/**
 * @file    bottle_of_ocean_v3.ino  (原 bottle_of_ocean5.ino)
 * @author  Leon🏸
 * @date    2025-09-11
 * @version 1.0
 * @brief   BottleOfOcean 水位灯柱固件 - 主程序入口（初始化、配网连击、睡眠管理调度）
 * @hardware ESP32-S3FH4R2 + QMI8658A + 8x32 XL-1010RGBC-2812B 灯板（Ocean Flask v3）
 * @note    FastLED 3.0.2 / Arduino-ESP32 3.x
 * @license GPL-3.0（原项目 hei_mao35 / oshwhub 为 GPL-3.0；Leon🏸 复刻版标注 MIT，本修改版按原项目 GPL-3.0 发布）
 *
 * Ocean Flask v3 修改：
 *  - IMU 换成 QMI8658A（gravity.cpp / qmi8658.cpp）
 *  - 灯板电源 GPIO4 改为高有效（rgb_power_on / rgb_power_off）
 *  - 新增电池电压采样：低电量调暗，过低时关灯睡眠（battery.cpp）
 *  - 触摸手势：连点 6 下配网，长按 3 秒电量，长按 7 秒板子信息；常态亮度见 board_v3.h 的 LED_BRIGHTNESS_PERCENT
 *  - 上板测试后：无操作睡眠时间测试时一度改为 30 s，之后改回 15 s；可选每秒打印电池读数（BATTERY_DEBUG_LOG）
 */

#include "panel_config.h"
#include "board_v3.h"
#include "battery.h"
#include "rgb.h"
#include "qmi8658.h"
#include "gravity.h"
#include "sim_manager.h"
#include "sleep_manager.h"
#include "time_sync.h"
#include "wifi_provisioning.h"
#include "board_info.h"
#include "battery_view.h"

// 水流体仿真模式
static sim_mode_t g_boot_mode = SIM_MODE_WATER;

// 睡眠管理配置
#define SLEEP_KEY_PIN PIN_TOUCH
#define SLEEP_IDLE_TIMEOUT_MS 15000  // 15秒


// ---------------- 触摸手势 ----------------
// 点击：按下不到 TAP_MAX_MS 就松手。相邻两下的按下间隔不超过 TAP_GAP_MS 算连续，
//       连续点满 6 下（第 6 下松手时）进入配网；配网中再连续点 6 下退出。
// 长按：按住满 3 秒显示电量，一直按着就一直显示，松手约 3 秒后回到水的画面；
//       继续按住到 7 秒，直接切换成板子信息。长按不算点击。
// 电量 / 板子信息显示中，再按一下 = 提前回到水的画面。
#define TAP_MAX_MS      600
#define TAP_GAP_MS      800
#define PROV_TAP_COUNT  6
#define HOLD_BATT_MS    3000
#define HOLD_INFO_MS    7000   // TTP223 按住约 10 秒会自己重新校准、放开输出，所以要明显短于 10 秒

enum {
  EV_PRESS     = 1 << 0,  // 按下沿
  EV_TAPS      = 1 << 1,  // 连续点满 PROV_TAP_COUNT 下
  EV_HOLD_BATT = 1 << 2,  // 这次按下已经按住 HOLD_BATT_MS
  EV_HOLD_INFO = 1 << 3,  // 这次按下已经按住 HOLD_INFO_MS
};

static bool     g_key_down = false;
static uint32_t g_press_ms = 0;     // 这次按下的时间
static uint8_t  g_hold_stage = 0;   // 这次按下已触发到哪一级长按：0 无，1 电量，2 板子信息
static bool     g_press_used = false; // 这次按下已经用来关画面了，松手时不再算一下点击
static uint32_t g_tap_last_ms = 0;  // 上一下点击的按下时间
static uint8_t  g_tap_count = 0;

// 每次 loop() 调用一次：自己读触摸电平（不依赖睡眠管理，各个画面里都能用），
// 返回这次检测到的事件（EV_* 的组合）
static uint8_t input_poll(void) {
  uint8_t ev = 0;
  uint32_t now = millis();
  bool down = (digitalRead(SLEEP_KEY_PIN) == LOW);
  if (down && !g_key_down) {          // 按下
    g_press_ms = now;
    g_hold_stage = 0;
    g_press_used = false;
    ev |= EV_PRESS;
  } else if (!down && g_key_down) {   // 松手：短按算一下点击，长按打断连击
    if (now - g_press_ms >= TAP_MAX_MS) {
      Serial.printf("[key] released after %lu ms\n", (unsigned long)(now - g_press_ms));
    }
    if (g_press_used) {
      g_press_used = false;
    } else if (now - g_press_ms < TAP_MAX_MS) {
      if (g_tap_count == 0 || (g_press_ms - g_tap_last_ms) > TAP_GAP_MS) g_tap_count = 0;
      g_tap_count++;
      g_tap_last_ms = g_press_ms;
      if (g_tap_count >= PROV_TAP_COUNT) {
        g_tap_count = 0;
        ev |= EV_TAPS;
      }
    } else {
      g_tap_count = 0;
    }
  } else if (down) {                  // 一直按着
    uint32_t held = now - g_press_ms;
    if (g_hold_stage < 1 && held >= HOLD_BATT_MS) { g_hold_stage = 1; ev |= EV_HOLD_BATT; }
    if (g_hold_stage < 2 && held >= HOLD_INFO_MS) { g_hold_stage = 2; ev |= EV_HOLD_INFO; }
  }
  g_key_down = down;
  return ev;
}

// 切换画面时清掉连击计数（还按着的那一下照常计长按时间）
static void reset_taps(void) {
  g_tap_count = 0;
}

void setup() {
  // 初始化重力传感器
  gravity_init();

  Serial.begin(115200);
  // 插着 USB 但电脑上没开串口监视器时，主机不收数据，发送缓冲一满，每次打印最多卡
  // 20 × 100 ms = 2 s（HWCDC 的默认超时）。[bat] 每秒打印一次，loop() 就几乎一直卡着，
  // 触摸只能隔约 2 秒检测一次，3 秒内 6 连击永远凑不齐。超时设为 0：没人收就直接丢弃。
  Serial.setTxTimeoutMs(0);
  delay(50);

  // 先测电池：电压过低就不给灯板上电，直接回到深度睡眠
  battery_init();
  Serial.printf("VBAT = %u mV\n", battery_get_mv());
  if (battery_is_critical()) {
    Serial.println("[bat] battery critical at boot, back to deep sleep");
    sleep_manager_sleep_now();
  }
  rgb_set_power_scale(battery_get_led_scale());

  // 灯板上电（v3：GPIO4 HIGH = 开）
  rgb_power_on();
  delay(50);
//  Serial.println("Bottle of Ocean 3 - Water Simulation Only");

  // 初始化时间同步模块（创建后台任务、设置时区）
  time_sync_init();

  
  
  int err = gravity_sensor_start();
  if (err != 0) {
    // v3：IMU 失败时不再直接 return（原来会导致不进睡眠、一直耗电），
    // 继续运行，水面不随倾斜变化，触摸和休眠仍然有效
    Serial.printf("gravity_sensor_start failed: %d (QMI8658A @0x%02X)\n", err, QMI8658_I2C_ADDRESS);
  }

  // 初始化仿真管理器
  sim_runtime_config_t cfg = {
    .core_id = 1,
    .stack_size = 8192,
    .priority = 5,
    .stop_timeout_ms = 1000,
  };

  err = sim_manager_init(&cfg);
  if (err != 0) {
    Serial.printf("sim_manager_init failed: %d\n", err);
    return;
  }

  // 启动水流体仿真模式
  err = sim_manager_start(g_boot_mode);
  if (err != 0) {
    Serial.printf("sim_manager_start failed: %d\n", err);
    return;
  }

  // 初始化睡眠管理器
  err = sleep_manager_init(SLEEP_KEY_PIN, SLEEP_IDLE_TIMEOUT_MS);
  if (err != 0) {
    Serial.printf("sleep_manager_init failed: %d\n", err);
    return;
  }

  // 启动睡眠管理器（检测是否从深度睡眠唤醒）
  err = sleep_manager_start();
  if (err != 0) {
    Serial.printf("sleep_manager_start failed: %d\n", err);
    return;
  }

  Serial.println("System initialized successfully");
}

static void battery_service(void) {
  battery_update();
  rgb_set_power_scale(battery_get_led_scale());

#if BATTERY_DEBUG_LOG
  // 上板测试用：每秒打印一次电池读数（TEST_PLAN 第 7 / 8.5 节），开关在 board_v3.h
  static uint32_t s_bat_dbg = 0;
  if (millis() - s_bat_dbg >= 1000) {
    s_bat_dbg = millis();
    Serial.printf("[bat] VBAT=%u mV (filtered)  adc_pin=%u mV  led_scale=%u\n",
                  battery_get_mv(), (unsigned)battery_get_adc_mv(),
                  battery_get_led_scale());
  }
#endif

  if (battery_is_critical()) {
    Serial.printf("[bat] VBAT %u mV below cutoff, sleeping\n", battery_get_mv());
    sim_manager_stop();
    sleep_manager_sleep_now();
  }
}

void loop() {
  battery_service();
  uint8_t ev = input_poll();

  // 配网模式下：停止休眠管理（避免误入深睡），专注处理 captive portal
  if (wifi_provisioning_is_active()) {
    // 再连续点 6 下退出配网
    if (ev & EV_TAPS) {
      Serial.println("[prov] 6 taps: exit provisioning");
      wifi_provisioning_stop();
    } else {
      wifi_provisioning_update();  // 内部处理 1 分钟超时
    }
    if (!wifi_provisioning_is_active()) {
      // 回到液体画面：无操作睡眠从现在重新计时
      reset_taps();
      sleep_manager_reset_timer();
    }
    delay(5);
    return;
  }

  // 电量 / 板子信息画面：再按一下提前退出，否则显示完自动回到水的画面
  if (board_info_is_active() || battery_view_is_active()) {
    if (battery_view_is_active() && (ev & EV_HOLD_INFO)) {
      // 从电量画面一直按到 7 秒：直接切到板子信息，中间不回水的画面
      Serial.println("[info] held 7 s");
      battery_view_stop(false);
      board_info_start();
    } else if (ev & EV_PRESS) {
      g_press_used = true;  // 这一下只用来关画面，不算进 6 连击
      if (board_info_is_active()) board_info_stop();
      else battery_view_stop(true);
    } else if (board_info_is_active()) {
      board_info_update();
    } else {
      battery_view_update(g_key_down);
    }
    if (!board_info_is_active() && !battery_view_is_active()) {
      reset_taps();
      sleep_manager_reset_timer();
    }
    delay(5);
    return;
  }

  // 更新睡眠管理器（检测按键、超时、处理亮度渐变等）
  sleep_manager_update();

  if (ev & EV_TAPS) {
    Serial.println("[prov] 6 taps: enter provisioning");
    reset_taps();
    wifi_provisioning_start();
  } else if (ev & EV_HOLD_INFO) {
    // 正常不会走到这里（按到 7 秒时已经在电量画面），留作保险
    Serial.println("[info] held 7 s");
    reset_taps();
    board_info_start();
  } else if (ev & EV_HOLD_BATT) {
    Serial.println("[batt] held 3 s");
    reset_taps();
    battery_view_start();
  }
  
  // 短暂延时，避免CPU占用过高
  delay(25);
}
