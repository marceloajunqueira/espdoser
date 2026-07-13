# Feature Specification: Dosador Automático de Grãos de Café (Single Doser)

**Feature Branch**: `001-coffee-bean-doser`

**Created**: 2026-07-10

**Status**: Draft

**Input**: User description: "Eu estou desenvolvendo um Automatic Bean doser para grãos de café. É um projeto antigo que comecei mas abandonei depois de um tempo, vou tentar retomar agora. A ideia é criar um dosador de grão de café para single doser. Para que ele funcione eu vou usar um servo de 20kg contínuo para girar a engrenagem do dispenser. Além disso vou usar uma célula de carga com um HX711 para pesar os grãos saindo. Para o controle e interface, eu comprei um ESP32-C6-Touch-LCD-1.47 da Waveshare. A ideia é que a interface do usuário seja super simples, seleciona o peso e tem um botão de start que dispensa e pesa sozinho, deixando reiniciar o processo. O firmware precisa controlar a saída do dispenser e finalizar de forma bem lenta para deixar chegar no peso mais próximo possível do target."

## Clarifications

### Session 2026-07-10

- Q: Qual deve ser o timeout de detecção de travamento/reservatório vazio (peso sem aumento perceptível enquanto o dispenser está ativo)? → A: 10 segundos sem aumento perceptível de peso aborta a dosagem e exibe alerta.
- Q: Como o dispenser deve reduzir a velocidade na finalização ("slow finish")? → A: Servo contínuo digital controlado via sinal PWM proporcional — velocidade variável real (não apenas liga/desliga), permitindo desaceleração suave conforme se aproxima do peso alvo.
- Q: O que deve acontecer se o recipiente for removido da balança durante a dosagem? → A: Uma queda abrupta de peso (retorno próximo de zero) interrompe imediatamente o dispenser e exibe um alerta "recipiente removido", permitindo reiniciar o processo.
- Q: Como o usuário ajusta o peso alvo na tela touch, e o que acontece se tentar selecionar um valor fora da faixa (5–50 g)? → A: Botões de incremento/decremento (+/-) que travam automaticamente no mínimo (5 g) e máximo (50 g) — nunca é possível selecionar um valor inválido, eliminando a necessidade de tela de erro para essa entrada.
- Q: Após um erro (travamento, sensor inválido, recipiente removido), o usuário precisa reconhecer/dispensar o alerta antes de reiniciar? → A: Não. Basta pressionar "Start" novamente — isso limpa automaticamente o estado de erro e inicia uma nova dose, sem confirmação extra.
- Q: O sistema deve aguardar a leitura de peso estabilizar antes de registrar o peso final, ou considerar o peso final assim que a leitura instantânea cruzar o alvo? → A: Após parar o servo, aguardar um curto intervalo de estabilização (leitura parar de variar) antes de registrar e exibir o peso final ao usuário.
- Q: A "velocidade mínima" configurável do servo (usada na finalização lenta) pode ser configurada como 0%? → A: Não. O sistema impõe um piso mínimo maior que 0% (ex: 5%), impedindo selecionar 0% e evitando que o timeout de travamento (FR-013) dispare falsamente durante a finalização lenta.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Dosar uma porção de grãos com peso alvo (Priority: P1)

Como usuário, eu quero selecionar o peso de grãos de café que desejo (ex: 18g para uma dose de espresso) e apertar um botão de start, para que o dispositivo libere automaticamente os grãos até atingir esse peso, sem que eu precise monitorar ou intervir manualmente.

**Why this priority**: É a funcionalidade central do produto — sem ela o dispositivo não cumpre seu propósito. Todas as demais funcionalidades (interface, calibração, tratamento de erros) existem para suportar este fluxo.

**Independent Test**: Pode ser testado colocando um recipiente vazio na balança, selecionando um peso alvo na tela touch, apertando "Start" e verificando que o dispositivo dispensa grãos automaticamente até parar próximo do peso selecionado, sem input adicional do usuário.

**Acceptance Scenarios**:

1. **Given** o dispositivo ligado, em repouso, e um recipiente vazio sobre a célula de carga, **When** o usuário seleciona um peso alvo válido e pressiona "Start", **Then** o dispenser começa a girar e liberar grãos, e a tela passa a exibir o peso atual em tempo real.
2. **Given** o dispenser está liberando grãos e o peso atual se aproxima do peso alvo, **When** o peso restante for pequeno, **Then** o dispositivo reduz a velocidade de saída dos grãos para minimizar ultrapassar o alvo (overshoot).
3. **Given** o peso atingiu o alvo (dentro da tolerância aceitável), **When** a condição de parada é satisfeita, **Then** o dispenser para completamente e a tela exibe o peso final dispensado.
4. **Given** uma dose foi concluída (ou abortada), **When** o usuário retira o recipiente cheio e coloca um novo recipiente vazio, **Then** o usuário consegue reiniciar o processo para uma nova dose sem precisar reiniciar o dispositivo.

---

### User Story 2 - Selecionar e ajustar o peso alvo pela tela touch (Priority: P2)

Como usuário, eu quero ajustar facilmente o peso alvo desejado através da tela touch antes de iniciar a dosagem, para que eu possa dosar diferentes quantidades conforme o método de preparo (ex: espresso, filtro, etc.).

**Why this priority**: Sem uma forma simples de definir o peso alvo, o fluxo principal (US1) não pode ser iniciado corretamente. É a interface mínima necessária, mas depende do hardware de dosagem (US1) para ter valor completo.

**Independent Test**: Pode ser testado interagindo apenas com a tela touch (sem iniciar dosagem), ajustando o valor de peso alvo para cima/baixo e confirmando que o valor exibido muda corretamente dentro dos limites permitidos.

**Acceptance Scenarios**:

1. **Given** o dispositivo está em repouso na tela principal, **When** o usuário toca nos controles de ajuste de peso, **Then** o valor de peso alvo exibido aumenta ou diminui de acordo, respeitando um valor mínimo e máximo.
2. **Given** o dispositivo está dispensando uma dose, **When** o usuário tenta ajustar o peso alvo, **Then** o sistema ignora a alteração até que a dose atual termine (o peso alvo não pode ser alterado em pleno andamento).

---

### User Story 3 - Recuperar de erros e reiniciar com segurança (Priority: P3)

Como usuário, eu quero que o dispositivo detecte situações anormais (por exemplo, grãos acabando no reservatório, ou o peso não aumentar mesmo com o dispenser girando) e me avise na tela, para que eu possa corrigir o problema e reiniciar a dosagem com segurança.

**Why this priority**: Aumenta a confiabilidade e evita desperdício de grãos ou desgaste do motor em condições de falha, mas o produto ainda tem valor sem esse tratamento (funciona no caso normal).

**Independent Test**: Pode ser testado simulando um travamento (bloqueando fisicamente a saída do dispenser) durante uma dosagem e verificando que o sistema interrompe a operação e exibe um alerta em vez de continuar girando indefinidamente.

**Acceptance Scenarios**:

1. **Given** uma dosagem em andamento, **When** o peso não aumenta por um período anormalmente longo enquanto o dispenser está ativo, **Then** o sistema interrompe a dosagem, exibe uma mensagem de alerta ao usuário e permite reiniciar o processo.
2. **Given** uma dosagem em andamento, **When** a célula de carga retorna uma leitura inválida ou o sensor perde comunicação, **Then** o sistema interrompe a dosagem imediatamente por segurança e exibe um erro na tela.
3. **Given** uma dosagem em andamento, **When** o peso registrado cai abruptamente para próximo de zero (indicando remoção do recipiente), **Then** o sistema interrompe o dispenser imediatamente e exibe um alerta de "recipiente removido", permitindo reiniciar o processo.

---

### User Story 4 - Usar o dispositivo como balança comum (Priority: P2)

Como usuário, eu quero poder usar o dispositivo apenas para pesar itens (não necessariamente café), com um botão de tara para zerar a balança quando quiser, aproveitando a célula de carga e a tela já embarcadas como uma balança de bancada comum, independente do fluxo de dosagem.

**Why this priority**: Agrega valor prático imediato usando o hardware que já é necessário para a dosagem (célula de carga + tela), sem depender do dispenser. É simples de implementar por reaproveitar a leitura de peso já existente, mas não faz parte do fluxo mínimo de dosagem (US1).

**Independent Test**: Pode ser testado entrando no "modo balança" pela tela, colocando qualquer objeto sobre a célula de carga e verificando que o peso é exibido ao vivo; pressionando "Tara" e verificando que o valor exibido zera; removendo/trocando o objeto e confirmando que a leitura responde corretamente.

**Acceptance Scenarios**:

1. **Given** o dispositivo em repouso na tela principal, **When** o usuário seleciona "modo balança", **Then** a tela passa a exibir o peso medido ao vivo, atualizando continuamente, sem acionar o servo do dispenser.
2. **Given** o dispositivo em modo balança com um objeto qualquer sobre a célula de carga, **When** o usuário pressiona "Tara", **Then** o peso exibido é zerado, passando a considerar a carga atual como novo ponto zero.
3. **Given** o dispositivo em modo balança, **When** o usuário escolhe sair e voltar à tela principal de dosagem, **Then** o modo balança é encerrado e a tela de dosagem volta a ser exibida normalmente, sem afetar o peso alvo configurado.

---

### User Story 5 - Configurar limites do servo e calibrar a balança (Priority: P3)

Como usuário, eu quero acessar um fluxo de configuração simples, apresentado como uma sequência de páginas (uma configuração por página, já que a tela é pequena), para ajustar a velocidade mínima e máxima de rotação do servo do dispenser e para calibrar a balança usando um peso de referência conhecido, para que o dispositivo funcione corretamente com o hardware montado e possa ser recalibrado sempre que necessário.

**Why this priority**: Importante para o funcionamento correto e a manutenção do hardware ao longo do tempo (motores e células de carga variam entre montagens), mas não bloqueia a primeira dosagem bem-sucedida, que pode usar valores padrão iniciais.

**Independent Test**: Pode ser testado entrando no menu "Configurações" independente da dosagem, navegando pelas páginas (velocidade mínima, velocidade máxima, calibração), ajustando e confirmando cada valor, e verificando que os novos valores persistem e afetam o comportamento das dosagens seguintes.

**Acceptance Scenarios**:

1. **Given** o dispositivo em repouso, **When** o usuário abre "Configurações", **Then** uma sequência de páginas é apresentada uma de cada vez (ex: "Velocidade Mínima", "Velocidade Máxima", "Calibração da Balança"), cada uma exibindo um único valor ajustável.
2. **Given** a página "Velocidade Mínima" ou "Velocidade Máxima", **When** o usuário ajusta o valor com os controles +/- e confirma, **Then** o sistema salva o novo valor e avança para a próxima página de configuração.
3. **Given** a página "Calibração da Balança", **When** o usuário posiciona um peso de referência conhecido, informa seu valor e confirma, **Then** o sistema calcula e salva um novo fator de calibração para a célula de carga.
4. **Given** o usuário concluiu todas as páginas de configuração, **When** ele chega ao fim da sequência, **Then** o sistema retorna à tela principal e os novos valores passam a valer imediatamente para as próximas operações.
5. **Given** o usuário está no meio do fluxo de configuração, **When** ele escolhe cancelar/sair antes de concluir, **Then** os valores das páginas ainda não confirmadas não são salvos, mantendo as configurações anteriores.

---

### Edge Cases

- O que acontece se o usuário selecionar um peso alvo igual a zero ou fora dos limites permitidos? Resolvido: os controles de ajuste (+/-) travam automaticamente nos limites de 5 g e 50 g, tornando essa situação impossível de ocorrer (ver FR-012).
- ~~O que acontece se o recipiente for removido da balança durante a dosagem?~~ Resolvido: queda abrupta de peso interrompe o dispenser imediatamente e alerta o usuário (ver FR-016).
- O que acontece se o reservatório de grãos esvaziar no meio da dosagem (peso para de aumentar, mas sem erro de sensor)? Resolvido: mesmo critério de FR-013 (10s sem aumento perceptível de peso) trata reservatório vazio e obstrução da mesma forma.
- Como o sistema se comporta se o usuário pressionar "Start" novamente enquanto uma dose já está em andamento? Resolvido: a tentativa é ignorada, pois uma nova dosagem não pode começar enquanto outra está ativa (ver FR-009).
- O que acontece se houver uma queda de energia durante uma dosagem em andamento? Resolvido: fora de escopo desta versão — a dose em andamento é perdida e deve ser reiniciada manualmente (ver Assumptions).
- Como o sistema lida com ruído/instabilidade na leitura da célula de carga (vibração do motor durante a pesagem)? Parcialmente resolvido: o peso final só é registrado após um intervalo de estabilização da leitura (ver FR-007); o tratamento de ruído durante a leitura ao vivo (ex: filtragem/média móvel) fica como detalhe de implementação para a fase de planejamento.
- O que acontece se o usuário tentar configurar a velocidade mínima do servo maior que a velocidade máxima (ou vice-versa)? Resolvido: o sistema rejeita/ajusta automaticamente a combinação inválida e impõe um piso mínimo maior que 0% (ver FR-023).
- O que acontece se o usuário tentar acessar o "modo balança" ou o menu "Configurações" enquanto uma dosagem está em andamento? Resolvido: o acesso é bloqueado enquanto a dosagem estiver ativa (ver FR-024).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: O sistema MUST permitir que o usuário selecione um peso alvo de dosagem através da tela touch antes de iniciar o processo.
- **FR-002**: O sistema MUST exibir o peso alvo selecionado e o peso atual medido em tempo real na tela durante a operação.
- **FR-003**: O sistema MUST fornecer um controle "Start" que inicia a dosagem automática quando pressionado.
- **FR-004**: O sistema MUST acionar o servo contínuo para girar a engrenagem do dispenser e liberar grãos de café enquanto a dosagem estiver ativa.
- **FR-005**: O sistema MUST medir continuamente o peso dos grãos dispensados através da célula de carga e do módulo HX711 durante a dosagem.
- **FR-006**: O sistema MUST reduzir progressivamente a velocidade de rotação do servo contínuo digital (via sinal PWM proporcional, não apenas liga/desliga) à medida que o peso atual se aproxima do peso alvo, de forma a minimizar o quanto o peso final ultrapassa o alvo (finalização lenta / "slow finish").
- **FR-007**: O sistema MUST parar automaticamente o dispenser assim que o peso atingir o peso alvo dentro da tolerância aceitável, e então aguardar um curto intervalo de estabilização da leitura (até a leitura parar de variar de forma perceptível) antes de considerar e registrar o peso final da dose.
- **FR-008**: O sistema MUST permitir que o usuário reinicie o processo (nova dose) simplesmente pressionando "Start" novamente após a conclusão ou interrupção (erro) de uma dosagem, sem exigir um toque de reconhecimento/dispensa do alerta em separado nem reiniciar o dispositivo; pressionar "Start" limpa automaticamente qualquer estado de erro anterior.
- **FR-009**: O sistema MUST impedir o início de uma nova dosagem enquanto uma dosagem já estiver em andamento.
- **FR-010**: O sistema MUST exibir o peso final estabilizado (após o intervalo de estabilização definido em FR-007) e a diferença em relação ao peso alvo ao término de cada dose.
- **FR-011**: O sistema MUST realizar a tara (zerar) da balança antes de iniciar cada nova dosagem, para compensar o peso do recipiente vazio colocado pelo usuário.
- **FR-012**: O sistema MUST permitir ajustar o peso alvo dentro de uma faixa entre 5 g e 50 g, em incrementos de 0,5 g, através de botões de incremento/decremento (+/-) na tela touch que travam automaticamente no mínimo (5 g) e no máximo (50 g), impedindo a seleção de qualquer valor fora dessa faixa. A dosagem é considerada bem-sucedida quando o peso final estiver dentro de ±0,3 g do alvo.
- **FR-013**: O sistema MUST interromper a dosagem e exibir um alerta ao usuário caso (a) o peso não aumente de forma perceptível por 10 segundos consecutivos enquanto o dispenser está ativo (indicando reservatório vazio ou obstrução), ou (b) a leitura da célula de carga se torne inválida/instável; em ambos os casos, permitindo ao usuário reiniciar o processo após corrigir o problema.
- **FR-014**: O sistema MUST oferecer uma rotina de calibração da célula de carga (usando um peso de referência conhecido informado pelo usuário) como uma das páginas do fluxo de configuração descrito em FR-020, permitindo ajustar o fator de calibração quando necessário.
- **FR-015**: O sistema MUST ignorar tentativas de alterar o peso alvo enquanto uma dosagem estiver em andamento.
- **FR-016**: O sistema MUST interromper imediatamente o dispenser e exibir um alerta de "recipiente removido" caso o peso registrado caia abruptamente para próximo de zero durante uma dosagem em andamento, permitindo ao usuário reiniciar o processo.
- **FR-017**: O sistema MUST fornecer um "modo balança" que exibe continuamente o peso medido ao vivo pela célula de carga, independente do fluxo de dosagem, sem acionar o servo do dispenser.
- **FR-018**: O sistema MUST fornecer um controle de "Tara" acessível no modo balança que zera o peso exibido com base na carga atualmente sobre a célula de carga.
- **FR-019**: O sistema MUST permitir que o usuário saia do modo balança e retorne à tela principal de dosagem a qualquer momento, sem afetar o peso alvo configurado para dosagem.
- **FR-020**: O sistema MUST fornecer um fluxo de configuração acessível pelo menu principal, apresentado como uma sequência de páginas com um único valor ajustável por página, incluindo no mínimo: velocidade mínima de rotação do servo, velocidade máxima de rotação do servo, e calibração da célula de carga.
- **FR-021**: O sistema MUST permitir que o usuário navegue entre as páginas de configuração (avançar/cancelar), ajustando cada valor com controles +/- (mesmo padrão de interação usado no ajuste de peso alvo) antes de confirmar e seguir para a próxima página.
- **FR-022**: O sistema MUST persistir os valores de configuração (velocidade mínima e máxima do servo, fator de calibração) entre reinícios/desligamentos do dispositivo.
- **FR-023**: O sistema MUST impedir que a velocidade mínima do servo seja configurada com um valor maior que a velocidade máxima (ou vice-versa), rejeitando ou ajustando automaticamente combinações inválidas, e MUST impor um piso mínimo maior que 0% (ex: 5%) para a velocidade mínima configurável, impedindo selecionar 0% e evitando falsos disparos do timeout de travamento (FR-013) durante a finalização lenta.
- **FR-024**: O sistema MUST bloquear o acesso ao modo balança e ao fluxo de configuração enquanto uma dosagem estiver em andamento.
- **FR-025**: O sistema MUST descartar alterações feitas em páginas de configuração ainda não confirmadas caso o usuário cancele o fluxo antes de concluí-lo, mantendo os valores previamente salvos.

### Key Entities

- **Ciclo de Dosagem (Dose Cycle)**: Representa uma execução completa do processo de dispensar grãos; possui peso alvo, peso atual, estado (aguardando, dispensando, finalizando devagar, concluído, erro) e peso final registrado ao término.
- **Configuração do Dispositivo (Device Configuration)**: Armazena o fator de calibração da célula de carga, o offset de tara, os limites de faixa de peso alvo permitidos, e a velocidade mínima e máxima de rotação do servo.
- **Modo Balança (Scale Mode)**: Estado operacional independente da dosagem, no qual o dispositivo apenas exibe o peso medido ao vivo e permite tara, sem acionar o servo do dispenser.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: O usuário consegue selecionar um peso alvo e iniciar uma dosagem usando apenas a tela touch em menos de 10 segundos, sem consultar instruções externas.
- **SC-002**: Pelo menos 95% das dosagens concluídas em condições normais (sem obstrução ou reservatório vazio) resultam em peso final dentro de ±0,3 g do peso alvo selecionado.
- **SC-003**: O usuário consegue iniciar uma nova dosagem em até 5 segundos após a conclusão da dosagem anterior, sem precisar reiniciar o dispositivo.
- **SC-004**: Em pelo menos 95% das dosagens, o peso final nunca ultrapassa o peso alvo em mais de 1 g, graças à redução de velocidade na finalização.
- **SC-005**: Em situações de falha simulada (obstrução do dispenser ou perda de leitura da célula de carga), o sistema interrompe a dosagem e exibe um alerta em até 5 segundos após a condição anormal ser detectada.
- **SC-006**: O usuário consegue concluir o fluxo completo de configuração (velocidade mínima, velocidade máxima e calibração) em menos de 3 minutos.
- **SC-007**: O usuário consegue pesar um item qualquer no modo balança e obter uma leitura estável e com tara zerada em menos de 15 segundos após selecionar o modo.

## Assumptions

- O dispositivo opera com um único reservatório e um único mecanismo dispensador ("single doser"), não havendo necessidade de suportar múltiplos grãos/reservatórios simultâneos nesta versão.
- O usuário é responsável por posicionar manualmente o recipiente vazio sobre a célula de carga antes de iniciar cada dose, e por retirá-lo após a conclusão.
- A tela touch ESP32-C6-LCD-1.47 é suficiente como única interface de entrada/saída do usuário (não há necessidade de botões físicos adicionais, app móvel ou conectividade remota nesta versão).
- Alimentação elétrica estável é considerada disponível durante a operação; recuperação automática de uma dose em andamento após queda de energia está fora do escopo desta versão (a dose em andamento é simplesmente perdida/deve ser reiniciada).
- O servo contínuo de 20 kg fornece torque suficiente para girar a engrenagem do dispenser mesmo com o reservatório cheio, sem necessidade de requisitos adicionais de torque nesta especificação.
- A faixa de peso alvo (5 g–50 g) e a tolerância (±0,3 g) definidas cobrem os casos de uso típicos de dosagem para café (ex: espresso, filtro), podendo ser ajustadas futuramente conforme testes práticos com o hardware real.
- A velocidade mínima e máxima de rotação do servo são configuradas como um percentual (0–100%) da velocidade total do servo contínuo, em vez de uma unidade física (ex: RPM), já que servos contínuos de hobby são controlados por largura de pulso PWM proporcional sem realimentação de velocidade real; a velocidade máxima é usada na fase inicial de dosagem e a mínima na fase de finalização lenta.
- Na calibração da balança, o usuário informa manualmente o valor numérico (em gramas) do peso de referência que colocou sobre a célula de carga (não há um peso fixo pré-definido), permitindo o uso de qualquer objeto com peso conhecido (ex: moeda, peso de cozinha).
- Os valores de configuração (velocidades mínima/máxima do servo e fator de calibração) são armazenados em memória não volátil do dispositivo, permanecendo válidos após desligar e religar o equipamento, até serem alterados novamente pelo fluxo de configuração.
- O "modo balança" reaproveita a mesma célula de carga e leitura via HX711 já usadas na dosagem; não há necessidade de hardware de pesagem adicional.
- No primeiro uso (antes de qualquer calibração pelo usuário), o sistema aplica valores padrão neutros/conservadores para permitir uma primeira dosagem funcional: velocidade máxima do servo = 100%, velocidade mínima do servo = 20%, fator de calibração = 1,0 e offset de tara = 0 (ver detalhamento e justificativa em research.md, seção 9).
