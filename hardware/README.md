# Ocean Flask hardware (v4)

中文在前，English below.

## 文件

| 文件 | 内容 |
| --- | --- |
| [schematic_v4.pdf](schematic_v4.pdf) | 原理图 v4（嘉立创 EDA 专业版导出，2 页） |
| [Gerber_v4.zip](Gerber_v4.zip) | Gerber + 钻孔文件 v4，4 层板，外形与 v3 相同（44.8 × 92.3 mm） |
| [schematic_v3.pdf](schematic_v3.pdf) | 原理图 v3（嘉立创 EDA 专业版导出，2 页） |
| [BOM_v3.xlsx](BOM_v3.xlsx) | BOM v3，LCSC 料号，可直接用于嘉立创 SMT |
| [BOM_v3.csv](BOM_v3.csv) | 同一份 BOM 的 CSV，方便在 GitHub 上查看和 diff |
| [Gerber_v3.zip](Gerber_v3.zip) | Gerber + 钻孔文件，4 层板，主控板和 LED 板拼成一块，外形 44.8 × 92.3 mm |

v4 是目前的最终版本，v3 文件保留作对比。v4 还没有单独导出 BOM：除 C11 改为不贴外，其余与 BOM v3 相同，下单前请重新导出 BOM 和坐标文件。v1/v2 只在本地保留，没有上传。`BOM_v3.csv` 已去掉 C11，`BOM_v3.xlsx` 仍列有 C11。

上板测试结果（第一块 v4 板）见 [../firmware/TEST_RESULTS.md](../firmware/TEST_RESULTS.md)。C11 的空焊盘可以用来把 GPIO0 短接到 GND 救砖。

## v4 相对 v3 的改动

器件位置、钻孔、板框、阻焊和钢网与 v3 完全相同，网表（飞针测试文件）也逐字节相同。

| 部分 | v3 | v4 |
| --- | --- | --- |
| C11（GPIO0 上的 1µF） | 贴装 | 改为不贴（DNP），避免影响下载模式 |
| USB-C SBU1/SBU2 | 未标注 | 加不连接标记，仅标注 |
| LED 板底层靠槽边缘 | 一条窄铜带，最左一列过孔（X≈27.87）在底层是孤立的 | +5V_2812 铜皮向左扩约 1 mm，把这列过孔连上；上方连接处底层铜全部清除，中间和下方连接处铜退到离板边约 0.45 mm |
| 主控板底层 R11/Q3 附近走线 | 折线 | 拉直为斜线，连接不变 |
| 顶层丝印 | — | 新增 “Ocean_Flask_v4 / For Lanstine” 和小图案；Q1 位号移开，不再重叠 |

## 原项目

本设计基于 **hei_mao35** 在立创开源硬件平台发布的「电子海洋 / bottle of ocean」：

- 原项目：<https://oshwhub.com/hei_mao35/bottle_of_ocean>
- 视频教程：<https://www.bilibili.com/video/BV1UDXhBPEod/>
- 公开复刻（固件参考）：<https://github.com/Leon54988/bottle_of_ocean>

据复刻仓库说明，原项目使用 GPL-3.0 协议；本目录的修改版沿用该协议并保留原作者署名。

## 我的改动（相对原项目）

| 部分 | 原项目 | v3 |
| --- | --- | --- |
| 拼板 | 主控板、LED 板两个独立 PCB | 两块板放在一个文件里，中间开槽，用邮票孔连接（0.5 mm 非金属化孔，间距 0.8 mm），一次下单两块板一起贴片 |
| IMU | MPU-6050（U9） | QMI8658A（U265，C3021082），INT1 接 GPIO5，SA0 经 R19 4.7k 上拉（I2C 地址 0x6A），SDA/SCL 仍为 GPIO17/18 |
| IMU 周边电容 | C24 2.2nF、C25 10nF、C28 47µF（MPU-6050 用） | C25、C28 删除；C26/C27 为 QMI8658A 的 100nF 去耦（C14663） |
| VDD_SPI 去耦 | 无 | C24 改为 1µF（C15849），放在 ESP32-S3 VDD_SPI 脚 |
| 复位 | R6 0Ω 把复位接地 | R6 删除（原理图中为灰色，不贴） |
| 充电电流 | R7 1.1k | R7 5.1k（C23186），配合 300 mAh 电池降低充电电流 |
| LED 板电源开关 | Q3 SI2301 由 GPIO 直接驱动，GPIO 3.3V 无法让 P-MOS 在 VBAT 4.2V 下完全关断 | 新增 Q3 2N7002（C8545）驱动 Q4 AO3401A（C15127）栅极：GPIO4（POWER_CONTROL）经 R11 22Ω 驱动 Q3，R16 10k 把 Q4 栅极上拉到 VBAT，R17 10k 下拉 Q3 栅极。固件中 LED 使能逻辑取反：HIGH = 开 |
| Q1/Q2 | CJ3401（C13799） | AO3401A（C15127），与 Q4 统一 |
| USB-C | KH-TYPEC-16P（未指定料号） | KH-TYPE-C-16P，C709357 |
| 射频匹配 | L2 2nH、L3 24nH 未指定料号；L4 1.3nH（村田） | L2 C395081、L3 C139271、L4 1.2nH C90200（风华），L5 不变 |
| 晶振负载电容 | C1/C2 10pF 未指定料号 | 10pF C0G，C1634 |
| 封装修正 | 多颗 0603 焊盘配了 0805 料号（R3/R4/R5/R9/R10、C3/C10/C14、C15/C16 等） | 全部改为 0603 料号，C15/C16 22µF 改为 C59461 |
| 其他料号补全 | 很多被动件没有料号 | 所有贴片件都有 LCSC 料号；LED1 改为 KT-0603R（C2286）；U8 改为 TTP223-BA6-TD（C42422127） |

配套固件改动（QMI8658A 驱动、LED 使能取反）见 [../firmware](../firmware)。

## 未解决 / 下单前确认

- 槽和邮票孔附近的铜皮、走线还需要内缩（建议 ≥ 1 mm），避免掰板时撕裂。v4 只处理了 LED 板底层；主控板靠槽一侧顶层铺铜离槽边仍只有约 0.1 mm。
- LED 板宽 17.9 mm，装进 18 mm 内径管很紧，需要实物确认。
- WS2812（XL-1010RGBC）直接接 VBAT，电池低于 4.5V 时低于其规格书电压；已决定保留，实测颜色和亮度。

---

## English

### Files

| File | What it is |
| --- | --- |
| [schematic_v4.pdf](schematic_v4.pdf) | Schematic v4, exported from EasyEDA Pro (2 pages) |
| [Gerber_v4.zip](Gerber_v4.zip) | Gerbers and drill files v4, 4 layers, same 44.8 × 92.3 mm outline as v3 |
| [schematic_v3.pdf](schematic_v3.pdf) | Schematic v3, exported from EasyEDA Pro (2 pages) |
| [BOM_v3.xlsx](BOM_v3.xlsx) | BOM v3 with LCSC part numbers, ready for JLCPCB assembly |
| [BOM_v3.csv](BOM_v3.csv) | Same BOM as CSV, readable and diffable on GitHub |
| [Gerber_v3.zip](Gerber_v3.zip) | Gerbers and drill files, 4 layers, main board and LED board panelized, outline 44.8 × 92.3 mm |

v4 is the current final version; the v3 files are kept for comparison. There is no separate v4 BOM yet: it matches BOM v3 except that C11 is no longer placed, so export a fresh BOM and placement file before ordering. v1 and v2 are kept locally only. `BOM_v3.csv` no longer lists C11; `BOM_v3.xlsx` still does.

Bring-up results for the first v4 board: [../firmware/TEST_RESULTS.md](../firmware/TEST_RESULTS.md). The empty C11 pads are a handy place to short GPIO0 to GND for recovery.

### Changes in v4 (vs. v3)

Placement, drills, outline, solder mask and paste are identical to v3, and so is the netlist (flying-probe file).

- **C11** (1 µF on GPIO0) is now DNP, so it cannot upset download mode.
- **USB-C SBU1/SBU2** get no-connect flags (annotation only).
- **LED board, bottom layer along the slot:** the +5V_2812 pour now extends about 1 mm further left and connects the leftmost via column (X ≈ 27.87), which was isolated on the bottom layer in v3. Bottom copper is cleared from the top tab and pulled back to about 0.45 mm from the edge at the middle and bottom tabs.
- **Main board, bottom layer:** one trace near R11/Q3 straightened; same connections.
- **Top silkscreen:** added "Ocean_Flask_v4 / For Lanstine" and a small drawing; Q1 designator moved so it no longer overlaps.

### Original project

Based on **hei_mao35**'s "electronic ocean / bottle of ocean" on OSHWHub:

- Original project: <https://oshwhub.com/hei_mao35/bottle_of_ocean>
- Video tutorial: <https://www.bilibili.com/video/BV1UDXhBPEod/>
- Public replica (firmware reference): <https://github.com/Leon54988/bottle_of_ocean>

The replica states the original is GPL-3.0; this modified version keeps that licence and credits the original author.

### My changes (vs. the original)

- **Panel:** both boards in one file, separated by a routed slot and joined by mouse-bite tabs (0.5 mm non-plated holes, 0.8 mm pitch), so one JLCPCB order assembles both.
- **IMU:** MPU-6050 (U9) replaced by QMI8658A (U265, C3021082). INT1 to GPIO5, SA0 pulled up by R19 4.7k (I2C address 0x6A), SDA/SCL unchanged on GPIO17/18. MPU-only caps C25 and C28 removed; C26/C27 are 100 nF (C14663) decoupling.
- **VDD_SPI:** C24 reused as 1 µF (C15849) decoupling on the ESP32-S3 VDD_SPI pin.
- **Reset:** R6 (0 Ω reset to GND) removed.
- **Charge current:** R7 1.1k → 5.1k (C23186) for a 300 mAh cell.
- **LED board power switch:** the original P-MOSFET driven straight from a 3.3 V GPIO could not fully turn off at 4.2 V VBAT. Added Q3 2N7002 (C8545) driving the gate of Q4 AO3401A (C15127). GPIO4 (POWER_CONTROL) drives Q3 through R11 22 Ω, R16 10k pulls Q4's gate to VBAT, R17 10k pulls Q3's gate down. Firmware LED enable is inverted: HIGH = on.
- **Q1/Q2:** CJ3401 → AO3401A (C15127).
- **USB-C:** USB1 = C709357.
- **RF matching:** L2 = C395081, L3 = C139271, L4 = 1.2 nH C90200.
- **Crystal load caps:** C1/C2 = 10 pF C0G, C1634.
- **Footprint fixes:** parts that had 0805 part numbers on 0603 pads moved to 0603 parts; every placed part now has an LCSC number (LED1 KT-0603R C2286, U8 TTP223-BA6-TD C42422127).

The matching firmware changes (QMI8658A driver, inverted LED enable) are in [../firmware](../firmware).

### Open items before ordering

- Pull copper and traces back from the slot and mouse bites (≥ 1 mm suggested). v4 only did this on the LED board's bottom layer; the main board's top pour is still about 0.1 mm from the slot edge.
- LED board is 17.9 mm wide, tight in an 18 mm ID tube; check with a real tube.
- WS2812 LEDs run straight from VBAT, below their 4.5 V spec once the cell drops; kept by choice, check colour and brightness on the prototype.
