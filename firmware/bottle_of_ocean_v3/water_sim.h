/**
 * @file    water_sim.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 流体仿真接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int water_sim_start(int core_id, uint32_t stack_size, int priority);
int water_sim_stop(uint32_t timeout_ms);
bool water_sim_is_running(void);

#ifdef __cplusplus
}
#endif

