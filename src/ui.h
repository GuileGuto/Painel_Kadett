#pragma once
#include "engine_data.h"
#include "wifi_portal.h"
// Interface que qualquer layout (A/B/C) implementa
void ui_init();
void ui_show(Screen s);
void ui_update(Screen s, InfoItem item, bool locked, const EngineData& d, const AlertState& a, uint32_t now);
void ui_update_wifi(const WifiInfo& w, uint32_t now);   // tela Wi-Fi
