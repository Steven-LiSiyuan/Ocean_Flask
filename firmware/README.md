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

**触摸、睡眠和连击**（`sleep_manager.cpp`、`bottle_of_ocean_v3.ino`）
- TTP223 输出接 GPIO2。15 秒没有触摸就渐暗，关掉灯板电源（GPIO4 → Q3 → Q4），进入深度睡眠；GPIO2 低电平（ext0）唤醒。
- 连击按"一串"计数：两下间隔不超过 0.8 秒算同一串，停手后再判断。6–8 下进配网，9 下及以上显示板子信息。

**Wi-Fi 配网和校时**（`wifi_provisioning.cpp`、`wifi_credentials.cpp`、`time_sync.cpp`）
- 配网时开热点 `BottleOfOcean-Setup`，用 DNS 劫持弹出配网页面。填写的 Wi-Fi 先试连，成功后存进 NVS。再按 6 下，或 1 分钟没有手机连接就退出。
- 每次触摸唤醒后，后台任务用保存的 Wi-Fi 做一次 NTP 校时（UTC+8）。深度睡眠时 RTC 继续计时。ESP32-S3 只支持 2.4 GHz Wi-Fi。

**板子信息**（`board_info.cpp`）
- 用 5×7 字模沿灯板长边滚动丝印上的 `Ocean_Flask_v4` 和 `For Lanstine`，播两遍后回到水的画面，摸一下提前退出。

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
| 连击次数 | `bottle_of_ocean_v3.ino` 的 `PROV_TAP_COUNT`、`INFO_TAP_COUNT` |
| 水的颜色和时段 | `time_sync.cpp` 的 `s_color_keys[]` |
| 潮汐水量范围 | `water_sim.cpp` 的 `TIDE_MIN/MAX_FILL_RATIO` |
| 板子信息的文字、方向 | `board_info.cpp` 开头 |

## 测试

[TEST_PLAN.md](TEST_PLAN.md) 是第一块板的分步上板测试流程，[TEST_RESULTS.md](TEST_RESULTS.md) 是实测结果和过程中发现、修复的问题。

## 许可与署名

GPL-3.0，全文见 [LICENSE](LICENSE)。原项目：hei_mao35 的[「电子海洋」](https://oshwhub.com/hei_mao35/bottle_of_ocean)（GPL-3.0）；固件参考：Leon🏸 的复刻（该仓库标注 MIT，但它是 GPL-3.0 原项目的衍生作品，所以本修改版按 GPL-3.0 发布）。各源文件头保留原作者署名，并注明了本项目的修改。
