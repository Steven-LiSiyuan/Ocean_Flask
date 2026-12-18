/**
 * @file    board_info.cpp
 * @brief   板子信息画面（12 连击触发）
 * @license GPL-3.0（Ocean Flask 新增文件，随本固件按 GPL-3.0 发布）
 *
 * 内容取自 v4 顶层丝印：一个爱心和两只猫脸的小图案，以及两行字
 * "Ocean_Flask_v4" / "For Lanstine"。灯板只有 8 颗宽，两行字并排放不下，
 * 所以先静态显示图案，再沿长边依次滚动两行字，循环 INFO_CYCLES 遍后回到水的画面。
 *
 * 画布按"横过来看"定义：长 32（u，阅读方向）× 高 8（v，0 = 字的顶部）。
 */
#include "board_info.h"
#include "panel_config.h"
#include "rgb.h"
#include "sim_manager.h"
#include <Arduino.h>
#include <string.h>

// ---------- 方向（第一次刷完看效果再调）----------
// 1 = 字从下往上读，字头朝左，和丝印一致（把瓶子逆时针转 90° 看是正的）；
// 0 = 字从上往下读，字头朝右（把瓶子顺时针转 90° 看是正的）
#define INFO_READ_BOTTOM_TO_TOP 1
// 字是镜像的就改成 1
#define INFO_MIRROR 0

#define INFO_CYCLES       2      // 播放几遍后自动回到水的画面
#define PICTURE_MS        2500   // 图案停留时间
#define SCROLL_STEP_MS    50     // 每滚动 1 格的时间（20 格/秒）
#define TEXT_GAP_MS       300    // 两行字之间的空档

#define CANVAS_W 32
#define CANVAS_H 8

static const char* kLine1 = "Ocean_Flask_v4";
static const char* kLine2 = "For Lanstine";

// 颜色：丝印是黄色；亮度和水的画面差不多（灯珠离眼睛很近，不用太亮）
static const uint8_t TEXT_R = 45, TEXT_G = 30, TEXT_B = 0;
static const uint8_t HEART_R = 50, HEART_G = 0, HEART_B = 12;

// 图案：32 × 8，'#' = 黄色，'@' = 粉色（爱心），其余不亮。按丝印手绘的简化版，可以直接改这里
static const char* const kPicture[CANVAS_H] = {
    "............#.....#.............",
    "..@@.@@....#.#...#.#....#...#...",
    ".@..@..@...#..###..#...#.###.#..",
    ".@.....@...#.......#...#.....#..",
    "..@...@....#.#...#.#...#.#.#.#..",
    "...@.@.....#..#.#..#...#..#..#..",
    "....@.......#.....#.....#...#...",
    ".............#####.......###....",
};

// 5×7 字模（列优先，bit0 = 最上面一行），只收录用到的字符
struct Glyph { char c; uint8_t col[5]; };
static const Glyph kFont[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
    {'_', {0x40, 0x40, 0x40, 0x40, 0x40}},
    {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'a', {0x20, 0x54, 0x54, 0x54, 0x78}},
    {'c', {0x38, 0x44, 0x44, 0x44, 0x20}},
    {'e', {0x38, 0x54, 0x54, 0x54, 0x18}},
    {'i', {0x00, 0x44, 0x7D, 0x40, 0x00}},
    {'k', {0x7F, 0x10, 0x28, 0x44, 0x00}},
    {'l', {0x00, 0x41, 0x7F, 0x40, 0x00}},
    {'n', {0x7C, 0x08, 0x04, 0x04, 0x78}},
    {'o', {0x38, 0x44, 0x44, 0x44, 0x38}},
    {'r', {0x7C, 0x08, 0x04, 0x04, 0x08}},
    {'s', {0x48, 0x54, 0x54, 0x54, 0x20}},
    {'t', {0x04, 0x3F, 0x44, 0x40, 0x20}},
    {'v', {0x1C, 0x20, 0x40, 0x20, 0x1C}},
};

static bool s_active = false;
static uint32_t s_start_ms = 0;
static int32_t s_last_frame = -1;

static const uint8_t* glyph(char c) {
    for (size_t i = 0; i < sizeof(kFont) / sizeof(kFont[0]); i++) {
        if (kFont[i].c == c) return kFont[i].col;
    }
    return kFont[0].col;  // 没收录的字符当空格
}

static void set_px(int u, int v, uint8_t r, uint8_t g, uint8_t b) {
    if (u < 0 || u >= CANVAS_W || v < 0 || v >= CANVAS_H) return;
#if INFO_READ_BOTTOM_TO_TOP
    int x = v;
    int y = PANEL_HEIGHT - 1 - u;
#else
    int x = PANEL_WIDTH - 1 - v;
    int y = u;
#endif
#if INFO_MIRROR
    x = PANEL_WIDTH - 1 - x;
#endif
    rgb_set_fast((uint32_t)panel_led_index(x, y), r, g, b);
}

static void draw_picture(void) {
    for (int v = 0; v < CANVAS_H; v++) {
        for (int u = 0; u < CANVAS_W && kPicture[v][u]; u++) {
            char c = kPicture[v][u];
            if (c == '#') set_px(u, v, TEXT_R, TEXT_G, TEXT_B);
            else if (c == '@') set_px(u, v, HEART_R, HEART_G, HEART_B);
        }
    }
}

static int text_width(const char* s) {
    return (int)strlen(s) * 6 - 1;  // 每个字 5 列 + 1 列间隔
}

// shift = 0 时整行刚好在画布外（阅读方向的末端），之后逐格往前移
static void draw_text(const char* s, int shift) {
    int u0 = CANVAS_W - shift;
    for (int i = 0; s[i]; i++) {
        const uint8_t* g = glyph(s[i]);
        for (int c = 0; c < 5; c++) {
            int u = u0 + i * 6 + c;
            if (u < 0 || u >= CANVAS_W) continue;
            for (int b = 0; b < 7; b++) {
                if (g[c] & (1 << b)) set_px(u, b, TEXT_R, TEXT_G, TEXT_B);
            }
        }
    }
}

static uint32_t scroll_ms(const char* s) {
    return (uint32_t)(CANVAS_W + text_width(s)) * SCROLL_STEP_MS;
}

static uint32_t cycle_ms(void) {
    return PICTURE_MS + scroll_ms(kLine1) + TEXT_GAP_MS + scroll_ms(kLine2) + TEXT_GAP_MS;
}

void board_info_start(void) {
    if (s_active) return;
    Serial.println("[info] showing board info");
    sim_manager_stop();
    rgb_clear();
    rgb_show();
    s_active = true;
    s_start_ms = millis();
    s_last_frame = -1;
}

void board_info_stop(void) {
    if (!s_active) return;
    Serial.println("[info] back to water");
    rgb_clear();
    rgb_show();
    sim_manager_start(SIM_MODE_WATER);
    s_active = false;
}

bool board_info_is_active(void) {
    return s_active;
}

bool board_info_update(void) {
    if (!s_active) return false;

    uint32_t elapsed = millis() - s_start_ms;
    uint32_t cyc = cycle_ms();
    if (elapsed >= cyc * INFO_CYCLES) {
        board_info_stop();
        return false;
    }
    uint32_t t = elapsed % cyc;

    // 算出这一刻应该显示哪一帧，帧没变就不重画
    int32_t frame;
    const char* line = nullptr;
    int shift = 0;
    if (t < PICTURE_MS) {
        frame = 0;
    } else if ((t -= PICTURE_MS) < scroll_ms(kLine1)) {
        line = kLine1;
        shift = (int)(t / SCROLL_STEP_MS);
        frame = 1000 + shift;
    } else if ((t -= scroll_ms(kLine1)) < TEXT_GAP_MS) {
        frame = 1;  // 空档：全灭
    } else if ((t -= TEXT_GAP_MS) < scroll_ms(kLine2)) {
        line = kLine2;
        shift = (int)(t / SCROLL_STEP_MS);
        frame = 2000 + shift;
    } else {
        frame = 1;
    }
    frame += (int32_t)(elapsed / cyc) * 10000;  // 下一遍的同一帧也要重画
    if (frame == s_last_frame) return true;
    s_last_frame = frame;

    rgb_clear();
    if (frame % 10000 == 0) draw_picture();
    else if (line) draw_text(line, shift);
    rgb_show();
    return true;
}
