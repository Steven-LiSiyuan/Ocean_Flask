/**
 * @file    board_info.h
 * @brief   板子信息画面：12 连击后显示丝印上的小图案和 "Ocean_Flask_v4" / "For Lanstine"
 * @license GPL-3.0（Ocean Flask 新增文件，随本固件按 GPL-3.0 发布）
 */
#pragma once

#include <stdbool.h>

// 停止水的仿真，开始播放板子信息
void board_info_start(void);
// 在 loop() 中周期调用；播放结束（循环 INFO_CYCLES 遍）后自动退出并返回 false
bool board_info_update(void);
// 立即退出，回到水的画面
void board_info_stop(void);
bool board_info_is_active(void);
