# Research: Dosador Automático de Grãos de Café (Single Doser)

**Feature**: [spec.md](./spec.md) | **Date**: 2026-07-10

## 1. Framework de firmware: ESP-IDF nativo vs Arduino vs ESPHome

**Decision**: ESP-IDF nativo em C (v5.3+), confirmado pelo usuário.

**Rationale**: O usuário optou explicitamente por ESP-IDF nativo em vez de continuar com ESPHome (usado no projeto abandonado anterior, em `Esphome/espdoser.yaml`, com um ESP32-C3 e display SSD1306) ou Arduino. ESP-IDF oferece controle de baixo nível necessário para: (a) geração precisa de PWM via LEDC para o servo contínuo sem jitter, (b) leitura bit-banged de baixa latência do HX711 com controle fino de timing, e (c) gerenciamento de tarefas FreeRTOS com prioridades explícitas, essencial para garantir que a tarefa de controle da dosagem nunca seja atrasada pela renderização da UI (requisito de confiabilidade do "slow finish").

**Alternatives considered**:
- **ESPHome**: mais rápido para prototipar (declarativo em YAML), mas limitado para lógica de controle fina (rampa de velocidade PWM customizada, estabilização de leitura, máquina de estados complexa) e para telas touch customizadas com múltiplas páginas. O componente `esphome-hx711` existe, mas a combinação com controle proporcional de servo + LVGL customizado é mais natural em ESP-IDF puro.
- **Arduino (via PlatformIO ou Arduino IDE)**: mais simples de iniciar (é a via recomendada pela Waveshare para iniciantes), mas oferece menos controle direto sobre prioridades de tarefas FreeRTOS e sobre o periférico LEDC. Rejeitado pela escolha explícita do usuário por ESP-IDF nativo.

## 2. Placa e display: Waveshare ESP32-C6-Touch-LCD-1.47

**Decision**: Usar o BSP e os exemplos oficiais da Waveshare para ESP-IDF (pacote `ESP32-C6-Touch-LCD-1.47-Demo.zip`, disponível em docs.waveshare.com/ESP32-C6-Touch-LCD-1.47/Resources-And-Documents) como base de referência para inicialização do display (via `bsp_display_init`), do touch (via `bsp_touch_init`) e do LVGL v8.x, adaptando para a lógica de dosagem.

**Rationale**: A documentação oficial atualizada (docs.waveshare.com/ESP32-C6-Touch-LCD-1.47, tabela "Parameters") confirma: display IPS 1.47", resolução 172×320, **chip de display JD9853**, **chip de touch capacitivo AXS5106L**, MCU ESP32-C6, requisito mínimo de **ESP-IDF v5.5.0+**, e um pacote de exemplos ESP-IDF oficial (`01_factory`, `02_sd_card_test`, `03_lvgl_example`, `04_lvgl_image`) com uma camada BSP (`bsp_i2c_init`, `bsp_display_init`, `bsp_touch_init`, `bsp_sdcard_init`, `app_lvgl_init`, `bsp_display_brightness_init/set_brightness`) que já resolve a inicialização SPI/I2C do display e do touch. Isso reduz o risco de bring-up de display/touch do zero.

**Follow-up resolvido (2026-07-10)**: o usuário baixou e apontou a pasta correta do demo oficial (`ESP32-C6-Touch-LCD-1.47-Demo.zip`, projeto `03_lvgl_example`). A partir dela, confirmamos e vendorizamos:

- **Componentes oficiais copiados** para `firmware/components/`: `esp_bsp` (bsp_i2c, bsp_spi, bsp_display, bsp_touch), `esp_lcd_jd9853` (driver do painel), `esp_lcd_touch_axs5106` (driver do touch).
- **Pinos confirmados**: SPI (display) — SCLK=GPIO1, MOSI=GPIO2, MISO=GPIO3; LCD — CS=GPIO14, DC=GPIO15, RST=GPIO22, Backlight=GPIO23 (PWM via LEDC, timer/channel 0, 5kHz, 10-bit); I2C (touch) — SDA=GPIO18, SCL=GPIO19; Touch — RST=GPIO20, INT=GPIO21. Clock do painel: 80MHz.
- **Pilha de software confirmada**: LVGL **v8.4.0** (não v9) integrado via o componente gerenciado `espressif/esp_lvgl_port` (`^2.5.0`) + `espressif/esp_lcd_touch` (`^1.1.2`), que já cuidam do `lv_disp_drv`/indev internamente (`lvgl_port_init`, `lvgl_port_add_disp`, `lvgl_port_add_touch`, `lvgl_port_lock`/`lvgl_port_unlock`) — portanto `firmware/main/ui/ui_common.c` não implementa mais o flush callback manualmente.
- **GPIOs de HX711 e servo (não fazem parte do demo oficial, que não tem célula de carga nem servo)**: escolhidos como GPIO6/GPIO7 (HX711 clock/data) e GPIO10 (servo PWM) por não colidirem com os pinos confirmados acima; **ainda não confirmados contra o esquemático oficial** (`ESP32-C6-Touch-LCD-1.47-Schematic.pdf`) — ajustar se necessário ao montar o hardware real.
- **Conflito de recurso evitado**: o backlight do BSP oficial já usa `LEDC_TIMER_0`/`LEDC_CHANNEL_0` (`LEDC_LOW_SPEED_MODE`); `servo_control.c` foi implementado usando `LEDC_TIMER_1`/`LEDC_CHANNEL_1` para não conflitar.

**Lição aprendida**: uma pasta de demo local apontada inicialmente pelo usuário (`ESP32-C6-LCD-1.47-Test`, sem "Touch" no nome, de `wiki.waveshare.com`) era de um **produto Waveshare diferente** — display ST7789T, sem nenhum código de touch. Os pinos e o driver extraídos dessa pasta foram descartados. Sempre confirmar o nome exato do produto (tabela "Parameters" em docs.waveshare.com) antes de reutilizar pinos/drivers de um demo.

**Alternatives considered**: Escrever um driver de display/touch do zero via `esp_lcd_panel`/leitura I2C manual sem se basear no BSP oficial — rejeitado por maior risco/esforço sem benefício, já que o BSP oficial já resolve a inicialização e o mapeamento de pinos corretos para o chip JD9853 + AXS5106L específicos desta placa.

## 3. Leitura da célula de carga: driver HX711

**Decision**: Implementar um componente ESP-IDF customizado (`components/hx711/`) com leitura bit-banged (GPIO clock + data, sem biblioteca de terceiros), rodando em uma tarefa FreeRTOS dedicada de prioridade alta.

**Rationale**: Não há um componente HX711 oficial mantido pela Espressif no ESP Component Registry; a maioria das implementações populares (Arduino `HX711` de bogde, `esphome-hx711`) são portáveis para C puro, mas a leitura do HX711 exige toggling preciso do pino de clock (ciclos de ~1µs) para ler os 24 bits de dados — isso é simples de implementar diretamente com `gpio_set_level`/`esp_rom_delay_us` em uma tarefa de prioridade alta, evitando dependências externas não mantidas oficialmente para ESP-IDF.

**Alternatives considered**: Usar um componente de terceiros via ESP Component Registry (`idf.py add-dependency`) — viável, mas a maioria dos componentes HX711 disponíveis no registry são portas recentes com manutenção incerta; implementar um componente pequeno e próprio (bit-bang) é direto e evita risco de dependência externa quebrar em atualizações do ESP-IDF.

## 4. Controle do servo contínuo digital (PWM)

**Decision**: Usar o periférico LEDC do ESP-IDF (`driver/ledc.h`) para gerar o sinal PWM de 50Hz padrão de servos RC, com largura de pulso mapeada de forma proporcional entre a posição "parado" (tipicamente ~1500µs) e as velocidades mínima/máxima configuráveis (FR-020, FR-023), em ambas as direções de rotação contínua.

**Rationale**: LEDC é gerado por hardware (temporizador dedicado), garantindo um sinal PWM estável e livre de jitter independentemente da carga da CPU (renderização LVGL, leitura do HX711, etc.) — crítico para a suavidade do "slow finish" (FR-006). Servos contínuos digitais aceitam o mesmo protocolo de pulso de 50Hz que servos posicionais comuns, apenas interpretando a largura de pulso como velocidade/direção em vez de posição.

**Alternatives considered**: Geração de PWM via bit-bang em uma tarefa FreeRTOS — rejeitada por introduzir jitter dependente do escalonador, o que compromete a precisão da rampa de desaceleração.

## 5. Persistência de configuração (NVS)

**Decision**: Usar a biblioteca NVS (`nvs_flash`) nativa do ESP-IDF para armazenar: fator de calibração da célula de carga, offset de tara, velocidade mínima e velocidade máxima do servo (FR-022).

**Rationale**: NVS é o mecanismo padrão do ESP-IDF para armazenamento key-value persistente em flash, já com wear-leveling embutido; a frequência de escrita esperada (apenas ao confirmar páginas do fluxo de configuração) é baixíssima, sem risco de desgaste prematuro da flash.

**Alternatives considered**: Sistema de arquivos (`SPIFFS`/`LittleFS`) com arquivo de configuração — desnecessariamente complexo para armazenar 3–4 valores escalares; NVS é mais simples e é o padrão idiomático do ESP-IDF para este caso de uso.

## 6. Interface gráfica touch (LVGL)

**Decision**: LVGL v8.x integrado via `esp_lcd` + a camada de indev (input device) do LVGL para o touch, seguindo o padrão dos exemplos oficiais da Waveshare/Espressif, com 6 telas/páginas lógicas (dosagem principal, modo balança, 3 páginas de configuração, overlay de alerta) implementadas como LVGL screens/objects distintos, alternados programaticamente.

**Rationale**: LVGL é a biblioteca gráfica usada em todos os exemplos oficiais da Waveshare para esta placa (tanto na via Arduino quanto ESP-IDF), o que reduz o risco de incompatibilidade com o driver de display/touch específico da placa. O padrão de múltiplas "páginas" com um valor por página (FR-020, FR-021) mapeia diretamente para múltiplos `lv_obj_t` screens no LVGL, cada um com seus próprios controles +/- e botão de confirmar/avançar.

**Alternatives considered**: Renderização direta (sem framework gráfico), desenhando primitivas na tela via `esp_lcd` — rejeitada por exigir reimplementar do zero widgets de toque (botões +/-, navegação entre páginas) que o LVGL já fornece prontos.

## 7. Estratégia de testes

**Decision**: Testes unitários com o framework Unity nativo do ESP-IDF (`idf.py test`, ou execução host-side via `pytest-embedded`/QEMU quando aplicável) para a lógica pura e determinística: máquina de estados do ciclo de dosagem (transições aguardando → dispensando → finalizando devagar → concluído/erro), cálculo da curva de velocidade do "slow finish" dado peso restante e velocidades min/max configuradas, lógica de detecção de estabilização de leitura (FR-007), e validação de limites de configuração (FR-012, FR-023). Validação end-to-end dependente de hardware real (servo físico, célula de carga, touch) é feita manualmente seguindo `quickstart.md`.

**Rationale**: Componentes de lógica pura (state machine, cálculo de rampa, validação de limites) não dependem de hardware e podem ser testados de forma determinística e rápida. Componentes que dependem fisicamente de sensores/atuadores (leitura real do HX711, rotação real do servo, toques reais na tela) não são efetivamente testáveis em CI sem hardware-in-the-loop, por isso ficam cobertos por um roteiro de validação manual.

**Alternatives considered**: Testes de hardware-in-the-loop automatizados (ex: bancada de testes com peso de referência automatizado) — desproporcional para um projeto pessoal de hobby com um único protótipo; documentado como fora de escopo.

## 8. Estrutura de tarefas FreeRTOS (visão geral)

**Decision**: Três tarefas principais, com prioridades diferenciadas:
1. **Tarefa de controle de dosagem** (prioridade mais alta): lê o HX711, executa a máquina de estados do ciclo de dosagem, e ajusta o PWM do servo via LEDC.
2. **Tarefa de UI/LVGL** (prioridade média): chama `lv_timer_handler()` periodicamente e processa eventos de toque.
3. **Tarefa de persistência/NVS** (prioridade baixa, sob demanda): só executa ao confirmar uma página de configuração.

**Rationale**: Isolar a tarefa de controle da dosagem com prioridade mais alta garante que a leitura de peso e o desligamento do servo nunca sejam atrasados pela renderização da tela, atendendo à exigência de precisão do "slow finish" mesmo sob carga de UI.

**Alternatives considered**: Uma única tarefa cooperativa fazendo tudo em sequência (leitura, controle, UI) — rejeitada por criar acoplamento entre a responsividade da UI e a precisão do controle de peso, especialmente arriscado em um MCU single-core.

## 9. Valores padrão iniciais de configuração (antes de qualquer calibração pelo usuário)

**Decision**: No primeiro boot (ou após um `nvs_flash_erase`), `device_config_load()` aplica e persiste os seguintes valores padrão:

| Campo | Valor padrão |
|---|---|
| `servo_max_speed_pct` | 100 |
| `servo_min_speed_pct` | 20 |
| `calibration_factor` | 1,0 |
| `tare_offset` | 0 |

**Rationale**: A User Story 5 assume explicitamente que a primeira dosagem bem-sucedida (US1/MVP) pode ocorrer "usando valores padrão iniciais", antes de o usuário calibrar a balança ou ajustar as velocidades do servo. `servo_max_speed_pct = 100` garante vazão máxima na fase inicial de dosagem; `servo_min_speed_pct = 20` é um valor conservador acima do piso mínimo de 5% (FR-023), suave o bastante para a finalização lenta sem arriscar ficar tão lento a ponto de disparar o timeout de travamento de 10s (FR-013) em uma primeira execução sem ajuste fino. `calibration_factor = 1,0` e `tare_offset = 0` são neutros (sem calibração aplicada) — o peso exibido só será fisicamente correto após a primeira calibração (FR-014), o que é esperado e documentado como parte do fluxo de configuração inicial (US5).

**Alternatives considered**: Não persistir nenhum valor padrão e exigir que o usuário complete o fluxo de configuração antes da primeira dose — rejeitado por contradizer explicitamente a intenção da User Story 5 de que o MVP (US1) funcione com valores padrão iniciais.
