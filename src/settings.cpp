#include "settings.h"
#include "config.h"
#include <Preferences.h>
#include <string.h>
#include <stdio.h>

Settings g_set;
static const uint8_t SETTINGS_VERSION = 1;    // mude se a struct mudar: o salvo antigo é ignorado

void settings_defaults(Settings& s) {
  memset(&s, 0, sizeof s);
  s.rpmMax = RPM_MAX;  s.rpmCut = RPM_CUT;  s.rpmShiftWarn = RPM_SHIFT_WARN;  s.rpmStep = RPM_DISPLAY_STEP;
  s.infoRotateS = INFO_ROTATE_MS / 1000;
  s.tempWarn = TEMP_WARN_C;  s.tempCrit = TEMP_CRIT_C;
  s.oilMinIdle = OIL_MIN_IDLE;  s.oilMinHigh = OIL_MIN_HIGH;
  s.oilRpmLow = OIL_RPM_LOW;  s.oilRpmHigh = OIL_RPM_HIGH;
  s.fuelMin = FUEL_MIN;  s.fuelVacuumRef = FUEL_VACUUM_REF;
  strncpy(s.wifiPass, WIFI_PASS_DEF, sizeof s.wifiPass - 1);
}

#define FAIL(...) do { snprintf(err, errLen, __VA_ARGS__); return false; } while (0)

bool settings_validate(const Settings& s, char* err, size_t errLen) {
  if (s.rpmMax < 3000 || s.rpmMax > 12000)              FAIL("Rotação máxima da escala: entre 3000 e 12000.");
  if (s.rpmCut < 1000 || s.rpmCut >= s.rpmMax)          FAIL("O corte precisa ser menor que a rotação máxima da escala.");
  if (s.rpmShiftWarn < 500 || s.rpmShiftWarn >= s.rpmCut) FAIL("O amarelo precisa começar abaixo do corte.");
  if (s.rpmStep < 1 || s.rpmStep > 100)                 FAIL("Passo do número: entre 1 e 100.");
  if (s.infoRotateS < 1 || s.infoRotateS > 30)          FAIL("Troca da tela 2: entre 1 e 30 s.");
  if (s.tempWarn < 60 || s.tempCrit > 130 || s.tempWarn >= s.tempCrit) FAIL("Temperatura: aviso menor que crítico, entre 60 e 130 °C.");
  if (s.oilMinIdle < 0 || s.oilMinHigh > 10 || s.oilMinIdle > s.oilMinHigh) FAIL("Óleo: mínimo da lenta não pode passar o da alta (0 a 10 bar).");
  if (s.oilRpmLow < 500 || s.oilRpmHigh > 9000 || s.oilRpmLow >= s.oilRpmHigh) FAIL("Óleo: rotação da lenta tem que ser menor que a da alta.");
  if (s.fuelMin < 0 || s.fuelMin > 8)                   FAIL("Combustível mínimo: entre 0 e 8 bar.");
  const size_t n = strlen(s.wifiPass);
  if (n < 8 || n > 32)                                  FAIL("Senha do Wi-Fi: de 8 a 32 caracteres.");
  for (size_t i = 0; i < n; i++) if (s.wifiPass[i] < 0x21 || s.wifiPass[i] > 0x7E) FAIL("Senha do Wi-Fi: sem espaços nem acentos.");
  return true;
}

void settings_load() {
  settings_defaults(g_set);
  Preferences p;
  if (!p.begin("painel", true)) return;
  Settings tmp; char err[96];
  if (p.getUChar("ver", 0) == SETTINGS_VERSION &&
      p.getBytesLength("cfg") == sizeof tmp &&
      p.getBytes("cfg", &tmp, sizeof tmp) == sizeof tmp) {
    tmp.wifiPass[sizeof tmp.wifiPass - 1] = 0;
    if (settings_validate(tmp, err, sizeof err)) g_set = tmp;   // salvo corrompido → fica no padrão
  }
  p.end();
}

bool settings_save(const Settings& s) {
  Preferences p;
  if (!p.begin("painel", false)) return false;
  const bool ok = p.putBytes("cfg", &s, sizeof s) == sizeof s && p.putUChar("ver", SETTINGS_VERSION) == 1;
  p.end();
  return ok;
}

void settings_reset() {
  Preferences p;
  if (p.begin("painel", false)) { p.clear(); p.end(); }
}
