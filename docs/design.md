# Ocean Flask redesign: requirements and parts shortlist

Dec 2, 2026

## Current direction: build the reference design

As of 2 Dec 2026 the plan is to build the original two-board design (main board + 256-LED board) as published, and to get both boards from one JLCPCB order by joining them into one panel with snap-apart tabs. The TFT single-board redesign further down is shelved and kept for reference.

## Panelizing the two boards

Put the two board outlines side by side in one PCB file, route a slot between them, and bridge the slot with three short tabs that each carry a row of small non-plated holes on both board edges ("mouse bites"). After assembly the boards snap apart along the hole rows.

![Panel sketch: two boards, one slot, three mouse-bite tabs](panel-sketch.png)

The tabs sit only where the boards face each other; the LED board's free edge beyond the main board needs nothing.

| Feature | Value | Why |
| --- | --- | --- |
| Mouse-bite holes | 0.5 mm non-plated, 0.75 to 0.8 mm centre to centre (0.25 to 0.3 mm of FR4 between holes) | 0.3 mm holes are below JLCPCB's usual 0.5 mm minimum for non-plated holes and barely weaken the joint |
| Hole position | One row on each board edge, hole centres on the edge line (or up to 0.25 mm inside it) | The break lands at the board edge and the leftover nubs stay small |
| Tab width | About 5 mm, 5 to 6 holes per row | Strong enough for assembly, easy to snap by hand |
| Tabs per joint | 2 to 4; 3 shown | Keeps the long, thin boards from flexing in the pick-and-place |
| Slot | Routed, 2 mm or wider | Room for the router bit; draw it on the board-outline layer |
| Keepout | No parts or traces within 1 mm of a tab | Snapping flexes the edge and can crack nearby 1010 LEDs or small capacitors |
| Ordering | Set "Different designs" to 2 when ordering | JLCPCB may otherwise flag the two outlines and add the fee later |

JLCPCB assembles the panel as one board, so the two BOMs and placement (CPL) files have to be merged into one of each. The replica says the reference design is GPL-3.0; keep the licence and credit hei_mao35 if you publish the panel.

Next steps for the panel:

- [ ] Clone the reference project in EasyEDA Pro and copy both board outlines and layouts into one PCB
- [ ] Draw the slot and tabs on the outline layer and place the 0.5 mm non-plated holes
- [ ] Merge the two BOMs and placement files for one assembly order
- [ ] Check the panel in JLCPCB's file viewer before paying

## Shelved: TFT single-board redesign

Everything below was the plan before 2 Dec 2026: replace the LED board with a 2.25" bar TFT on a single board. It is kept for reference only.

## Reference design

The original "electronic ocean" is an ESP32-S3 in a 19 mm clear tube that runs a FLIP fluid simulation on a 256-LED panel and tilts the water with an IMU. The oshwhub page blocked automated reading, so these facts come from a public study replica of it ([Leon54988/bottle\_of\_ocean](https://github.com/Leon54988/bottle_of_ocean)) and the [tutorial video page](https://www.bilibili.com/video/BV1UDXhBPEod/).

| Block | Original choice |
| --- | --- |
| MCU | ESP32-S3-FH4R2 (4 MB flash, 2 MB PSRAM in package) |
| Display | 8 x 32 = 256 WS2812 LEDs, 1010 package, matte, driven by FastLED |
| Motion | MPU-6050 6-axis IMU, used only for the gravity direction |
| Input | Capacitive touch on a copper-foil pad; touch wakes, 15 s idle sleeps, 6 quick taps start Wi-Fi setup |
| Connectivity | Wi-Fi: NTP time sync; water level follows a tide clock |
| Power | 601235 lithium cell, 300 mAh, inside the tube; charger and regulator not documented in the replica |
| Boards | Two: main controller board + LED board |
| Enclosure | PC tube, 100 mm long, 19 mm OD, 18 mm ID |
| Firmware | Arduino, ESP32 core 3.x; modules water\_sim, flip, gravity, mpu6050, rgb, time\_sync, sleep\_manager, wifi\_provisioning |

The replica states the project is GPL-3.0. If we reuse its code, our firmware must stay GPL-3.0; a clean rewrite of the renderer and sim avoids that.

## Requirements

The redesign keeps the original's behaviour and replaces the 256-LED board with one SPI colour display, so the whole gadget becomes a single board that JLCPCB can assemble cheaply.

**Must have**

1. Render the pixel ocean in software: simulate on a coarse grid (8 x 32 to start, finer later) and draw each cell as a square block with a dark gap, so it reads like LEDs.
2. Tilt response: water flows toward real gravity, updated at 30 fps or better.
3. Touch to wake, sleep after 15 s idle, near-zero drain while asleep.
4. Rechargeable from USB-C, with the cell protected against over-discharge and short circuit.
5. Fit inside a clear tube, with the display facing out through the wall.
6. One PCB assembled by JLCPCB on one side, using only common DIY parts that are also sold on Taobao and Shopee.

**Should have**

- Wi-Fi tide clock and phone setup page, as in the original.
- 2 to 3 colour palettes, plus brightness control (PWM on the backlight).
- Firmware upload over USB-C using the ESP32-S3's built-in USB.

**Targets to confirm**

- Runtime per charge: 3 h of continuous animation on 300 mAh (see power budget below).
- Tube size: decided, 25 mm OD / 22 mm ID, about 150 mm long, to fit the 2.25" bar screen.

## Display options

Recommendation: the 2.25" 76 x 284 IPS bar TFT. Its 1 : 3.7 shape matches the original 8 x 32 panel almost exactly, it is full colour, and it needs only an 8-pin FPC connector on the board. At 17.9 mm wide it does not fit the original 18 mm ID tube, so the design moves to a 25 mm OD / 22 mm ID tube. The 0.96" 160 x 80 TFT stays only as a fallback.

| Option | Resolution | Outline W x H (mm) | Colour | Fits 18 mm ID tube | Trade-off |
| --- | --- | --- | --- | --- | --- |
| [2.25" bar IPS TFT, ST7789P3](https://www.buydisplay.com/2-25-inch-tft-serial-spi-76x284-lcd-display-module-w-st7789p3) (recommended) | 76 x 284 | 17.9 x 62.5, active 14.8 x 55.3 | 16-bit RGB | No, needs ~22 mm ID | Best match to the original look; backlight draws ~60 mA at full brightness |
| 0.96" IPS TFT, ST7735 | 160 x 80 | ~10.8 x 24 (approximate, from memory) | 16-bit RGB | Yes | Cheap and common on LCSC, but only about a third of the original panel's length |
| [1.14" IPS TFT, ST7789](https://www.waveshare.com/1.14inch-lcd-module.htm) | 240 x 135 | display area 24.9 x 14.9 | 16-bit RGB | Tight, needs checking | Wider than tall in the tube; short like the 0.96" |
| [1.9" IPS TFT, ST7789V2](https://www.waveshare.com/1.9inch-lcd-module.htm) | 170 x 320 | active 22.7 x 42.7 | 16-bit RGB | No, needs ~27 mm tube | Big and sharp, but a chunky flask |
| 0.91" OLED, SSD1306 | 128 x 32 | ~30 x 11.5 module (approximate, from memory) | Monochrome | Yes | Cheapest and lowest power, but loses the blue ocean, which is most of the effect |

Why not a colour OLED: the small RGB OLEDs (SSD1331 and similar) are square-ish, wider than 18 mm, and cost more than the TFTs; bar-shaped colour OLEDs are rare.

**How the pixel look is made in software.** The ESP32-S3 holds a full 76 x 284 x 16-bit frame (about 43 KB) in RAM. Each sim cell is drawn as, for example, a 7 x 7 pixel block with a 2 pixel black gap, giving a 8 x 31 LED-style grid on the bar panel. At 40 MHz SPI a full frame takes roughly 9 ms, so 60 fps is possible. A ready-made board with exactly this panel, the [LILYGO T-Display Bar](https://wiki.lilygo.cc/products/t-display-series/t-display-bar/) (ESP32-S3 + 2.25" ST7789 + IMU), can run the firmware before our own PCB exists.

## Parts shortlist

Every part below is a common DIY component sold on Taobao and Shopee, checked against JLCPCB's parts library, for a 25 mm OD / 22 mm ID clear tube. The JLCPCB check changed two picks. The MPU-6050 costs about $16 at LCSC with under 2,000 in stock, so the IMU is now the SC7A20H accelerometer at about $0.16. The DW01A + FS8205A protection pair is dropped in favour of a LiPo with its own protection board, which nearly every Taobao/Shopee cell already has. Taobao and Shopee could not be searched directly from here, so the search terms are what to paste in; the bar screen is widely listed by Chinese sellers such as [BuyDisplay](https://www.buydisplay.com/2-25-inch-tft-serial-spi-76x284-lcd-display-module-w-st7789p3), [iFutureTech](https://ifuturetech.org/?p=61521) and [RJY Display](https://rjydisplay.com/product/2-25-inch-tft-bar-lcd/).

| Block | Part | LCSC | JLCPCB library | LCSC stock | Price from (USD) | Taobao / Shopee search term |
| --- | --- | --- | --- | --- | --- | --- |
| MCU | [ESP32-S3-MINI-1-N4R2](https://jlcpcb.com/partdetail/3522411-ESP32_S3_MINI_1N4R2/C3013941) module, 4 MB flash, 2 MB PSRAM | C3013941 | Extended | 5,189 | 3.43 | ESP32-S3-MINI-1 |
| Display | 2.25" 76 x 284 IPS bar TFT, ST7789, 8-pin 0.5 mm FPC | bought separately | n/a, plugged in by hand | n/a | n/a | 2.25寸 TFT 76x284 / 2.25 inch TFT 76x284 ST7789 |
| FPC connector | 0.5 mm 8-pin flip-lock, e.g. [AFC01-S08FCA-00](https://jlcpcb.com/partdetail/AFC01-S08FCA-00/C262657) | C262657 | Extended (not checked) | not checked | not checked | 0.5mm FPC 8P 翻盖 |
| Accelerometer | [SC7A20HTR](https://jlcpcb.com/partdetail/20603496-2G_4G_8G_16G/C19274408), 3-axis, I2C, LGA-12 2 x 2 mm | C19274408 | Extended | 52,669 | 0.16 | SC7A20 |
| Charger | [TP4056-42-ESOP8](https://jlcpcb.com/partdetail/C16581) (TOPPOWER) | C16581 | Preferred extended | 71,162 | 0.18 | TP4056 |
| 3.3 V regulator | [ME6211C33M5G-N](https://www.lcsc.com/product-detail/C82942.html), 500 mA LDO, SOT-23-5 | C82942 | Extended | 174,310 | 0.03 | ME6211C33 |
| USB-C | [TYPE-C-31-M-12](https://jlcpcb.com/partdetail/Korean_HropartsElec-TYPE_C_31_M12/C165948) (HRO), 16-pin | C165948 | Extended | 351,220 | 0.10 | Type-C 16P 母座 贴片 |
| Backlight switch | [AO3400A](https://jlcpcb.com/partdetail/Alpha_OmegaSemicon-AO3400A/C20917) N-MOSFET, SOT-23 | C20917 | Basic | 591,760 | 0.04 | AO3400 |
| Touch | Copper foil tape on an ESP32-S3 touch pin | none | n/a | n/a | n/a | 铜箔胶带 |
| Battery | 3.7 V LiPo with protection board, about 6 x 20 x 40 mm (602040) | bought separately | n/a | n/a | n/a | 602040 锂电池 带保护板 |
| Tube | Clear PC or acrylic, 25 mm OD / 22 mm ID, about 150 mm, with end caps | bought separately | n/a | n/a | n/a | 亚克力管 外径25 内径22 |
| Passives | 0603 resistors and capacitors | various | Basic | n/a | n/a | not needed |

Stock and prices are LCSC listing figures read on 2 Dec 2026; check again when ordering. Preferred extended parts are meant to skip the extended loading fee on JLCPCB's economic assembly; confirm on the quote.

**Power budget (rough).** Animation with Wi-Fi off: about 40 to 60 mA for the ESP32-S3 plus 20 to 60 mA of backlight, so roughly 4 to 8 hours on a 450 mAh cell. Deep sleep with the IMU idle: well under 0.1 mA, so standby lasts weeks to months. These are estimates to check on the prototype.

**Prototype kit before the PCB.** All of these are standard Taobao and Shopee modules: a [LILYGO T-Display Bar](https://wiki.lilygo.cc/products/t-display-series/t-display-bar/) (ESP32-S3 + this exact screen, the quickest start), or an ESP32-S3 SuperMini board + the 2.25" screen on a breakout + a GY-521 (MPU-6050) module + a TP4056 USB-C charger module + a small LiPo.

## Assembly cost and next steps

Dropping the LED board removes 256 extended-part placements and a whole second PCB, which is where most of the original's assembly cost came from. The display itself is bought separately and plugged into the FPC connector by hand, so JLCPCB only places about 30 to 40 ordinary parts.

Ways to keep the JLCPCB bill low:

- Use basic-library parts for every resistor, capacitor and LED; each extended part adds a one-time loading fee.
- Keep all parts on one side, and use a 4-layer board only if the ESP32-S3 RF layout needs it.
- Order 5 boards with assembly on 2 first, to check the design before a larger run.

Next steps:

- [x] Decide the tube size: decided, 22 mm ID tube with the 2.25" bar panel
- [ ] Buy the prototype kit and one bare 2.25" panel to test the firmware and check the look
- [ ] Confirm Taobao/Shopee listings and JLCPCB stock for each shortlisted part
- [ ] Write the firmware: sim on a grid, LED-style renderer, accelerometer gravity, touch wake and sleep
- [ ] Draw the schematic and a single-board PCB in KiCad or EasyEDA
- [ ] Decide whether to reuse the GPL-3.0 reference code or write our own

## Sources

- [Original project on oshwhub](https://oshwhub.com/hei_mao35/bottle_of_ocean) (could not be read automatically)
- [Study replica on GitHub, Leon54988/bottle\_of\_ocean](https://github.com/Leon54988/bottle_of_ocean)
- [Tutorial video page on Bilibili](https://www.bilibili.com/video/BV1UDXhBPEod/)
- [BuyDisplay 2.25" 76 x 284 TFT](https://www.buydisplay.com/2-25-inch-tft-serial-spi-76x284-lcd-display-module-w-st7789p3)
- [Waveshare 1.14" LCD module](https://www.waveshare.com/1.14inch-lcd-module.htm)
- [Waveshare 1.9" LCD module](https://www.waveshare.com/1.9inch-lcd-module.htm)
- [LILYGO T-Display Bar](https://wiki.lilygo.cc/products/t-display-series/t-display-bar/)

_Living version: the Claude Doc this file was exported from. Re-export here when it changes._
