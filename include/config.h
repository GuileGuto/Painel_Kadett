#pragma once
#include <stdint.h>

#define FW_VERSION "1.3.1"

// Valores com (*) são os padrões de fábrica: o valor em uso fica salvo no ESP e é
// ajustado pela página web (Wi-Fi). "Restaurar padrão" na página volta a estes.
// ---------- Pinagem (ESP32-C3 SuperMini) ----------
#define PIN_TFT_SCK   4
#define PIN_TFT_MOSI  6
#define PIN_TFT_CS    7
#define PIN_TFT_DC    2
#define PIN_TFT_RST   10
#define PIN_TFT_BL    -1  // módulo sem pino BL: backlight sempre ligado (use 3 se ligar o BL depois)
#define PIN_CAN_TX    1
#define PIN_CAN_RX    0
#define PIN_BUTTON    9   // botão BOOT da própria placa (para teste). Botão externo: GPIO3 ou GPIO5 → GND

// ---------- Fonte de dados ----------
#define DATA_SOURCE_SIM 1          // 1 = simulador, 0 = CAN (FTCAN 2.0)

// ---------- Rotação ----------
#define RPM_MAX        7500        // (*)
#define RPM_CUT        6500        // (*) corte
#define RPM_SHIFT_WARN 5500        // (*) começa a amarelar
#define RPM_DISPLAY_STEP 1         // (*) passo do número na tela (1, 10, 25, 50...)

#ifndef GEAR_STYLE
#define GEAR_STYLE 3               // indicador de marcha: 1 texto, 2 contorno, 3 pílula
#endif

#ifndef FOOTER_ITEMS
#define FOOTER_ITEMS 4             // rodapé da tela 1: 3 (λ, motor, óleo) ou 4 (+ combustível)
#endif
#ifndef FOOTER_ICONS
#define FOOTER_ICONS 1             // 1 = símbolos de painel, 0 = nomes
#endif

// ---------- Tela 2 ----------
#define INFO_ROTATE_MS 3000        // (*) troca de item a cada N ms

// ---------- Alertas ----------
#define TEMP_WARN_C     100.0f     // (*)
#define TEMP_CRIT_C     105.0f     // (*)
#define OIL_MIN_IDLE    0.8f       // (*) bar, abaixo de OIL_RPM_LOW
#define OIL_MIN_HIGH    2.5f       // (*) bar, acima de OIL_RPM_HIGH
#define OIL_RPM_LOW     2000       // (*)
#define OIL_RPM_HIGH    4000       // (*)
#define OIL_RPM_ENABLE  600        // abaixo disso o motor é considerado desligado
#define ENGINE_SETTLE_MS 2500      // óleo/combustível só alarmam após N ms acima de OIL_RPM_ENABLE (partida)
#define FUEL_MIN        2.5f       // (*) bar, pressão mínima de combustível (diferencial se FUEL_VACUUM_REF)
#define FUEL_VACUUM_REF 1          // (*) 1 = regulador referenciado ao coletor: alerta usa combustível − MAP relativo
#define MAP_IS_ABSOLUTE 1          // 1 = EngineData.map em bar absoluto; 0 = relativo (vácuo negativo) — confirmar no FTCAN
#define ATM_BAR         1.013f
#define ALERT_ON_MS     300        // condição precisa persistir
#define ALERT_OFF_MS    1500       // tempo normal para limpar
#define ALERT_SNOOZE_MS 20000      // crítico silenciado volta depois disso; aviso fica silenciado até limpar ou piorar
#define DATA_TIMEOUT_MS 500        // sem pacote = "SEM DADOS"

// ---------- Botão ----------
#define BTN_DEBOUNCE_MS 30
#define BTN_LONG_MS     700        // segurar 0,7–3 s (evento ao soltar)
#define BTN_VERYLONG_MS 3000       // segurar 3 s: liga/desliga o Wi-Fi

// ---------- Wi-Fi (página de ajustes) ----------
#define WIFI_SSID       "Painel-Kadett"
#define WIFI_PASS_DEF   "kadett2.0" // (*) mínimo 8 caracteres
#define WIFI_IDLE_MS    600000     // desliga após 10 min sem ninguém conectado
#define WIFI_CHANNEL    6
// ESP32-C3 SuperMini: com a potência padrão (19,5 dBm) o rádio falha. 8,5 dBm é o valor
// que funciona na maioria das placas; se a rede ainda não aparecer, teste WIFI_POWER_11dBm ou 7dBm.
#define WIFI_TX_POWER   WIFI_POWER_8_5dBm

// ---------- Atualização (GitHub) ----------
// O painel entra no roteador do celular e baixa o último release publicado pelo GitHub Actions.
#define OTA_URL_BASE    "https://github.com/GuileGuto/Painel_Kadett/releases/latest/download/"
#define OTA_REPO_NAME   "GuileGuto/Painel_Kadett"
#define OTA_CONNECT_MS  20000      // tempo para achar o roteador do celular

// ---------- Brilho ----------
static const uint8_t BRIGHTNESS_LEVELS[] = {255, 140, 50};
