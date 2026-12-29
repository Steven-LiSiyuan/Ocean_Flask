/**
 * @file    board_v3.h
 * @brief   Ocean Flask v3 主板引脚与电源参数（对照 hardware/schematic_v3.pdf）
 *
 *  网络名          ESP32-S3 引脚        说明
 *  TOUCH           GPIO2  (pin 7)       TTP223 输出，SLH 接 3.3V → 触摸时输出低电平；R18 10k 上拉
 *  POWER_CONTROL   GPIO4  (pin 9)       Q3 2N7002 → Q4 AO3401A，HIGH = 灯板通电（v3 改为高有效）
 *  INT1            GPIO5  (pin 10)      QMI8658A INT1（目前固件未使用，预留运动唤醒）
 *  ADC_VBAT        GPIO14 (pin 19)      VBAT 经 R3/R4 100k/100k 分压，ADC2_CH3
 *  SDA / SCL       GPIO17 / GPIO18      QMI8658A，SA0 经 R19 上拉 → 地址 0x6A
 *  DIN             GPIO48 (pin 36)      256 颗 XL-1010RGBC-2812B 数据线
 * @license GPL-3.0（Ocean Flask v3 新增文件，随本固件按 GPL-3.0 发布）
 */
#pragma once

// ---------- 灯板 ----------
#define PIN_LED_DATA          48
#define PIN_LED_POWER         4
#define LED_POWER_ON_LEVEL    HIGH   // v3：HIGH = 开
#define LED_POWER_OFF_LEVEL   LOW    // LOW（或高阻，R17 下拉）= 关

// 灯板总电流上限（mA）。FastLED 的功耗模型按 5050 WS2812 估算，
// 对 1010 小灯珠偏保守，实际电流会低于这个值。
#define LED_MAX_CURRENT_MA    600

// 常态亮度（%）：所有画面（水、配网图标、板子信息、电量）写进灯珠前统一乘这个比例。
// 100 = 原项目的亮度。灯珠点亮部分的电流和它成正比；但每颗灯珠不亮时也有约 0.35 mA
// 静态电流（256 颗约 90 mA，只要灯板通电就有），这部分不受亮度影响。
#define LED_BRIGHTNESS_PERCENT 50

// ---------- 触摸 ----------
#define PIN_TOUCH             2      // 低电平 = 按下

// ---------- IMU (QMI8658A) ----------
#define PIN_I2C_SDA           17
#define PIN_I2C_SCL           18
#define I2C_FREQ_HZ           400000
#define PIN_IMU_INT1          5

// ---------- 电池 ----------
#define PIN_ADC_VBAT          14
#define VBAT_DIVIDER_RATIO    2.0f   // R3 100k / R4 100k

// 低电量策略（单位 mV）
#define VBAT_DIM_START_MV     3550   // 低于此电压开始线性调暗
#define VBAT_DIM_END_MV       3300   // 到此电压时亮度降到 VBAT_DIM_MIN_SCALE
#define VBAT_DIM_MIN_SCALE    90     // 0~255，最暗时保留的亮度比例
#define VBAT_CUTOFF_MV        3300   // 持续低于此电压 → 关灯并深度睡眠
                                     // （原 3200；4.20 V 实测 ADC 读高约 36 mV，低压段无法校准，留 100 mV 余量）
#define VBAT_BOOT_MIN_MV      3400   // 开机（含唤醒）时空载电压低于此值不点灯，直接回去睡。
                                     // 比 CUTOFF 高 100 mV 作回差：电池快空时空载电压会回升到 CUTOFF 以上，
                                     // 没有回差就会"一摸亮一下，3 秒后又灭"

// 1 = 每秒在串口打印一次 VBAT / ADC 读数（上板测试用），量产改为 0
#define BATTERY_DEBUG_LOG     1
