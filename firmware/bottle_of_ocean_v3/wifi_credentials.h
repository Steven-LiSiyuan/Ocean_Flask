/**
 * @file    wifi_credentials.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 凭据接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// 从 NVS 读取 WiFi 凭据；返回 true 表示存在且非空
bool wifi_credentials_load(char* ssid_out, size_t ssid_out_len,
                           char* pass_out, size_t pass_out_len);

// 保存 WiFi 凭据到 NVS；ssid 不能为空
bool wifi_credentials_save(const char* ssid, const char* pass);

// 清除 WiFi 凭据
void wifi_credentials_clear(void);

#ifdef __cplusplus
}
#endif


