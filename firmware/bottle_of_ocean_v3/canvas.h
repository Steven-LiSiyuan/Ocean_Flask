/**
 * @file    canvas.h
 * @brief   横屏画布：把灯板横过来当 32 × 8 的屏幕用（板子信息、电量显示共用）
 * @license GPL-3.0（Ocean Flask 新增文件，随本固件按 GPL-3.0 发布）
 *
 * u：沿长边，0..31，阅读方向（从左往右）；v：沿短边，0..7，0 = 字的顶部。
 */
#pragma once

#include "panel_config.h"
#include "rgb.h"

#define CANVAS_W 32
#define CANVAS_H 8

// ---------- 方向（已上板确认：默认值是对的）----------
// 1 = 从下往上读，字头朝左，和丝印一致（把瓶子逆时针转 90° 看是正的）；
// 0 = 从上往下读，字头朝右（把瓶子顺时针转 90° 看是正的）
#define CANVAS_READ_BOTTOM_TO_TOP 1
// 画面是镜像的就改成 1
#define CANVAS_MIRROR 0

static inline void canvas_set(int u, int v, uint8_t r, uint8_t g, uint8_t b) {
    if (u < 0 || u >= CANVAS_W || v < 0 || v >= CANVAS_H) return;
#if CANVAS_READ_BOTTOM_TO_TOP
    int x = v;
    int y = PANEL_HEIGHT - 1 - u;
#else
    int x = PANEL_WIDTH - 1 - v;
    int y = u;
#endif
#if CANVAS_MIRROR
    x = PANEL_WIDTH - 1 - x;
#endif
    rgb_set_fast((uint32_t)panel_led_index(x, y), r, g, b);
}
