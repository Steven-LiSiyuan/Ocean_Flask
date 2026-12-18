# Ocean Flask v4 固件

基于 hei_mao35 的原项目「电子海洋」（GPL-3.0）和 Leon🏸 的公开复刻 [Leon54988/bottle_of_ocean](https://github.com/Leon54988/bottle_of_ocean)（`bottle_of_ocean5`，2025-09-11）移植到本仓库的 v4 硬件（`hardware/schematic_v4.pdf`）。流体仿真、潮汐水位、触摸休眠、6 连击配网这些功能都保持原样，只改了和硬件有关的部分，另外修了上板测试中发现的问题。

v4 和 v3 在固件用到的电路（引脚、灯板开关、电池分压、QMI8658A）上完全相同，所以本固件也能直接用在 v3 板上。工程目录、`board_v3.h` 和 PlatformIO 环境名 `ocean_flask_v3` 都是 v3 时起的名字，为了不打断已有的命令和链接，没有改名。

> 状态（2026-12-17）：第一块 v4 板（主控板 + 灯板，背对背对折装配）已按 [TEST_PLAN.md](TEST_PLAN.md) 测完第 1–9 节和配网的进入/退出，结果和发现的问题见 [TEST_RESULTS.md](TEST_RESULTS.md)。还没测：充电（第 10 节）、配网填写和校时（11.1–11.2）、整机装管。

## 编译

### PlatformIO（推荐）

```bash
cd firmware
pio run                 # 编译
pio run -t upload       # 通过板上 Type-C 下载
pio device monitor      # 串口日志，115200
```

电脑上有蓝牙串口等其他 COM 口时，建议指定端口：`pio run -t upload --upload-port COM4`、`pio device monitor -p COM4`。

**不重新编译、直接烧上次的固件**：pioarduino 平台下 `pio run -t nobuild -t upload` 会因为缺少要写入的文件列表而报错（`Invalid value for '<address> <filename>...'`），改用 esptool 直接写编译生成的合并镜像（bootloader + 分区表 + 应用，从 0x0 开始）：

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" "$env:USERPROFILE\.platformio\packages\tool-esptoolpy\esptool.py" --chip esp32s3 --port COM4 write-flash 0x0 .pio\build\ocean_flask_v3\firmware.factory.bin
```

板子没有触摸会在 15 秒后深度睡眠，USB 随之断开、COM 口消失。烧录或开串口前先按住触摸铜箔把它唤醒。

- 平台：[pioarduino](https://github.com/pioarduino/platform-espressif32) `55.03.39` → arduino-esp32 **3.3.9**（原项目用 3.0.2，同为 3.x）。PlatformIO 官方的 espressif32 平台只支持到 arduino-esp32 2.x，所以用 pioarduino。
- 库：FastLED 3.10.3（从 GitHub 拉取）。
- 实测编译结果：Flash 35.6%（1.12 MB / 3 MB），RAM 15.4%。

### Arduino IDE

`bottle_of_ocean_v3/` 本身也是一个 Arduino 工程，直接打开 `bottle_of_ocean_v3.ino`：

| 选项 | 值 |
| --- | --- |
| 开发板 | ESP32S3 Dev Module（esp32 core 3.x） |
| Flash Size | 4MB |
| PSRAM | QSPI PSRAM |
| Partition Scheme | Huge APP (3MB No OTA) |
| USB CDC On Boot | Enabled（想在 Type-C 上看日志时） |
| 库 | FastLED 3.10.x |

## v4 引脚（与 v3 相同；已对照原理图核对，并在 v4 板上实测）

| 网络 | GPIO | 说明 |
| --- | --- | --- |
| TOUCH | 2 | TTP223 输出，低电平 = 触摸；也是深度睡眠唤醒脚（ext0） |
| POWER_CONTROL | 4 | Q3 2N7002 → Q4 AO3401A，**HIGH = 灯板通电** |
| INT1 | 5 | QMI8658A INT1，暂未使用（配置为输入） |
| ADC_VBAT | 14 | VBAT 经 100k/100k 分压，ADC2_CH3 |
| SDA / SCL | 17 / 18 | QMI8658A，地址 0x6A |
| DIN | 48 | 256 颗 XL-1010RGBC-2812B |

全部集中在 [`board_v3.h`](bottle_of_ocean_v3/board_v3.h)。

## 相对原固件的改动

| 文件 | 改动 |
| --- | --- |
| `board_v3.h`（新） | v3/v4 引脚、电流上限、低电量阈值、`BATTERY_DEBUG_LOG`（1 = 每秒打印电池读数，上板测试用，量产改 0） |
| `qmi8658.cpp/.h`（新） | QMI8658A 最小驱动：软复位、WHO_AM_I=0x05 检查、只开加速度计（±4g，约 125 Hz），小端读数，睡眠时关加速度计和内部振荡器。初始化时先打开内部振荡器再软复位，并等待 RST_RESULT=0x80（上板发现：深睡唤醒后振荡器仍是关的，软复位完成不了，三轴读数卡在 +4 g） |
| `mpu6050.cpp/.h` | 删除 |
| `gravity.cpp` | 改用 QMI8658A；接口不变 |
| `rgb.cpp/.h` | 新增 `rgb_power_on()/rgb_power_off()`（高有效；断电前把 DIN 拉低防倒灌）；FastLED 总电流上限 600 mA；实际亮度 = 渐变亮度 × 电池系数；新增 `rgb_quiet_begin()/rgb_quiet_end()`，电池 ADC 读取等灯珠这一帧发完再读（上板发现：ADC2 读取打断 RMT 发送，灯板约每 2–3 秒闪一帧，水面附近隔行错位） |
| `battery.cpp/.h`（新） | 每 500 ms 采样 VBAT 并滤波；3.55 V 以下线性调暗，到 3.30 V 时只剩约 35%；持续低于 3.30 V 约 3 秒就关灯深睡（原为 3.20 V；ADC 在 4.20 V 时读高约 36 mV，低压段没法用稳压电源校准，所以留出 100 mV 余量）；开机/唤醒时空载电压低于 3.40 V 不点灯、直接回去睡（100 mV 回差，防止电池快空时摸一下亮 3 秒又灭） |
| `sleep_manager.cpp/.h` | 睡前用 `rgb_power_off()`（原来是写 HIGH）；新增 `sleep_manager_sleep_now()`；`sleep_manager_reset_timer()` 现在会真正重新计无操作时间（原来只改了一个超时判断不用的变量） |
| `wifi_provisioning.cpp` | 原来进了配网只有配网成功或断电才能退出，期间不睡眠、约 0.3 A 一直耗电。现在：再按 6 下退出；没有手机连着热点满 1 分钟自动退出；总时长上限 5 分钟。退出后回到液体画面，无操作睡眠从头计时 |
| `time_sync.cpp/.h`、`water_sim.cpp` | 水色随时间变化：原来是固定的紫红色，再按时间缩放蓝色分量。现在改为早上（7:00–11:00）薄荷绿、下午（13:00–17:00）天蓝、晚上（19:00–5:00）原来的紫色，交界处渐变两小时；三种颜色都掺了些白，饱和度较低。时间没校准（没联网过）时固定用紫色。颜色和时间点在 `time_sync.cpp` 的 `s_color_keys[]` 里改 |
| `board_info.cpp/.h`（新） | 9 连击显示板子信息：沿长边滚动 v4 丝印上的 `Ocean_Flask_v4`、`For Lanstine`，播 2 遍后回到水的画面，摸一下提前退出。文字、颜色、方向都在文件开头，可以直接改 |
| `bottle_of_ocean_v3.ino` | 开机先测电池，欠压直接回去睡；灯板上电改为 HIGH；IMU 初始化失败不再 `return`（原来会导致永远不休眠、一直耗电），改为继续运行，只是水面不随倾斜变化；无操作睡眠时间仍为 15 s（测试期间一度改为 30 s）；`Serial.setTxTimeoutMs(0)`，插着 USB 但没开串口监视器时打印不阻塞 `loop()`（上板发现：否则每次打印最多卡 2 s，6 连击失效）；配网期间自己检测触摸，6 连击退出配网；连击改为停手约 0.8 秒后按次数判断（6–8 下进配网，9 下及以上显示板子信息） |

## 上板测试要点

完整的分步测试流程（含 Windows 编译环境配置和每一步的通过标准）见 [TEST_PLAN.md](TEST_PLAN.md)，第一块 v4 板的结果见 [TEST_RESULTS.md](TEST_RESULTS.md)。摘要：

1. **倾斜方向**：✓ 灯板和主控板背对背对折装配时，`gravity.cpp` 里的默认设置（`gx = −ax`，`gy = −ay`）就是对的，不用改。
2. **IMU 通讯**：✓（0x6A，WHO_AM_I=0x05），深睡唤醒后读数异常的问题已修复。串口出现 `gravity_sensor_start failed: -1` 说明 0x6A 没应答、WHO_AM_I 不对，或者软复位没完成（会先打印 `[qmi] soft reset not done`）。
3. **电池读数**：4.20 V 时读数偏高约 36 mV（+0.9%），`VBAT_DIVIDER_RATIO` 不改；低压段偏差更小，3.30 V 关机、3.40 V 才能重新点亮，都已验证。**用稳压电源模拟电池时要拔掉 USB**，否则 TP5400 会把 VBAT 顶到约 4.16 V 并来回跳。GPIO14 是 ADC2，Wi-Fi 联网期间读数可能失败，代码会丢弃失败的读数。
4. **灯板电流**：✓ 水的画面下整板约 0.2 A。FastLED 的功耗模型按 5050 灯珠估算，600 mA 上限对 1010 灯珠基本不起作用。
5. **低压颜色**：灯珠直接接 VBAT，低于约 3.5 V 时蓝色可能变暗或偏色，还没专门观察，必要时调整 `VBAT_DIM_*` 阈值。
6. **深睡电流**：睡眠时 LED_OUT 只有 25 mV，灯板确实断电；平均电流还没测到（见 TEST_RESULTS 第 9 节）。

## 许可与署名

本固件按 **GPL-3.0** 发布，全文见 [LICENSE](LICENSE)。

- 原项目：**hei_mao35** 的「电子海洋 / bottle of ocean」，[oshwhub](https://oshwhub.com/hei_mao35/bottle_of_ocean)，GPL-3.0（已在原页面确认）。
- 固件参考：**Leon🏸** 的复刻 [Leon54988/bottle_of_ocean](https://github.com/Leon54988/bottle_of_ocean)（`bottle_of_ocean5`，2025-09-11）。该仓库标注为 MIT，但它是 GPL-3.0 原项目的衍生作品，所以本修改版按原项目的 GPL-3.0 发布。
- 每个源文件头保留了原作者署名；Ocean Flask 的修改在文件头注明（文件头里写的是 v3，v4 沿用同一份代码），新增文件（`board_v3.h`、`battery.*`、`qmi8658.*`）同样按 GPL-3.0 发布。
