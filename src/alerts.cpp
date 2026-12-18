#include "alerts.h"
#include "config.h"
#include "settings.h"

struct Track { AlertLevel cond = AlertLevel::None, active = AlertLevel::None; uint32_t tOn = 0; };
static constexpr int N_ALERTS = 6;           // tamanho de AlertId (Fuel = 5)
static Track      tr[N_ALERTS];               // indexado por AlertId
static AlertLevel snoozedLevel[N_ALERTS];
static uint32_t   snoozeUntil = 0;
static bool       engineOn = false;
static uint32_t   tEngineOn = 0;

// Diferença de tempo com sinal: segura no estouro do millis() e se 'b' vier "do futuro"
static inline int32_t elapsed(uint32_t now, uint32_t since) { return (int32_t)(now - since); }

static float oilMin(int rpm) {
  const Settings& s = g_set;
  if (rpm <= s.oilRpmLow)  return s.oilMinIdle;
  if (rpm >= s.oilRpmHigh) return s.oilMinHigh;
  float f = float(rpm - s.oilRpmLow) / (s.oilRpmHigh - s.oilRpmLow);
  return s.oilMinIdle + f * (s.oilMinHigh - s.oilMinIdle);
}

// Pressão de combustível usada no alerta: diferencial (combustível − coletor) se o
// regulador for referenciado ao vácuo; senão a pressão lida.
static float fuelForAlert(const EngineData& d) {
  if (!g_set.fuelVacuumRef) return d.fuelPressure;
  const float mapGauge = MAP_IS_ABSOLUTE ? d.map - ATM_BAR : d.map;   // bar relativo (vácuo < 0)
  return d.fuelPressure - mapGauge;
}

// Debounce: precisa ficar ALERT_ON_MS em falha para ativar e ALERT_OFF_MS normal para limpar
static void step(Track& t, AlertLevel cond, uint32_t now) {
  if (cond != t.cond) { t.cond = cond; t.tOn = now; }
  if (cond > t.active && elapsed(now, t.tOn) >= ALERT_ON_MS)  t.active = cond;
  if (cond < t.active && elapsed(now, t.tOn) >= ALERT_OFF_MS) t.active = cond;
}

static void reset_all() {
  for (int i = 0; i < N_ALERTS; i++) { tr[i] = Track{}; snoozedLevel[i] = AlertLevel::None; }
}

void alerts_update(const EngineData& d, uint32_t now, AlertState& out) {
  out = AlertState{};

  // Sem dados: mostra na hora e descarta alertas baseados em valores congelados
  if (elapsed(now, d.lastUpdateMs) > DATA_TIMEOUT_MS) {
    reset_all();                 // estado do motor (engineOn) é mantido: um soluço da CAN não cega o alerta
    out.id = AlertId::NoData; out.level = AlertLevel::Warn;
    return;
  }

  // Motor "rodando" só depois de ENGINE_SETTLE_MS contínuos acima de OIL_RPM_ENABLE
  // (evita alerta de óleo/combustível a cada partida enquanto a pressão sobe)
  if (d.rpm > OIL_RPM_ENABLE) { if (!engineOn) { engineOn = true; tEngineOn = now; } }
  else engineOn = false;
  const bool running = engineOn && elapsed(now, tEngineOn) >= ENGINE_SETTLE_MS;

  AlertLevel c[N_ALERTS] = {};
  if (d.engineTemp >= g_set.tempCrit)      c[(int)AlertId::Temp] = AlertLevel::Crit;
  else if (d.engineTemp >= g_set.tempWarn) c[(int)AlertId::Temp] = AlertLevel::Warn;
  if (running && d.oilPressure < oilMin(d.rpm)) c[(int)AlertId::Oil]  = AlertLevel::Crit;
  if (running && fuelForAlert(d) < g_set.fuelMin)    c[(int)AlertId::Fuel] = AlertLevel::Crit;

  for (int i = 1; i < N_ALERTS; i++) {
    step(tr[i], c[i], now);
    if (tr[i].active == AlertLevel::None) snoozedLevel[i] = AlertLevel::None;  // alerta novo não herda o silêncio
  }

  // Prioridade: óleo > combustível > temperatura (lambda não gera alerta)
  static const AlertId prio[] = {AlertId::Oil, AlertId::Fuel, AlertId::Temp};
  for (AlertId id : prio) {
    const AlertLevel lv = tr[(int)id].active;
    if (lv == AlertLevel::None) continue;
    out.id = id; out.level = lv;
    // Silenciado enquanto não piorar. Aviso: até limpar. Crítico: por ALERT_SNOOZE_MS.
    const bool ack = snoozedLevel[(int)id] >= lv;
    out.snoozed = ack && (lv == AlertLevel::Warn || elapsed(snoozeUntil, now) > 0);
    break;
  }
}

void alerts_snooze(uint32_t now) {
  snoozeUntil = now + ALERT_SNOOZE_MS;
  for (int i = 0; i < N_ALERTS; i++) snoozedLevel[i] = tr[i].active;
}
