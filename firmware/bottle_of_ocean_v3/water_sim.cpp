/**
 * @file    water_sim.cpp
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 水流体仿真（调色板与水位）
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 */

#include "water_sim.h"
#include "flip.h"
#include "gravity.h"
#include "panel_config.h"
#include "rgb.h"
#include "time_sync.h"
#include <math.h>
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define W PANEL_WIDTH
#define H PANEL_HEIGHT
#define LED_COUNT PANEL_LED_COUNT

#define SIM_FPS 30

#define LED_VAL_MAX_I PANEL_LED_VALUE_MAX
#define LED_VAL_MAX_F ((float)PANEL_LED_VALUE_MAX)
#define LED_LEVELS (LED_VAL_MAX_I + 1)

// ------------------ 潮汐控制相关常量（你可以修改这两个值）------------------
// 最高潮时对应的水量倍率（相对于创建 FlipFluid 时的“基础水量”）：
// 1.0 表示“基础水量”，>1.0 表示比现在更多的水（上限受内部 max_particles 限制）
#define TIDE_MAX_FILL_RATIO 1.4f

// 最低潮时对应的水量倍率：
// 0.3f 表示最低潮时只保留约 30% 的基础水量，你可以根据喜好改成 0.1f~0.9f 等。
#define TIDE_MIN_FILL_RATIO 0.5f

typedef struct {
    uint8_t r, g, b;
} rgb8_t;

// 当前水色对应的亮度查找表：lv = 0..LED_VAL_MAX_I，最大通道等于 lv，色调由 time_sync_get_color() 决定
static rgb8_t s_lut[LED_LEVELS];
static rgb8_t s_lut_base = {0, 0, 0};

static TaskHandle_t s_task = NULL;
static volatile bool s_running = false;

static void build_lut(rgb8_t base) {
    uint8_t m = base.r;
    if (base.g > m) m = base.g;
    if (base.b > m) m = base.b;
    for (int lv = 0; lv < LED_LEVELS; lv++) {
        rgb8_t c = {0, 0, 0};
        if (m > 0 && lv > 0) {
            float k = (float)lv / (float)m;
            c.r = (uint8_t)lrintf((float)base.r * k);
            c.g = (uint8_t)lrintf((float)base.g * k);
            c.b = (uint8_t)lrintf((float)base.b * k);
        }
        s_lut[lv] = c;
    }
    s_lut_base = base;
}

static inline float grid_get(const float* grid, int x, int y) {
    return grid[x * H + y];
}

static void sim_task(void* arg) {
    (void)arg;

    FlipFluid* f = NULL;
    // 模拟网格与面板分辨率一致：W × H
    float grid[LED_COUNT];

    rgb_init();

    {
        rgb8_t base;
        time_sync_get_color(&base.r, &base.g, &base.b);
        build_lut(base);
    }

    const TickType_t frame_ticks = pdMS_TO_TICKS(1000 / SIM_FPS);
    const float dt = 1.0f / (float)SIM_FPS;
    TickType_t last_wake = xTaskGetTickCount();

    // 让内部网格就是 W×H（无拉伸、无缩放），并保持方格 spacing
    const float sim_w = 1.0f;
    const float sim_h = sim_w * ((float)(H + 1) / (float)(W + 1));
    f = flip_create(sim_w, sim_h, W, H, 0.6f);
    if (f) {
        flip_set_gravity_scale(f, 9.81f);
        flip_set_solver_quality(f, 1, 10, 0.9f);

        while (s_running) {
            vTaskDelayUntil(&last_wake, frame_ticks);

            gravity_xy_t g = gravity_get();
            float gx = g.valid ? g.gx : 0.0f;
            float gy = g.valid ? g.gy : 0.0f;

            // 根据当前时间计算潮汐因子（0.0 = 最低潮, 1.0 = 最高潮），
            // 并在每一帧更新内部粒子数量，实现真实“水量”随潮汐变化。
            float tide = time_sync_get_tide_level();
            flip_set_tide_level(f, tide, TIDE_MIN_FILL_RATIO, TIDE_MAX_FILL_RATIO);

            flip_step(f, dt, gx, gy);
            flip_get_led_grid(f, grid, W, H);

            // 根据当前本地时间取水色；颜色变了才重建查找表（渐变很慢，大部分帧不用重建）
            rgb8_t base;
            time_sync_get_color(&base.r, &base.g, &base.b);
            if (base.r != s_lut_base.r || base.g != s_lut_base.g || base.b != s_lut_base.b) {
                build_lut(base);
            }

            for (int y = 0; y < H; y++) {
                for (int x = 0; x < W; x++) {
                    float v = grid_get(grid, x, y);
                    if (!isfinite(v)) v = 0.0f;
                    if (v < 0.0f) v = 0.0f;
                    if (v > LED_VAL_MAX_F) v = LED_VAL_MAX_F;

                    int lv = (int)(v + 0.5f);
                    if (lv < 0) lv = 0;
                    if (lv >= LED_LEVELS) lv = LED_LEVELS - 1;

                    rgb8_t c = s_lut[lv];

                    // 将模拟坐标 (x, y) 在输出到面板时旋转 180°，
                    // 这样不改变内部物理模拟，只是把整幅画面倒转显示。
                    int rx = W - 1 - x;
                    int ry = H - 1 - y;

                    int idx = panel_led_index(rx, ry);
                    rgb_set((uint32_t)idx, c.r, c.g, c.b);
                }
            }
            rgb_show();
        }
    }

    if (f) {
        flip_destroy(f);
    }
    rgb_clear();
    rgb_show();

    s_running = false;
    s_task = NULL;
    vTaskDelete(NULL);
}

int water_sim_start(int core_id, uint32_t stack_size, int priority) {
    if (s_task) {
        return -1;
    }

    s_running = true;
    BaseType_t ok = xTaskCreatePinnedToCore(sim_task, "water_sim", stack_size, NULL, priority, &s_task, core_id);
    if (ok != pdPASS) {
        s_running = false;
        s_task = NULL;
        return -1;
    }
    return 0;
}

int water_sim_stop(uint32_t timeout_ms) {
    if (!s_task) {
        return 0;
    }

    s_running = false;

    TickType_t start = xTaskGetTickCount();
    TickType_t timeout_ticks = pdMS_TO_TICKS(timeout_ms);

    while (s_task) {
        if ((xTaskGetTickCount() - start) >= timeout_ticks) {
            TaskHandle_t task = s_task;
            if (task) {
                vTaskDelete(task);
            }
            s_task = NULL;
            return -1;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return 0;
}

bool water_sim_is_running(void) {
    return s_task != NULL && s_running;
}
