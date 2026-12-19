# 3.5" SPI TFT Touch Display + ESP32

Simple, tested Arduino code for the **3.5 inch 480 × 320 SPI TFT touch display** (board label **V1.0 KMRTM35018-SPI**) on an **ESP32 Dev Module**.

The display has two chips inside:
- **ILI9488**: draws the picture
- **XPT2046**: reads your finger on the touch screen

One sketch tests both:

| Sketch | What it does |
|---|---|
| [`TFT_Touch_Test`](sketches/TFT_Touch_Test/TFT_Touch_Test.ino) | Color test, text and shapes, a speed test, then a finger-painting screen to test touch |

---

## 1. What you need

- ESP32 Dev Module (any common 30-pin or 38-pin ESP32 board)
- 3.5" SPI TFT touch display (KMRTM35018-SPI, 14 pins)
- Jumper wires and a breadboard (two ESP32 pins each go to two display pins)
- A USB cable that can carry data, not just charge
- A computer with the **Arduino IDE** installed ([download it here](https://www.arduino.cc/en/software))

---

## 2. Wiring

![Wiring diagram](docs/wiring.svg)

| Display pin | Connect to ESP32 | What it does |
|---|---|---|
| **VCC** | **5V** (also called **VIN**) | Power (+) |
| **GND** | **GND** | Power (−) |
| **CS** | **GPIO 5** | "Chip select": tells the screen it's being talked to |
| **RESET** | **GPIO 4** | Restarts the screen |
| **D/C** | **GPIO 2** | Tells the screen if it's getting a picture or a command |
| **SDI** | **GPIO 23** | Data from the ESP32 to the screen |
| **SCK** | **GPIO 18** | Clock (keeps the data in time) |
| **LED** | **3V3** | Backlight (always on) |
| **SDO** | **Leave it unconnected** | See the note below |
| **T_CLK** | **GPIO 18** | Touch clock (same pin as SCK) |
| **T_CS** | **GPIO 21** | Touch "chip select" |
| **T_DIN** | **GPIO 23** | Data to the touch chip (same pin as SDI) |
| **T_OUT** | **GPIO 19** | Touch readings back to the ESP32 |
| **T_IRQ** | **GPIO 27** | Tells the ESP32 when the screen is touched |

**Good to know:**

- **Unplug the USB cable while you wire.** Plug it back in when everything is connected.
- **GPIO 18 and GPIO 23 are shared.** Each one goes to two display pins (SCK + T_CLK, and SDI + T_DIN). Put the ESP32 wire and both display wires in the same breadboard row.
- **Don't connect SDO.** The display chip keeps holding that wire, which blocks the touch chip from answering. The sketch doesn't need it.
- **Pin names on your board:** they may be printed as `D5`, `G5`, `IO5` or just `5`. They all mean GPIO 5.
- **Why CS on GPIO 5, not GPIO 15?** Many guides use GPIO 15, but some ESP32 boards don't have it. GPIO 5 is on every board. You can use other pins by changing the `#define` lines at the top of the sketch.
- **Power:** VCC on **5V** is the safest choice. Most of these modules also work on 3V3.

---

## 3. Set up the Arduino IDE (one time only)

### a) Add ESP32 support

1. Open the Arduino IDE.
2. Go to **Tools → Board → Boards Manager**.
3. Search for **esp32** and install **"esp32" by Espressif Systems**.

> **Can't find it?** Go to **File → Preferences** (on a Mac: **Arduino IDE → Settings**). In **Additional boards manager URLs**, paste
> `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
> then click OK and search again.

> **Errors when you compile?** This project was tested with version **3.3.12**. In the Boards Manager, pick **3.3.12** from the version list next to "esp32" and click **Install**.

### b) Install the screen library

1. Go to **Tools → Manage Libraries**.
2. Search for **LovyanGFX**.
3. Install **"LovyanGFX" by lovyan03**.

That's the only extra library you need. You don't have to edit any library files: all the pin settings are inside the sketch.

---

## 4. Upload the sketch

1. **Download this project:** click the green **Code** button at the top of this page → **Download ZIP**, then unzip it.
2. In the Arduino IDE, go to **File → Open** and open
   `sketches/TFT_Touch_Test/TFT_Touch_Test.ino`.
3. **Tools → Board → esp32 → ESP32 Dev Module**.
4. **Tools → Port:** pick the port that appears when you plug in the ESP32. On a Mac it looks like `/dev/cu.usbserial-…`, on Windows `COM3`, `COM4`, etc.
5. Click **Upload** (the ➡️ arrow button).
6. Wait for **"Done uploading"** at the bottom.

> **No port shows up?** Your board probably needs a USB driver. Look at the small chip next to the USB socket:
> - If it says **CP2102**, install the [CP210x driver](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers).
> - If it says **CH340**, install the CH340 driver from the chip maker, WCH ([wch-ic.com](https://www.wch-ic.com)).
>
> Then unplug and replug the board.

---

## 5. What you should see

1. **Color test:** the screen turns **red, green, blue, white, then black**, with the color's name written on it.
2. **Graphics test:** color bars, text, shapes, a gray fade and the measured speed (about **10 fps** for a full screen).
3. **Paint mode:** draw on the screen with your finger. The top bar shows:
   - **X / Y:** where you're touching
   - **CAL** (blue): calibrate the touch screen again
   - **CLEAR** (red): wipe the drawing

Want to see what's happening? Open **Tools → Serial Monitor** and set it to **115200 baud**. It prints each step and the touch position.

---

## 6. Touch calibration

Calibration teaches the ESP32 where your finger is on the screen.

- **The sketch has calibration values built in**, measured on a real display. On your display they might be a little off.
- **If the dot doesn't appear right under your finger:** tap **CAL**, then tap the tip of each arrow that appears in the four corners.
- **It's saved automatically.** The new values are stored in the ESP32's memory and stay there, even after you unplug it or upload the sketch again.
- **Can't hit the CAL button?** Open the Serial Monitor, type **`c`** and press Enter. That starts calibration too.

---

## 7. Something wrong? Fix it step by step

| Problem | What to try |
|---|---|
| **Screen stays white or black** | 1. Check every wire against the table above. 2. Make sure **SDO is not connected**. 3. Try VCC on **5V** instead of 3V3. 4. Check CS is on **GPIO 5**, D/C on **GPIO 2**, RESET on **GPIO 4**. |
| **Red and blue are swapped** (the "RED" screen looks blue) | In the sketch, change `cfg.rgb_order = false;` to `cfg.rgb_order = true;` |
| **Colors look like a photo negative** | Change `cfg.invert = false;` to `cfg.invert = true;` |
| **Speckles, stripes or flicker** | Use shorter wires, or slow it down: change `cfg.freq_write = 40000000;` to `cfg.freq_write = 27000000;` |
| **Picture is upside down** | Change `lcd.setRotation(1);` to `lcd.setRotation(3);`, then tap **CAL** to calibrate again |
| **Touch does nothing** | Check the five **T_** wires, especially that T_CLK shares GPIO 18 and T_DIN shares GPIO 23. Make sure **SDO is not connected**. |
| **Touch is in the wrong place** | Tap **CAL** (or send `c` in the Serial Monitor) and calibrate again |
| **Upload fails with "Failed to connect"** | Hold the **BOOT** button on the ESP32 when "Connecting…" appears, and let go when it starts writing |
| **Upload fails with "port busy"** | Close the **Serial Monitor** first. Only one program can use the port at a time. |

---

## 8. Settings you can change

All of these are near the top of the sketch:

| Setting | What it does |
|---|---|
| `#define TFT_CS 5` (and the other `#define` lines) | Which ESP32 pins the display uses |
| `cfg.freq_write = 40000000;` | Screen speed. 40 MHz is the fastest this display handles. Use 27 MHz with long wires. |
| `lcd.setRotation(1);` | `1` = landscape, `3` = landscape upside down, `0` / `2` = portrait |
| `cfg.rgb_order` / `cfg.invert` | Color fixes (see the table above) |
| `touchCal[8] = { ... }` | The built-in touch calibration values |

---

## 9. Draw your own stuff (LovyanGFX cheat sheet)

```cpp
lcd.fillScreen(TFT_BLACK);                          // fill the whole screen with one color
lcd.setTextColor(TFT_WHITE);                        // text color
lcd.setFont(&fonts::FreeSans12pt7b);                // choose a font
lcd.drawString("Hello!", 20, 20);                   // text at x=20, y=20
lcd.drawRect(10, 50, 100, 60, TFT_RED);             // empty rectangle: x, y, width, height, color
lcd.fillRect(10, 50, 100, 60, TFT_RED);             // filled rectangle
lcd.fillRoundRect(140, 50, 100, 60, 12, TFT_BLUE);  // rectangle with round corners
lcd.drawCircle(300, 80, 30, TFT_YELLOW);            // empty circle: centre x, centre y, radius
lcd.fillCircle(300, 80, 30, TFT_YELLOW);            // filled circle
lcd.drawLine(0, 0, 479, 319, TFT_GREEN);            // line from one point to another
lcd.color565(255, 128, 0);                          // make your own color (red, green, blue)

int32_t x, y;
if (lcd.getTouch(&x, &y)) {                         // true while a finger is on the screen
  lcd.fillCircle(x, y, 5, TFT_WHITE);               // draw where it's touched
}
```

- In landscape, the screen is **480 pixels wide** (x = 0 to 479) and **320 pixels tall** (y = 0 to 319). The point (0, 0) is the **top-left** corner.
- More drawing commands and fonts: see the [LovyanGFX project page](https://github.com/lovyan03/LovyanGFX).

---

## 10. Can I use this display with a Raspberry Pi 5?

**The display works with a Pi 5, but this Arduino sketch doesn't.** The Pi runs Linux, so it needs different software.

- **Touch** is easy: the Pi has a built-in driver for the XPT2046 touch chip.
- **The picture** is harder. The ILI9488 needs 3 bytes per pixel over SPI, and most Pi guides for these screens use tools that don't work on the Pi 5. The reliable way is a small Python program that sends pictures to the screen itself.

Wiring for the Pi 5 (pin numbers are the physical header pins):

| Display pin | Pi 5 | Header pin |
|---|---|---|
| VCC | 5V | 2 |
| GND | GND | 6 |
| CS | GPIO 8 (CE0) | 24 |
| RESET | GPIO 25 | 22 |
| D/C | GPIO 24 | 18 |
| SDI | GPIO 10 (MOSI) | 19 |
| SCK | GPIO 11 (SCLK) | 23 |
| LED | 3.3V | 17 |
| SDO | **leave unconnected** | — |
| T_CLK | GPIO 11 | 23 (shared with SCK) |
| T_CS | GPIO 7 (CE1) | 26 |
| T_DIN | GPIO 10 | 19 (shared with SDI) |
| T_OUT | GPIO 9 (MISO) | 21 |
| T_IRQ | GPIO 17 | 11 |

> ⚠️ The Pi 5 wiring hasn't been tested on a real Pi yet. The ESP32 setup above has.

---

## Tested with

- ESP32 Dev Module (CP2102 USB chip)
- 3.5" SPI TFT, V1.0 KMRTM35018-SPI (ILI9488 + XPT2046)
- Arduino IDE 2 · esp32 board package 3.3.12 · LovyanGFX 1.2.31 (also builds with 1.3.1)
- Measured speed: about 10.7 full-screen redraws per second at 40 MHz
