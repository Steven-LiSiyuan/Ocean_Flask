/**
 * @file    battery.cpp
 * @brief   电池电压采样与低电量调光
 * @note    GPIO14 属于 ADC2。ESP32-S3 上 Wi-Fi 工作时 ADC2 读数可能失败，
 *          失败的读数直接丢弃，保留上一次的滤波值。
 * @license GPL-3.0（Ocean Flask v3 新增文件，随本固件按 GPL-3.0 发布）
 */
#include "battery.h"
#include "board_v3.h"
#include "rgb.h"
#include <Arduino.h>

#define SAMPLE_PERIOD_MS   500
#define EMA_ALPHA          0.25f
#define CRITICAL_COUNT     6      // 连续 6 次（约 3 s）低于截止电压才判定

static float    s_vbat_mv = 0.0f;
static uint32_t s_last_ms = 0;
static uint8_t  s_low_count = 0;
static uint16_t s_last_adc_mv = 0;   // 最近一次原始 ADC 读数（调试打印用）

static bool sample_mv(float* out) {
    // 避开灯珠数据发送：ADC2 读取会短暂关中断，打断 RMT 补数据导致闪烁
    bool locked = rgb_quiet_begin();
    uint32_t adc_mv = analogReadMilliVolts(PIN_ADC_VBAT);
    rgb_quiet_end(locked);
    s_last_adc_mv = (uint16_t)adc_mv;
    // 分压后 0.5~2.5 V 之外视为无效读数（ADC2 被 Wi-Fi 占用时会返回 0）
    if (adc_mv < 500 || adc_mv > 2500) return false;
    *out = (float)adc_mv * VBAT_DIVIDER_RATIO;
    return true;
}

static void update_critical(void) {
    if (s_vbat_mv > 0.0f && s_vbat_mv < (float)VBAT_CUTOFF_MV) {
        if (s_low_count < 255) s_low_count++;
    } else {
        s_low_count = 0;
    }
}

void battery_init(void) {
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_ADC_VBAT, ADC_11db);

    // 上电先取 8 次平均，便于开机时立即判断是否欠压
    float sum = 0.0f;
    int n = 0;
    for (int i = 0; i < 8; i++) {
        float v;
        if (sample_mv(&v)) { sum += v; n++; }
        delay(2);
    }
    s_vbat_mv = (n > 0) ? (sum / n) : 0.0f;
    // 开机时灯板还没上电，测到的是空载电压，所以用更高的 VBAT_BOOT_MIN_MV（回差）；
    // 运行中带载后仍按 VBAT_CUTOFF_MV 判定
    s_low_count = (s_vbat_mv > 0.0f && s_vbat_mv < (float)VBAT_BOOT_MIN_MV) ? CRITICAL_COUNT : 0;
    s_last_ms = millis();
}

void battery_update(void) {
    uint32_t now = millis();
    if (now - s_last_ms < SAMPLE_PERIOD_MS) return;
    s_last_ms = now;

    float v;
    if (!sample_mv(&v)) return;
    s_vbat_mv = (s_vbat_mv <= 0.0f) ? v : (1.0f - EMA_ALPHA) * s_vbat_mv + EMA_ALPHA * v;
    update_critical();
}

uint16_t battery_get_adc_mv(void) {
    return s_last_adc_mv;
}

uint16_t battery_get_mv(void) {
    return (uint16_t)(s_vbat_mv + 0.5f);
}

uint8_t battery_get_led_scale(void) {
    float mv = s_vbat_mv;
    if (mv <= 0.0f || mv >= (float)VBAT_DIM_START_MV) return 255;
    if (mv <= (float)VBAT_DIM_END_MV) return VBAT_DIM_MIN_SCALE;
    float t = (mv - (float)VBAT_DIM_END_MV) / (float)(VBAT_DIM_START_MV - VBAT_DIM_END_MV);
    return (uint8_t)(VBAT_DIM_MIN_SCALE + t * (255 - VBAT_DIM_MIN_SCALE) + 0.5f);
}

bool battery_is_critical(void) {
    return s_low_count >= CRITICAL_COUNT;
}

// 锂电池电压 → 剩余电量。参考常见单节锂聚合物电池的放电曲线，按灯亮着、约 0.2 A 放电时
// 电压会低几十 mV 做了下移；0 % 对应关机电压 VBAT_CUTOFF_MV。中间 3.7–3.9 V 一段曲线很平，
// 电压差几十 mV 就是 10–20 % 的电量，所以只适合看个大概。
static const struct { uint16_t mv; uint8_t pct; } kSocCurve[] = {
    {VBAT_CUTOFF_MV, 0},
    {3550,   5},
    {3680,  10},
    {3730,  20},
    {3760,  30},
    {3790,  40},
    {3820,  50},
    {3870,  60},
    {3930,  70},
    {4000,  80},
    {4080,  90},
    {4150, 100},
};

uint8_t battery_get_percent(void) {
    if (s_vbat_mv <= 0.0f) return 255;
    const int n = (int)(sizeof(kSocCurve) / sizeof(kSocCurve[0]));
    float mv = s_vbat_mv;
    if (mv <= (float)kSocCurve[0].mv) return 0;
    if (mv >= (float)kSocCurve[n - 1].mv) return 100;
    for (int i = 1; i < n; i++) {
        if (mv < (float)kSocCurve[i].mv) {
            float t = (mv - (float)kSocCurve[i - 1].mv) / (float)(kSocCurve[i].mv - kSocCurve[i - 1].mv);
            return (uint8_t)(kSocCurve[i - 1].pct + t * (kSocCurve[i].pct - kSocCurve[i - 1].pct) + 0.5f);
        }
    }
    return 100;
}
