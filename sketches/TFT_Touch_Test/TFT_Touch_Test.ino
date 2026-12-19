/*
  ESP32 + 3.5" SPI TFT 480x320 (KMRTM35018-SPI, ILI9488 driver, XPT2046 touch) test
  Library: LovyanGFX (Library Manager)   Board: "ESP32 Dev Module"

  Wiring (display and touch share the ESP32 VSPI bus):
    TFT pin     ESP32
    VCC      -> 5V (VIN)   (3.3V also works on most modules)
    GND      -> GND
    CS       -> GPIO 5
    RESET    -> GPIO 4
    D/C      -> GPIO 2
    SDI      -> GPIO 23  (MOSI)
    SCK      -> GPIO 18
    LED      -> 3.3V     (backlight always on)
    SDO      -> not connected (ILI9488 never releases MISO, it would block touch)
    T_CLK    -> GPIO 18  (shared with SCK)
    T_CS     -> GPIO 21
    T_DIN    -> GPIO 23  (shared with SDI)
    T_OUT    -> GPIO 19  (MISO)
    T_IRQ    -> GPIO 27
*/

#include <LovyanGFX.hpp>
#include <Preferences.h>

#define PIN_SCLK  18
#define PIN_MOSI  23
#define PIN_MISO  19
#define TFT_CS     5
#define TFT_DC     2
#define TFT_RST    4
#define TOUCH_CS  21
#define TOUCH_IRQ 27

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9488 _panel;
  lgfx::Bus_SPI       _bus;
  lgfx::Touch_XPT2046 _touch;

public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI3_HOST;   // VSPI
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;    // 40 MHz (drop to 27000000 if you see glitches)
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_SCLK;
      cfg.pin_mosi    = PIN_MOSI;
      cfg.pin_miso    = PIN_MISO;
      cfg.pin_dc      = TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs          = TFT_CS;
      cfg.pin_rst         = TFT_RST;
      cfg.pin_busy        = -1;
      cfg.panel_width     = 320;
      cfg.panel_height    = 480;
      cfg.offset_x        = 0;
      cfg.offset_y        = 0;
      cfg.offset_rotation = 0;
      cfg.readable        = false;   // SDO not connected
      cfg.invert          = false;   // set true if colours look inverted
      cfg.rgb_order       = false;   // set true if red and blue are swapped
      cfg.dlen_16bit      = false;
      cfg.bus_shared      = true;    // touch is on the same bus
      _panel.config(cfg);
    }
    {
      auto cfg = _touch.config();
      cfg.x_min           = 300;
      cfg.x_max           = 3900;
      cfg.y_min           = 200;
      cfg.y_max           = 3700;
      cfg.pin_int         = TOUCH_IRQ;
      cfg.bus_shared      = true;
      cfg.offset_rotation = 0;
      cfg.spi_host        = SPI3_HOST;
      cfg.freq            = 1000000;
      cfg.pin_sclk        = PIN_SCLK;
      cfg.pin_mosi        = PIN_MOSI;
      cfg.pin_miso        = PIN_MISO;
      cfg.pin_cs          = TOUCH_CS;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};

LGFX lcd;
Preferences prefs;

// Touch calibration measured on this panel (rotation 1). Overridden by a saved
// calibration in flash if one exists; recalibrate with the CAL button.
uint16_t touchCal[8] = { 383, 3803, 450, 230, 3591, 3737, 3710, 336 };

const int BAR_H = 30;            // top status bar in paint mode
const int BTN_W = 80;            // CAL / CLEAR button width
uint16_t paintColor = TFT_YELLOW;

void showFill(uint16_t color, const char *name, uint16_t textColor) {
  lcd.fillScreen(color);
  lcd.setTextColor(textColor);
  lcd.setTextDatum(middle_center);
  lcd.setFont(&fonts::FreeSansBold24pt7b);
  lcd.drawString(name, lcd.width() / 2, lcd.height() / 2);
  Serial.printf("  fill %s\n", name);
  delay(500);
}

void graphicsTest() {
  // Speed benchmark, then draw the test screen
  uint32_t t = millis();
  for (int i = 0; i < 10; i++) lcd.fillScreen(i & 1 ? TFT_BLACK : TFT_NAVY);
  uint32_t ms = millis() - t;
  Serial.printf("  10 full-screen fills: %lu ms (%.1f fps)\n", ms, 10000.0 / ms);

  lcd.startWrite();
  lcd.fillScreen(TFT_BLACK);
  const uint16_t bars[] = { TFT_RED, TFT_ORANGE, TFT_YELLOW, TFT_GREEN,
                            TFT_CYAN, TFT_BLUE, TFT_MAGENTA, TFT_WHITE };
  int bw = lcd.width() / 8;
  for (int i = 0; i < 8; i++) lcd.fillRect(i * bw, 0, bw, 40, bars[i]);
  lcd.setTextDatum(top_left);
  lcd.setFont(&fonts::FreeSansBold18pt7b);
  lcd.setTextColor(TFT_WHITE);
  lcd.drawString("ESP32 + ILI9488", 20, 75);
  lcd.setFont(&fonts::FreeSans12pt7b);
  lcd.setTextColor(TFT_GREEN);
  lcd.drawString("480 x 320  SPI 40 MHz  Display OK", 20, 120);
  char buf[32];
  snprintf(buf, sizeof(buf), "Fill speed: %.1f fps", 10000.0 / ms);
  lcd.setTextColor(TFT_CYAN);
  lcd.drawString(buf, 20, 160);
  lcd.drawRect(20, 205, 100, 70, TFT_RED);
  lcd.fillRoundRect(140, 205, 100, 70, 12, TFT_BLUE);
  lcd.fillCircle(305, 240, 35, TFT_YELLOW);
  lcd.fillTriangle(360, 275, 410, 205, 460, 275, TFT_MAGENTA);
  for (int x = 0; x < lcd.width(); x++) {          // grey gradient
    uint8_t v = x * 255 / lcd.width();
    lcd.drawFastVLine(x, 295, 25, lcd.color565(v, v, v));
  }
  lcd.endWrite();
  delay(2500);
}

bool loadCalibration() {
  prefs.begin("tft", true);
  bool ok = prefs.getBytesLength("cal") == sizeof(touchCal) &&
            prefs.getBytes("cal", touchCal, sizeof(touchCal)) == sizeof(touchCal);
  prefs.end();
  return ok;
}

void saveCalibration() {
  prefs.begin("tft", false);
  prefs.putBytes("cal", touchCal, sizeof(touchCal));
  prefs.end();
}

void runCalibration() {
  lcd.fillScreen(TFT_BLACK);
  lcd.setFont(&fonts::FreeSansBold12pt7b);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(TFT_WHITE);
  lcd.drawString("Tap the tip of each arrow", lcd.width() / 2, lcd.height() / 2);
  lcd.calibrateTouch(touchCal, TFT_MAGENTA, TFT_BLACK, 20);
  saveCalibration();
  Serial.print("Calibration saved: {");
  for (int i = 0; i < 8; i++) Serial.printf("%u%s", touchCal[i], i < 7 ? ", " : "}\n");
}

void drawCoords(int32_t x, int32_t y) {
  char buf[24];
  snprintf(buf, sizeof(buf), "X:%3ld  Y:%3ld", (long)x, (long)y);
  lcd.setFont(&fonts::Font2);                      // fast bitmap font
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(TFT_YELLOW, TFT_DARKGREY);      // background colour = no flicker
  lcd.setTextPadding(110);
  lcd.drawString(buf, 220, BAR_H / 2);
  lcd.setTextPadding(0);
}

void drawPaintUI() {
  int w = lcd.width();
  lcd.startWrite();
  lcd.fillScreen(TFT_BLACK);
  lcd.fillRect(0, 0, w, BAR_H, TFT_DARKGREY);
  lcd.fillRect(w - 2 * BTN_W - 4, 0, BTN_W, BAR_H, TFT_BLUE);
  lcd.fillRect(w - BTN_W, 0, BTN_W, BAR_H, TFT_RED);
  lcd.setFont(&fonts::FreeSansBold9pt7b);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(TFT_WHITE);
  lcd.drawString("CAL", w - BTN_W * 3 / 2 - 4, BAR_H / 2);
  lcd.drawString("CLEAR", w - BTN_W / 2, BAR_H / 2);
  lcd.setTextDatum(middle_left);
  lcd.drawString("Draw here", 8, BAR_H / 2);
  lcd.endWrite();
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32 3.5\" ILI9488 TFT test ===");

  lcd.init();
  lcd.setRotation(1);           // landscape 480x320 (use 3 to flip 180)
  Serial.printf("Display init done: %d x %d\n", lcd.width(), lcd.height());

  bool saved = loadCalibration();
  lcd.setTouchCalibrate(touchCal);
  Serial.printf("Touch calibration (%s): {", saved ? "saved in flash" : "built-in defaults");
  for (int i = 0; i < 8; i++) Serial.printf("%u%s", touchCal[i], i < 7 ? ", " : "}\n");

  Serial.println("Test 1: colour fills");
  showFill(TFT_RED,   "RED",   TFT_WHITE);
  showFill(TFT_GREEN, "GREEN", TFT_BLACK);
  showFill(TFT_BLUE,  "BLUE",  TFT_WHITE);
  showFill(TFT_WHITE, "WHITE", TFT_BLACK);
  showFill(TFT_BLACK, "BLACK", TFT_WHITE);

  Serial.println("Test 2: text, shapes, speed");
  graphicsTest();

  drawPaintUI();
  Serial.println("Paint mode running (press CAL on screen or send 'c' to recalibrate)");
}

void loop() {
  static bool    wasTouched = false;
  static int32_t lastX = 0, lastY = 0;
  static uint32_t lastUi = 0, lastPrint = 0;

  if (Serial.available() && Serial.read() == 'c') {
    runCalibration();
    drawPaintUI();
    wasTouched = false;
    return;
  }

  int32_t x, y;
  if (!lcd.getTouch(&x, &y)) {
    wasTouched = false;
    return;
  }

  int w = lcd.width();
  if (y < BAR_H) {                                  // buttons
    if (!wasTouched && x > w - BTN_W) {
      drawPaintUI();
    } else if (!wasTouched && x > w - 2 * BTN_W - 4 && x < w - BTN_W - 4) {
      while (lcd.getTouch(&x, &y)) delay(10);        // wait for release
      runCalibration();
      drawPaintUI();
    }
    wasTouched = true;
    lastX = x; lastY = y;
    return;
  }

  if (y > BAR_H + 4) {
    lcd.startWrite();
    if (wasTouched && lastY > BAR_H + 4)
      lcd.drawWideLine(lastX, lastY, x, y, 3, paintColor);   // continuous stroke
    else
      lcd.fillCircle(x, y, 3, paintColor);
    lcd.endWrite();
    paintColor = lcd.color565((x * 255) / w, (y * 255) / lcd.height(), 200);
  }
  wasTouched = true;
  lastX = x; lastY = y;

  uint32_t now = millis();
  if (now - lastUi > 40) { drawCoords(x, y); lastUi = now; }
  if (now - lastPrint > 100) {
    Serial.printf("touch x=%ld y=%ld\n", (long)x, (long)y);
    lastPrint = now;
  }
}
