/**
 * @file    rgb.cpp
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - RGB 灯效驱动
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 *
 * Ocean Flask v3 修改：
 *  - 引脚取自 board_v3.h
 *  - FastLED 总电流上限 LED_MAX_CURRENT_MA（灯板由 VBAT 直接供电）
 *  - 实际亮度 = 渐变亮度 × 电池亮度系数，rgb_get_brightness() 仍返回渐变亮度，
 *    sleep_manager 的渐变逻辑不受影响
 *  - 新增 rgb_power_on()/rgb_power_off() 控制灯板电源（v3 高有效）
 */

#include "rgb.h"
#include "panel_config.h"
#include "board_v3.h"
#include <Arduino.h>
#include <FastLED.h>
#include <esp_sleep.h>

#define RGB_GPIO_PIN PIN_LED_DATA
#define RGB_LED_COUNT PANEL_LED_COUNT

CRGB leds[RGB_LED_COUNT];

// 渐变亮度（sleep_manager 控制）与电池亮度系数分开保存
static uint8_t s_fade_brightness = 255;
static uint8_t s_power_scale = 255;

static void apply_brightness(void) {
  FastLED.setBrightness((uint8_t)(((uint16_t)s_fade_brightness * s_power_scale + 127) / 255));
}

void rgb_power_on(void) {
  pinMode(PIN_LED_POWER, OUTPUT);
  digitalWrite(PIN_LED_POWER, LED_POWER_ON_LEVEL);
}

void rgb_power_off(void) {
  // 先把数据线拉低，避免灯板断电后经 DIN 倒灌
  pinMode(PIN_LED_DATA, OUTPUT);
  digitalWrite(PIN_LED_DATA, LOW);
  pinMode(PIN_LED_POWER, OUTPUT);
  digitalWrite(PIN_LED_POWER, LED_POWER_OFF_LEVEL);
}

void rgb_init(void) {
  FastLED.addLeds<WS2812, RGB_GPIO_PIN, GRB>(leds, RGB_LED_COUNT);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, LED_MAX_CURRENT_MA);
  
  // 检查是否从深度睡眠唤醒，如果是则设置亮度为0（避免闪烁）
  // 否则设置最大亮度
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  if (wakeup_reason == ESP_SLEEP_WAKEUP_EXT0) {
    // 从深度睡眠唤醒，设置亮度为0，等待后续渐变恢复
    s_fade_brightness = 0;
  }
  apply_brightness();// else {
    // 正常启动，设置最大亮度
  //FastLED.setBrightness(255);
  //}
  
  //FastLED.clear();
  FastLED.show();
}

void rgb_deinit(void) {
  // FastLED库不需要显式清理
}

void rgb_set(uint32_t index, uint8_t r, uint8_t g, uint8_t b) {
  if (index >= RGB_LED_COUNT) {
    return;
  }

  uint8_t m = r;
  if (g > m) {
    m = g;
  }
  if (b > m) {
    m = b;
  }

  if (m > PANEL_LED_VALUE_MAX) {
    r = (uint16_t)r * PANEL_LED_VALUE_MAX / m;
    g = (uint16_t)g * PANEL_LED_VALUE_MAX / m;
    b = (uint16_t)b * PANEL_LED_VALUE_MAX / m;
  }

  leds[index] = CRGB(r, g, b);
}

void rgb_set_fast(uint32_t index, uint8_t r, uint8_t g, uint8_t b) {
  if (index >= RGB_LED_COUNT) {
    return;
  }
  leds[index] = CRGB(r, g, b);
}

void rgb_clear(void) {
  FastLED.clear();
}

void rgb_set_hsv(uint32_t index, uint16_t hue, uint16_t light) {
  if (index >= RGB_LED_COUNT) {
    return;
  }

  hue %= 360;
  light = (light > PANEL_LED_VALUE_MAX) ? PANEL_LED_VALUE_MAX : light;
  
  CHSV hsv(hue, 255, light);
  CRGB rgb;
  hsv2rgb_spectrum(hsv, rgb);
  leds[index] = rgb;
}

void rgb_show(void) {
  FastLED.show();
  delayMicroseconds(80);
}

void rgb_set_brightness(uint8_t brightness) {
  s_fade_brightness = brightness;
  apply_brightness();
}

uint8_t rgb_get_brightness(void) {
  return s_fade_brightness;
}

void rgb_set_power_scale(uint8_t scale) {
  s_power_scale = scale;
  apply_brightness();
}
