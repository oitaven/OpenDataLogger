# Plano de aceitação — OpenDataLogger 1.2.0-rc2e

## Preparação segura

- Conservar uma cópia integral da pasta 1.2.0-rc2d instalada. Instalar a RC2e numa pasta nova chamada `OpenDataLogger` (e.g., `testes_rc2e/OpenDataLogger`).
- Copiar para essa nova pasta, **apenas localmente**, o `arduino_secrets.h` existente. Nunca enviar credenciais ao GitHub.
- Desligar o circuito do frigorífico e outros circuitos de rede antes do primeiro teste. Usar apenas sinais digitais de baixa tensão ou interfaces de isolamento verificadas.
- Compilar com Verify na Arduino IDE, seleccionar UNO R4 WiFi e registar utilização de Flash/RAM. **Sem Verify bem-sucedido, não fazer Upload.**

## Ensaios de bancada

1. Fazer Upload e confirmar no Serial Monitor `OpenDataLogger 1.2.0-rc2e TEST`. Verificar que o cabeçalho Web mostra `v1.2.0-rc2e` e `/api/status` devolve a mesma versão.
2. Com SD inserido, deixar gravar 30 segundos, parar a sessão e ler o CSV pelo Mac. Confirmar cabeçalho `# OpenDataLogger 1.2.0-rc2e` e marcador `# END`.
3. Deixar gravar 15 minutos. Em Sessões/Sistema verificar `syncCount` a aumentar (aproximadamente de 5 em 5 segundos **quando existem dados por sincronizar**); `maxSdWriteUs` e `maxSdSyncUs` devem ser não negativos. Verificar `sdDroppedBytes=0`, `sdMissedEdges=0` e ausência de perdas de FIFO.
4. Fazer download de um CSV já fechado, observando progresso e `downloadMaxWriteUs`. Repetir durante aquisição. Se houver lentidão nova ou bloqueio, registar o valor e não voltar a tentar repetidamente.
5. Testar alteração do intervalo apenas com gravação SD parada. Guardar a configuração e reiniciar para verificar EEPROM. Enquanto gravação activa, o comportamento da RC2d continua a recusar alterações de intervalo.

## Ensaio de carga digital, apenas com circuito isolado

6. Aplicar a D2 um sinal digital de 50 Hz **seguro para a placa** (verificar níveis eléctricos). Gravar 15 minutos com 250 ms de aquisição. Confirmar contagem esperada de transições, ausência de lacunas de sequência dentro do mesmo ficheiro e verificar `sdMissedEdges`, `queueDrops`, `skippedIrqPeriods` e `sdDroppedBytes`.
7. Para testar a rotação, deixar a sessão decorrer mais de 60 minutos. Comparar último número de sequência do ficheiro anterior com primeiro do novo. Deve ser consecutivo se não houver eventos reais perdidos no buffer circular. Confirmar que os timestamps de amostra prosseguem sem salto injustificado.
8. Durante aquisição de 50 Hz, tentar download de uma sessão **fechada**, observando `downloadMaxWriteUs` e responsividade. Se a sobrecarga provocar perdas, registar o diagnóstico e suspender este ensaio.

## Critérios de aceitação

- Nenhuma regressão no NTP, Wi-Fi, reinício ou aquisição com sinais inactivos.
- `sdDroppedBytes=0`, `sdMissedEdges=0`, `queueDrops=0` durante o ensaio de referência.
- O novo CSV contém a versão correcta, fecha normalmente e o seu tamanho é plausível.
- A passagem entre dois ficheiros consecutivos preserva a sequência de flancos **caso não exista saturação do buffer**.
- `syncCount` avança durante gravação sustentada.

**Notas:** o pior tempo de `flush()` não é um indicador directo de perda. A interrupção GPT pode continuar enquanto a tarefa principal está bloqueada, mas filas e buffers finitos continuam sujeitos a sobrecarga. Não retirar o cartão com alimentação; parar a gravação e desligar o Arduino primeiro.
