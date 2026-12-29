# Ocean Flask v4 固件

ESP32-S3 + Arduino（PlatformIO）。基于 hei_mao35 的原项目「电子海洋」和 Leon🏸 的固件复刻 [Leon54988/bottle_of_ocean](https://github.com/Leon54988/bottle_of_ocean)，移植到本仓库的 v4 硬件，并补充了电池管理、板子信息、按时间变色等功能。

v4 和 v3 在固件用到的电路上完全相同。工程目录、`board_v3.h` 和 PlatformIO 环境名 `ocean_flask_v3` 是 v3 时起的名字，为了不打断已有命令，没有改名。

## 功能怎么实现

**流动的水**（`water_sim.cpp`、`flip.cpp`、`gravity.cpp`、`qmi8658.cpp`）
- QMI8658A 只开加速度计（±4 g），在 core 0 的任务里读数并低通滤波，得到屏幕平面内的重力方向。
- `water_sim` 在 core 1 的任务里以 30 帧/秒运行 FLIP 粒子流体仿真，网格就是 8 × 32 灯阵本身。每格的水量映射成亮度，经 `rgb.cpp` 由 FastLED 输出到灯珠。

**潮汐和颜色**（`time_sync.cpp`）
- 水量按 12 小时一个周期变化，用 8 段分段曲线近似"八分算潮"，通过增减仿真粒子数实现。
- 颜色按本地时间在三种色调间插值：早上薄荷绿、下午天蓝、晚上紫色。时间没校准过时固定用紫色。颜色和时间点在 `s_color_keys[]` 里改。

**触摸、睡眠和手势**（`sleep_manager.cpp`、`bottle_of_ocean_v3.ino`）
- TTP223 输出接 GPIO2。15 秒没有触摸就渐暗，关掉灯板电源（GPIO4 → Q3 → Q4），进入深度睡眠；GPIO2 低电平（ext0）唤醒。
- 手势在 `input_poll()` 里统一识别：按下不到 0.6 秒算一下点击，相邻两下间隔不超过 0.8 秒算连续，连点 6 下进配网；按住满 3 秒显示电量，继续按到 10 秒切到板子信息。长按不算点击。

**Wi-Fi 配网和校时**（`wifi_provisioning.cpp`、`wifi_credentials.cpp`、`time_sync.cpp`）
- 配网时开热点 `BottleOfOcean-Setup`，用 DNS 劫持弹出配网页面。填写的 Wi-Fi 先试连，成功后存进 NVS。再按 6 下，或 1 分钟没有手机连接就退出。
- 每次触摸唤醒后，后台任务用保存的 Wi-Fi 做一次 NTP 校时（UTC+8）。深度睡眠时 RTC 继续计时。ESP32-S3 只支持 2.4 GHz Wi-Fi。

**电量显示**（`battery_view.cpp`、`battery.cpp`）
- 横屏显示一个电池图标和剩余电量百分比：电量条 0.8 秒内从空涨到当前电量，数字同步往上数，之后一道亮光扫过电量条。按着就一直显示，松手约 3 秒后回到水的画面，再按一下提前退出。
- 颜色随电量变化：≥ 50 % 青绿，20–49 % 琥珀，< 20 % 红，< 15 % 时电量条闪烁。
- 百分比按电压查表估算（0 % = 关机电压 3.30 V，约 4.15 V 以上为 100 %），读的是灯亮着时的电压，误差约 ±10 %；插着 USB 充电时会偏高。

**板子信息**（`board_info.cpp`）
- 用 5×7 字模沿灯板长边滚动丝印上的 `Ocean_Flask_v4` 和 `For Lanstine`，播两遍后回到水的画面，再按一下提前退出。
- 板子信息和电量都用 `canvas.h` 把灯板当成横放的 32 × 8 屏幕，方向在那里统一设置。

**亮度**（`rgb.cpp`）
- 所有画面写进灯珠前统一乘常态亮度 `LED_BRIGHTNESS_PERCENT`（默认 30 %），原来亮着的通道至少保留 1，水面边缘的暗像素不会消失。
- 灯珠点亮部分的电流和亮度成正比；但每颗灯珠不亮时也有约 0.35 mA 静态电流（256 颗约 90 mA），只要灯板通电就有，调亮度省不掉这部分。

**电池**（`battery.cpp`）
- GPIO14 经 100k/100k 分压读 VBAT，每 500 ms 采样一次并做指数滤波。
- 3.55 V 以下线性调暗；持续低于 3.30 V 约 3 秒就关灯睡眠；开机或唤醒时要 ≥ 3.40 V 才点亮（回差，避免电池快空时反复亮灭）。
- GPIO14 属于 ADC2，读取会短暂关中断。FastLED 在 S3 上用 RMT 中断补数据，所以 ADC 读取和灯珠发送共用一把锁，等这一帧发完再读，避免闪烁。

## 编译和烧录

```bash
cd firmware
pio run                                  # 编译
pio run -t upload --upload-port COM4     # 通过板上 Type-C 烧录
pio device monitor -p COM4               # 串口日志，115200
```

- 平台：[pioarduino](https://github.com/pioarduino/platform-espressif32) 55.03.39（arduino-esp32 3.3.9）；库：FastLED 3.10.3。
- 板子 15 秒没触摸就会睡，USB 随之断开。烧录或开串口前先摸一下把它唤醒。
- 不重新编译、直接烧上次的结果：用 esptool 把 `.pio/build/ocean_flask_v3/firmware.factory.bin` 写到 0x0。
- 也可以用 Arduino IDE 打开 `bottle_of_ocean_v3/bottle_of_ocean_v3.ino`（ESP32S3 Dev Module，4 MB Flash，QSPI PSRAM，Huge APP 分区）。

## 引脚和可调参数

| 网络 | GPIO | 用途 |
| --- | --- | --- |
| TOUCH | 2 | TTP223 输出，低电平 = 触摸；深度睡眠唤醒 |
| POWER_CONTROL | 4 | 灯板电源，HIGH = 通电 |
| ADC_VBAT | 14 | 电池电压 / 2 |
| SDA / SCL | 17 / 18 | QMI8658A，I²C 地址 0x6A |
| DIN | 48 | 灯珠数据 |

| 想改什么 | 在哪里 |
| --- | --- |
| 引脚、电流上限、低电量阈值、电池调试打印 | `board_v3.h`（量产前把 `BATTERY_DEBUG_LOG` 设为 0） |
| 无操作睡眠时间 | `bottle_of_ocean_v3.ino` 的 `SLEEP_IDLE_TIMEOUT_MS` |
| 常态亮度 | `board_v3.h` 的 `LED_BRIGHTNESS_PERCENT` |
| 手势（连点次数、长按时间） | `bottle_of_ocean_v3.ino` 的 `PROV_TAP_COUNT`、`HOLD_BATT_MS`、`HOLD_INFO_MS` |
| 水的颜色和时段 | `time_sync.cpp` 的 `s_color_keys[]` |
| 潮汐水量范围 | `water_sim.cpp` 的 `TIDE_MIN/MAX_FILL_RATIO` |
| 板子信息的文字 | `board_info.cpp` 开头 |
| 电量百分比的估算曲线 | `battery.cpp` 的 `kSocCurve[]` |
| 横屏画面（板子信息、电量）的方向 | `canvas.h` |

## 测试

[TEST_PLAN.md](TEST_PLAN.md) 是第一块板的分步上板测试流程，[TEST_RESULTS.md](TEST_RESULTS.md) 是实测结果和过程中发现、修复的问题。

## 许可与署名

GPL-3.0，全文见 [LICENSE](LICENSE)。原项目：hei_mao35 的[「电子海洋」](https://oshwhub.com/hei_mao35/bottle_of_ocean)（GPL-3.0）；固件参考：Leon🏸 的复刻（该仓库标注 MIT，但它是 GPL-3.0 原项目的衍生作品，所以本修改版按 GPL-3.0 发布）。各源文件头保留原作者署名，并注明了本项目的修改。
