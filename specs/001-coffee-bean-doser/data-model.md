# Data Model: Dosador Automático de Grãos de Café (Single Doser)

**Feature**: [spec.md](./spec.md) | **Date**: 2026-07-10

Este documento descreve as entidades de domínio identificadas na especificação, seus campos, estados/transições e regras de validação. Estas entidades são representadas em memória (RAM) durante a execução do firmware; apenas o subconjunto indicado como persistente é salvo em NVS.

## 1. DoseCycle (Ciclo de Dosagem)

Representa uma execução do processo de dispensar grãos até um peso alvo (User Story 1, 2, 3).

| Campo | Tipo | Descrição | Regras de validação |
|---|---|---|---|
| `target_weight_g` | float (0,5g de resolução) | Peso alvo selecionado pelo usuário | 5,0 ≤ valor ≤ 50,0 (FR-012); ajustável somente em incrementos de 0,5g via stepper +/- travado nos limites |
| `current_weight_g` | float | Última leitura de peso (pós-tara) vinda do `weight_reader` | Atualizado continuamente durante `DISPENSING`/`FINISHING` |
| `final_weight_g` | float \| null | Peso final estabilizado, registrado ao concluir a dose | Só é preenchido após o intervalo de estabilização (FR-007); `null` enquanto não concluído |
| `state` | enum `DoseState` | Estado atual do ciclo (ver máquina de estados abaixo) | Ver transições |
| `error_reason` | enum `DoseErrorReason` \| null | Motivo do erro, quando `state == ERROR` | Um de: `STALL_TIMEOUT`, `SENSOR_INVALID`, `CONTAINER_REMOVED` |
| `stall_timer_ms` | uint32 | Tempo decorrido sem aumento perceptível de peso enquanto ativo | Reinicia a cada aumento perceptível de peso; dispara erro `STALL_TIMEOUT` aos 10000ms (FR-013) |

### Máquina de estados `DoseState`

```text
IDLE ── (Start pressionado, peso alvo válido) ──► DISPENSING
DISPENSING ── (peso restante pequeno) ──► FINISHING
FINISHING ── (peso atingido + estabilização concluída) ──► DONE
DISPENSING/FINISHING ── (stall 10s | leitura inválida | queda abrupta de peso) ──► ERROR
DONE ── (Start pressionado novamente) ──► DISPENSING   (nova dose; FR-008)
ERROR ── (Start pressionado novamente) ──► DISPENSING   (limpa erro automaticamente; FR-008)
```

- `IDLE`: aguardando o usuário selecionar peso e pressionar "Start". Tara é realizada ao sair de `IDLE`/`DONE`/`ERROR` para `DISPENSING` (FR-011).
- `DISPENSING`: servo na velocidade máxima configurada; peso restante grande.
- `FINISHING`: servo reduzindo progressivamente para a velocidade mínima configurada conforme o peso se aproxima do alvo (FR-006).
- `DONE`: servo parado, peso final estabilizado exibido (FR-007, FR-010).
- `ERROR`: servo parado imediatamente; alerta exibido; limpo apenas ao pressionar "Start" novamente (FR-008, FR-013, FR-016).

**Invariantes**:
- Nunca há mais de um `DoseCycle` ativo simultaneamente (FR-009).
- `target_weight_g` não pode ser alterado enquanto `state ∈ {DISPENSING, FINISHING}` (FR-015).
- Acesso ao modo balança e ao fluxo de configuração é bloqueado enquanto `state ∈ {DISPENSING, FINISHING}` (FR-024).

## 2. DeviceConfiguration (Configuração do Dispositivo) — persistente em NVS

| Campo | Tipo | Descrição | Regras de validação |
|---|---|---|---|
| `calibration_factor` | float | Fator de conversão de contagens brutas do HX711 para gramas | Calculado a partir do peso de referência informado pelo usuário durante a calibração (FR-014) |
| `tare_offset` | int32 | Offset de contagens brutas correspondente ao zero da balança | Recalculado a cada tara (FR-011, FR-018) |
| `servo_min_speed_pct` | uint8 (0–100) | Velocidade mínima do servo (fase de finalização lenta) | 5 ≤ valor ≤ 100 (piso mínimo, FR-023); deve ser < `servo_max_speed_pct` |
| `servo_max_speed_pct` | uint8 (0–100) | Velocidade máxima do servo (fase inicial de dosagem) | 0 ≤ valor ≤ 100; deve ser > `servo_min_speed_pct` |
| `target_weight_min_g` / `target_weight_max_g` | float | Limites da faixa de peso alvo selecionável | Fixos em 5,0 / 50,0 nesta versão (ver Assumptions do spec.md) |

**Persistência**: gravado em NVS somente ao confirmar cada página do fluxo de configuração (FR-021, FR-022) ou ao concluir uma calibração; alterações não confirmadas em páginas ainda não confirmadas são descartadas ao cancelar o fluxo (FR-025).

## 3. ScaleModeState (Modo Balança) — não persistente

| Campo | Tipo | Descrição |
|---|---|---|
| `active` | bool | Indica se o modo balança está ativo (independente do `DoseCycle`) |
| `displayed_weight_g` | float | Peso ao vivo exibido, relativo ao último ponto de tara do modo balança |

**Regras**: só pode ficar `active = true` quando `DoseCycle.state ∈ {IDLE, DONE, ERROR}` (FR-024); pressionar "Tara" (FR-018) redefine o ponto zero local sem afetar `DeviceConfiguration.tare_offset` usado pela dosagem.

## 4. ConfigFlowState (Fluxo de Configuração Paginado) — não persistente

| Campo | Tipo | Descrição |
|---|---|---|
| `active` | bool | Indica se o fluxo de configuração está em andamento |
| `current_page` | enum `ConfigPage` (`MIN_SPEED`, `MAX_SPEED`, `CALIBRATION`) | Página atualmente exibida |
| `pending_values` | struct (mesmos campos de `DeviceConfiguration` relevantes) | Valores ainda não confirmados/gravados em NVS |

**Regras**: ao confirmar uma página, o valor correspondente em `pending_values` é validado (FR-023) e persistido incrementalmente; ao cancelar antes de concluir todas as páginas, `pending_values` é descartado sem gravar em NVS (FR-025); só pode ficar `active = true` quando `DoseCycle.state ∈ {IDLE, DONE, ERROR}` (FR-024).
