/**
 * @file    battery_view.h
 * @brief   电量画面：长按 3 秒后显示电池图标和剩余电量百分比
 * @license GPL-3.0（Ocean Flask 新增文件，随本固件按 GPL-3.0 发布）
 */
#pragma once

#include <stdbool.h>

// 停止水的仿真，开始显示电量
void battery_view_start(void);
// 在 loop() 中周期调用，key_held = 触摸是否还按着。按着时一直显示，
// 松手约 3 秒后自动退出（回到水的画面）并返回 false
bool battery_view_update(bool key_held);
// 立即退出；resume_water = true 回到水的画面，false 只关掉画面（马上要切到别的画面时用）
void battery_view_stop(bool resume_water);
bool battery_view_is_active(void);
