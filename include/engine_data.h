#pragma once
#include <stdint.h>

struct EngineData {
  int      rpm          = 0;
  float    lambda       = 0;     // λ
  float    engineTemp   = 0;     // °C
  float    oilPressure  = 0;     // bar
  float    fuelPressure = 0;     // bar
  float    tps          = 0;     // %
  float    map          = 0;     // bar
  int      gear         = 0;     // 0 = neutro, -1 = ré, 1..6
  uint32_t lastUpdateMs = 0;     // millis() do último dado válido
};

enum class Screen : uint8_t { Rpm, Info, Wifi, Ota };
enum class InfoItem : uint8_t { Lambda, Temp, Oil, Fuel, Count };

enum class AlertId : uint8_t { None, Oil, Temp, Lambda, NoData, Fuel };
enum class AlertLevel : uint8_t { None, Warn, Crit };

struct AlertState {
  AlertId    id    = AlertId::None;
  AlertLevel level = AlertLevel::None;
  bool       snoozed = false;
};

inline InfoItem alert_item(AlertId id) {
  return id == AlertId::Temp ? InfoItem::Temp : id == AlertId::Lambda ? InfoItem::Lambda :
         id == AlertId::Fuel ? InfoItem::Fuel : InfoItem::Oil;
}
