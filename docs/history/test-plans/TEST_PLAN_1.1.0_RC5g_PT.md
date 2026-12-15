# Plano de ensaio na UNO R4 WiFi — RC5g

1. Preservar a versão RC5f, as credenciais locais e os ficheiros microSD importantes. Selecionar `Arduino UNO R4 WiFi` no IDE. Executar **Verify** e registar Flash e RAM. Carregar apenas se não houver erros.
2. Com o microSD detetado e a gravar, confirmar a ausência de mensagens `SD SPI test refused`. Não testar mudança estrutural de canais nesta fase: deverá continuar bloqueada enquanto o SD grava.
3. Em **Sessões**, parar gravação SD. Fazer vários impulsos D2/D3 até GND (apenas entradas de baixa tensão) e registar `edgesSerial` por `/api/diagnostics`.
4. No separador **Canais**, ativar A2. Regressar à Monitorização: A0, A1, A2, D2 e D3 devem começar todos na mesma referência temporal (à esquerda dessa referência há ausência de dados, não dados inventados). Aplicar mais impulsos e confirmar que `edgesSerial` aumenta.
5. Desativar A2 e repetir. Os flancos antigos não devem ser misturados na nova vista em direto, mas não devem ser apagados retroativamente de ficheiros anteriores. A gravação parada deverá continuar parada.
6. Iniciar nova sessão SD. Confirmar novo ficheiro, cabeçalho coerente e crescimento de `bytes` e `frames` sem erros. A reconfiguração estrutural durante a gravação deverá ser recusada, sem mutação.
7. Avaliar lentidão: deixar Safari aberto alguns minutos e recolher `/api/diagnostics` após eventual pausa. Inspecionar `wifiRecoveryAttempts`, `maxHttpUs`, `maxLoopGapMs`, `queueDrops`, `skippedIrqPeriods`, `sdReady`, `sdLogging`. Uma pausa visual não prova suspensão da aquisição; reconexão Wi-Fi e bloqueios de HTTP continuam problemas independentes.
8. Confirmar que `curl -s http://192.168.1.121/api/status` contém `layoutEpochMs`, e que o Serial Monitor indica `1.1.0-rc5g`.

**Sem cortar alimentação nem retirar o SD durante uma escrita.** O comando experimental `S` deixa de atuar por defeito nesta RC.
