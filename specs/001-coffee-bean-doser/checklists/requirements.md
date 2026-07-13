# Specification Quality Checklist: Dosador Automático de Grãos de Café (Single Doser)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-07-10
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification

## Notes

- Faixa de peso alvo (5–50 g) e tolerância (±0,3 g) permanecem como suposições razoáveis (ver seção Assumptions do spec.md), já que o usuário não as especificou explicitamente.
- Sessão de clarificação em 2026-07-10 (7 perguntas no total) resolveu: (1) timeout de detecção de travamento/reservatório vazio (10s), (2) mecanismo de controle de velocidade do servo para "slow finish" (PWM proporcional, servo digital), (3) comportamento ao remover o recipiente durante a dosagem (parada imediata + alerta), (4) mecanismo de entrada do peso alvo (stepper +/- travado nos limites), (5) fluxo de recuperação de erro (Start novamente limpa o erro, sem confirmação extra), (6) estabilização da leitura antes de registrar o peso final, (7) piso mínimo (>0%) para a velocidade mínima configurável do servo.
- Escopo ampliado em 2026-07-10 (adendo pós-clarificação, a pedido do usuário): adicionadas User Story 4 (modo balança com tara) e User Story 5 (fluxo de configuração paginado para velocidade mín/máx do servo e calibração), com FR-017 a FR-025 e SC-006/SC-007. Detalhes de unidade de velocidade (percentual 0–100%) e entrada manual do peso de calibração foram definidos como suposições razoáveis, documentadas em Assumptions.
- Todos os edge cases foram revisados e marcados como resolvidos, exceto o tratamento de ruído/filtragem da leitura ao vivo durante a dosagem, deliberadamente deferido para a fase de planejamento (detalhe de algoritmo/implementação, não de requisito de produto).
- Todos os itens do checklist passaram na validação (antes e depois de todas as atualizações — nenhuma regressão).
