#pragma once
#include "engine_data.h"
void      alerts_update(const EngineData& d, uint32_t now, AlertState& out);
void      alerts_snooze(uint32_t now);
