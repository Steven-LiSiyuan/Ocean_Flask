/**
 * @file    time_sync.cpp
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 潮汐时间同步与水位映射
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#include "time_sync.h"
#include "wifi_credentials.h"

#include <Arduino.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <time.h>
#include <math.h>

static TaskHandle_t s_time_sync_task = nullptr;

// ------------------ 潮汐相关配置（可以按需修改）------------------
// 假设每天有两个完整潮汐周期，每个周期：
// - 从高潮到下一次低潮约 6 小时
// - 从低潮到下一次高潮约 6 小时
// 这里用一个 12 小时的简化模型，并用 8 段“八分算潮”近似每个 6 小时过程。
//
// 参考：我们用一个 8 段的累计高度表 s_tide_cumulative[0..8]，
// 表示从“起点潮位”到“终点潮位”的累计比例（0.0~1.0），
// 在每一小段内部再做线性插值。
//
// 你可以根据自己的八分算潮经验把这个数组改掉，比如：
//   - 低潮到高潮：前期涨得慢、中间快、后期再慢
//   - 数组必须单调不减，首元素为 0.0，最后一个元素为 1.0
static const float s_tide_cumulative[9] = {
    0.0f,  // 第 0 段起点
    0.05f, // 第 1 段末
    0.15f, // 第 2 段末
    0.35f, // 第 3 段末
    0.65f, // 第 4 段末
    0.85f, // 第 5 段末
    0.95f, // 第 6 段末
    0.99f, // 第 7 段末
    1.0f   // 终点
};

// 一个潮汐周期（从高潮到下一次高潮）的时长（秒）
// 这里简化为 12 小时，你可以略微调整（例如真实平均 12h25m）
static const float TIDE_CYCLE_SECONDS = 12.0f * 3600.0f;

// 参考高潮时刻（本地时间，单位：小时）
// 我们假定当天 00:00 左右是一个高潮时间，后面按 12 小时间隔重复。
// 如果你知道自己所在地某一个“基准高潮”的时刻，可以把这里改成那个时间。
static const float TIDE_REF_HIGH_HOUR = 0.0f;

// 将 [0,1] 范围内的“阶段进度”用 8 段线性插值成潮位高度（0~1）
static float tide_curve_eighths(float phase)
{
    if (phase <= 0.0f) return 0.0f;
    if (phase >= 1.0f) return 1.0f;

    float pos = phase * 8.0f;   // 落在 [0,8)
    int idx = (int)pos;         // 段索引 0..7
    float t = pos - (float)idx; // 段内插值 0..1

    float h0 = s_tide_cumulative[idx];
    float h1 = s_tide_cumulative[idx + 1];
    return h0 + (h1 - h0) * t;
}

static void do_ntp_sync(void) {
    char ssid[64] = {0};
    char pass[64] = {0};
    if (!wifi_credentials_load(ssid, sizeof(ssid), pass, sizeof(pass))) {
        Serial.println("[time_sync] 未保存 Wi-Fi 凭据，跳过 NTP 同步");
        return;
    }

    Serial.println("[time_sync] 开始 NTP 同步...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);

    const uint32_t connect_timeout_ms = 8000;
    uint32_t start_ms = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start_ms) < connect_timeout_ms) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[time_sync] Wi-Fi 连接失败");
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        return;
    }

    // 使用中国时区的 NTP 服务器
    configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
    
    
    // 等待时间同步完成
    const uint32_t ntp_timeout_ms = 5000;
    start_ms = millis();
    time_t now = 0;
    while ((now = time(nullptr)) < (time_t)(8 * 3600) && (millis() - start_ms) < ntp_timeout_ms) {
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    if (now >= (time_t)(8 * 3600)) {
        struct tm info;
        localtime_r(&now, &info);
        Serial.printf("[time_sync] NTP 同步成功，当前时间：%04d-%02d-%02d %02d:%02d:%02d\n",
                      info.tm_year + 1900,
                      info.tm_mon + 1,
                      info.tm_mday,
                      info.tm_hour,
                      info.tm_min,
                      info.tm_sec);

        // 同步成功后，打印一次当前水色，方便在串口监视器中观察
        uint8_t r, g, b;
        time_sync_get_color(&r, &g, &b);
        Serial.printf("[time_sync] 当前水色 RGB = (%u, %u, %u)\n", r, g, b);
    } else {
        Serial.println("[time_sync] NTP 同步超时");
    }

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

static void time_sync_task(void* arg) {
    (void)arg;

    for (;;) {
        // 等待手动唤醒发来的通知
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        // 收到通知后执行一次 NTP 同步
        do_ntp_sync();
    }
}

void time_sync_init(void) {
    // 设置时区为中国（UTC+8）
    setenv("TZ", "CST-8", 1);
    //setenv("TZ", "UTCm2+2", 1);//比中国晚十小时
    tzset();

    if (!s_time_sync_task) {
        xTaskCreatePinnedToCore(
            time_sync_task,
            "time_sync_task",
            4096,
            nullptr,
            1,
            &s_time_sync_task,
            1  // 放在 APP CPU 上运行
        );
    }

    // 开机后立即触发一次 NTP 同步（如果任务已创建），
    // 避免长时间处于默认时间导致蓝色值不随真实时间变化。
//    if (s_time_sync_task) {
//        xTaskNotifyGive(s_time_sync_task);
//    }
}

void time_sync_on_manual_wakeup(void) {
    if (s_time_sync_task) {
        xTaskNotifyGive(s_time_sync_task);
    }
}

// ------------------ 一天中的水色 ------------------
// 只决定色调（饱和度）；亮度由仿真的水量决定，最亮一格的最大通道恒为 PANEL_LED_VALUE_MAX。
// 灯珠离眼睛很近，三种颜色都掺了一些白，饱和度比纯色低。
typedef struct { float hour; uint8_t r, g, b; } color_key_t;

#define COLOR_MORNING    110, 255, 150   // 早上：薄荷绿
#define COLOR_AFTERNOON   90, 165, 255   // 下午：天蓝
#define COLOR_NIGHT      255,   0,  75   // 晚上：原来的紫色（时间没校准时看到的就是它）

// 按时间排序；相邻两个关键点之间线性渐变，最后一个和第一个（+24 h）之间也一样
static const color_key_t s_color_keys[] = {
    { 5.0f, COLOR_NIGHT},      // 5:00 起由紫色渐变……
    { 7.0f, COLOR_MORNING},    // ……到 7:00 变成绿色
    {11.0f, COLOR_MORNING},
    {13.0f, COLOR_AFTERNOON},  // 11:00–13:00 绿色渐变到蓝色
    {17.0f, COLOR_AFTERNOON},
    {19.0f, COLOR_NIGHT},      // 17:00–19:00 蓝色渐变到紫色，之后一直是紫色到第二天 5:00
};

// 时间早于 2023-11 说明还没校准过（上电后从 1970 年开始计时）
static bool time_is_valid(time_t now) {
    return now >= (time_t)1700000000;
}

void time_sync_get_color(uint8_t* r, uint8_t* g, uint8_t* b) {
    const color_key_t night = {0.0f, COLOR_NIGHT};
    *r = night.r; *g = night.g; *b = night.b;

    time_t now = time(nullptr);
    if (!time_is_valid(now)) return;

    struct tm info;
    localtime_r(&now, &info);
    float h = (float)info.tm_hour + (float)info.tm_min / 60.0f + (float)info.tm_sec / 3600.0f;

    const int n = (int)(sizeof(s_color_keys) / sizeof(s_color_keys[0]));
    if (h < s_color_keys[0].hour) h += 24.0f;  // 第一个关键点之前，算到前一天的最后一段
    for (int i = 0; i < n; i++) {
        const color_key_t* a = &s_color_keys[i];
        const color_key_t* z = &s_color_keys[(i + 1) % n];
        float h0 = a->hour;
        float h1 = z->hour + ((i + 1 == n) ? 24.0f : 0.0f);
        if (h < h0 || h >= h1) continue;
        float t = (h1 > h0) ? (h - h0) / (h1 - h0) : 0.0f;
        *r = (uint8_t)lrintf((float)a->r + ((float)z->r - (float)a->r) * t);
        *g = (uint8_t)lrintf((float)a->g + ((float)z->g - (float)a->g) * t);
        *b = (uint8_t)lrintf((float)a->b + ((float)z->b - (float)a->b) * t);
        return;
    }
}

float time_sync_get_tide_level(void) {
    time_t now = time(nullptr);
    if (now <= 0) {
        // 时间尚未同步时，返回中等潮位，避免一开始就极端高潮/低潮
        return 0.5f;
    }

    struct tm info;
    localtime_r(&now, &info);

    // 当前本地时间（以秒计）
    float hour_f = (float)info.tm_hour +
                   (float)info.tm_min / 60.0f +
                   (float)info.tm_sec / 3600.0f;  // [0,24)
    if (hour_f < 0.0f || hour_f >= 24.0f) {
        return 0.5f;
    }

    // 以某个“参考高潮时刻”为 0，相对于这个高潮的秒数
    float ref_high_sec = TIDE_REF_HIGH_HOUR * 3600.0f;
    float day_sec = hour_f * 3600.0f;
    float rel_sec = day_sec - ref_high_sec;

    // 折算到一个 12 小时潮汐周期内 [0, TIDE_CYCLE_SECONDS)
    float cycle = TIDE_CYCLE_SECONDS;
    // 做一个浮点 fmod，结果落在 [-cycle, cycle)
    float phase_sec = fmodf(rel_sec, cycle);
    if (phase_sec < 0.0f) {
        phase_sec += cycle;
    }

    // [0,1) 表示从“参考高潮”开始的相位
    float cycle_phase = phase_sec / cycle; // 0.0 -> 1.0

    // 0.0~0.5: 从高潮往低潮的 6 小时
    // 0.5~1.0: 从低潮往下一次高潮的 6 小时
    float tide_level;
    if (cycle_phase < 0.5f) {
        // 第一半个周期：从 1.0 下降到 0.0
        float phase_down = cycle_phase / 0.5f; // 0..1
        float h = tide_curve_eighths(phase_down);
        tide_level = 1.0f - h;
    } else {
        // 第二半个周期：从 0.0 上升到 1.0
        float phase_up = (cycle_phase - 0.5f) / 0.5f; // 0..1
        tide_level = tide_curve_eighths(phase_up);
    }

    if (tide_level < 0.0f) tide_level = 0.0f;
    if (tide_level > 1.0f) tide_level = 1.0f;
    return tide_level;
}
