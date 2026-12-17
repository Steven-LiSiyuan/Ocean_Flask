/**
 * @file    qmi8658.cpp
 * @brief   QMI8658A 最小驱动，Arduino-ESP32 3.x，I2C (Wire)
 *          寄存器依据 QST QMI8658A Datasheet Rev A
 * @license GPL-3.0（Ocean Flask v3 新增文件，随本固件按 GPL-3.0 发布）
 */
#include "qmi8658.h"
#include <Arduino.h>
#include <Wire.h>

// 寄存器
#define REG_WHO_AM_I   0x00
#define REG_CTRL1      0x02   // bit6 ADDR_AI 地址自增, bit5 BE(1=大端), bit4 INT2_EN, bit3 INT1_EN, bit0 关闭振荡器
#define REG_CTRL2      0x03   // bit6:4 aFS, bit3:0 aODR
#define REG_CTRL3      0x04   // 陀螺仪（不用）
#define REG_CTRL7      0x08   // bit1 gEN, bit0 aEN
#define REG_AX_L       0x35   // AX_L, AX_H, AY_L, AY_H, AZ_L, AZ_H
#define REG_RST_RESULT 0x4D   // 复位成功后读出 0x80
#define REG_RESET      0x60   // 写 0xB0 软复位

#define CTRL1_ADDR_AI  0x40
#define CTRL1_LE       0x00   // BE=0：小端，与 AX_L/AX_H 的寄存器顺序一致
#define ODR_125HZ      0x06   // 仅加速度计时 125 Hz

static uint8_t s_addr = QMI8658_I2C_ADDRESS;
static float   s_lsb_per_g = 8192.0f;

static bool wr(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(s_addr);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
}

static bool rd(uint8_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(s_addr);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(s_addr, len) != len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
    return true;
}

bool qmi8658_begin(uint8_t dev_addr) {
    s_addr = dev_addr;
    // 深度睡眠期间 QMI8658A 不断电，qmi8658_enter_sleep() 关掉的内部振荡器（CTRL1 bit0=1）
    // 唤醒后仍是关的。振荡器关着时软复位完成不了（上板实测：唤醒后 RST_RESULT=0x00，
    // 数据寄存器停在 0x7FFF / 温度 0x8000），所以先打开振荡器，再软复位。
    wr(REG_CTRL1, CTRL1_ADDR_AI | CTRL1_LE);
    delay(5);
    wr(REG_RESET, 0xB0);          // 软复位，手册最长 15 ms
    uint8_t rst = 0;
    uint32_t t0 = millis();
    do {
        delay(2);
        rd(REG_RST_RESULT, &rst, 1);
    } while (rst != 0x80 && millis() - t0 < 50);
    if (rst != 0x80) {
        Serial.printf("[qmi] soft reset not done, RST_RESULT=0x%02X\n", rst);
        return false;
    }
    uint8_t v = 0;
    if (!rd(REG_WHO_AM_I, &v, 1) || v != QMI8658_WHO_AM_I_VAL) return false;
    // 地址自增（连读 6 字节需要），小端输出，INT1/INT2 保持高阻
    return wr(REG_CTRL1, CTRL1_ADDR_AI | CTRL1_LE);
}

bool qmi8658_config(qmi8658_acc_fs_t fs) {
    static const float lsb[] = {16384.0f, 8192.0f, 4096.0f, 2048.0f};
    s_lsb_per_g = lsb[fs & 3];
    return wr(REG_CTRL2, (uint8_t)(((fs & 3) << 4) | ODR_125HZ));
}

bool qmi8658_wake_up(void) {
    if (!wr(REG_CTRL1, CTRL1_ADDR_AI | CTRL1_LE)) return false;   // 打开内部振荡器
    bool ok = wr(REG_CTRL7, 0x01);                               // 只开加速度计
    delay(5);
    return ok;
}

bool qmi8658_enter_sleep(void) {
    if (!wr(REG_CTRL7, 0x00)) return false;                       // 关闭加速度计/陀螺仪
    return wr(REG_CTRL1, CTRL1_ADDR_AI | CTRL1_LE | 0x01);        // 关闭内部高速振荡器
}

bool qmi8658_get_acce(qmi8658_acce_value_t* out) {
    if (!out) return false;
    uint8_t d[6];
    if (!rd(REG_AX_L, d, 6)) return false;
    // 注意：与 MPU-6050 相反，低字节在前（AX_L 在 0x35，AX_H 在 0x36）
    int16_t x = (int16_t)((d[1] << 8) | d[0]);
    int16_t y = (int16_t)((d[3] << 8) | d[2]);
    int16_t z = (int16_t)((d[5] << 8) | d[4]);
    out->acce_x = x / s_lsb_per_g;
    out->acce_y = y / s_lsb_per_g;
    out->acce_z = z / s_lsb_per_g;
    return true;
}
