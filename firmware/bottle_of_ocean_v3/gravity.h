/**
 * @file    gravity.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 重力感应接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#ifndef GRAVITY_H
#define GRAVITY_H

#include <stdbool.h>

typedef struct {
    float gx;
    float gy;
    bool valid;
} gravity_xy_t;

void gravity_init(void);
void gravity_set(float gx, float gy);
gravity_xy_t gravity_get(void);
bool gravity_is_valid(void);

// Start gravity sensor producer task (current backend: QMI8658A).
int gravity_sensor_start(void);  // 返回0表示成功，非0表示失败

// 让重力传感器（QMI8658A）进入睡眠模式以降低功耗
void gravity_sensor_sleep(void);

#endif

