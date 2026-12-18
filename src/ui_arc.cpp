// Layout A — arco de 270°
// Tela 1: rotação grande + arco com cor perto do corte + faixa vermelha + rodapé λ/temp/óleo
// Tela 2: lambda / temperatura / pressão de óleo alternando, com alerta
#include "ui.h"
#include "config.h"
#include "settings.h"
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// fontes geradas em C (src/fonts) — precisam de linkagem C
extern "C" {
LV_FONT_DECLARE(font_big_80);
LV_FONT_DECLARE(font_big_64);
LV_FONT_DECLARE(font_lbl_20);
LV_FONT_DECLARE(font_lbl_16);
extern const lv_img_dsc_t icon_temp, icon_oil, icon_fuel;   // src/icons.c
}

// ---------- cores ----------
#define C_BG     lv_color_hex(0x000000)
#define C_TRACK  lv_color_hex(0x1C1C1C)
#define C_TXT    lv_color_hex(0xEDEDED)
#define C_DIM    lv_color_hex(0x7C7C7C)
#define C_OK     lv_color_hex(0x2EC27E)
#define C_WARN   lv_color_hex(0xF5A524)
#define C_CRIT   lv_color_hex(0xE5484D)
#define C_COLD   lv_color_hex(0x3B9EFF)
#define C_FLASH  lv_color_hex(0x3A0606)

static constexpr int ARC_ROT = 135, ARC_SWEEP = 270, ARC_RES = 1000;

// ---------- configuração dos itens da tela 2 ----------
struct ItemCfg { const char* title; const char* alertTitle; const char* unit; float lo, hi; const char* fmt; const char* fmtLo; const char* fmtHi; };
static const ItemCfg ITEMS[] = {
  {"LAMBDA",       "MISTURA POBRE",    "\xCE\xBB", 0.65f, 1.35f, "%.2f", "0.65", "1.35"},
  {"TEMPERATURA",  "SUPERAQUECIMENTO", "\xC2\xB0""C", 40.f, 120.f, "%.0f", "40", "120"},
  {"PRESS\xC3\x83O \xC3\x93LEO", "\xC3\x93LEO BAIXO", "bar", 0.f, 7.f, "%.1f", "0", "7"},
  {"PRESS\xC3\x83O COMB.", "COMBUST\xC3\x8DVEL BAIXO", "bar", 0.f, 6.f, "%.1f", "0", "6"},
};

// ---------- objetos ----------
static lv_obj_t *scrRpm, *arcRpm, *lblRpm, *lblFootVal[FOOTER_ITEMS], *lblGear;
static lv_obj_t *scrWifi, *arcWifi, *lblWTitle, *lblWSsid, *lblWPass, *lblWIp, *lblWFoot;
static lv_obj_t *scrInfo, *arcInfo, *lblTitle, *lblVal, *lblUnit, *lblLo, *lblHi, *dots[(int)InfoItem::Count];

// ---------- helpers ----------
static lv_obj_t* label(lv_obj_t* parent, const lv_font_t* f, lv_color_t c, lv_coord_t x, lv_coord_t y, const char* txt = "") {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, c, 0);
  lv_label_set_text(l, txt);
  lv_obj_align(l, LV_ALIGN_CENTER, x, y);
  return l;
}

static lv_obj_t* arc(lv_obj_t* parent, lv_coord_t size, lv_coord_t width, uint16_t a0, uint16_t a1, lv_color_t track) {
  lv_obj_t* a = lv_arc_create(parent);
  lv_obj_remove_style_all(a);                      // sem tema: só o que definimos aqui
  lv_obj_set_size(a, size, size);
  lv_obj_center(a);
  lv_arc_set_rotation(a, ARC_ROT);
  lv_arc_set_bg_angles(a, a0, a1);
  lv_arc_set_range(a, 0, ARC_RES);
  lv_arc_set_value(a, 0);
  lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
  lv_obj_set_style_arc_color(a, track, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(a, false, LV_PART_MAIN);
  lv_obj_set_style_arc_width(a, width, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(a, false, LV_PART_INDICATOR);
  return a;
}

static lv_obj_t* screen() {
  lv_obj_t* s = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(s, C_BG, 0);
  lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
  lv_obj_clear_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  return s;
}

static int frac(float v, float lo, float hi) {
  float f = (v - lo) / (hi - lo);
  if (f < 0) f = 0;
  if (f > 1) f = 1;
  return (int)(f * ARC_RES);
}

// Só mexe no LVGL quando muda (evita redesenho desnecessário no C3)
static void set_text(lv_obj_t* l, const char* t) { if (strcmp(lv_label_get_text(l), t)) lv_label_set_text(l, t); }
static void set_color(lv_obj_t* o, lv_color_t c, lv_part_t part, bool isArc) {
  lv_color_t cur = isArc ? lv_obj_get_style_arc_color(o, part) : lv_obj_get_style_text_color(o, part);
  if (cur.full == c.full) return;
  if (isArc) lv_obj_set_style_arc_color(o, c, part); else lv_obj_set_style_text_color(o, c, part);
}
static void set_arc(lv_obj_t* a, int v) { if (abs(lv_arc_get_value(a) - v) >= 2 || v == 0 || v == ARC_RES) lv_arc_set_value(a, v); }
static void set_bg(lv_obj_t* s, lv_color_t c) { if (lv_obj_get_style_bg_color(s, 0).full != c.full) lv_obj_set_style_bg_color(s, c, 0); }

// ---------- montagem ----------
static void build_rpm() {
  scrRpm = screen();
  arc(scrRpm, 240, 4, ARC_SWEEP * g_set.rpmCut / g_set.rpmMax, ARC_SWEEP, C_CRIT);   // faixa do corte (anel externo)
  arcRpm = arc(scrRpm, 228, 16, 0, ARC_SWEEP, C_TRACK);
  lv_obj_set_style_arc_opa(lv_obj_get_child(scrRpm, 0), LV_OPA_TRANSP, LV_PART_INDICATOR);

  // números 1..7 (x1000) por dentro do arco
  for (int k = 1; k * 1000 <= g_set.rpmMax; k++) {
    float a = (ARC_ROT + ARC_SWEEP * (k * 1000.0f) / g_set.rpmMax) * (float)M_PI / 180.0f;
    char t[3]; snprintf(t, sizeof t, "%d", k);
    label(scrRpm, &font_lbl_16, k * 1000 >= g_set.rpmCut ? C_CRIT : C_DIM, (lv_coord_t)(88 * cosf(a)), (lv_coord_t)(88 * sinf(a)), t);
  }

  // marcha (acima do RPM)
#if GEAR_STYLE == 1
  lblGear = label(scrRpm, &font_lbl_20, C_DIM, 0, -60, "N");
#else
  lv_obj_t* box = lv_obj_create(scrRpm);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, 26, 24);
  lv_obj_set_style_radius(box, 6, 0);
#if GEAR_STYLE == 2
  lv_obj_set_style_border_width(box, 1, 0);
  lv_obj_set_style_border_color(box, C_DIM, 0);
#else
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(0x2A2A2A), 0);
#endif
  lv_obj_align(box, LV_ALIGN_CENTER, 0, -60);
  lblGear = label(box, &font_lbl_20, C_TXT, 0, 0, "N");
#endif

  lblRpm = label(scrRpm, &font_big_80, C_TXT, 0, -10, "0");
  label(scrRpm, &font_lbl_16, C_DIM, 0, 34, "RPM");

  static const char* cap[] = {"\xCE\xBB", "MOTOR", "\xC3\x93LEO", "COMB."};
  const float sp = FOOTER_ITEMS == 4 ? 36 : 44;
  const lv_coord_t yv = FOOTER_ITEMS == 4 ? 60 : 64;
  for (int i = 0; i < FOOTER_ITEMS; i++) {
    const lv_coord_t x = (lv_coord_t)((i - (FOOTER_ITEMS - 1) / 2.0f) * sp);
    lblFootVal[i] = label(scrRpm, &font_lbl_20, C_TXT, x, yv, "--");
    if (i == 0 || !FOOTER_ICONS) {
      label(scrRpm, &font_lbl_16, C_DIM, x, yv + 19, cap[i]);          // λ não tem símbolo padrão
    } else {
      static const lv_img_dsc_t* ico[] = {nullptr, &icon_temp, &icon_oil, &icon_fuel};
      lv_obj_t* im = lv_img_create(scrRpm);
      lv_img_set_src(im, ico[i]);
      lv_obj_set_style_img_recolor(im, C_DIM, 0);
      lv_obj_set_style_img_recolor_opa(im, LV_OPA_COVER, 0);
      lv_obj_align(im, LV_ALIGN_CENTER, x, yv + 20);
    }
  }
}

static void build_info() {
  scrInfo  = screen();
  arcInfo  = arc(scrInfo, 228, 16, 0, ARC_SWEEP, C_TRACK);
  lblTitle = label(scrInfo, &font_lbl_20, C_DIM, 0, -52);
  lblVal   = label(scrInfo, &font_big_64, C_TXT, 0, -2, "--");
  lblUnit  = label(scrInfo, &font_lbl_20, C_DIM, 0, 40);
  lblLo    = label(scrInfo, &font_lbl_16, C_DIM, -62, 82);
  lblHi    = label(scrInfo, &font_lbl_16, C_DIM, 62, 82);
  for (int i = 0; i < (int)InfoItem::Count; i++) {
    dots[i] = lv_obj_create(scrInfo);
    lv_obj_remove_style_all(dots[i]);
    lv_obj_set_size(dots[i], 7, 7);
    lv_obj_set_style_radius(dots[i], LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dots[i], LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(dots[i], C_TRACK, 0);
    lv_obj_align(dots[i], LV_ALIGN_CENTER, (lv_coord_t)((i - ((int)InfoItem::Count - 1) / 2.0f) * 14), 74);
  }
}

static void build_wifi() {
  scrWifi   = screen();
  arcWifi   = arc(scrWifi, 228, 14, 0, ARC_SWEEP, C_TRACK);
  lv_obj_set_style_arc_color(arcWifi, C_COLD, LV_PART_INDICATOR);
  lblWTitle = label(scrWifi, &font_lbl_20, C_COLD, 0, -46, "WI-FI ATIVO");
  lblWSsid  = label(scrWifi, &font_lbl_20, C_TXT, 0, -16, WIFI_SSID);
  lblWPass  = label(scrWifi, &font_lbl_16, C_DIM, 0, 8, "");
  lblWIp    = label(scrWifi, &font_lbl_20, C_TXT, 0, 36, "");
  lblWFoot  = label(scrWifi, &font_lbl_16, C_DIM, 0, 70, "");
}

void ui_init() {
  build_rpm();
  build_info();
  build_wifi();
  lv_scr_load(scrRpm);
}

void ui_show(Screen s) { lv_scr_load(s == Screen::Rpm ? scrRpm : s == Screen::Info ? scrInfo : scrWifi); }

// ---------- cores por grandeza ----------
static lv_color_t rpm_color(int rpm) { return rpm >= g_set.rpmCut ? C_CRIT : rpm >= g_set.rpmShiftWarn ? C_WARN : C_OK; }

static lv_color_t item_color(InfoItem it, const EngineData& d, const AlertState& a) {
  if (a.id != AlertId::None && a.id != AlertId::NoData && alert_item(a.id) == it)
    return a.level == AlertLevel::Crit ? C_CRIT : C_WARN;
  switch (it) {
    case InfoItem::Lambda: return C_OK;            // lambda: só leitura, sem alerta
    case InfoItem::Temp:   return d.engineTemp < 60 ? C_COLD : C_OK;
    default:               return C_OK;
  }
}

// Valor mostrado arredondado PARA BAIXO na precisão da tela (temperatura, óleo, combustível),
// para não contradizer o alerta (ex.: 2,46 bar aparecer "2.5" junto de "BAIXO").
static float shown_value(InfoItem it, float v) {
  switch (it) {
    case InfoItem::Temp: return floorf(v);
    case InfoItem::Oil:
    case InfoItem::Fuel: return floorf(v * 10.0f + 1e-4f) / 10.0f;
    default:             return v;
  }
}

static float item_value(InfoItem it, const EngineData& d) {
  switch (it) {
    case InfoItem::Lambda: return d.lambda;
    case InfoItem::Temp:   return d.engineTemp;
    case InfoItem::Fuel:   return d.fuelPressure;
    default:               return d.oilPressure;
  }
}

// ---------- atualização ----------
void ui_update(Screen s, InfoItem item, bool locked, const EngineData& d, const AlertState& a, uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 33) return;                       // ~30 Hz
  last = now;

  const bool stale   = a.id == AlertId::NoData;
  const bool blinkFast = (now / 100) % 2;           // 5 Hz (corte)
  const bool blinkSlow = (now / 250) % 2;           // 2 Hz (alerta)
  char buf[16];

  if (s == Screen::Rpm) {
    const lv_color_t c = rpm_color(d.rpm);
    set_arc(arcRpm, stale ? 0 : frac(d.rpm, 0, g_set.rpmMax));
    set_color(arcRpm, c, LV_PART_INDICATOR, true);

    if (stale) strcpy(buf, "----");
    else snprintf(buf, sizeof buf, "%d", d.rpm / g_set.rpmStep * g_set.rpmStep);   // arredonda p/ baixo
    set_text(lblRpm, buf);
    set_color(lblRpm, d.rpm >= g_set.rpmCut && blinkFast ? C_CRIT : C_TXT, LV_PART_MAIN, false);

    if (stale) strcpy(buf, "-");
    else if (d.gear == 0) strcpy(buf, "N");
    else if (d.gear < 0) strcpy(buf, "R");
    else snprintf(buf, sizeof buf, "%d", d.gear);
    set_text(lblGear, buf);

    for (int i = 0; i < FOOTER_ITEMS; i++) {
      InfoItem it = (InfoItem)i;
      if (stale) strcpy(buf, "--");
      else if (it == InfoItem::Temp) snprintf(buf, sizeof buf, "%.0f\xC2\xB0", shown_value(it, d.engineTemp));
      else snprintf(buf, sizeof buf, ITEMS[i].fmt, shown_value(it, item_value(it, d)));
      set_text(lblFootVal[i], buf);
      lv_color_t ic = stale ? C_TXT : item_color(it, d, a);       // sem dados: cor neutra
      set_color(lblFootVal[i], (ic.full == C_OK.full) ? C_TXT : ic, LV_PART_MAIN, false);
    }
    return;
  }

  // ---- tela 2 ----
  const ItemCfg& cfg = ITEMS[(int)item];
  const bool alerting = a.id != AlertId::None && a.id != AlertId::NoData && alert_item(a.id) == item;
  const float v = item_value(item, d);
  const lv_color_t c = stale ? C_DIM : item_color(item, d, a);

  set_text(lblTitle, stale ? "SEM DADOS" : alerting ? cfg.alertTitle : cfg.title);
  set_color(lblTitle, stale ? C_WARN : alerting ? c : C_DIM, LV_PART_MAIN, false);

  if (stale) strcpy(buf, "--"); else snprintf(buf, sizeof buf, cfg.fmt, shown_value(item, v));
  set_text(lblVal, buf);
  set_color(lblVal, alerting ? c : C_TXT, LV_PART_MAIN, false);
  set_text(lblUnit, cfg.unit);
  set_text(lblLo, cfg.fmtLo);
  set_text(lblHi, cfg.fmtHi);

  set_arc(arcInfo, stale ? 0 : frac(v, cfg.lo, cfg.hi));
  set_color(arcInfo, c, LV_PART_INDICATOR, true);

  // fundo pisca em alerta crítico não reconhecido
  set_bg(scrInfo, alerting && a.level == AlertLevel::Crit && !a.snoozed && blinkSlow ? C_FLASH : C_BG);

  for (int i = 0; i < (int)InfoItem::Count; i++) {
    lv_color_t dc = i == (int)item ? (locked ? C_WARN : C_TXT) : C_TRACK;
    if (lv_obj_get_style_bg_color(dots[i], 0).full != dc.full) lv_obj_set_style_bg_color(dots[i], dc, 0);
  }
}

void ui_update_wifi(const WifiInfo& w, uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 200) return;
  last = now;
  char buf[40];
  snprintf(buf, sizeof buf, "senha %s", w.pass);
  set_text(lblWPass, buf);
  set_text(lblWIp, w.ip);
  if (w.clients > 0) {
    snprintf(buf, sizeof buf, w.clients == 1 ? "1 conectado" : "%u conectados", (unsigned)w.clients);
    set_arc(arcWifi, ARC_RES);
  } else {
    const uint32_t s = (w.msLeft + 999) / 1000;
    snprintf(buf, sizeof buf, "desliga em %u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
    set_arc(arcWifi, (int)((uint64_t)w.msLeft * ARC_RES / WIFI_IDLE_MS));
  }
  set_text(lblWFoot, buf);
}
