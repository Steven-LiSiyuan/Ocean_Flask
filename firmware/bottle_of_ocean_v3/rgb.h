/**
 * @file    rgb.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - RGB 接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#ifndef __RGB_H_
#define __RGB_H_
#include <stdint.h>

void rgb_init(void);
void rgb_deinit(void);
void rgb_set(uint32_t index, uint8_t r, uint8_t g, uint8_t b);
void rgb_set_fast(uint32_t index, uint8_t r, uint8_t g, uint8_t b);
void rgb_clear(void);
void rgb_set_hsv(uint32_t index, uint16_t hue, uint16_t light);
void rgb_show(void);
void rgb_set_brightness(uint8_t brightness);
uint8_t rgb_get_brightness(void);

// Ocean Flask v3
void rgb_power_on(void);                 // 灯板上电（GPIO4 = HIGH）
void rgb_power_off(void);                // 灯板断电（GPIO4 = LOW），DIN 拉低
void rgb_set_power_scale(uint8_t scale); // 电池亮度系数 0~255
// 读 ADC 前调用：等当前一帧灯珠数据发完，并在 rgb_quiet_end() 之前不让下一帧开始
bool rgb_quiet_begin(void);
void rgb_quiet_end(bool locked);         // 传入 rgb_quiet_begin() 的返回值

#endif // !__RGB_H_

