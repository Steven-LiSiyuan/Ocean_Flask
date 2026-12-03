/**
 * @file    sim_manager.h
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 仿真调度接口
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#pragma once

#include <stdint.h>


#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SIM_MODE_NONE = -1,
    SIM_MODE_WATER = 0,
} sim_mode_t;

typedef struct {
    int core_id;
    uint32_t stack_size;
    int priority;
    uint32_t stop_timeout_ms;
} sim_runtime_config_t;

int sim_manager_init(const sim_runtime_config_t* cfg);
int sim_manager_start(sim_mode_t mode);
int sim_manager_stop(void);
sim_mode_t sim_manager_current(void);

#ifdef __cplusplus
}
#endif
