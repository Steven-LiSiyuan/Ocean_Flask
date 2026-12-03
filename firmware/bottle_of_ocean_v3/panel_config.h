/**
 * @file    panel_config.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 灯板参数配置
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#ifndef PANEL_CONFIG_H
#define PANEL_CONFIG_H

// 修改为8x32点阵屏
#define PANEL_WIDTH 8
#define PANEL_HEIGHT 32
#define PANEL_LED_COUNT (PANEL_WIDTH * PANEL_HEIGHT)

// 1: odd rows reversed, 0: normal row-major.
#define PANEL_SERPENTINE 1

// Unified max value for LED channels used by all simulators.
#define PANEL_LED_VALUE_MAX 30

static inline int panel_led_index(int x, int y) {
#if PANEL_SERPENTINE
    if (y & 1) {
        return y * PANEL_WIDTH + (PANEL_WIDTH - 1 - x);
    }
#endif
    return y * PANEL_WIDTH + x;
}

#endif
