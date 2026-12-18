#pragma once
#include <stdint.h>
#include <stddef.h>

// Atualização do firmware:
//  - pelo roteador do celular: o painel entra na rede do celular, lê version.json do último
//    release no GitHub, baixa firmware.bin, confere tamanho e MD5 e grava na outra partição;
//  - de reserva, por arquivo .bin enviado pela página (rede Painel-Kadett).
// Se falhar, a versão atual continua intacta.

enum class OtaState : uint8_t { Idle, Connecting, Checking, UpToDate, Downloading, Receiving, Done, Error };

struct OtaInfo {
  OtaState    state;
  uint8_t     pct;            // 0..100 (Downloading/Receiving)
  const char* ssid;           // rede do celular
  const char* newVer;         // versão encontrada no GitHub ("" se ainda não leu)
  const char* err;            // mensagem curta de erro (maiúsculas, para a fonte da tela)
};

// Rede do celular (salva no ESP, separada dos ajustes)
void        ota_load_sta();
bool        ota_save_sta(const char* ssid, const char* pass);
const char* ota_sta_ssid();
bool        ota_sta_has_pass();
void        ota_forget_sta();

bool ota_engine_stopped();                  // motor parado (rotação 0 / sem dados / simulador)
void ota_set_rpm(int rpm, bool dataStale);  // chamado no loop

void ota_start_router(uint32_t now);        // inicia pelo roteador (desliga a rede própria)
bool ota_busy();                            // qualquer estado diferente de Idle
void ota_poll(uint32_t now);                // chamar no loop: avança a máquina de estados
void ota_info(OtaInfo& out);
void ota_dismiss();                         // botão em UpToDate/Error: volta ao normal

// Upload pela página (chamado pelo servidor web)
bool ota_upload_begin(char* err, size_t errLen);
bool ota_upload_write(const uint8_t* data, size_t len);
bool ota_upload_end(bool ok, char* err, size_t errLen);   // ok=false: cancela
