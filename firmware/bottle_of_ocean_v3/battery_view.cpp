/**
 * @file    battery_view.cpp
 * @brief   电量画面（长按 3 秒触发）
 * @license GPL-3.0（Ocean Flask 新增文件，随本固件按 GPL-3.0 发布）
 *
 * 横屏画布（canvas.h，32 × 8，和板子信息同一个方向）：
 *
 *   u 0........18 19   22.......31
 *     .#################.          v0   电池外框（圆角）+ 右侧正极凸点
 *     #.................#
 *     #.FFFFFFFFFFFFFFF.##  888    v2   F = 电量条（15 格），外框和电量条之间留 1 格空隙
 *     #.FFFFFFFFFFFFFFF.##  8 8         右边是 3×5 数字的百分比（"1" 只占 1 列，100 也放得下）
 *     #.FFFFFFFFFFFFFFF.##  888
 *     #.FFFFFFFFFFFFFFF.##  8 8    v5
 *     #.................#   888
 *     .#################.          v7
 *
 * 动画：前 0.8 秒电量条从空涨到当前电量，数字同步往上数；之后一道亮光扫过电量条。
 * 按着触摸时一直显示，松手约 3 秒后回到水的画面。
 * 电量低于 15 % 时电量条改为闪烁。颜色：≥ 50 % 青绿，20–49 % 琥珀，< 20 % 红。
 */
#include "battery_view.h"
#include "battery.h"
#include "canvas.h"
#include "sim_manager.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

#define LINGER_MS        3000   // 松手后再显示多久
#define SWEEP_MS         800    // 电量条涨上来的时间
#define FRAME_MS         33     // 约 30 帧/秒
#define SCAN_PERIOD_MS   1400   // 扫光每隔多久一次
#define SCAN_RUN_MS      700    // 扫光走完电量条的时间
#define LOW_PCT          15     // 低于这个电量时闪烁
#define BLINK_MS         350

// 版面（canvas 坐标）
#define BODY_U1   18    // 外框右边那一列
#define NUB_U     19    // 正极凸点
#define FILL_U0   2
#define FILL_N    15    // 电量条长度（格）
#define FILL_V0   2
#define FILL_V1   5
#define DIG_U0    22    // 数字区域起点
#define DIG_W     10    // 数字区域宽度
#define DIG_V     2     // 数字顶部所在行，和电量条顶部对齐

// 颜色（写入时还会乘 LED_BRIGHTNESS_PERCENT），整体和水的亮度相当
struct Rgb { uint8_t r, g, b; };
static const Rgb kOutline = { 8, 14, 18};   // 冷白偏青
static const Rgb kDigits  = {16, 18, 20};   // 白
static const Rgb kHigh    = { 2, 22, 12};   // 青绿
static const Rgb kMid     = {22, 14,  0};   // 琥珀
static const Rgb kLow     = {24,  3,  2};   // 红

// 3×5 数字：每行一个字节，bit (w-1-列) = 1 表示亮
struct Digit { char c; uint8_t w; uint8_t rows[5]; };
static const Digit kFont[] = {
    {'0', 3, {7, 5, 5, 5, 7}},
    {'1', 1, {1, 1, 1, 1, 1}},
    {'2', 3, {7, 1, 7, 4, 7}},
    {'3', 3, {7, 1, 7, 1, 7}},
    {'4', 3, {5, 5, 7, 1, 1}},
    {'5', 3, {7, 4, 7, 1, 7}},
    {'6', 3, {7, 4, 7, 5, 7}},
    {'7', 3, {7, 1, 1, 1, 1}},
    {'8', 3, {7, 5, 7, 5, 7}},
    {'9', 3, {7, 5, 7, 1, 7}},
    {'-', 3, {0, 0, 7, 0, 0}},
};

static bool s_active = false;
static uint32_t s_start_ms = 0;
static uint32_t s_last_held_ms = 0;  // 最后一次看到触摸还按着的时间
static int32_t s_last_frame = -1;
static uint8_t s_pct = 255;  // 进入画面时的电量（255 = 读不到）

static const Digit* find_digit(char c) {
    for (size_t i = 0; i < sizeof(kFont) / sizeof(kFont[0]); i++) {
        if (kFont[i].c == c) return &kFont[i];
    }
    return nullptr;
}

static void put(int u, int v, Rgb c, float k = 1.0f) {
    float r = c.r * k, g = c.g * k, b = c.b * k;
    canvas_set(u, v,
               (uint8_t)(r > 255.0f ? 255 : lrintf(r)),
               (uint8_t)(g > 255.0f ? 255 : lrintf(g)),
               (uint8_t)(b > 255.0f ? 255 : lrintf(b)));
}

static void draw_outline(void) {
    for (int u = 1; u < BODY_U1; u++) {   // 上下边，跳过四个角做成圆角
        put(u, 0, kOutline);
        put(u, CANVAS_H - 1, kOutline);
    }
    for (int v = 1; v < CANVAS_H - 1; v++) {
        put(0, v, kOutline);
        put(BODY_U1, v, kOutline);
    }
    for (int v = FILL_V0; v <= FILL_V1; v++) put(NUB_U, v, kOutline);
}

// pct 可以是小数（动画中间值）；最后一格按小数部分调暗，涨上来时看起来是连续的
static void draw_fill(float pct, Rgb c, int scan_col) {
    float len = pct * FILL_N / 100.0f;
    if (pct > 0.0f && len < 1.0f) len = 1.0f;  // 有电就至少亮一格
    int full = (int)len;
    float frac = len - (float)full;
    for (int i = 0; i < FILL_N; i++) {
        float k = (i < full) ? 1.0f : ((i == full) ? frac : 0.0f);
        if (k < 0.05f) continue;
        if (i == scan_col) k = 1.8f;  // 扫光
        for (int v = FILL_V0; v <= FILL_V1; v++) put(FILL_U0 + i, v, c, k);
    }
}

static void draw_number(const char* s) {
    int w = -1;
    for (const char* p = s; *p; p++) {
        const Digit* d = find_digit(*p);
        if (d) w += d->w + 1;
    }
    int u = DIG_U0 + (DIG_W - w + 1) / 2;
    for (const char* p = s; *p; p++) {
        const Digit* d = find_digit(*p);
        if (!d) continue;
        for (int r = 0; r < 5; r++) {
            for (int c = 0; c < d->w; c++) {
                if (d->rows[r] & (1 << (d->w - 1 - c))) put(u + c, DIG_V + r, kDigits);
            }
        }
        u += d->w + 1;
    }
}

static Rgb color_for(uint8_t pct) {
    if (pct >= 50) return kHigh;
    if (pct >= 20) return kMid;
    return kLow;
}

void battery_view_start(void) {
    if (s_active) return;
    s_pct = battery_get_percent();
    Serial.printf("[batt] showing battery: VBAT=%u mV, %u%%\n", battery_get_mv(), s_pct);
    sim_manager_stop();
    rgb_clear();
    rgb_show();
    s_active = true;
    s_start_ms = millis();
    s_last_held_ms = s_start_ms;
    s_last_frame = -1;
}

void battery_view_stop(bool resume_water) {
    if (!s_active) return;
    rgb_clear();
    rgb_show();
    if (resume_water) sim_manager_start(SIM_MODE_WATER);
    s_active = false;
}

bool battery_view_is_active(void) {
    return s_active;
}

bool battery_view_update(bool key_held) {
    if (!s_active) return false;

    uint32_t now = millis();
    if (key_held) s_last_held_ms = now;
    if (now - s_last_held_ms >= LINGER_MS) {
        battery_view_stop(true);
        return false;
    }
    uint32_t t = now - s_start_ms;
    int32_t frame = (int32_t)(t / FRAME_MS);
    if (frame == s_last_frame) return true;
    s_last_frame = frame;

    rgb_clear();
    draw_outline();

    if (s_pct > 100) {  // 读不到电压
        draw_number("--");
        rgb_show();
        return true;
    }

    // 前 SWEEP_MS 用缓出曲线从 0 涨到当前电量，之后保持
    float x = (t >= SWEEP_MS) ? 1.0f : (float)t / (float)SWEEP_MS;
    float ease = 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x);
    float shown = (float)s_pct * ease;

    int scan = -1;
    bool visible = true;
    if (t >= SWEEP_MS) {
        if (s_pct < LOW_PCT) {
            visible = ((t / BLINK_MS) % 2) == 0;
        } else {
            uint32_t ph = (t - SWEEP_MS) % SCAN_PERIOD_MS;
            int full = (int)((float)s_pct * FILL_N / 100.0f);
            if (ph < SCAN_RUN_MS && full > 0) scan = (int)(ph * (uint32_t)full / SCAN_RUN_MS);
        }
    }
    if (visible) draw_fill(shown, color_for(s_pct), scan);

    char buf[4];
    snprintf(buf, sizeof(buf), "%u", (unsigned)lrintf(shown));
    draw_number(buf);
    rgb_show();
    return true;
}
