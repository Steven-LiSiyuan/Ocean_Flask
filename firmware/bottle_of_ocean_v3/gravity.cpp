/**
 * @file    gravity.cpp
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 重力感应
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 *
 * Ocean Flask v3 修改：MPU-6050 换成 QMI8658A（0x6A，SDA/SCL 仍为 GPIO17/18）。
 * 只用加速度计，量程 ±4g 与原来一致。轴向和符号需要上板后按实际倾斜方向调整
 * GX_FROM_AX / GY_FROM_AY / GX_SIGN / GY_SIGN。
 */

#include "gravity.h"
#include "qmi8658.h"
#include "board_v3.h"
#include <math.h>
#include <Arduino.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// I2C配置（board_v3.h）
#define I2C_MASTER_SCL_IO      PIN_I2C_SCL
#define I2C_MASTER_SDA_IO      PIN_I2C_SDA
#define I2C_MASTER_FREQ_HZ     I2C_FREQ_HZ   // QMI8658A 最高 400 kHz

#define SENSOR_TASK_HZ 80
#define SENSOR_LPF_ALPHA 0.40f
#define G_CLAMP 1.5f

#define GX_FROM_AX 1
#define GY_FROM_AY 1
#define GX_SIGN (-1.0f)
#define GY_SIGN (-1.0f)

static float s_gx = 0.0f;
static float s_gy = 0.0f;
static bool s_valid = false;

static bool s_imu_ok = false;
static bool s_sensor_running = false;

static inline float clampf_fast(float x, float lo, float hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static inline void normalize_to_g(float* ax, float* ay, float* az) {
    float mag = sqrtf((*ax) * (*ax) + (*ay) * (*ay) + (*az) * (*az));
    if (mag > 5.0f) {
        const float inv_g = 1.0f / 9.80665f;
        *ax *= inv_g;
        *ay *= inv_g;
        *az *= inv_g;
    }
}

static void gravity_sensor_task(void* arg) {
    (void)arg;
    
    float gx_f = 0.0f;
    float gy_f = 0.0f;
    
    while (s_sensor_running) {
        if (!s_imu_ok) {
            delay(200);
            continue;
        }
        
        qmi8658_acce_value_t acce;
        if (qmi8658_get_acce(&acce)) {
            float ax = acce.acce_x;
            float ay = acce.acce_y;
            float az = acce.acce_z;
            
            normalize_to_g(&ax, &ay, &az);
            
            float gx = 0.0f;
            float gy = 0.0f;
            
#if GX_FROM_AX
            gx = ax;
#else
            gx = ay;
#endif
            
#if GY_FROM_AY
            gy = ay;
#else
            gy = ax;
#endif
            
            gx *= GX_SIGN;
            gy *= GY_SIGN;
            
            gx = clampf_fast(gx, -G_CLAMP, G_CLAMP);
            gy = clampf_fast(gy, -G_CLAMP, G_CLAMP);
            
            gx_f = (1.0f - SENSOR_LPF_ALPHA) * gx_f + SENSOR_LPF_ALPHA * gx;
            gy_f = (1.0f - SENSOR_LPF_ALPHA) * gy_f + SENSOR_LPF_ALPHA * gy;
            
            gravity_set(gx_f, gy_f);
        }
        
        delay(1000 / SENSOR_TASK_HZ);
    }
}

void gravity_init(void) {
    s_gx = 0.0f;
    s_gy = 0.0f;
    s_valid = false;
}

void gravity_set(float gx, float gy) {
    s_gx = gx;
    s_gy = gy;
    s_valid = true;
}

gravity_xy_t gravity_get(void) {
    gravity_xy_t out;
    out.gx = s_gx;
    out.gy = s_gy;
    out.valid = s_valid;
    return out;
}

bool gravity_is_valid(void) {
    return s_valid;
}

int gravity_sensor_start(void) {
    if (s_imu_ok) {
        return 0;  // 已经启动
    }

    // 初始化I2C
    Wire.begin(I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
    Wire.setClock(I2C_MASTER_FREQ_HZ);

    // INT1 目前不用，配置为输入避免浮空
    pinMode(PIN_IMU_INT1, INPUT);

    // qmi8658_begin 内含软复位和 WHO_AM_I 检查
    if (!qmi8658_begin(QMI8658_I2C_ADDRESS)) {
        return -1;
    }
    if (!qmi8658_config(QMI_ACC_FS_4G)) {
        return -2;
    }
    if (!qmi8658_wake_up()) {
        return -3;
    }

    s_imu_ok = true;
    s_sensor_running = true;
    xTaskCreatePinnedToCore(gravity_sensor_task, "gravity_task", 4096, NULL, 6, NULL, 0);

    return 0;
}

void gravity_sensor_sleep(void) {
    // 进入深度睡眠前关闭 QMI8658A 的加速度计和内部振荡器
    if (s_imu_ok) {
        qmi8658_enter_sleep();
    }
}
