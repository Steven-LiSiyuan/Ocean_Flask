/**
 * @file    battery_view.h
 * @brief   电量画面：3 连击后显示电池图标和剩余电量百分比
 * @license GPL-3.0（Ocean Flask 新增文件，随本固件按 GPL-3.0 发布）
 */
#pragma once

#include <stdbool.h>

// 停止水的仿真，开始显示电量
void battery_view_start(void);
// 在 loop() 中周期调用；显示约 4 秒后自动退出并返回 false
bool battery_view_update(void);
// 立即退出，回到水的画面
void battery_view_stop(void);
bool battery_view_is_active(void);
