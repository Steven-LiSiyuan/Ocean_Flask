# Ocean Flask

一支装在 18 mm 试管里的"电子海洋"：256 颗 1010 RGB 灯珠模拟一管会随倾斜流动的水，水量随潮汐涨落，颜色随一天的时间变化。

基于 hei_mao35 的开源项目[「电子海洋 / bottle of ocean」](https://oshwhub.com/hei_mao35/bottle_of_ocean)改版：换了 IMU、重做了灯板电源开关、两块板拼成一块下单，固件移植并补充了一些功能。

*English summary below.*

<p align="center">
  <img src="docs/images/front.jpg" width="45%" alt="正面：灯板显示的水" />
  &nbsp;
  <img src="docs/images/back.jpg" width="45%" alt="背面：主控板和电池" />
</p>

## 功能

- **流动的水**：加速度计测出重力方向，粒子流体仿真算出水面，30 帧/秒刷新到 8 × 32 灯阵。
- **潮汐**：按 12 小时一个周期改变水量，涨落速度用"八分算潮"的分段曲线近似。
- **一天的颜色**：早上薄荷绿、下午天蓝、晚上紫色，交界处渐变。
- **触摸**：摸一下唤醒；15 秒没碰就渐暗并深度睡眠，灯板彻底断电。
- **手势**：连点 6 下进入 Wi-Fi 配网；长按 3 秒显示电量，长按 10 秒滚动显示板子信息。
- **联网校时**：每次唤醒时用保存的 Wi-Fi 做一次 NTP 校时，睡眠期间时间继续走。
- **电池保护**：电量低时逐渐调暗，过低时关灯睡眠；USB-C 充电。

## 硬件概要

- **主控**：ESP32-S3FH4R2（4 MB Flash，2 MB PSRAM），板载 USB 下载和串口。
- **灯板**：256 颗 XL-1010RGBC-2812B（8 × 32），由 P-MOS 开关从电池直接供电。
- **传感器**：QMI8658A 加速度计（I²C）；TTP223 电容触摸。
- **电源**：300 mAh 锂电池；TP5400 负责充电和 5 V 升压，RT9013 输出 3.3 V。
- **结构**：主控板和灯板在一张拼板上生产，掰开后背对背对折粘合，装进试管。

## 目录

| 目录 | 内容 |
| --- | --- |
| [hardware/](hardware/) | 原理图、Gerber、BOM，以及相对原项目的硬件改动 |
| [firmware/](firmware/) | PlatformIO 固件、实现说明，以及测试计划和测试记录 |
| [docs/](docs/) | 早期设计笔记（拼板方案）和照片 |

## 许可

GPL-3.0，沿用原项目的协议。原作者：hei_mao35（硬件和原始设计），Leon🏸（固件复刻 [Leon54988/bottle_of_ocean](https://github.com/Leon54988/bottle_of_ocean)）。

---

## English summary

Ocean Flask is a "bottle of ocean" in an 18 mm test tube. 256 tiny RGB LEDs show water that flows as you tilt the tube, rises and falls with a simulated tide, and changes colour with the time of day. It is a modified build of hei_mao35's open-source [bottle of ocean](https://oshwhub.com/hei_mao35/bottle_of_ocean), licensed GPL-3.0.

- **Water:** an accelerometer (QMI8658A) gives the gravity direction, and a particle fluid simulation renders the surface to the 8 × 32 LED panel at 30 fps.
- **Tide and colour:** the amount of water follows a 12-hour tide curve. The colour is mint green in the morning, sky blue in the afternoon and purple at night. Time comes from NTP over Wi-Fi.
- **Touch:** a touch wakes it; after 15 s idle it fades out, cuts power to the LEDs and deep-sleeps. 6 quick taps start Wi-Fi setup (an access point with a setup page); holding for 3 s shows the battery level, and holding for 10 s scrolls the board name.
- **Power:** a 300 mAh LiPo charged over USB-C (TP5400). The LEDs dim when the battery is low and switch off before it is empty.
- **Hardware:** ESP32-S3; the main board and LED board are made as one panel, snapped apart and folded back to back.

See [hardware/](hardware/) for schematics, Gerbers and BOM, and [firmware/](firmware/) for the code.
