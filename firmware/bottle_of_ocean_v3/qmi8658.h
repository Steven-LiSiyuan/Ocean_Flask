/**
 * @file    qmi8658.h
 * @brief   QMI8658A 驱动（替换 mpu6050.h，接口保持一致，gravity.cpp 只需改名字）
 *          只用加速度计；陀螺仪默认关闭（原固件从未读取陀螺仪）
 * @license GPL-3.0（Ocean Flask v3 新增文件，随本固件按 GPL-3.0 发布）
 */
#ifndef QMI8658_H
#define QMI8658_H

#include <stdint.h>
#include <stdbool.h>

#define QMI8658_I2C_ADDRESS      0x6Au   // SA0 接 3.3V（或悬空）
#define QMI8658_I2C_ADDRESS_ALT  0x6Bu   // SA0 接 GND
#define QMI8658_WHO_AM_I_VAL     0x05u

typedef enum {
    QMI_ACC_FS_2G  = 0,
    QMI_ACC_FS_4G  = 1,
    QMI_ACC_FS_8G  = 2,
    QMI_ACC_FS_16G = 3,
} qmi8658_acc_fs_t;

typedef struct {
    float acce_x;   // 单位 g
    float acce_y;
    float acce_z;
} qmi8658_acce_value_t;

/* 复位并检查 WHO_AM_I，成功返回 true */
bool qmi8658_begin(uint8_t dev_addr);
/* 配置加速度量程，ODR 固定 125 Hz（gravity 任务 80 Hz 读取） */
bool qmi8658_config(qmi8658_acc_fs_t fs);
/* 打开加速度计（陀螺仪保持关闭） */
bool qmi8658_wake_up(void);
/* 关闭传感器和内部高速振荡器，进入最低功耗 */
bool qmi8658_enter_sleep(void);
/* 读三轴加速度（g） */
bool qmi8658_get_acce(qmi8658_acce_value_t* out);

#endif
