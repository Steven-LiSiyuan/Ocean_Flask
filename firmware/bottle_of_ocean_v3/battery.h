/**
 * @file    battery.h
 * @brief   电池电压采样（GPIO14 / ADC_VBAT）与低电量调光
 * @license GPL-3.0（Ocean Flask v3 新增文件，随本固件按 GPL-3.0 发布）
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

void battery_init(void);
// 在 loop() 中周期调用，内部每 500 ms 采样一次
void battery_update(void);
// 滤波后的电池电压（mV），尚无有效采样时返回 0
uint16_t battery_get_mv(void);
// 最近一次 GPIO14 原始读数（mV，分压后），不额外触发 ADC
uint16_t battery_get_adc_mv(void);
// 根据电压给出的灯板亮度系数（0~255，255 = 不限制）
uint8_t battery_get_led_scale(void);
// 按电压估算的剩余电量（0~100 %，0 = 快到关机电压），尚无有效采样时返回 255。
// 只是估算：读数是灯亮着（带载）时的电压，误差约 ±10 %；插着 USB 充电时会显示偏高
uint8_t battery_get_percent(void);
// 运行中：电压持续低于 VBAT_CUTOFF_MV；battery_init() 之后：开机电压低于 VBAT_BOOT_MIN_MV
bool battery_is_critical(void);
