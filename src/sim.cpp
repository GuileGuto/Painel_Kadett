// Simulador: ciclo de 60 s que passa por todas as situações de tela e alerta.
#include "sim.h"
#include <Arduino.h>
#include "config.h"
#include "settings.h"

static float approach(float cur, float target, float k) { return cur + (target - cur) * k; }
static float noise(float amp) { return amp * ((esp_random() & 0xFFFF) / 32767.5f - 1.0f); }

void sim_update(EngineData& d, uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 20) return;          // 50 Hz, igual à taxa típica do FTCAN
  last = now;
  const float t = (now % 60000) / 1000.0f;

  float rpmT = 900, tpsT = 0, lamT = 1.00f, tempT = 88, oilDip = 0, fuelT = 3.0f;  // fuelT = pressão do regulador (diferencial)

  if (t < 8)       { rpmT = 900; }                                  // marcha lenta
  else if (t < 20) {                                                // puxadas até o corte
    const float p = fmodf(t - 8, 4.0f) / 4.0f;
    rpmT = p < 0.8f ? 2000 + (g_set.rpmCut - 1000) * (p / 0.8f) : 2500;
    if (rpmT > g_set.rpmCut) rpmT = g_set.rpmCut + 150 + noise(100);          // batendo no corte
    tpsT = p < 0.8f ? 100 : 5;
    lamT = p < 0.8f ? 0.85f : 1.05f;
  }
  else if (t < 30) { rpmT = 3000; tpsT = 20; }                       // cruzeiro
  else if (t < 36) { rpmT = 3500; tpsT = 30; oilDip = 2.4f; }       // ALERTA óleo
  else if (t < 46) { rpmT = 1500; tpsT = 10; tempT = 107; }         // ALERTA temperatura
  else if (t < 52) { rpmT = 5000; tpsT = 100; lamT = 1.02f; }       // lambda pobre (sem alerta)
  else if (t < 54) { rpmT = 900; }
  else             { rpmT = 1200; fuelT = 1.8f; }                     // ALERTA combustível

  d.rpm         = (int)approach(d.rpm, rpmT + noise(25), 0.08f);
  d.tps         = approach(d.tps, tpsT, 0.2f);
  d.lambda      = approach(d.lambda < 0.5f ? 1.0f : d.lambda, lamT + noise(0.01f), 0.1f);
  d.engineTemp  = approach(d.engineTemp < 1 ? 70 : d.engineTemp, tempT, 0.01f);
  float oil     = min(5.5f, 1.0f + d.rpm / 1000.0f * 0.8f) - oilDip;
  d.oilPressure = approach(d.oilPressure, max(0.2f, oil) + noise(0.05f), 0.15f);
  d.map         = 0.3f + d.tps / 100.0f * 0.7f;               // bar absoluto
  // regulador referenciado ao coletor: pressão lida = regulador + MAP relativo (cai na lenta)
  const float fuelGauge = fuelT + (d.map - ATM_BAR);
  d.fuelPressure = approach(d.fuelPressure < 0.1f ? fuelGauge : d.fuelPressure, fuelGauge + noise(0.04f), 0.15f);
  // marcha simulada: neutro na lenta, 2ª→3ª→4ª nas puxadas, 4ª/5ª no resto
  if (rpmT <= 950)            d.gear = 0;
  else if (t >= 8 && t < 20)  d.gear = 2 + (int)((t - 8) / 4.0f);
  else if (t >= 46 && t < 52) d.gear = 3;
  else                        d.gear = (rpmT < 2000) ? 4 : 5;
  d.lastUpdateMs = now;
}
