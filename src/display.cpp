#include "display.h"
#include "config.h"
#include <LovyanGFX.hpp>
#include <lvgl.h>

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 _panel;
  lgfx::Bus_SPI      _bus;
  lgfx::Light_PWM    _light;
 public:
  LGFX() {
    auto b = _bus.config();
    b.spi_host    = SPI2_HOST;
    b.spi_mode    = 0;
    b.freq_write  = 40000000;     // testar 80 MHz depois
    b.spi_3wire   = false;
    b.use_lock    = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_TFT_SCK;
    b.pin_mosi = PIN_TFT_MOSI;
    b.pin_miso = -1;
    b.pin_dc   = PIN_TFT_DC;
    _bus.config(b);
    _panel.setBus(&_bus);

    auto p = _panel.config();
    p.pin_cs   = PIN_TFT_CS;
    p.pin_rst  = PIN_TFT_RST;
    p.pin_busy = -1;
    p.panel_width  = 240;
    p.panel_height = 240;
    p.invert    = true;           // GC9A01 normalmente precisa de inversão
    p.rgb_order = false;          // se vermelho e azul vierem trocados, mude para true
    p.readable  = false;
    _panel.config(p);

    if (PIN_TFT_BL >= 0) {
      auto l = _light.config();
      l.pin_bl      = PIN_TFT_BL;
      l.invert      = false;
      l.freq        = 20000;
      l.pwm_channel = 0;
      _light.config(l);
      _panel.setLight(&_light);
    }

    setPanel(&_panel);
  }
};

static LGFX tft;
static constexpr int BUF_LINES = 40;
static lv_color_t buf1[240 * BUF_LINES];
static lv_color_t buf2[240 * BUF_LINES];

static void flush_cb(lv_disp_drv_t* drv, const lv_area_t* a, lv_color_t* px) {
  const uint32_t w = a->x2 - a->x1 + 1;
  const uint32_t h = a->y2 - a->y1 + 1;
  tft.startWrite();
  tft.setAddrWindow(a->x1, a->y1, w, h);
  tft.writePixels((lgfx::rgb565_t*)&px->full, w * h);
  tft.endWrite();
  lv_disp_flush_ready(drv);
}

void display_init() {
  tft.init();
  tft.setRotation(0);             // 0..3 conforme montagem no painel
  tft.fillScreen(TFT_BLACK);
  tft.setBrightness(BRIGHTNESS_LEVELS[0]);

  lv_init();
  static lv_disp_draw_buf_t db;
  lv_disp_draw_buf_init(&db, buf1, buf2, 240 * BUF_LINES);
  static lv_disp_drv_t drv;
  lv_disp_drv_init(&drv);
  drv.hor_res  = 240;
  drv.ver_res  = 240;
  drv.flush_cb = flush_cb;
  drv.draw_buf = &db;
  lv_disp_drv_register(&drv);
}

void display_set_brightness(uint8_t level) { tft.setBrightness(level); }
