/**
 * @file    wifi_provisioning.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 配网接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 开始配网模式：停止仿真、显示提示图案、开启热点与网页配网
// 返回 true 表示启动成功
bool wifi_provisioning_start(void);

// 在 loop() 中周期调用，驱动 DNS/WebServer
void wifi_provisioning_update(void);

// 是否处于配网模式
bool wifi_provisioning_is_active(void);

// 主动退出配网模式（无论是否成功）
void wifi_provisioning_stop(void);

#ifdef __cplusplus
}
#endif


