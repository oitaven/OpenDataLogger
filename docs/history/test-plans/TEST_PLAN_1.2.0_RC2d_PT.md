# Plano mínimo de aceitação — OpenDataLogger RC2d

**Não repetir** testes de aquisição adaptativa, navegação multi-CSV nem NTP por coprocessador que já passaram na RC2c1, salvo indicação de regressão.

1. Verify/Upload RC2d no Arduino IDE. Registar Flash/RAM e confirmar `OpenDataLogger 1.2.0-rc2d TEST` no Serial.
2. Opcional: com `#define ODL_NTP_SERVER "pool.ntp.org"` no `arduino_secrets.h` e Safari fechado, aguardar até 1 min pela sincronização UDP; verificar `ntpMode=2`, `clockSource=1`, `ntpUdpReplies>=1`. Se não definir o macro, `ntpMode=1` e o comportamento anterior mantém-se.
3. Monitorização por 10–15 minutos, com SD ativo, janela de 2 ou 5 minutos. Verificar ausência de chamadas automáticas longas ao catálogo, fluidez do gráfico e `queueDrops=0`, `missedSlots=0`, `skippedIrqPeriods=0`, `sdDroppedBytes=0`.
4. Entrar em Sessões, consultar o catálogo manualmente e regressar à Monitorização; verificar que não provoca consultas repetidas involuntariamente.

**Critério de aceitação:** sem regressões no comportamento de aquisição, sem falhas de interface recorrentes no ensaio, NTP opcional funciona quando configurado. Uma consulta manual ao catálogo pode continuar a demorar cerca de cinco segundos; este custo conhecido não está resolvido nesta RC.
