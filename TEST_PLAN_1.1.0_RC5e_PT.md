# Plano de ensaio RC5e — diagnosticar SD sem desligar a alimentação

## Antes de começar

1. Guardar a RC5d que funcionava, cópia local de `arduino_secrets.h`, e os CSV importantes. Se existir sessão Safari, exportá-la para JSON antes de fechar ou recarregar a página.
2. Não retirar o cartão do módulo durante a gravação. Não formatar o cartão. Garantir que o pino D10 é o CS do leitor e que o módulo é compatível com os níveis elétricos usados.
3. Fazer Verify no Arduino IDE com placa UNO R4 WiFi, observar consumo de Flash/RAM, e só depois efetuar Upload da RC5e.

## Ensaio A — comportamento depois do Upload

1. **Não cortar a alimentação após o Upload**, de modo a reproduzir a condição que temos observado.
2. Abrir Serial Monitor a **115200 baud**; confirmar `OpenDataLogger 1.1.0-rc5e`.
3. Consultar `/api/sd/status`.
   - Se `ready=1`, `logging=1`, não executar o teste S. O cartão está funcional e o programa **recusará** o comando para não tocar no SPI durante uma sessão.
   - Se `ready=0`, registar `initAttempts` e prosseguir para o Ensaio B.

## Ensaio B — reinicializar o periférico SPI, sem power-cycle

1. No Serial Monitor, em **Line ending: No line ending**, escrever `S` e carregar em Send.
2. Deverá aparecer `SD SPI test: end/begin peripheral, then SD.begin (no power cycle)`.
3. Se indicar `recovered`, consultar `/api/sd/status` e confirmar `ready=1`, `logging=1`, crescimento de `frames` e `bytes`, e `spiRearmSuccesses=1`.
4. Se indicar `failed`, consultar os contadores; se ainda estiver `ready=0`, parar o ensaio. **Não enviar repetidamente S**. Depois de exportar qualquer sessão Safari que importe, fazer um único corte completo de alimentação e confirmar recuperação como nos ensaios anteriores.

## Ensaio C — retentativas limitadas (só se SD continuar indisponível)

Com o Safari fechado, aguardar até `initAttempts=3` (conta também a primeira tentativa do arranque). Confirmar `retryHalted=1`: novas esperas de 45 s não deverão aumentar `initAttempts`. Os tempos dos dois `SD.begin()` automáticos podem interromper temporariamente a resposta HTTP, mas não devem ser repetidos indefinidamente.

## Segurança e métricas

- Durante todo o ensaio confirmar `/api/diagnostics`: `queueDrops=0`, `skippedIrqPeriods=0`, `maxQueueDepth`, `sdDroppedBytes`, `httpMaxHandlerUs`, `maxLoopGapMs`.
- Quando o SD está indisponível, **não existem ficheiros novos a serem gravados**. Uma sessão Safari precisa de exportação explícita; o histórico RAM é volátil.
- `SD SPI test recovered` significa que o controlador SPI recuperou **nesse ensaio**, não prova a causa elétrica do problema inicial.
- Um sucesso após corte total de alimentação continua a ser a alternativa demonstrada, mas não é uma solução autónoma.
