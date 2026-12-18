#include <Arduino.h>
#include <lvgl.h>
#include "config.h"
#include "settings.h"
#include "engine_data.h"
#include "display.h"
#include "button.h"
#include "alerts.h"
#include "wifi_portal.h"
#include "ui.h"
#if DATA_SOURCE_SIM
#include "sim.h"
#endif

static EngineData data;
static AlertState alert;
static Screen     screen = Screen::Rpm, userScreen = Screen::Rpm;
static InfoItem   item = InfoItem::Lambda;      // item escolhido pelo usuário / rotação
static bool       itemLocked = false;
static uint8_t    brightIdx = 0;
static uint32_t   tRotate = 0;

static void next_item() { item = InfoItem(((int)item + 1) % (int)InfoItem::Count); }

// Toque curto: RPM → Info → (Wi-Fi, se ligado) → RPM
static Screen next_screen(Screen s) {
  switch (s) {
    case Screen::Rpm:  return Screen::Info;
    case Screen::Info: return wifi_active() ? Screen::Wifi : Screen::Rpm;
    default:           return Screen::Rpm;
  }
}

void setup() {
  // CTX do SN65HVD230 em recessivo (alto) desde o boot: TX baixo prenderia a rede CAN da FT470
  pinMode(PIN_CAN_TX, OUTPUT);
  digitalWrite(PIN_CAN_TX, HIGH);

  Serial.begin(115200);
  settings_load();                 // antes da UI: escala e corte vêm dos ajustes
  button_init();
  display_init();
  ui_init();
  ui_show(screen);
}

void loop() {
  const uint32_t now = millis();

#if DATA_SOURCE_SIM
  sim_update(data, now);
#else
  // can_poll(data);   // etapa 2: FTCAN 2.0
#endif

  wifi_poll(data, now);
  if (userScreen == Screen::Wifi && !wifi_active()) userScreen = Screen::Rpm;   // desligou por tempo

  alerts_update(data, now, alert);
  const bool alerting = alert.id != AlertId::None && alert.id != AlertId::NoData && !alert.snoozed;

  // ---- botão ----
  switch (button_poll()) {
    case BtnEvent::Short:
      if (alerting) { alerts_snooze(now); break; }          // reconhece o alerta
      userScreen = next_screen(userScreen);
      break;
    case BtnEvent::Long:
      if (userScreen == Screen::Info) itemLocked = !itemLocked;   // trava o item da tela 2
      else if (userScreen == Screen::Rpm) {
        brightIdx = (brightIdx + 1) % sizeof(BRIGHTNESS_LEVELS);
        display_set_brightness(BRIGHTNESS_LEVELS[brightIdx]);
      }
      break;
    case BtnEvent::VeryLong:                                  // 3 s: liga/desliga o Wi-Fi
      if (wifi_active()) { wifi_stop(); if (userScreen == Screen::Wifi) userScreen = Screen::Rpm; }
      else               { wifi_start(); userScreen = Screen::Wifi; }
      break;
    default: break;
  }

  // ---- qual tela mostrar ----
  Screen   want  = userScreen;
  InfoItem shown = item;                                     // alerta não sobrescreve a escolha do usuário
  if (alerting) { want = Screen::Info; shown = alert_item(alert.id); tRotate = now; }
  else if (want == Screen::Info && !itemLocked &&
           (int32_t)(now - tRotate) >= (int32_t)(g_set.infoRotateS * 1000UL)) {
    next_item(); shown = item; tRotate = now;
  }

  if (want != screen) { screen = want; ui_show(screen); }
  if (screen == Screen::Wifi) {
    WifiInfo w; wifi_info(w, now);
    ui_update_wifi(w, now);
  } else {
    ui_update(screen, shown, itemLocked && !alerting, data, alert, now);
  }

  lv_timer_handler();
  delay(2);
}
