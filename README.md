# Painel Kadett — FT470 / FTCAN 2.0

ESP32-C3 SuperMini + GC9A01 1,28" (240×240) + SN65HVD230 (listen-only). PlatformIO + LovyanGFX + LVGL 8.3.

## Gravar
- `instalar.bat`: instala Python + PlatformIO, compila (`-e c3`) e oferece gravar.
- `gravar.bat`: acha o ESP pela USB (VID 303A), testa a porta e grava com a placa em modo BOOT
  (segure BOOT, aperte e solte RST, solte BOOT). Feche programas que usem a porta COM antes.
- Desligue o 12 V do carro ao gravar pela USB.

## Telas (layout A — arco de 270°)
- **Tela 1:** rotação (passo `RPM_DISPLAY_STEP`, hoje 1 rpm; dígitos de largura fixa), arco verde → amarelo a partir de 5.500 → vermelho no corte (6.500) com número piscando, marcha em pílula (N neutro, R ré), rodapé com λ, temperatura do motor, óleo e combustível (ícones de painel).
- **Tela 2:** lambda / temperatura / óleo / combustível alternando a cada 3 s; bolinhas mostram o item (amarela = travado).
- Valores de temperatura, óleo e combustível são arredondados para baixo, para nunca contradizer o alerta.

## Botão (GPIO9 = BOOT da placa, por enquanto)
| Ação | Tela 1 (RPM) | Tela 2 (info) | Tela Wi-Fi | Com alerta na tela |
|---|---|---|---|---|
| Toque curto | vai p/ tela 2 | tela Wi-Fi (se ligado) ou tela 1 | vai p/ tela 1 | silencia |
| Segurar 0,7–3 s e soltar | brilho (sem efeito: tela sem pino BL) | trava/destrava o item | — | — |
| Segurar 3 s | liga/desliga o Wi-Fi | liga/desliga o Wi-Fi | desliga o Wi-Fi | — |

Botão definitivo: GPIO3 ou GPIO5 para o GND (mude `PIN_BUTTON`). Não use o GPIO9 externo: apertado ao ligar, entra em modo de gravação.

## Wi-Fi e página de ajustes
1. Segure o botão 3 s: o painel cria a rede **Painel-Kadett** (senha padrão `kadett2.0`) e mostra a tela Wi-Fi.
2. Conecte o celular nessa rede e abra **http://192.168.4.1**.
3. Aba **Ajustes**: corte, amarelo, fim da escala, passo do número, limites de temperatura/óleo/combustível, regulador referenciado ao coletor, troca da tela 2 e senha do Wi-Fi. **Salvar e reiniciar** grava no ESP e reinicia o painel (≈2 s). **Restaurar padrão de fábrica** volta aos valores do `config.h`.
4. Aba **Info**: valores ao vivo, versão, tempo ligado, memória livre.
5. Aba **Atualizar**: atualização do firmware pelo GitHub (ver abaixo).
- O Wi-Fi desliga sozinho após 10 min sem aparelho conectado, e sempre volta desligado depois de reiniciar.
- Os ajustes ficam na memória do ESP e **sobrevivem a regravações** do firmware.
- A partição foi trocada para `min_spiffs.csv` (2 × 1,9 MB) para caber o Wi-Fi e permitir atualização sem fio depois: **esta versão precisa ser gravada pela USB** (`gravar.bat`).

## Atualizar o firmware sem cabo
**Pelo roteador do celular (principal)**
1. Uma vez: na aba **Atualizar**, salve o nome e a senha do roteador (ponto de acesso) do celular.
2. Ligue o roteador do celular (com dados móveis) e toque em **Atualizar pelo roteador**.
3. A rede Painel-Kadett desliga, o painel entra no roteador, lê `version.json` do último release no GitHub e, se for mais novo que o instalado, baixa o `firmware.bin`, confere tamanho e MD5, grava e reinicia. O progresso aparece na tela redonda.
4. Se falhar (roteador não encontrado, senha, sem internet, download cortado, MD5), a versão atual continua instalada, a tela mostra o motivo e a rede Painel-Kadett volta. Toque curto fecha o aviso.

**Por arquivo (reserva)**: baixe o `firmware.bin` do release no celular, conecte na Painel-Kadett e envie pela aba **Atualizar**.

- Só funciona com o motor parado (rotação 0 ou sem dados da FT). No simulador é liberado.
- O download usa HTTPS sem validar o certificado; a integridade é conferida pelo tamanho e MD5 do `version.json`.
- **Restaurar padrão de fábrica** também apaga o roteador salvo.

## Alertas (valores padrão; ajustáveis pela página)
| Alerta | Condição | Nível |
|---|---|---|
| Óleo baixo | abaixo de 0,8 bar (≤2.000 rpm) subindo até 2,5 bar (≥4.000 rpm) | crítico |
| Combustível baixo | diferencial (combustível − pressão do coletor) < 2,5 bar | crítico |
| Superaquecimento | ≥100 °C aviso, ≥105 °C crítico | aviso / crítico |
| Sem dados | nada novo há 500 ms — aparece na hora e descarta alertas com valores congelados | — |

- Lambda não gera alerta.
- Óleo e combustível só alarmam depois de 2,5 s com o motor acima de 600 rpm (partida).
- Debounce: 300 ms para ativar, 1,5 s para limpar.
- Silenciar: **crítico** volta depois de 20 s; **aviso** fica silenciado até limpar ou piorar. Um alerta que limpou e voltou **não** herda o silêncio.
- Combustível: `FUEL_VACUUM_REF 1` assume regulador referenciado ao coletor (na lenta a pressão lida cai, o diferencial não). `MAP_IS_ABSOLUTE` precisa ser conferido quando entrar o FTCAN.

## Simulador (`DATA_SOURCE_SIM 1`)
Ciclo de 60 s: lenta → puxadas até o corte → cruzeiro → queda de óleo → superaquecimento → WOT com lambda pobre (sem alerta) → lenta → queda de combustível.

## Esquema elétrico
```
+12V pós-chave (conector do relógio — medir com a chave desligada: tem que dar 0 V)
  └─ fusível lâmina mini 1 A
      └─ diodo 1N4004 (faixa p/ o lado da carga)  — ou fusível-diodo GM 1A/400V (NÃO substitui o fusível)
          └─ resistor 10 Ω 1 W
              ├─ TVS 1.5KE33A p/ GND (faixa no +)
              ├─ capacitor 100 µF 63 V + cerâmico 100 nF p/ GND
              └─ XL7015 (entrada 5–80 V) ajustado em 5,3 V  — medir ANTES de ligar no ESP, colar o trimpot
                  └─ diodo SS14 (faixa p/ o ESP) → pino 5V do ESP32-C3 (chega ~4,95 V)
ESP 3V3 → VCC da tela e do SN65HVD230
Tela: SCL 4 · SDA 6 · CS 7 · DC 2 · RST 10
SN65HVD230: CTX → GPIO1 (+ resistor 10 kΩ do CTX para 3V3) · CRX → GPIO0
CAN H / CAN L: par trançado até a rede da FT470, derivação ≤ 30 cm
GND comum: XL7015, ESP, CAN e o terra da FT470
```
- **Terminação CAN:** com tudo desligado, meça entre CAN H e CAN L no ponto de ligação. **60 Ω** = rede já terminada nas duas pontas → tire o resistor de 120 Ω do módulo ("121"). **120 Ω** = falta uma terminação → mantenha.
- **Não ligue CAN H/L no carro com o firmware de simulação** sem o resistor de 10 kΩ no CTX. O firmware já coloca o CTX em nível alto no boot, mas o pull-up protege também durante reset e gravação.
- **Listen-only não confirma mensagens (ACK):** a rede precisa de outro nó ativo além da FT470 e do painel (ex.: o módulo de pressões). Se não houver, a FT fica repetindo a mesma mensagem.
- Por que essa proteção: o XL7015 aguenta 80 V, o TVS de 33 V não conduz nem com partida auxiliar de 24 V e grampeia em ~53 V, e o resistor limita a corrente no TVS. Num load dump forte o TVS pode entrar em curto e o fusível abre — o painel apaga, mas nada pega fogo.

## Fontes e ícones
- `src/fonts/`: `lv_font_conv` a partir da Barlow Condensed (OFL) + λ da DejaVu Sans Condensed. `font_big_80/64` com dígitos de largura fixa e sem kerning.
- `src/icons.c`: gerado por `extras/make_icons.py` (cairo), ALPHA_8BIT recolorível.
- `extras/ui_debug.cpp.txt`: tela de texto para bring-up (renomeie para `src/ui_debug.cpp` e tire o `ui_arc.cpp`).

## Publicar uma versão (GitHub)
1. Mude `FW_VERSION` no `include/config.h` (ex.: `"1.3.2"`), faça o commit e envie para o `main`.
2. O GitHub Actions compila e, como essa versão ainda não tem release, cria a tag `v1.3.2` e o release com `firmware.bin` e `version.json` (versão, tamanho e MD5).
3. Envios sem mudar `FW_VERSION` só compilam. Também dá para enviar a tag à mão (`git tag v1.3.2` + `git push origin v1.3.2`); se ela não bater com `FW_VERSION`, para com erro.
- O painel consulta `https://github.com/GuileGuto/Painel_Kadett/releases/latest/download/version.json`.
- Erro de compilação aparece em **Actions** e, nesse caso, nada é publicado.
- **Actions → Release do firmware → Run workflow** só compila e guarda o `.bin` como artefato, sem publicar.
- O repositório é público: não coloque senhas reais no código. A senha do Wi-Fi do painel é trocada pela página e fica só no ESP.

## Próximo passo (CAN)
TWAI listen-only a 1 Mbit/s, fila de RX ≥ 64 drenada inteira a cada loop, mesmo `now` no `lastUpdateMs`, timestamp por grandeza, tratamento de valores inválidos de sensor.
