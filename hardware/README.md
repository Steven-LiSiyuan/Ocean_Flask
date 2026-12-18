# Ocean Flask hardware (v4)

中文在前，English below.

## 文件

| 文件 | 内容 |
| --- | --- |
| [schematic_v4.pdf](schematic_v4.pdf) | 原理图 v4（当前版本，嘉立创 EDA 专业版导出） |
| [Gerber_v4.zip](Gerber_v4.zip) | Gerber + 钻孔 v4，4 层板，主控板和灯板拼成一块，外形 44.8 × 92.3 mm |
| [BOM_v3.xlsx](BOM_v3.xlsx) / [BOM_v3.csv](BOM_v3.csv) | BOM，带 LCSC 料号，可直接用于嘉立创 SMT |
| [schematic_v3.pdf](schematic_v3.pdf)、[Gerber_v3.zip](Gerber_v3.zip) | 上一版，保留作对比 |

v4 没有单独的 BOM：除 C11 不贴外与 BOM v3 相同（CSV 已去掉 C11，xlsx 还没改），下单前请从 EDA 重新导出 BOM 和坐标文件。

## 板子结构

- **主控板**：ESP32-S3FH4R2、QMI8658A 加速度计、TTP223 触摸、TP5400 充电 / 5 V 升压、RT9013 3.3 V 稳压、USB-C。
- **灯板**：256 颗 XL-1010RGBC-2812B（8 × 32），电源经 Q4 从 VBAT 直接取。
- **拼板**：两块板在同一个 PCB 文件里，中间开槽、用邮票孔连接，一次下单一起贴片。掰开后背对背对折粘合，灯板底部焊盘对准主控板的三个过孔（LED_OUT / DIN / GND）。

## 相对原项目的主要改动

- **拼板**：两块独立 PCB 合并成一张拼板（0.5 mm 非金属化邮票孔，间距 0.8 mm）。
- **IMU**：MPU-6050 换成 QMI8658A（I²C 地址 0x6A），删掉 MPU-6050 专用的电容。
- **灯板电源开关**：原来 3.3 V GPIO 直接驱动 P-MOS，在 4.2 V 电池下关不断。改为 GPIO4 → 2N7002（Q3）→ AO3401A（Q4），固件里 HIGH = 开。
- **充电电流**：R7 1.1k → 5.1k，约 0.2 A，适合 300 mAh 电池。
- **其他**：去掉复位接地的 R6；VDD_SPI 加 1 µF 去耦；封装和料号整理（0603 焊盘配 0603 料号，所有贴片件补齐 LCSC 料号，射频匹配和晶振电容指定料号）。

## v4 相对 v3

器件位置、钻孔、板框和网表都没变：
- C11（GPIO0 上的 1 µF）改为不贴，避免影响下载模式。它的空焊盘可以用来短接 GPIO0 到 GND，强制进下载模式。
- 灯板底层靠槽一侧的铜皮调整，最左一列过孔不再孤立，铜退离板边。
- 新增丝印 "Ocean_Flask_v4 / For Lanstine"。

## 下次改版可以考虑

- 主控板靠槽一侧的顶层铺铜离槽边只有约 0.1 mm，建议内缩 ≥ 1 mm。
- TP5400 的 CHRG#（充电中）没接指示灯，只有充满时 LED1 才亮。
- 灯板宽 17.9 mm，装进 18 mm 内径的管子很紧。

## 原项目与许可

基于 **hei_mao35** 在立创开源硬件平台发布的[「电子海洋 / bottle of ocean」](https://oshwhub.com/hei_mao35/bottle_of_ocean)（[视频教程](https://www.bilibili.com/video/BV1UDXhBPEod/)），沿用 GPL-3.0 并保留原作者署名。

---

## English

### Files

| File | What it is |
| --- | --- |
| [schematic_v4.pdf](schematic_v4.pdf) | Schematic v4 (current), exported from EasyEDA Pro |
| [Gerber_v4.zip](Gerber_v4.zip) | Gerbers and drill files v4: 4 layers, main board and LED board in one 44.8 × 92.3 mm panel |
| [BOM_v3.xlsx](BOM_v3.xlsx) / [BOM_v3.csv](BOM_v3.csv) | BOM with LCSC part numbers, ready for JLCPCB assembly |
| [schematic_v3.pdf](schematic_v3.pdf), [Gerber_v3.zip](Gerber_v3.zip) | Previous version, kept for comparison |

There is no separate v4 BOM: it matches BOM v3 except that C11 is not placed. The CSV already drops C11; the xlsx does not yet. Export a fresh BOM and placement file before ordering.

### Boards

- **Main board:** ESP32-S3FH4R2, QMI8658A accelerometer, TTP223 touch, TP5400 charger / 5 V boost, RT9013 3.3 V regulator, USB-C.
- **LED board:** 256 × XL-1010RGBC-2812B (8 × 32), powered from VBAT through Q4.
- **Panel:** both boards in one PCB, joined by mouse-bite tabs and assembled in one order. After snapping them apart, they are glued back to back so the LED board's pads line up with three vias on the main board (LED_OUT / DIN / GND).

### Main changes from the original

- **Panel:** two separate PCBs merged into one panel (0.5 mm non-plated mouse bites, 0.8 mm pitch).
- **IMU:** MPU-6050 replaced by QMI8658A (I²C 0x6A); MPU-only capacitors removed.
- **LED power switch:** a 3.3 V GPIO driving the P-MOSFET directly could not turn it off at 4.2 V. Now GPIO4 → 2N7002 (Q3) → AO3401A (Q4); HIGH = on in firmware.
- **Charge current:** R7 1.1k → 5.1k, about 0.2 A for a 300 mAh cell.
- **Other:** R6 (reset to GND) removed; 1 µF added on VDD_SPI; footprints and part numbers cleaned up (0603 parts on 0603 pads, LCSC numbers for every placed part, including RF matching and crystal caps).

### v4 vs. v3

Placement, drills, outline and netlist are unchanged:
- C11 (1 µF on GPIO0) is no longer placed, so it cannot upset download mode. Its empty pads are a handy place to short GPIO0 to GND to force download mode.
- Bottom copper on the LED board along the slot reworked: the leftmost via column is no longer isolated, and copper is pulled back from the edge.
- Silkscreen "Ocean_Flask_v4 / For Lanstine" added.

### Ideas for the next revision

- The main board's top pour is only about 0.1 mm from the slot; pull it back at least 1 mm.
- TP5400's CHRG# (charging) pin has no LED; only LED1 on STDBY# (charge complete) is fitted.
- The LED board is 17.9 mm wide, a tight fit in an 18 mm ID tube.

### Original project and licence

Based on **hei_mao35**'s ["bottle of ocean"](https://oshwhub.com/hei_mao35/bottle_of_ocean) on OSHWHub ([video](https://www.bilibili.com/video/BV1UDXhBPEod/)). GPL-3.0, with credit to the original author.
