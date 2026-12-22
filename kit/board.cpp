#include "dial.h"
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include <lvgl.h>
#include <driver/spi_master.h>
#include <soc/gpio_reg.h>
#include <atomic>
#include "st77916_knob_init.h"

// ---- Pins ----
static const int LCD_CS = 14, LCD_SCK = 13, LCD_D0 = 15, LCD_D1 = 16, LCD_D2 = 17, LCD_D3 = 18;
static const int LCD_RST = 21, LCD_BL = 47;
static const int I2C_SDA = 11, I2C_SCL = 12;
static const int TP_INT = 9, TP_RST = 10;
static const int ENC_A = 8, ENC_B = 7;
static const uint8_t TOUCH_ADDR = 0x15, HAPTIC_ADDR = 0x5A;
static const uint8_t HAPTIC_CLAMP = 70;  // motor drive level (DRV2605 overdrive clamp), see hapticInit
static const int W = 360, C = 180;

// ---- Display ----
// Arduino_GFX sends the panel's start-up sequence and sets the drawing window.
// Pixels can go two ways (prefer DMA):
//   gfx  Arduino_GFX copies and sends each strip, and LVGL waits for it.
//   dma  our own SPI device streams LVGL's buffer by DMA in the background
//        while LVGL draws the next strip.
// The bus is "shared" so Arduino_GFX doesn't lock it for itself.
Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3, true);
Arduino_TFT *panel = new Arduino_ST77916(bus, LCD_RST, 0, true, W, W, 0, 0, 0, 0,
                                         st77916_knob_init_operations, sizeof(st77916_knob_init_operations));
static const int BUF_LINES = 60;

static bool hapticOk = false;
static int brightness = 80;
static std::atomic<int32_t> encDelta{0};

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static bool i2cWrite(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static int i2cRead(uint8_t addr, uint8_t reg) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(addr, (uint8_t)1) != 1) return -1;
  return Wire.read();
}

static void hapticInit() {
  if (i2cRead(HAPTIC_ADDR, 0x00) < 0) return;
  i2cWrite(HAPTIC_ADDR, 0x01, 0x00);
  int fb = i2cRead(HAPTIC_ADDR, 0x1A);
  if (fb >= 0) i2cWrite(HAPTIC_ADDR, 0x1A, (uint8_t)(fb | 0x80));  // LRA mode
  int c3 = i2cRead(HAPTIC_ADDR, 0x1D);
  if (c3 >= 0) i2cWrite(HAPTIC_ADDR, 0x1D, (uint8_t)(c3 | 0x01));  // open-loop LRA
  i2cWrite(HAPTIC_ADDR, 0x03, 6);
  // Drive the motor at about half the chip's default level (140). At full
  // strength each click pulls the supply down enough to dim the backlight
  // for a moment, which shows as a flicker.
  i2cWrite(HAPTIC_ADDR, 0x17, HAPTIC_CLAMP);
  hapticOk = true;
}

// Up to 8 sequence slots (effect ids; 0x80|n = wait n*10 ms).
static void hapticSeq(const uint8_t *seq, int n, bool skipIfBusy) {
  if (!hapticOk) return;
  if (skipIfBusy && i2cRead(HAPTIC_ADDR, 0x0C) > 0) return;
  i2cWrite(HAPTIC_ADDR, 0x0C, 0);
  for (int i = 0; i < 8; i++) i2cWrite(HAPTIC_ADDR, 0x04 + i, i < n ? seq[i] : 0);
  i2cWrite(HAPTIC_ADDR, 0x0C, 1);
}
static void hapticTap() { static const uint8_t s[] = {4}; hapticSeq(s, 1, false); }

static void touchInit() {
  pinMode(TP_INT, INPUT_PULLUP);
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, HIGH); delay(10);
  digitalWrite(TP_RST, LOW); delay(10);
  digitalWrite(TP_RST, HIGH); delay(50);
  i2cWrite(TOUCH_ADDR, 0xFE, 0x01);  // no auto-sleep
  i2cWrite(TOUCH_ADDR, 0xFA, 0x60);  // report position continuously
}

// Distinguish a bus error from finger-up. A failed read after locking must
// never turn the rest of that contact into a fresh tap on Reveal.
static int touchContacts(int &x, int &y) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(TOUCH_ADDR, (uint8_t)5) != 5) return -1;
  uint8_t n = Wire.read();
  uint8_t xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return n & 0x0F;
}

// Knob: a clockwise click pulses A low, anticlockwise pulses B low.
static void encoderTask(void *) {
  uint8_t lowA = 0, lowB = 0;
  for (;;) {
    bool a = digitalRead(ENC_A), b = digitalRead(ENC_B);
    if (!a) { if (lowA < 255) lowA++; } else { if (lowA) encDelta++; lowA = 0; }
    if (!b) { if (lowB < 255) lowB++; } else { if (lowB) encDelta--; lowB = 0; }
    vTaskDelay(1);
  }
}

static uint32_t lvTick() { return millis(); }

static bool useDma = true;
static lv_display_t *gDisp;
static spi_device_handle_t dmaDev;
static spi_transaction_ext_t dmaTrans[8];
static int dmaQueued = 0;
static const size_t DMA_CHUNK = 16384;  // the bus was set up for at most ~16 KB per transfer

// Runs when a DMA transfer finishes. The last chunk of a strip ends the write
// and tells LVGL the buffer is free again.
static void dmaDone(spi_transaction_t *t) {
  if (t->user) {
    REG_WRITE(GPIO_OUT_W1TS_REG, 1UL << LCD_CS);  // CS high
    lv_display_flush_ready(gDisp);
  }
}

static bool dmaInit() {
  spi_device_interface_config_t cfg = {};
  cfg.command_bits = 8;
  cfg.address_bits = 24;
  cfg.mode = 0;
  cfg.clock_source = SPI_CLK_SRC_DEFAULT;
  cfg.clock_speed_hz = 40000000;
  cfg.spics_io_num = -1;  // CS is driven by hand, like Arduino_GFX does
  cfg.flags = SPI_DEVICE_HALFDUPLEX;
  cfg.queue_size = 8;
  cfg.post_cb = dmaDone;
  return spi_bus_add_device(SPI2_HOST, &cfg, &dmaDev) == ESP_OK;
}

static void dmaDrain() {
  spi_transaction_t *done;
  while (dmaQueued) {
    spi_device_get_trans_result(dmaDev, &done, portMAX_DELAY);
    dmaQueued--;
  }
}

static void flushDma(const lv_area_t *a, uint8_t *px) {
  dmaDrain();  // collect the previous strip's finished transfers
  int w = lv_area_get_width(a), h = lv_area_get_height(a);
  lv_draw_sw_rgb565_swap(px, w * h);  // the panel wants big-endian pixels
  panel->startWrite();
  panel->writeAddrWindow(a->x1, a->y1, w, h);
  panel->endWrite();

  REG_WRITE(GPIO_OUT_W1TC_REG, 1UL << LCD_CS);  // CS low for the pixel stream
  size_t left = (size_t)w * h * 2;
  uint8_t *p = px;
  for (int n = 0; left; n++) {
    size_t len = left > DMA_CHUNK ? DMA_CHUNK : left;
    spi_transaction_ext_t &t = dmaTrans[n];
    memset(&t, 0, sizeof(t));
    if (n == 0) {
      t.base.flags = SPI_TRANS_MODE_QIO;
      t.base.cmd = 0x32;       // quad pixel write
      t.base.addr = 0x003C00;  // "memory write continue"
    } else {
      t.base.flags = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR |
                     SPI_TRANS_VARIABLE_DUMMY;  // plain continuation, no command
    }
    t.base.tx_buffer = p;
    t.base.length = len * 8;
    t.base.user = (void *)(uintptr_t)(len == left);  // last chunk of this strip
    spi_device_queue_trans(dmaDev, &t.base, portMAX_DELAY);
    dmaQueued++;
    p += len;
    left -= len;
  }
}


static void lvFlush(lv_display_t *disp, const lv_area_t *a, uint8_t *px) {
  if (useDma) {
    flushDma(a, px);
  } else {
    panel->draw16bitRGBBitmap(a->x1, a->y1, (uint16_t *)px, lv_area_get_width(a), lv_area_get_height(a));
    lv_display_flush_ready(disp);
  }
}

static void lvRounder(lv_event_t *e) {
  lv_area_t *a = (lv_area_t *)lv_event_get_param(e);
  a->x1 &= ~1;
  a->y1 &= ~1;
  a->x2 |= 1;
  a->y2 |= 1;
}


static bool lit = false;
void dial::dark() {
  lit = false;
  ledcWrite(LCD_BL, 0);
}

void dial::setBrightness(int percent) {
  brightness = clampi(percent, 5, 100);
  if (lit) ledcWrite(LCD_BL, brightness * 255 / 100);
}

void dial::showFrame() {
  lv_refr_now(gDisp);
  dmaDrain();
  delay(20);
  lit = true;
  setBrightness(brightness);
}

void dial::buzz() {
  if (!hapticOk) hapticInit();
  hapticTap();
}

void setup() {
  Serial.begin(115200);
  ledcAttach(LCD_BL, 5000, 8);
  ledcWrite(LCD_BL, 0);
  if (!panel->begin(40000000)) Serial.println("# error: display init failed");
  panel->fillScreen(0x0000);

  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  touchInit();
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  xTaskCreatePinnedToCore(encoderTask, "enc", 2048, nullptr, 5, nullptr, 0);

  lv_init();
  lv_tick_set_cb(lvTick);
  lv_display_t *disp = lv_display_create(W, W);
  gDisp = disp;
  if (!dmaInit()) {
    useDma = false;
    Serial.println("# error: DMA device not added, using Arduino_GFX path");
  }
  size_t bufBytes = W * BUF_LINES * 2;
  void *buf1 = heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  void *buf2 = heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  lv_display_set_buffers(disp, buf1, buf2, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, lvFlush);
  lv_display_add_event_cb(disp, lvRounder, LV_EVENT_INVALIDATE_AREA, nullptr);
  app::begin();
  dial::showFrame();
  Serial.printf("HELLO %s\n", app::name());
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 5) {
    last = millis();
    int x = 0, y = 0;
    const int contacts = touchContacts(x, y);
    if (contacts >= 0) app::step({millis(), x, y, contacts > 0, encDelta.exchange(0)});
  }
  lv_timer_handler();
  delay(1);
}
