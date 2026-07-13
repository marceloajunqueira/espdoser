# Quickstart: Dosador Automático de Grãos de Café (Single Doser)

**Feature**: [spec.md](./spec.md) | **Plan**: [plan.md](./plan.md)

Este guia descreve como compilar, gravar e validar manualmente o firmware no hardware real. Não substitui os testes unitários automatizados (ver [research.md](./research.md), seção 7) — cobre os cenários que dependem fisicamente do servo, da célula de carga e da tela touch.

## Pré-requisitos

- ESP-IDF v5.3.1 ou superior instalado (via VS Code + extensão Espressif IDF, ou linha de comando `install.ps1`/`export.ps1`).
- Hardware montado: Waveshare ESP32-C6-Touch-LCD-1.47, servo contínuo digital 20kg conectado a um pino PWM livre, célula de carga + HX711 conectados a dois GPIOs livres (clock/data), cabo USB Type-C.
- Um objeto de peso conhecido (ex: moeda ou peso de cozinha) para a calibração da balança.
- Grãos de café e um recipiente vazio para o teste de dosagem real.

## Compilar e gravar

```powershell
cd firmware
idf.py set-target esp32c6
idf.py build
idf.py -p COMx flash monitor   # substitua COMx pela porta serial do dispositivo
```

## Cenários de validação (mapeados às User Stories do spec.md)

### 1. Dosar uma porção com peso alvo (US1 — P1)

1. Com o dispositivo ligado e na tela principal, coloque um recipiente vazio sobre a célula de carga.
2. Ajuste o peso alvo (ex: 18g) usando os controles +/- na tela.
3. Pressione "Start".
4. **Esperado**: o servo gira, o peso ao vivo é exibido na tela, a velocidade reduz perto do alvo, o servo para automaticamente, e o peso final estabilizado é exibido dentro de ±0,3g do alvo (SC-002).

### 2. Ajustar o peso alvo (US2 — P2)

1. Na tela principal, sem iniciar dosagem, toque nos controles +/- de peso.
2. **Esperado**: o valor muda em passos de 0,5g e trava em 5g/50g nos limites (FR-012). Durante uma dose em andamento, tentativas de ajuste são ignoradas (FR-015).

### 3. Recuperação de erros (US3 — P3)

1. Inicie uma dose e bloqueie fisicamente a saída do dispenser (ou remova o recipiente da balança).
2. **Esperado**: após ~10s sem aumento de peso (obstrução) ou imediatamente (recipiente removido), o servo para e um alerta é exibido (FR-013, FR-016).
3. Pressione "Start" novamente.
4. **Esperado**: o erro é limpo automaticamente e uma nova dose começa, sem necessidade de confirmar/dispensar o alerta antes (FR-008).

### 4. Modo balança (US4 — P2)

1. Na tela principal, selecione "modo balança".
2. Coloque qualquer objeto sobre a célula de carga.
3. **Esperado**: o peso é exibido ao vivo, sem acionar o servo (FR-017).
4. Pressione "Tara".
5. **Esperado**: o peso exibido zera (FR-018).
6. Saia do modo balança.
7. **Esperado**: retorna à tela de dosagem sem alterar o peso alvo configurado (FR-019).

### 5. Configuração paginada (US5 — P3)

1. Abra "Configurações" a partir do menu principal.
2. Navegue pelas páginas "Velocidade Mínima", "Velocidade Máxima" e "Calibração da Balança", ajustando cada valor com os controles +/- e confirmando.
3. **Esperado**: tentar definir velocidade mínima ≥ velocidade máxima (ou mínima = 0%) é rejeitado/ajustado automaticamente (FR-023).
4. Na página de calibração, posicione o peso de referência conhecido, informe seu valor e confirme.
5. **Esperado**: novo fator de calibração é calculado e salvo.
6. Conclua o fluxo.
7. **Esperado**: valores persistem após reiniciar o dispositivo (desligar e religar) — FR-022.
8. Repita o fluxo e cancele antes de concluir todas as páginas.
9. **Esperado**: nenhuma alteração não confirmada é salva (FR-025).

## Critérios de sucesso a observar durante a validação

- SC-001: seleção de peso + início da dose em menos de 10s.
- SC-002 / SC-004: precisão do peso final (±0,3g) e não ultrapassar o alvo em mais de 1g, em pelo menos 95% das doses em condições normais.
- SC-003: nova dose iniciável em até 5s após a conclusão da anterior.
- SC-005: alerta exibido em até 5s após condição anormal detectada.
- SC-006: fluxo de configuração completo em menos de 3 minutos.
- SC-007: leitura estável no modo balança em menos de 15s após ativar o modo.
