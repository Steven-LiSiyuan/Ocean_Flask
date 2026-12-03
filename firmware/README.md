# Ocean Flask v3 固件

基于 hei_mao35 的原项目「电子海洋」（GPL-3.0）和 Leon🏸 的公开复刻 [Leon54988/bottle_of_ocean](https://github.com/Leon54988/bottle_of_ocean)（`bottle_of_ocean5`，2025-09-11）移植到本仓库的 v3 硬件（`hardware/schematic_v3.pdf`）。流体仿真、潮汐水位、触摸休眠、6 连击配网这些功能都保持原样，只改了和 v3 硬件有关的部分。

> 状态：**能编译，还没有上板测试**（板子未到）。下面"上板后要确认"一节列出了需要实物验证的地方。

## 编译

### PlatformIO（推荐）

```bash
cd firmware
pio run                 # 编译
pio run -t upload       # 通过板上 Type-C 下载
pio device monitor      # 串口日志，115200
```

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

## v3 引脚（已对照原理图核对）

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
| `board_v3.h`（新） | v3 引脚、电流上限、低电量阈值 |
| `qmi8658.cpp/.h`（新） | QMI8658A 最小驱动：软复位、WHO_AM_I=0x05 检查、只开加速度计（±4g，约 125 Hz），小端读数，睡眠时关加速度计和内部振荡器 |
| `mpu6050.cpp/.h` | 删除 |
| `gravity.cpp` | 改用 QMI8658A；接口不变 |
| `rgb.cpp/.h` | 新增 `rgb_power_on()/rgb_power_off()`（高有效；断电前把 DIN 拉低防倒灌）；FastLED 总电流上限 600 mA；实际亮度 = 渐变亮度 × 电池系数 |
| `battery.cpp/.h`（新） | 每 500 ms 采样 VBAT 并滤波；3.55 V 以下线性调暗，到 3.30 V 时只剩约 35%；持续低于 3.20 V 约 3 秒就关灯深睡 |
| `sleep_manager.cpp/.h` | 睡前用 `rgb_power_off()`（原来是写 HIGH）；新增 `sleep_manager_sleep_now()` |
| `bottle_of_ocean_v3.ino` | 开机先测电池，欠压直接回去睡；灯板上电改为 HIGH；IMU 初始化失败不再 `return`（原来会导致永远不休眠、一直耗电），改为继续运行，只是水面不随倾斜变化 |

## 上板后要确认

完整的分步测试流程（含 Windows 编译环境配置和每一步的通过标准）见 [TEST_PLAN.md](TEST_PLAN.md)。下面是最关键的几项摘要。

1. **倾斜方向**：QMI8658A 在 PCB 上的朝向和原来的 MPU-6050 不一定相同。倾斜瓶子看水流方向，不对就改 `gravity.cpp` 里的 `GX_FROM_AX / GY_FROM_AY / GX_SIGN / GY_SIGN`。
2. **IMU 通讯**：串口出现 `gravity_sensor_start failed: -1` 说明 0x6A 没应答或 WHO_AM_I 不对，先查 SA0（R19）和 I2C 上拉。
3. **电池读数**：开机日志会打印 `VBAT = xxxx mV`，用万用表对比；偏差大就调 `VBAT_DIVIDER_RATIO`。注意 GPIO14 是 ADC2，Wi-Fi 联网（NTP 校时、配网）期间读数可能失败，代码会丢弃失败的读数。
4. **灯板电流**：FastLED 的功耗模型按 5050 灯珠估算，对 1010 灯珠偏保守。满亮时用电源表测一下实际电流，再决定 `LED_MAX_CURRENT_MA` 要不要调。
5. **低压颜色**：灯珠直接接 VBAT，低于约 3.5 V 时蓝色可能变暗或偏色，看实际效果调整 `VBAT_DIM_*` 阈值。
6. **深睡电流**：睡眠时 GPIO4 释放，靠 R17 下拉保持 Q3 关断，测一下睡眠电流确认灯板确实断电。

## 许可与署名

本固件按 **GPL-3.0** 发布，全文见 [LICENSE](LICENSE)。

- 原项目：**hei_mao35** 的「电子海洋 / bottle of ocean」，[oshwhub](https://oshwhub.com/hei_mao35/bottle_of_ocean)，GPL-3.0（已在原页面确认）。
- 固件参考：**Leon🏸** 的复刻 [Leon54988/bottle_of_ocean](https://github.com/Leon54988/bottle_of_ocean)（`bottle_of_ocean5`，2025-09-11）。该仓库标注为 MIT，但它是 GPL-3.0 原项目的衍生作品，所以本修改版按原项目的 GPL-3.0 发布。
- 每个源文件头保留了原作者署名；Ocean Flask v3 的修改在文件头注明，新增文件（`board_v3.h`、`battery.*`、`qmi8658.*`）同样按 GPL-3.0 发布。
