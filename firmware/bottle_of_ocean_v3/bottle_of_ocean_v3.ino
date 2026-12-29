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
 *  - 连击：3 下电量、6 下配网、9 下板子信息；常态亮度见 board_v3.h 的 LED_BRIGHTNESS_PERCENT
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


// ---------------- 连击 ----------------
// 两下之间不超过 TAP_GAP_MS 算同一串连击；停手超过这个时间，这一串结束，按次数决定做什么：
//   3–5 下：显示电量
//   6–8 下：进入配网（配网中：6 下及以上退出配网）
//   9 下及以上：显示板子信息
// 因为要等这一串结束才能区分 3 下、6 下和 9 下，所以停手约 0.8 秒后才会响应。
#define TAP_GAP_MS 800
#define BATT_TAP_COUNT 3
#define PROV_TAP_COUNT 6
#define INFO_TAP_COUNT 9
static uint32_t g_tap_last_ms = 0;
static uint8_t g_tap_count = 0;
static bool g_key_pressed = false;  // 睡眠管理暂停时（配网、板子信息、电量）自己检测按下沿用

static void on_key_press_edge(void) {
  // 注意：该回调在 loop() 上下文中被调用（sleep_manager_update 内部），必须足够快
  uint32_t now = millis();
  if (g_tap_count == 0 || (now - g_tap_last_ms) > TAP_GAP_MS) g_tap_count = 0;
  if (g_tap_count < 255) g_tap_count++;
  g_tap_last_ms = now;
}

// 一串连击结束时返回次数并清零；还在连击中或没有连击时返回 0
static uint8_t take_tap_burst(void) {
  if (g_tap_count == 0 || (millis() - g_tap_last_ms) <= TAP_GAP_MS) return 0;
  uint8_t n = g_tap_count;
  g_tap_count = 0;
  return n;
}

// 睡眠管理暂停期间用：自己读触摸电平，返回这次是否是按下沿
static bool poll_key_press(void) {
  bool pressed = (digitalRead(SLEEP_KEY_PIN) == LOW);
  bool edge = pressed && !g_key_pressed;
  g_key_pressed = pressed;
  return edge;
}

// 切换模式时调用：清掉连击计数，并把当前电平记成"已知"，免得还按着的那一下被算成新的按下
static void reset_taps(void) {
  g_tap_count = 0;
  g_key_pressed = (digitalRead(SLEEP_KEY_PIN) == LOW);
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

  // 注册按键“按下沿”回调，用于 6 连击进入配网模式
  sleep_manager_set_key_press_callback(on_key_press_edge);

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

  // 配网模式下：停止休眠管理（避免误入深睡），专注处理 captive portal
  if (wifi_provisioning_is_active()) {
    // 睡眠管理暂停期间，自己检测触摸按下沿，再按 6 下（或更多）退出配网
    if (poll_key_press()) on_key_press_edge();
    if (take_tap_burst() >= PROV_TAP_COUNT) {
      Serial.println("[prov] 6-tap detected: exit provisioning");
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

  // 板子信息 / 电量画面：摸一下提前退出，否则播完自动回到水的画面
  if (board_info_is_active() || battery_view_is_active()) {
    bool tapped = poll_key_press();
    if (board_info_is_active()) {
      if (tapped) board_info_stop();
      else board_info_update();
    } else {
      if (tapped) battery_view_stop();
      else battery_view_update();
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

  uint8_t taps = take_tap_burst();
  if (taps >= INFO_TAP_COUNT) {
    Serial.printf("[info] %u-tap detected\n", taps);
    reset_taps();
    board_info_start();
  } else if (taps >= PROV_TAP_COUNT) {
    Serial.printf("[prov] %u-tap detected: enter provisioning\n", taps);
    reset_taps();
    wifi_provisioning_start();
  } else if (taps >= BATT_TAP_COUNT) {
    Serial.printf("[batt] %u-tap detected\n", taps);
    reset_taps();
    battery_view_start();
  }
  
  // 短暂延时，避免CPU占用过高
  delay(25);
}
