---

description: "Task list template for feature implementation"
---

# Tasks: Dosador Automático de Grãos de Café (Single Doser)

**Input**: Design documents from `/specs/001-coffee-bean-doser/`

**Prerequisites**: [plan.md](./plan.md) (required), [spec.md](./spec.md) (required for user stories), [research.md](./research.md), [data-model.md](./data-model.md), [contracts/](./contracts)

**Tests**: Testes unitários são incluídos para a lógica pura testável sem hardware (máquina de estados, cálculo de rampa do servo, estabilização de leitura, validação de limites de configuração), conforme decidido em [research.md](./research.md) §7. Validação end-to-end dependente de hardware é feita manualmente via [quickstart.md](./quickstart.md), não como tarefas automatizadas.

**Organization**: Tasks are grouped by user story (spec.md) to enable independent implementation and testing of each story.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (US1–US5)
- Include exact file paths in descriptions

## Path Conventions

Projeto único de firmware ESP-IDF (ver *Project Structure* em [plan.md](./plan.md)):

- `firmware/main/` — código da aplicação (módulos de lógica + UI)
- `firmware/components/hx711/` — driver customizado do HX711
- `firmware/test/` — projeto ESP-IDF standalone do app de testes Unity (fontes em `firmware/test/main/`)

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Inicialização do projeto ESP-IDF e estrutura básica

- [X] T001 Criar esqueleto do projeto ESP-IDF em `firmware/` (`CMakeLists.txt` raiz, `sdkconfig.defaults`, `partitions.csv`, `main/CMakeLists.txt`) conforme *Project Structure* em [plan.md](./plan.md)
- [ ] T002 [P] Configurar o alvo do projeto para `esp32c6` (`idf.py set-target esp32c6`) e validar que o ESP-IDF instalado é v5.3+ conforme requisito da placa — **requer ESP-IDF instalado localmente; não disponível neste ambiente, ver Completion Report**
- [X] T003 [P] Criar esqueleto do componente `firmware/components/hx711/` (`CMakeLists.txt`, `include/hx711.h` inicial)
- [X] T004 [P] Criar esqueleto do app de testes Unity em `firmware/test/CMakeLists.txt`
- [X] T005 [P] Adicionar `.clang-format` para padronizar estilo do código C em `firmware/`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Camada de abstração de hardware/persistência que TODAS as user stories dependem (leitura de peso, controle do servo, configuração persistente, inicialização de display/touch e das tarefas FreeRTOS)

**⚠️ CRITICAL**: Nenhuma user story pode começar antes desta fase estar completa

- [X] T006 Implementar o módulo `device_config` (NVS) — carregar/salvar `calibration_factor`, `tare_offset`, `servo_min_speed_pct`, `servo_max_speed_pct`, aplicando os valores padrão definidos em [research.md](./research.md) §9 (`servo_max_speed_pct=100`, `servo_min_speed_pct=20`, `calibration_factor=1,0`, `tare_offset=0`) quando não houver configuração prévia na NVS, e validação de limites (piso >0% e min < max, FR-023) — conforme [contracts/device_config.h](./contracts/device_config.h) — em `firmware/main/device_config.c` e `firmware/main/device_config.h`
- [X] T007 [P] Teste unitário da validação `device_config_set_servo_speed_limits` (rejeita min ≥ max e min < piso mínimo, FR-023) em `firmware/test/main/test_device_config.c`
- [X] T008 Implementar o driver bit-banged do HX711 (leitura dos 24 bits via GPIO clock/data) em `firmware/components/hx711/hx711.c`
- [X] T009 [P] Implementar o módulo `weight_reader` (envolve o driver HX711 + `device_config`; expõe `get_grams`, `is_valid`, `is_stable`, `tare`, `calibrate`, incluindo a janela de estabilização de leitura usada em FR-007) conforme [contracts/weight_reader.h](./contracts/weight_reader.h) — em `firmware/main/weight_reader.c` e `firmware/main/weight_reader.h`
- [X] T010 [P] Teste unitário da lógica de detecção de estabilização de leitura (`weight_reader_is_stable`) em `firmware/test/main/test_weight_stability.c`
- [X] T011 [P] Implementar o módulo `servo_control` (inicialização do LEDC a 50Hz, `set_speed_percent`, `stop`, e a função pura `compute_ramp_speed_percent` do "slow finish") conforme [contracts/servo_control.h](./contracts/servo_control.h) — em `firmware/main/servo_control.c` e `firmware/main/servo_control.h`
- [X] T012 [P] Teste unitário da curva de rampa `servo_control_compute_ramp_speed_percent` (velocidade decresce de max para min conforme peso restante diminui) em `firmware/test/main/test_servo_ramp.c`
- [X] T013 Inicializar display + touch (BSP oficial Waveshare vendorizado: `bsp_i2c_init`, `bsp_spi_init`, `bsp_display_init` com o driver JD9853, `bsp_touch_init` com o driver AXS5106L, registrados no LVGL v8.4 via `esp_lvgl_port`) em `firmware/main/ui/ui_common.c` e `firmware/main/ui/ui_common.h` — **pinos e drivers confirmados a partir do demo oficial ESP-IDF correto (`ESP32-C6-Touch-LCD-1.47-Demo.zip`, projeto `03_lvgl_example`), fornecido pelo usuário; componentes `esp_bsp`, `esp_lcd_jd9853`, `esp_lcd_touch_axs5106` vendorizados em `firmware/components/`. Pinos do HX711/servo permanecem não confirmados contra o esquemático, ver Completion Report**
- [X] T014 Criar o esqueleto das tarefas FreeRTOS em `firmware/main/main.c`: tarefa de controle de dosagem (prioridade alta, lê peso e aciona servo) e tarefa de UI (prioridade média, chama `lv_timer_handler`), conforme research.md §8

**Checkpoint**: Fundação pronta — a implementação das user stories pode começar

---

## Phase 3: User Story 1 - Dosar uma porção de grãos com peso alvo (Priority: P1) 🎯 MVP

**Goal**: Selecionar um peso alvo (inicialmente um valor padrão fixo; o ajuste interativo completo vem na US2) e, ao pressionar "Start", dispensar automaticamente até esse peso, com finalização lenta e parada automática.

**Independent Test**: Com um recipiente vazio na balança, pressionar "Start" com o peso alvo padrão e verificar que o servo dispensa, reduz a velocidade perto do alvo, para automaticamente e exibe o peso final estabilizado.

### Tests for User Story 1 ⚠️

- [X] T015 [P] [US1] Teste unitário do caminho feliz da máquina de estados do `dose_cycle` (IDLE → DISPENSING → FINISHING → DONE; tara ao iniciar; estabilização antes de DONE) em `firmware/test/main/test_dose_cycle.c`

### Implementation for User Story 1

- [X] T016 [US1] Implementar o módulo `dose_cycle` — máquina de estados do caminho feliz (`init`, `start`, `tick`, `get_state`, `get_current_weight_g`, `get_final_weight_g`), incluindo tara automática ao iniciar (FR-011), bloqueio de novo start durante dose ativa (FR-009), e transição para DONE somente após estabilização da leitura (FR-007) — conforme [contracts/dose_cycle.h](./contracts/dose_cycle.h) — em `firmware/main/dose_cycle.c` e `firmware/main/dose_cycle.h` (depende de T006, T009, T011)
- [X] T017 [US1] Conectar `dose_cycle` à tarefa de controle: a cada amostra de `weight_reader_get_grams`, chamar `dose_cycle_tick` e aplicar a saída em `servo_control_set_speed_percent` (FR-004, FR-005, FR-006) em `firmware/main/main.c`
- [X] T018 [US1] Implementar `ui_dose_screen` (LVGL): exibição do peso alvo, peso atual ao vivo, botão "Start", e exibição do peso final + diferença ao concluir (FR-002, FR-003, FR-010) em `firmware/main/ui/ui_dose_screen.c` e `firmware/main/ui/ui_dose_screen.h`
- [X] T019 [US1] Integrar `ui_dose_screen` com `dose_cycle` (botão Start chama `dose_cycle_start`; atualização periódica da tela a partir de `dose_cycle_get_state`/`get_current_weight_g`/`get_final_weight_g`) (FR-008 caminho feliz) em `firmware/main/main.c`

**Checkpoint**: User Story 1 funcional e testável de forma independente (com peso alvo padrão fixo)

---

## Phase 4: User Story 2 - Selecionar e ajustar o peso alvo pela tela touch (Priority: P2)

**Goal**: Permitir ajustar o peso alvo via botões +/- na tela, travados entre 5g e 50g em passos de 0,5g, ignorando alterações durante uma dose ativa.

**Independent Test**: Sem iniciar dosagem, tocar nos controles +/- e verificar que o valor muda em passos de 0,5g e trava nos limites de 5g/50g; durante uma dose ativa, verificar que o ajuste é ignorado.

### Tests for User Story 2 ⚠️

- [X] T020 [P] [US2] Teste unitário do travamento de `target_weight_g` na faixa [5,0 ; 50,0] em passos de 0,5g e do bloqueio de alteração durante DISPENSING/FINISHING (FR-012, FR-015) em `firmware/test/main/test_dose_cycle.c`

### Implementation for User Story 2

- [X] T021 [US2] Implementar o guard de `dose_cycle_set_target_weight_g` (no-op durante DISPENSING/FINISHING, FR-015) em `firmware/main/dose_cycle.c`
- [X] T022 [US2] Implementar o controle +/- de peso alvo em `ui_dose_screen`, travado em 5g/50g com passos de 0,5g (FR-001, FR-012) em `firmware/main/ui/ui_dose_screen.c`

**Checkpoint**: User Stories 1 e 2 funcionais de forma independente

---

## Phase 5: User Story 3 - Recuperar de erros e reiniciar com segurança (Priority: P3)

**Goal**: Detectar travamento/reservatório vazio (10s sem aumento de peso), leitura inválida do sensor, e remoção do recipiente (queda abrupta de peso), parando o dispenser e alertando o usuário; permitir reiniciar apenas pressionando "Start" novamente.

**Independent Test**: Bloquear fisicamente a saída do dispenser durante uma dose e verificar que o sistema para e alerta após 10s; remover o recipiente durante uma dose e verificar parada imediata com alerta; em ambos os casos, verificar que pressionar "Start" novamente limpa o erro e inicia uma nova dose.

### Tests for User Story 3 ⚠️

- [X] T023 [P] [US3] Teste unitário da transição para ERROR por timeout de travamento (10s sem aumento perceptível de peso, FR-013) em `firmware/test/main/test_dose_cycle.c`
- [X] T024 [P] [US3] Teste unitário da transição para ERROR por remoção do recipiente (queda abrupta de peso para próximo de zero, FR-016) em `firmware/test/main/test_dose_cycle.c`

### Implementation for User Story 3

- [X] T025 [US3] Implementar o rastreamento de `stall_timer_ms` e as transições para ERROR (`STALL_TIMEOUT`, `SENSOR_INVALID`) em `dose_cycle_tick` (FR-013) em `firmware/main/dose_cycle.c`
- [X] T026 [US3] Implementar a detecção de `CONTAINER_REMOVED` (queda abrupta de peso) em `dose_cycle_tick` (FR-016) em `firmware/main/dose_cycle.c`
- [X] T027 [US3] Implementar `ui_alert` (overlay de alerta exibindo o motivo do erro, sem exigir toque de reconhecimento — limpo automaticamente ao pressionar "Start" novamente, FR-008) em `firmware/main/ui/ui_alert.c` e `firmware/main/ui/ui_alert.h`

**Checkpoint**: User Stories 1, 2 e 3 funcionais de forma independente

---

## Phase 6: User Story 4 - Usar o dispositivo como balança comum (Priority: P2)

**Goal**: Modo balança independente do fluxo de dosagem, com peso ao vivo e botão de tara, bloqueado durante uma dose ativa.

**Independent Test**: Selecionar "modo balança", colocar um objeto qualquer, verificar peso ao vivo sem acionar o servo; pressionar "Tara" e verificar que zera; sair e voltar à tela principal sem alterar o peso alvo configurado.

### Tests for User Story 4 ⚠️

- [X] T028 [P] [US4] Teste unitário do bloqueio de entrada no modo balança enquanto `dose_cycle` está em DISPENSING/FINISHING (FR-024) em `firmware/test/main/test_scale_mode.c`

### Implementation for User Story 4

- [X] T029 [US4] Implementar o módulo `scale_mode` (`active`, `displayed_weight_g` relativo ao último ponto de tara local) conforme `ScaleModeState` em [data-model.md](./data-model.md) (FR-017, FR-018, FR-019) em `firmware/main/scale_mode.c` e `firmware/main/scale_mode.h`
- [X] T030 [US4] Implementar `ui_scale_screen` (LVGL): peso ao vivo, botão "Tara", controle de saída (FR-017, FR-018, FR-019) em `firmware/main/ui/ui_scale_screen.c` e `firmware/main/ui/ui_scale_screen.h`
- [X] T031 [US4] Adicionar o ponto de entrada "modo balança" no menu principal de `ui_dose_screen`, bloqueado enquanto uma dose estiver ativa (FR-024) em `firmware/main/ui/ui_dose_screen.c`

**Checkpoint**: User Stories 1, 2, 3 e 4 funcionais de forma independente

---

## Phase 7: User Story 5 - Configurar limites do servo e calibrar a balança (Priority: P3)

**Goal**: Fluxo de configuração paginado (uma página por valor) para velocidade mínima/máxima do servo e calibração da célula de carga, com persistência em NVS e descarte de alterações não confirmadas ao cancelar.

**Independent Test**: Abrir "Configurações", navegar pelas 3 páginas, ajustar e confirmar cada valor, verificar persistência após reiniciar o dispositivo; repetir e cancelar no meio do fluxo, verificando que nada é salvo.

### Tests for User Story 5 ⚠️

- [X] T032 [P] [US5] Teste unitário da sequência de páginas do `config_flow`, do descarte de `pending_values` ao cancelar (FR-025), e do bloqueio de entrada no fluxo de configuração enquanto `dose_cycle` está em DISPENSING/FINISHING (FR-024, mesmo padrão de gate validado para o modo balança em T028) em `firmware/test/main/test_config_flow.c`

### Implementation for User Story 5

- [X] T033 [US5] Implementar o módulo `config_flow` (`ConfigFlowState`: `active`, `current_page`, `pending_values`; navegar/confirmar/cancelar) conforme [data-model.md](./data-model.md) (FR-020, FR-021, FR-025) em `firmware/main/config_flow.c` e `firmware/main/config_flow.h`
- [X] T034 [US5] Implementar `ui_config_pages` (LVGL): 3 páginas ("Velocidade Mínima", "Velocidade Máxima", "Calibração da Balança") com controles +/- e confirmação/avanço (FR-020, FR-021) em `firmware/main/ui/ui_config_pages.c` e `firmware/main/ui/ui_config_pages.h`
- [X] T035 [US5] Conectar a página de calibração a `weight_reader_calibrate` e `device_config_set_calibration_factor`, usando o peso de referência informado pelo usuário (FR-014) em `firmware/main/ui/ui_config_pages.c`
- [X] T036 [US5] Conectar as páginas de velocidade mín/máx a `device_config_set_servo_speed_limits`, exibindo feedback quando a combinação é rejeitada (FR-023) em `firmware/main/ui/ui_config_pages.c`
- [X] T037 [US5] Adicionar o ponto de entrada "Configurações" no menu principal de `ui_dose_screen`, bloqueado enquanto uma dose estiver ativa (FR-024) em `firmware/main/ui/ui_dose_screen.c`

**Checkpoint**: Todas as 5 user stories funcionais de forma independente

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Validação final e qualidade geral do firmware

- [ ] T038 [P] Executar toda a validação manual de [quickstart.md](./quickstart.md) no hardware real (5 cenários + critérios SC-001 a SC-007) — **requer hardware físico; não disponível neste ambiente, ver Completion Report**
- [X] T039 [P] Adicionar logging (`ESP_LOGI`/`ESP_LOGW`/`ESP_LOGE`) em `dose_cycle`, `weight_reader` e `servo_control` para depuração em campo
- [X] T040 Revisão final de código: remover código morto/comentado e validar que não há TODOs pendentes em `firmware/`
- [X] T041 [P] Criar `firmware/README.md` com instruções de build/flash espelhando [quickstart.md](./quickstart.md)

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: Sem dependências — pode começar imediatamente
- **Foundational (Phase 2)**: Depende da conclusão do Setup — BLOQUEIA todas as user stories
- **User Stories (Phase 3+)**: Todas dependem da conclusão da fase Foundational
  - US1 (P1) é o MVP e deve ser implementada primeiro
  - US2, US3 dependem de `dose_cycle` (criado em US1) para estender a máquina de estados — implementar em ordem (US1 → US2 → US3)
  - US4 depende apenas da fase Foundational (`weight_reader`) e de `dose_cycle_get_state` (US1) para o gate de bloqueio — pode ser feita em paralelo com US2/US3 por outra pessoa
  - US5 depende apenas da fase Foundational (`device_config`, `servo_control`, `weight_reader`) e de `dose_cycle_get_state` (US1) para o gate de bloqueio — pode ser feita em paralelo com US2/US3/US4
- **Polish (Final Phase)**: Depende de todas as user stories desejadas estarem completas

### User Story Dependencies

- **US1 (P1)**: Depende apenas da fase Foundational
- **US2 (P2)**: Estende o `dose_cycle` criado em US1 (mesmo arquivo `dose_cycle.c`) — implementar após US1
- **US3 (P3)**: Estende o `dose_cycle` criado em US1 (mesmo arquivo `dose_cycle.c`) — implementar após US1 (pode ser em paralelo com US2 por pessoas diferentes, com cuidado de merge no mesmo arquivo)
- **US4 (P2)**: Depende apenas da Foundational + leitura do estado de US1 (`dose_cycle_get_state`) — independente de US2/US3
- **US5 (P3)**: Depende apenas da Foundational + leitura do estado de US1 (`dose_cycle_get_state`) — independente de US2/US3/US4

### Within Each User Story

- Testes (quando incluídos) devem ser escritos e falhar antes da implementação
- Módulos de lógica antes da integração com a tarefa de controle
- Integração com a tarefa de controle antes da UI
- História completa antes de avançar para a próxima prioridade (ou em paralelo, respeitando as dependências acima)

### Parallel Opportunities

- Todas as tarefas de Setup marcadas [P] podem rodar em paralelo
- Dentro da Foundational: T007/T009/T010/T011/T012 podem rodar em paralelo entre si após T006/T008 (que são pré-requisitos diretos)
- Após a Foundational, US1 deve ser feita primeiro (é a base do MVP); depois disso, US4 e US5 podem começar em paralelo com US2/US3 por pessoas diferentes
- Testes de uma mesma user story marcados [P] podem rodar em paralelo

---

## Parallel Example: Foundational Phase

```bash
# Após T006 (device_config) e T008 (driver HX711) concluídos, rodar em paralelo:
Task: "Unit test device_config_set_servo_speed_limits validation in firmware/test/test_device_config.c"
Task: "Implement weight_reader module in firmware/main/weight_reader.c"
Task: "Unit test weight_reader stability detection in firmware/test/test_weight_stability.c"
Task: "Implement servo_control module in firmware/main/servo_control.c"
Task: "Unit test servo_control ramp curve in firmware/test/test_servo_ramp.c"
```

## Parallel Example: User Story 1

```bash
# T015 (teste) pode ser escrito em paralelo com o planejamento de T016-T019,
# mas deve FALHAR antes de T016 ser implementada:
Task: "Unit test dose_cycle happy-path transitions in firmware/test/test_dose_cycle.c"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Completar Phase 1: Setup
2. Completar Phase 2: Foundational (CRÍTICO — bloqueia todas as user stories)
3. Completar Phase 3: User Story 1
4. **PARAR e VALIDAR**: testar User Story 1 de forma independente (peso alvo fixo, dosagem completa funcionando)
5. Este é o MVP demonstrável: dosagem automática com finalização lenta

### Incremental Delivery

1. Setup + Foundational → Fundação pronta
2. + User Story 1 → Testar independentemente → MVP demonstrável
3. + User Story 2 → Testar independentemente → Peso alvo ajustável
4. + User Story 3 → Testar independentemente → Recuperação de erros
5. + User Story 4 → Testar independentemente → Modo balança
6. + User Story 5 → Testar independentemente → Configuração completa
7. Cada história agrega valor sem quebrar as anteriores

### Parallel Team Strategy

Com múltiplos desenvolvedores:

1. Equipe completa Setup + Foundational juntos
2. Um desenvolvedor completa User Story 1 (bloqueia US2/US3, que dependem do `dose_cycle`)
3. Após US1 pronta:
   - Desenvolvedor A: User Story 2 (ajuste de peso) e depois User Story 3 (erros) — mesmo arquivo `dose_cycle.c`
   - Desenvolvedor B: User Story 4 (modo balança) — arquivos independentes
   - Desenvolvedor C: User Story 5 (configuração) — arquivos independentes
4. Histórias completam e se integram de forma independente

---

## Notes

- [P] tasks = arquivos diferentes, sem dependências entre si
- [Story] label mapeia a tarefa para a user story correspondente, para rastreabilidade
- US2 e US3 compartilham o arquivo `firmware/main/dose_cycle.c` com US1 — não são [P] entre si
- Verificar que os testes falham antes de implementar
- Fazer commit após cada tarefa ou grupo lógico de tarefas
- Parar em qualquer checkpoint para validar a história de forma independente
- Evitar: tarefas vagas, conflitos no mesmo arquivo entre tarefas [P], dependências entre histórias que quebrem a independência
