/**
 * @file    sleep_manager.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 睡眠管理接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// v3：灯板电源引脚见 board_v3.h（PIN_LED_POWER，高有效）

typedef void (*sleep_manager_key_cb_t)(void);

// 初始化睡眠管理器
// key_pin: 按键引脚（GPIO2）
// idle_timeout_ms: 无操作超时时间（毫秒），默认30000（实际值由 bottle_of_ocean_v3.ino 的 SLEEP_IDLE_TIMEOUT_MS 传入）
int sleep_manager_init(uint8_t key_pin, uint32_t idle_timeout_ms);

// 启动睡眠管理器（需要在主循环中定期调用）
int sleep_manager_start(void);

// 设置按键“按下沿”(松开->按下, 高->低)回调
// 注意：回调在 sleep_manager_update() 的上下文中执行，应尽量短小且非阻塞
void sleep_manager_set_key_press_callback(sleep_manager_key_cb_t cb);

// 更新按键状态（检测到按键按下时调用，重置计时器）
void sleep_manager_reset_timer(void);

// 处理睡眠管理逻辑（在主循环中调用）
void sleep_manager_update(void);

// 立即关灯并进入深度睡眠（低电量保护用，可在 sleep_manager_init 之前调用）
void sleep_manager_sleep_now(void);

// 获取当前是否处于睡眠状态
bool sleep_manager_is_sleeping(void);

#ifdef __cplusplus
}
#endif
