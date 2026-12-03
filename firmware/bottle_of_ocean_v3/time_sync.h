/**
 * @file    time_sync.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 时间同步接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 初始化时间同步模块（创建后台任务、设置时区等）
void time_sync_init(void);

// 在“手动唤醒”（按键从深度睡眠唤醒）时调用，触发后台 NTP 同步
void time_sync_on_manual_wakeup(void);

// 根据当前本地时间（时）计算蓝色通道的值：
// - 0:00 -> 12:00 逐小时从 0 增加到 255
// - 12:00 -> 24:00 逐小时从 255 降到 0
uint8_t time_sync_get_blue(void);

// 根据当前本地时间计算潮位因子（0.0 = 最低潮, 1.0 = 最高潮）
// 实现为“8 段分段线性近似”的潮差曲线，你可以在 time_sync.cpp 里修改
// s_tide_cumulative[] 数组来微调每一段的权重，实现你习惯的“八分算潮法”。
float time_sync_get_tide_level(void);

#ifdef __cplusplus
}
#endif


