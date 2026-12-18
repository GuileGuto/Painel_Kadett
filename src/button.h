#pragma once
// Short: solto antes de 0,7 s · Long: solto entre 0,7 e 3 s · VeryLong: ao completar 3 s segurando
enum class BtnEvent { None, Short, Long, VeryLong };
void      button_init();
BtnEvent  button_poll();   // chamar no loop
