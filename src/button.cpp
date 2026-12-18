// Botão lido por uma tarefa FreeRTOS a cada 5 ms (independente do desenho da tela).
// Debounce por integrador: precisa de BTN_DEBOUNCE_MS estável para mudar de estado.
#include "button.h"
#include "config.h"
#include <Arduino.h>

static volatile uint8_t cntShort = 0, cntLong = 0, cntVeryLong = 0;   // escritos só pela tarefa
static uint8_t seenShort = 0, seenLong = 0, seenVeryLong = 0;         // lidos só pelo loop

static void button_task(void*) {
  const uint8_t N = BTN_DEBOUNCE_MS / 5;
  uint8_t integ = 0;
  bool pressed = false, veryFired = false;
  uint32_t tPress = 0;
  for (;;) {
    const bool low = digitalRead(PIN_BUTTON) == LOW;
    if (low && integ < N) integ++;
    else if (!low && integ > 0) integ--;

    const uint32_t now = millis();
    if (!pressed && integ == N) { pressed = true; tPress = now; veryFired = false; }
    else if (pressed && integ == 0) {
      pressed = false;
      if (!veryFired) { if (now - tPress >= BTN_LONG_MS) cntLong++; else cntShort++; }
    }
    if (pressed && !veryFired && now - tPress >= BTN_VERYLONG_MS) { veryFired = true; cntVeryLong++; }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void button_init() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  xTaskCreate(button_task, "btn", 2048, nullptr, 2, nullptr);   // prioridade acima do loop (1)
}

BtnEvent button_poll() {
  if (seenVeryLong != cntVeryLong) { seenVeryLong++; return BtnEvent::VeryLong; }
  if (seenLong != cntLong)         { seenLong++;     return BtnEvent::Long; }
  if (seenShort != cntShort)       { seenShort++;    return BtnEvent::Short; }
  return BtnEvent::None;
}
