// Wi-Fi em modo ponto de acesso + página de ajustes (porta 80).
// Liga só quando pedido (botão 3 s) e desliga sozinho após WIFI_IDLE_MS sem aparelho conectado.
#include "wifi_portal.h"
#include "config.h"
#include "settings.h"
#include "web_page.h"
#include "ota.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);
static bool active = false, routesSet = false;
static uint32_t tLastSeen = 0, tRestart = 0;
static bool restartPending = false, otaPending = false;
static uint32_t tOta = 0;
static char uploadErr[96] = "";
static const EngineData* live = nullptr;

static void schedule_restart() { restartPending = true; tRestart = millis() + 800; }

static void send_json(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

static void h_root() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
}

static void h_get_settings() {
  const Settings& s = g_set;
  char b[400];
  snprintf(b, sizeof b,
    "{\"ver\":\"%s\",\"rpmMax\":%u,\"rpmCut\":%u,\"rpmShiftWarn\":%u,\"rpmStep\":%u,\"infoRotateS\":%u,"
    "\"tempWarn\":%.0f,\"tempCrit\":%.0f,\"oilMinIdle\":%.1f,\"oilMinHigh\":%.1f,"
    "\"oilRpmLow\":%u,\"oilRpmHigh\":%u,\"fuelMin\":%.1f,\"fuelVacuumRef\":%d}",
    FW_VERSION, s.rpmMax, s.rpmCut, s.rpmShiftWarn, s.rpmStep, s.infoRotateS,
    s.tempWarn, s.tempCrit, s.oilMinIdle, s.oilMinHigh, s.oilRpmLow, s.oilRpmHigh, s.fuelMin, s.fuelVacuumRef ? 1 : 0);
  send_json(200, b);
}

static uint16_t argU(const char* k, uint16_t def) { return server.hasArg(k) ? (uint16_t)constrain(server.arg(k).toInt(), 0, 65535) : def; }
static float    argF(const char* k, float def)    { return server.hasArg(k) ? server.arg(k).toFloat() : def; }

static void h_post_settings() {
  Settings s = g_set;
  s.rpmMax = argU("rpmMax", s.rpmMax);         s.rpmCut = argU("rpmCut", s.rpmCut);
  s.rpmShiftWarn = argU("rpmShiftWarn", s.rpmShiftWarn);  s.rpmStep = argU("rpmStep", s.rpmStep);
  s.infoRotateS = argU("infoRotateS", s.infoRotateS);
  s.tempWarn = argF("tempWarn", s.tempWarn);   s.tempCrit = argF("tempCrit", s.tempCrit);
  s.oilMinIdle = argF("oilMinIdle", s.oilMinIdle);  s.oilMinHigh = argF("oilMinHigh", s.oilMinHigh);
  s.oilRpmLow = argU("oilRpmLow", s.oilRpmLow);     s.oilRpmHigh = argU("oilRpmHigh", s.oilRpmHigh);
  s.fuelMin = argF("fuelMin", s.fuelMin);
  if (server.hasArg("fuelVacuumRef")) s.fuelVacuumRef = server.arg("fuelVacuumRef") == "1";
  if (server.hasArg("wifiPass") && server.arg("wifiPass").length() > 0) {
    const String p = server.arg("wifiPass");
    if (p.length() >= sizeof s.wifiPass) { send_json(400, "{\"ok\":false,\"err\":\"Senha do Wi-Fi: de 8 a 32 caracteres.\"}"); return; }
    strncpy(s.wifiPass, p.c_str(), sizeof s.wifiPass - 1);
    s.wifiPass[sizeof s.wifiPass - 1] = 0;
  }

  char err[96];
  if (!settings_validate(s, err, sizeof err)) {
    String body = "{\"ok\":false,\"err\":\""; body += err; body += "\"}";
    send_json(400, body);
    return;
  }
  if (!settings_save(s)) { send_json(500, "{\"ok\":false,\"err\":\"Falha ao gravar na memória do painel.\"}"); return; }
  send_json(200, "{\"ok\":true}");
  schedule_restart();                           // escala e corte são montados no boot
}

static void h_defaults() {
  settings_reset();
  ota_forget_sta();
  send_json(200, "{\"ok\":true}");
  schedule_restart();
}

static void h_info() {
  char b[260];
  const EngineData d = live ? *live : EngineData{};
  snprintf(b, sizeof b,
    "{\"ver\":\"%s\",\"sim\":%d,\"uptime\":%lu,\"heap\":%lu,\"clients\":%u,"
    "\"rpm\":%d,\"lambda\":%.2f,\"temp\":%.1f,\"oil\":%.2f,\"fuel\":%.2f,\"gear\":%d}",
    FW_VERSION, DATA_SOURCE_SIM, (unsigned long)(millis() / 1000), (unsigned long)ESP.getFreeHeap(),
    (unsigned)WiFi.softAPgetStationNum(), d.rpm, d.lambda, d.engineTemp, d.oilPressure, d.fuelPressure, d.gear);
  send_json(200, b);
}

// ---------- atualização ----------
static void json_esc(String& out, const char* s) {
  for (; *s; s++) { if (*s == '"' || *s == '\\') out += '\\'; if ((uint8_t)*s >= 0x20) out += *s; }
}

static void h_get_ota() {
  String b = "{\"ver\":\"" FW_VERSION "\",\"repo\":\"" OTA_REPO_NAME "\",\"ssid\":\"";
  json_esc(b, ota_sta_ssid());
  b += "\",\"hasPass\":"; b += ota_sta_has_pass() ? "1" : "0";
  b += ",\"stopped\":"; b += ota_engine_stopped() ? "1" : "0";
  b += "}";
  send_json(200, b);
}

static void h_post_sta() {
  const String ssid = server.arg("ssid"), pass = server.arg("pass");
  if (ssid.length() < 1 || ssid.length() > 32) { send_json(400, "{\"ok\":false,\"err\":\"Nome da rede: de 1 a 32 caracteres.\"}"); return; }
  if (pass.length() > 0 && (pass.length() < 8 || pass.length() > 63)) { send_json(400, "{\"ok\":false,\"err\":\"Senha do roteador: de 8 a 63 caracteres.\"}"); return; }
  if (!ota_save_sta(ssid.c_str(), pass.length() ? pass.c_str() : nullptr)) { send_json(500, "{\"ok\":false,\"err\":\"Falha ao gravar na memória do painel.\"}"); return; }
  send_json(200, "{\"ok\":true}");
}

static void h_ota_start() {
  if (!ota_sta_ssid()[0])     { send_json(400, "{\"ok\":false,\"err\":\"Salve primeiro o nome e a senha do roteador do celular.\"}"); return; }
  if (!ota_engine_stopped())  { send_json(400, "{\"ok\":false,\"err\":\"Desligue o motor antes de atualizar.\"}"); return; }
  send_json(200, "{\"ok\":true}");
  otaPending = true; tOta = millis() + 700;       // dá tempo da resposta chegar antes de desligar a rede
}

static void h_upload_chunk() {
  HTTPUpload& up = server.upload();
  switch (up.status) {
    case UPLOAD_FILE_START:
      uploadErr[0] = 0;
      Serial.printf("[ota] recebendo %s\n", up.filename.c_str());
      ota_upload_begin(uploadErr, sizeof uploadErr);
      break;
    case UPLOAD_FILE_WRITE:
      if (!uploadErr[0] && !ota_upload_write(up.buf, up.currentSize)) snprintf(uploadErr, sizeof uploadErr, "Erro ao gravar o arquivo.");
      break;
    case UPLOAD_FILE_END:
      if (!uploadErr[0]) ota_upload_end(true, uploadErr, sizeof uploadErr);
      else ota_upload_end(false, uploadErr + strlen(uploadErr), 0);
      break;
    case UPLOAD_FILE_ABORTED:
      ota_upload_end(false, uploadErr, sizeof uploadErr);
      break;
  }
}

static void h_upload_done() {
  if (uploadErr[0]) { String b = "{\"ok\":false,\"err\":\""; json_esc(b, uploadErr); b += "\"}"; send_json(400, b); }
  else send_json(200, "{\"ok\":true}");
}

void wifi_start() {
  if (active) return;
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_TX_POWER);                       // antes de subir a rede...
  const bool ok = WiFi.softAP(WIFI_SSID, g_set.wifiPass, WIFI_CHANNEL, 0, 4);
  WiFi.setTxPower(WIFI_TX_POWER);                       // ...e depois (alguns cores reaplicam o padrão)
  Serial.printf("[wifi] softAP %s ssid=%s canal=%d ip=%s tx=%d\n", ok ? "OK" : "FALHOU", WIFI_SSID,
                WIFI_CHANNEL, WiFi.softAPIP().toString().c_str(), (int)WiFi.getTxPower());
  if (!ok) { WiFi.mode(WIFI_OFF); return; }
  if (!routesSet) {
    server.on("/", HTTP_GET, h_root);
    server.on("/api/settings", HTTP_GET, h_get_settings);
    server.on("/api/settings", HTTP_POST, h_post_settings);
    server.on("/api/defaults", HTTP_POST, h_defaults);
    server.on("/api/info", HTTP_GET, h_info);
    server.on("/api/ota", HTTP_GET, h_get_ota);
    server.on("/api/ota/sta", HTTP_POST, h_post_sta);
    server.on("/api/ota/start", HTTP_POST, h_ota_start);
    server.on("/api/ota/upload", HTTP_POST, h_upload_done, h_upload_chunk);
    server.onNotFound([] { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
    routesSet = true;
  }
  server.begin();
  active = true;
  tLastSeen = millis();
}

void wifi_stop() {
  if (!active) return;
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  active = false;
}

bool wifi_active() { return active; }

void wifi_poll(const EngineData& d, uint32_t now) {
  live = &d;
  if (!active) return;
  server.handleClient();
  if (WiFi.softAPgetStationNum() > 0) tLastSeen = now;
  if (restartPending && (int32_t)(now - tRestart) >= 0) ESP.restart();
  if (otaPending && (int32_t)(now - tOta) >= 0) { otaPending = false; ota_start_router(now); return; }
  if (ota_busy()) tLastSeen = now;                // não desliga no meio de um envio
  if ((int32_t)(now - tLastSeen) >= (int32_t)WIFI_IDLE_MS) wifi_stop();
}

void wifi_info(WifiInfo& w, uint32_t now) {
  w.active  = active;
  w.ssid    = WIFI_SSID;
  w.pass    = g_set.wifiPass;
  w.clients = active ? WiFi.softAPgetStationNum() : 0;
  const int32_t left = (int32_t)WIFI_IDLE_MS - (int32_t)(now - tLastSeen);
  w.msLeft  = left > 0 ? (uint32_t)left : 0;
  if (active) strncpy(w.ip, WiFi.softAPIP().toString().c_str(), sizeof w.ip - 1);
  else        strcpy(w.ip, "-");
  w.ip[sizeof w.ip - 1] = 0;
}
