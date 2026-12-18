#pragma once
#include <stdint.h>
#include "engine_data.h"

struct WifiInfo {
  bool        active;
  const char* ssid;
  const char* pass;
  char        ip[16];
  uint32_t    msLeft;      // até desligar por inatividade
  uint8_t     clients;
};

void wifi_start();
void wifi_stop();
bool wifi_active();
void wifi_poll(const EngineData& d, uint32_t now);    // atende a página e controla o tempo
void wifi_info(WifiInfo& out, uint32_t now);
