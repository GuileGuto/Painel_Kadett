#pragma once
#include <stdint.h>
#include <stddef.h>

// Ajustes em uso (salvos no ESP). Padrões vêm do config.h.
struct Settings {
  uint16_t rpmMax, rpmCut, rpmShiftWarn, rpmStep;
  uint16_t infoRotateS;
  float    tempWarn, tempCrit;
  float    oilMinIdle, oilMinHigh;
  uint16_t oilRpmLow, oilRpmHigh;
  float    fuelMin;
  bool     fuelVacuumRef;
  char     wifiPass[33];
};

extern Settings g_set;

void settings_defaults(Settings& s);
void settings_load();                                     // chama no setup(), antes da UI
bool settings_validate(const Settings& s, char* err, size_t errLen);
bool settings_save(const Settings& s);
void settings_reset();                                    // apaga o salvo (volta ao config.h)
