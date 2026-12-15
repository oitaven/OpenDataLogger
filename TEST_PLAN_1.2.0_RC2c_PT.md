# Plano de aceitação — OpenDataLogger RC2c

1. Guardar RC2b e `arduino_secrets.h`; fazer **Verify** no Arduino IDE. Registar Flash/RAM e confirmar `OpenDataLogger 1.2.0-rc2c TEST` no Serial Monitor após Upload. O ZIP **não** contém credenciais.
2. Com STA conectado, observar o arranque. Se a primeira consulta NTP falhar rapidamente, deve aparecer «NTP ainda sem hora; nova consulta em segundo plano», não uma sequência de mensagens contínuas. Sem Safari aberto, aguardar os resultados das retentativas. Se a hora chegar, aparecerá «NTP: hora sincronizada na tentativa N».
3. Abrir `http://192.168.1.121/api/diagnostics`, observar `ntpQueries` (1..5), `ntpRetryDone`, `ntpLastQueryMs`, `ntpMaxQueryMs`, `bootClockNtpOk`, `queueDrops`, `skippedIrqPeriods`, `maxLoopGapMs`. Não assumir que `bootClockNtpOk:0` é uma falha se `clockSource:1` surgir posteriormente.
4. Ler `/api/status`: `clockSource:1` significa hora de rede, `2` hora fornecida pelo Safari e `0` ainda sem hora. Se a página estava aberta e a hora chegou do Safari antes do NTP, o ensaio de NTP isolado não é conclusivo.
5. Regressão: Monitorização a 2/5 min sem leituras SD periódicas, Sessões por pedido, SD a gravar, D2/D3 e amostras sem perdas. Evitar power-cycle durante escrita sem uma cópia dos ficheiros.
6. AP: se não houver rede no arranque, o AP `OpenDataLogger` em `192.168.4.1` continua a funcionar. Esta RC **não** melhora a associação inicial nem faz reconexão STA depois da entrada em AP.

**Critério de aceitação:** sincronização NTP tardia observável em condições adequadas, sem repetição constante das consultas, sem perdas reportadas da FIFO nem regressões na ligação e gravação. Os testes locais não substituem o ensaio físico.
