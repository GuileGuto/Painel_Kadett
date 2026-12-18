// Atualização de firmware — ver ota.h
#include "ota.h"
#include "config.h"
#include "wifi_portal.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <Preferences.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static char staSsid[33] = "", staPass[65] = "";

static OtaState st = OtaState::Idle;
static uint32_t tState = 0, tLastData = 0;
static uint8_t  pct = 0;
static char     newVer[16] = "", errMsg[40] = "", md5[33] = "";
static int32_t  binSize = 0, written = 0;
static int      curRpm = 0;
static bool     curStale = true;

static WiFiClientSecure tls;
static HTTPClient       http;
static WiFiClient*      stream = nullptr;

// ---------- rede do celular ----------
void ota_load_sta() {
  Preferences p;
  if (!p.begin("ota", true)) return;
  p.getString("ssid", staSsid, sizeof staSsid);
  p.getString("pass", staPass, sizeof staPass);
  p.end();
}

bool ota_save_sta(const char* ssid, const char* pass) {
  Preferences p;
  if (!p.begin("ota", false)) return false;
  bool ok = p.putString("ssid", ssid) == strlen(ssid);
  if (pass) ok = ok && p.putString("pass", pass) == strlen(pass);
  p.end();
  if (ok) {
    strncpy(staSsid, ssid, sizeof staSsid - 1); staSsid[sizeof staSsid - 1] = 0;
    if (pass) { strncpy(staPass, pass, sizeof staPass - 1); staPass[sizeof staPass - 1] = 0; }
  }
  return ok;
}

const char* ota_sta_ssid()     { return staSsid; }
bool        ota_sta_has_pass() { return staPass[0] != 0; }

void ota_forget_sta() {
  Preferences p;
  if (p.begin("ota", false)) { p.clear(); p.end(); }
  staSsid[0] = staPass[0] = 0;
}

// ---------- motor ----------
void ota_set_rpm(int rpm, bool stale) { curRpm = rpm; curStale = stale; }
bool ota_engine_stopped() {
#if DATA_SOURCE_SIM
  return true;                        // bancada: o simulador sempre "gira"
#else
  return curStale || curRpm == 0;
#endif
}

// ---------- máquina de estados ----------
static void go(OtaState s, uint32_t now) { st = s; tState = now; }

static void fail(const char* msg, uint32_t now) {
  Serial.printf("[ota] erro: %s\n", msg);
  strncpy(errMsg, msg, sizeof errMsg - 1); errMsg[sizeof errMsg - 1] = 0;
  if (Update.isRunning()) Update.abort();
  stream = nullptr;
  http.end();
  go(OtaState::Error, now);
}

static void leave_router() {           // volta para a rede própria
  http.end();
  stream = nullptr;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(50);
  wifi_start();
}

// "1.2.10" > "1.2.9"
static bool newer(const char* a, const char* b) {
  int x[3] = {0}, y[3] = {0};
  sscanf(a, "%d.%d.%d", &x[0], &x[1], &x[2]);
  sscanf(b, "%d.%d.%d", &y[0], &y[1], &y[2]);
  for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
  return false;
}

// Extrai "chave":"texto" ou "chave":número de um JSON simples
static bool json_str(const String& j, const char* key, char* out, size_t n) {
  String k = String("\"") + key + "\":\"";
  int i = j.indexOf(k); if (i < 0) return false;
  i += k.length(); int e = j.indexOf('"', i); if (e < 0 || (size_t)(e - i) >= n) return false;
  memcpy(out, j.c_str() + i, e - i); out[e - i] = 0;
  return true;
}
static long json_num(const String& j, const char* key) {
  String k = String("\"") + key + "\":";
  int i = j.indexOf(k); if (i < 0) return -1;
  return j.substring(i + k.length()).toInt();
}

static bool http_get(const String& url) {
  http.end();
  tls.setInsecure();                   // integridade garantida pelo tamanho + MD5 do version.json
  tls.setTimeout(15);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);   // GitHub redireciona para o CDN
  http.setTimeout(15000);
  http.setUserAgent("Painel-Kadett/" FW_VERSION);
  if (!http.begin(tls, url)) return false;
  return http.GET() == HTTP_CODE_OK;
}

void ota_start_router(uint32_t now) {
  if (st != OtaState::Idle) return;
  newVer[0] = errMsg[0] = 0; pct = 0;
  if (!staSsid[0]) { fail("ROTEADOR NAO CONFIGURADO", now); return; }
  if (!ota_engine_stopped()) { fail("DESLIGUE O MOTOR", now); return; }
  wifi_stop();                         // sai da rede Painel-Kadett
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_TX_POWER);
  WiFi.begin(staSsid, staPass);
  WiFi.setTxPower(WIFI_TX_POWER);
  Serial.printf("[ota] conectando em %s\n", staSsid);
  go(OtaState::Connecting, now);
}

bool ota_busy() { return st != OtaState::Idle; }

void ota_dismiss() {
  if (st == OtaState::UpToDate || st == OtaState::Error) {
    const bool wasRouter = WiFi.getMode() & WIFI_STA;
    st = OtaState::Idle;
    if (wasRouter) leave_router();
  }
}

void ota_poll(uint32_t now) {
  const int32_t dt = (int32_t)(now - tState);      // com sinal: tState pode ser um pouco depois de now
  switch (st) {
    case OtaState::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[ota] conectado, ip %s\n", WiFi.localIP().toString().c_str());
        go(OtaState::Checking, now);
      } else if (WiFi.status() == WL_CONNECT_FAILED) fail("SENHA DO ROTEADOR?", now);
      else if (dt > (int32_t)OTA_CONNECT_MS) fail("ROTEADOR NAO ENCONTRADO", now);
      break;

    case OtaState::Checking: {
      if (dt < 250) break;               // deixa a tela mostrar "VERIFICANDO" antes de bloquear
      // bloqueia alguns segundos (TLS + redirecionamento); a tela fica em "VERIFICANDO"
      if (!http_get(OTA_URL_BASE "version.json")) { fail("SEM INTERNET / GITHUB", now); break; }
      const String j = http.getString();
      http.end();
      binSize = json_num(j, "size");
      if (!json_str(j, "version", newVer, sizeof newVer) || !json_str(j, "md5", md5, sizeof md5) || binSize <= 0) {
        fail("VERSION.JSON INVALIDO", now); break;
      }
      Serial.printf("[ota] GitHub %s (%ld bytes), instalada %s\n", newVer, (long)binSize, FW_VERSION);
      if (!newer(newVer, FW_VERSION)) { go(OtaState::UpToDate, now); break; }
      if (!http_get(OTA_URL_BASE "firmware.bin")) { fail("FALHA NO DOWNLOAD", now); break; }
      if (http.getSize() != binSize) { fail("TAMANHO DIFERENTE", now); break; }
      if (!Update.begin(binSize, U_FLASH)) { fail("SEM ESPACO NA MEMORIA", now); break; }
      Update.setMD5(md5);
      stream = http.getStreamPtr();
      written = 0; pct = 0; tLastData = now;
      go(OtaState::Downloading, now);
      break;
    }

    case OtaState::Downloading: {
      static uint8_t buf[2048];
      // lê o que chegou, no máximo ~40 ms por volta do loop para a tela continuar viva
      const uint32_t t0 = millis();
      while (stream && written < binSize && millis() - t0 < 40) {
        const int av = stream->available();
        if (av <= 0) { if (!http.connected()) break; delay(1); continue; }
        const int n = stream->readBytes(buf, av < (int)sizeof buf ? av : (int)sizeof buf);
        if (n <= 0) break;
        if (Update.write(buf, n) != (size_t)n) { fail("ERRO AO GRAVAR", now); return; }
        written += n; tLastData = millis();
      }
      pct = (uint8_t)((int64_t)written * 100 / binSize);
      if (written >= binSize) {
        http.end(); stream = nullptr;
        if (!Update.end(true)) { fail(Update.getError() == UPDATE_ERROR_MD5 ? "MD5 NAO CONFERE" : "ARQUIVO INVALIDO", now); break; }
        Serial.println("[ota] gravado, reiniciando");
        go(OtaState::Done, now);
      } else if ((int32_t)(millis() - tLastData) > 15000) fail("DOWNLOAD PAROU", now);   // millis(): tLastData é atualizado dentro desta volta
      break;
    }

    case OtaState::Done:
      if (dt > 2500) ESP.restart();
      break;

    case OtaState::UpToDate:
      if (dt > 6000) ota_dismiss();
      break;
    case OtaState::Error:
      if (dt > 10000) ota_dismiss();
      break;
    default: break;
  }
}

void ota_info(OtaInfo& o) {
  o.state = st; o.pct = pct; o.ssid = staSsid; o.newVer = newVer; o.err = errMsg;
}

// ---------- upload pela página ----------
bool ota_upload_begin(char* err, size_t n) {
  if (st != OtaState::Idle)      { snprintf(err, n, "Já existe uma atualização em andamento."); return false; }
  if (!ota_engine_stopped())     { snprintf(err, n, "Desligue o motor antes de atualizar."); return false; }
  if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { snprintf(err, n, "Sem espaço para o firmware."); return false; }
  written = 0; binSize = 0; pct = 0; newVer[0] = 0;
  go(OtaState::Receiving, millis());
  return true;
}

bool ota_upload_write(const uint8_t* data, size_t len) {
  if (st != OtaState::Receiving) return false;
  if (Update.write((uint8_t*)data, len) != len) return false;
  written += len;
  const int32_t p = written / 19000;                  // aproximado: ~1,9 MB = 100 %
  pct = (uint8_t)(p > 99 ? 99 : p);
  return true;
}

bool ota_upload_end(bool ok, char* err, size_t n) {
  if (st != OtaState::Receiving) { snprintf(err, n, "Envio interrompido."); return false; }
  if (!ok || written == 0) {
    Update.abort();
    st = OtaState::Idle;
    snprintf(err, n, "Envio interrompido.");
    return false;
  }
  if (!Update.end(true)) {
    snprintf(err, n, "Arquivo inválido (não é um firmware do painel?). Erro %u.", (unsigned)Update.getError());
    st = OtaState::Idle;
    return false;
  }
  pct = 100;
  go(OtaState::Done, millis());
  return true;
}
