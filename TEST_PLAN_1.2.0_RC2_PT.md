# Plano curto de validação RC2 — antes de congelar funcionalidades

**Não repetir** gravações SD durante horas nem navegação entre CSV já validadas. Usar um cartão de ensaio para testes destrutivos. Confirmar sempre `OpenDataLogger 1.2.0-rc2 TEST` no Serial Monitor após Upload, para não confundir versões. Fazer `Verify` primeiro e guardar Flash/RAM. Manter cópia da RC5g, do `arduino_secrets.h`, dos CSV e das sessões Safari.

## A. Numeração crescente e encerramento
1. Com ficheiros `ODL0042.CSV` e `ODL0043.CSV` preservados, iniciar uma sessão e verificar `/api/sd/status`. **Esperado:** `ODL0044.CSV` ou nome superior se houver ficheiro existente mais recente; não `ODL0035.CSV`.
2. Parar gravação, confirmar marcador final `# END;...` no CSV bruto (não é exigido no CSV legível). Iniciar de novo: novo nome, sem reutilizar buracos.
3. Confirmar `directoryIndexed:1`. Se `directoryIndexed:0`, não tentar forçar gravação: preservar cartão e investigar leitura FAT.
4. Um corte elétrico com gravação ativa só deverá ser ensaiado com cartão descartável; `previousIncomplete:1` indica **suspeita** se o ficheiro anterior ainda for legível e tiver marcador de início mas não de fim.

## B. Hora de calendário
1. Arrancar sem Internet/NTP num ensaio controlado. A aquisição e o SD continuam com `clockSource:0` e linhas S com `unix_s=0`.
2. Abrir/recarregar Safari com a hora correta. O campo `/api/status.clockSource` deverá passar para `2` e o CSV ativo conter `# CLOCK;...;...;2`; as linhas posteriores já terão Unix seconds.
3. Reiniciar com o separador Safari aberto, sem fechar o browser: após reconexão, o relógio deve voltar a ser configurado pelo browser quando NTP não funcionar. Os registos anteriores a uma âncora tardia não devem ganhar datas artificiais no histórico. Não esperar UTC absoluto se não houver NTP nem browser.

## C. Diário
1. Consultar `/api/events` antes e depois de iniciar/parar gravação; eventos continuam em RAM.
2. Abrir novo CSV e garantir que NÃO contém um evento `EV_SD_OFF` com timestamp anterior à sua abertura. Deve conter `EV_SD_ON` próprio.
3. Confirmar que os contadores de FIFO/IRQ/SD permanecem a zero durante as operações.

## D. Aquisição adaptativa — antes de qualquer novo reinício
1. Parar gravação SD, escolher **Intervalo 1000 ms** e modo **Contínuo**.
2. Marcar **Aquisição adaptativa**, selecionar **Rápida 250 ms**, **Após evento 10 s**, **Variação analógica 40 ADC** e carregar **Aplicar adaptação**.
3. Consultar `/api/status` imediatamente: `adaptive.enabled:1`, `baseMs:1000`, `fastMs:250`, `sampleMs:1000`. Depois iniciar nova gravação SD.
4. Aplicar um impulso de baixa tensão D2→GND→D2 (somente os pinos previstos; **nunca 230 V**). A Monitorização deverá mostrar «TAXA RÁPIDA · 250 ms» e voltar a «taxa normal · 1000 ms» ~10 s depois do último evento.
5. Antes de reiniciar, consultar `/api/status`: `adaptive.transitions` deve ter aumentado. Encerrar e descarregar CSV bruto: procurar `# ADAPTIVE` e `# RATE`, verificar amostras mais frequentes após o evento. Confirmar `queueDrops:0`, `skippedIrqPeriods:0`, `sdDroppedBytes:0`, `missedEdges:0`.
6. **Depois de qualquer reset**, `adaptive.enabled:0` é o comportamento previsto e **não invalida o ensaio anterior**.

## Critérios para congelamento
Aprovar as quatro melhorias apenas com Verify/Upload bem-sucedidos, contadores estáveis, nomes de ficheiro coerentes, hora recuperada e transições adaptativas observadas. Se os diagnósticos indicarem perda de dados ou incoerência, conservar a RC5g como rollback e corrigir somente o defeito observado.
