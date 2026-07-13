# Implementation Plan: Dosador Automático de Grãos de Café (Single Doser)

**Branch**: `001-coffee-bean-doser` | **Date**: 2026-07-10 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/001-coffee-bean-doser/spec.md`

**Note**: This template is filled in by the `/speckit.plan` command. See `.specify/templates/plan-template.md` for the execution workflow.

## Summary

Firmware embarcado para um dosador automático de grãos de café single-doser. O usuário seleciona um peso alvo (5–50g) e pressiona "Start" na tela touch; o firmware aciona um servo contínuo digital (via PWM proporcional) para girar a engrenagem do dispenser, monitora o peso em tempo real através de uma célula de carga + HX711, reduz progressivamente a velocidade do servo perto do alvo ("slow finish") e para automaticamente dentro da tolerância (±0,3g), com estabilização da leitura antes de registrar o peso final. O firmware também oferece um modo balança independente (com tara) e um fluxo de configuração paginado (velocidade mínima/máxima do servo e calibração da célula de carga). Abordagem técnica: ESP-IDF nativo em C, rodando em um ESP32-C6 (Waveshare ESP32-C6-Touch-LCD-1.47), com LVGL para a interface touch, LEDC para geração de PWM do servo, um driver bit-banged para o HX711, e NVS para persistir configurações.

## Technical Context

**Language/Version**: C (ESP-IDF v5.5.0+, requisito mínimo confirmado pela documentação oficial da placa em docs.waveshare.com/ESP32-C6-Touch-LCD-1.47), FreeRTOS como RTOS subjacente.

**Primary Dependencies**: ESP-IDF (esp_lcd, esp_timer, driver/ledc, nvs_flash), LVGL v8.x (UI touch, conforme demos oficiais da Waveshare para esta placa), driver HX711 bit-banged (componente customizado ou vendorizado, já que não há driver oficial no ESP Component Registry mantido pela Espressif), driver de display JD9853 e driver de touch capacitivo AXS5106L (ambos confirmados pela tabela de Parâmetros oficial da placa — ver research.md).

**Storage**: NVS (Non-Volatile Storage, partição flash key-value nativa do ESP-IDF) para persistir fator de calibração da célula de carga, offset de tara e velocidades mínima/máxima do servo (FR-022).

**Testing**: Testes unitários com o framework Unity do ESP-IDF (`idf.py test`), como abordagem primária, cobrindo lógica pura e testável sem hardware: máquina de estados do ciclo de dosagem, cálculo da curva de desaceleração (slow-finish), lógica de estabilização de leitura, validação de limites de configuração (min/max do servo), sequenciamento do fluxo de configuração e do modo balança. `pytest-embedded` pode ser usado opcionalmente para execução host-side desses mesmos testes, mas não é uma dependência obrigatória. Validação end-to-end com hardware real é feita manualmente via quickstart.md (não é possível automatizar totalmente testes que dependem do servo físico e da célula de carga).

**Target Platform**: ESP32-C6 (RISC-V single-core, Wi-Fi/Bluetooth LE/Zigbee/Thread), placa Waveshare ESP32-C6-Touch-LCD-1.47 (display IPS 1.47" 172×320 SPI + touch, GPIOs expostos para I2C/HX711 e PWM/servo).

**Project Type**: Firmware embarcado single-project (projeto ESP-IDF baseado em componentes, sem frontend/backend separados).

**Performance Goals**: Amostragem do HX711 na taxa nativa do módulo (10 Hz, salvo configuração de RATE diferente) com decisões de controle (redução de velocidade, parada) reagindo dentro de 1–2 ciclos de amostragem; interface touch (LVGL) respondendo a toques em menos de 100ms percebidos pelo usuário, sem bloquear a tarefa de controle de dosagem.

**Constraints**: ESP32-C6 é single-core — a tarefa de controle da dosagem (leitura de peso + PWM do servo) deve rodar em uma tarefa FreeRTOS de prioridade mais alta que a tarefa de renderização LVGL, para que a UI nunca atrase o desligamento do servo perto do peso alvo; geração do PWM do servo deve usar o periférico LEDC (hardware) e não bit-banging, para evitar jitter causado por outras tarefas; escritas na NVS devem ser pouco frequentes (apenas ao confirmar páginas de configuração), respeitando o desgaste da flash.

**Scale/Scope**: Dispositivo único, single-user,~6 telas (dosagem principal, modo balança, 3 páginas de configuração — velocidade mínima, velocidade máxima, calibração —, e overlay de alerta/erro); sem conectividade de rede exigida por esta feature (Wi-Fi da placa não é usado pelos requisitos atuais).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

O arquivo `.specify/memory/constitution.md` deste repositório ainda é o template padrão não preenchido (placeholders como `[PRINCIPLE_1_NAME]`), ou seja, nenhum princípio de constituição foi ratificado para este projeto. Não há gates constitucionais específicos a verificar nesta etapa. Caso uma constituição seja adotada futuramente, este plano deve ser reavaliado contra ela.

## Project Structure

### Documentation (this feature)

```text
specs/001-coffee-bean-doser/
├── plan.md              # This file (/speckit.plan command output)
├── research.md          # Phase 0 output (/speckit.plan command)
├── data-model.md        # Phase 1 output (/speckit.plan command)
├── quickstart.md        # Phase 1 output (/speckit.plan command)
├── contracts/           # Phase 1 output (/speckit.plan command)
└── tasks.md             # Phase 2 output (/speckit.tasks command - NOT created by /speckit.plan)
```

### Source Code (repository root)

Projeto ESP-IDF nativo (baseado em componentes), estrutura única (não há frontend/backend separados — é um único firmware embarcado):

```text
firmware/
├── CMakeLists.txt
├── sdkconfig.defaults
├── partitions.csv
├── main/
│   ├── CMakeLists.txt
│   ├── main.c                  # app_main: inicializa periféricos e tarefas FreeRTOS
│   ├── dose_cycle.{c,h}        # Máquina de estados do ciclo de dosagem (FR-001 a FR-016)
│   ├── scale_mode.{c,h}        # Modo balança independente + tara (FR-017 a FR-019)
│   ├── config_flow.{c,h}       # Fluxo de configuração paginado (FR-020, FR-021, FR-025)
│   ├── servo_control.{c,h}     # Geração de PWM (LEDC) e rampa de velocidade min/max (FR-004, FR-006, FR-023)
│   ├── weight_reader.{c,h}     # Leitura/filtragem/estabilização do HX711 (FR-005, FR-007, FR-013)
│   ├── device_config.{c,h}     # Wrapper de persistência NVS (calibração, tara, min/max servo) (FR-022)
│   └── ui/
│       ├── ui_dose_screen.{c,h}    # Tela principal: peso alvo, start, peso ao vivo (FR-001..003, FR-008..010, FR-012, FR-015)
│       ├── ui_scale_screen.{c,h}   # Tela de modo balança (FR-017..019)
│       ├── ui_config_pages.{c,h}   # Páginas de configuração (FR-020, FR-021)
│       └── ui_alert.{c,h}          # Overlay de alerta/erro (FR-013, FR-016)
├── components/
│   ├── hx711/                  # Componente vendorizado/custom do driver HX711 (bit-bang GPIO)
│   │   ├── CMakeLists.txt
│   │   ├── include/hx711.h
│   │   └── hx711.c
│   ├── esp_bsp/                 # BSP oficial Waveshare vendorizado (bsp_i2c, bsp_spi, bsp_display, bsp_touch)
│   ├── esp_lcd_jd9853/           # Driver oficial do painel JD9853 (vendorizado)
│   └── esp_lcd_touch_axs5106/    # Driver oficial do touch AXS5106L (vendorizado)
└── test/
    ├── CMakeLists.txt           # Projeto ESP-IDF standalone do app de testes Unity
    ├── sdkconfig.defaults
    └── main/
        ├── CMakeLists.txt       # Compila os test_*.c + reusa os .c puros de ../../main/
        ├── test_dose_cycle.c
        ├── test_servo_ramp.c
        ├── test_weight_stability.c
        ├── test_device_config.c     # Validação de limites de velocidade min/max (FR-023)
        ├── test_scale_mode.c        # Bloqueio de acesso ao modo balança durante dose ativa (FR-024)
        └── test_config_flow.c       # Sequenciamento de páginas e descarte ao cancelar (FR-025)
```

**Structure Decision**: Projeto único de firmware ESP-IDF (`firmware/`) baseado em componentes, seguindo a convenção padrão do ESP-IDF (`main/` + `components/` + `test/`). Não se aplicam as opções de "web application" ou "mobile + API" do template, pois não há backend/frontend nem app móvel — apenas firmware embarcado com UI local (LVGL) na própria tela touch do dispositivo.

## Complexity Tracking

> Não há violações do Constitution Check a justificar (nenhuma constituição ratificada — ver seção acima). Esta seção fica vazia.
