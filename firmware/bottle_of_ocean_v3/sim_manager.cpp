/**
 * @file    sim_manager.cpp
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 仿真调度
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#include "sim_manager.h"
#include "water_sim.h"

static sim_runtime_config_t s_cfg = {
    .core_id = 1,
    .stack_size = 8192,
    .priority = 5,
    .stop_timeout_ms = 1000,
};

static sim_mode_t s_current = SIM_MODE_NONE;
static bool s_inited = false;

static int start_mode(sim_mode_t mode) {
    if (mode == SIM_MODE_WATER) {
        return water_sim_start(s_cfg.core_id, s_cfg.stack_size, s_cfg.priority);
    }
    return -1;
}

static int stop_mode(sim_mode_t mode) {
    if (mode == SIM_MODE_WATER) {
        return water_sim_stop(s_cfg.stop_timeout_ms);
    }
    return 0;
}

int sim_manager_init(const sim_runtime_config_t* cfg) {
    if (cfg) {
        s_cfg = *cfg;
    }
    s_current = SIM_MODE_NONE;
    s_inited = true;
    return 0;
}

int sim_manager_start(sim_mode_t mode) {
    if (!s_inited) {
        return -1;
    }
    if (s_current != SIM_MODE_NONE) {
        return -1;
    }

    int err = start_mode(mode);
    if (err == 0) {
        s_current = mode;
    }
    return err;
}

int sim_manager_stop(void) {
    if (!s_inited) {
        return -1;
    }

    int err = stop_mode(s_current);
    s_current = SIM_MODE_NONE;
    return err;
}

sim_mode_t sim_manager_current(void) {
    return s_current;
}

