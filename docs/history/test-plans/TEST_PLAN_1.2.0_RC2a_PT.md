# Plano curto RC2a — reconexão automática STA desativada

1. **Backup**: guardar RC2 funcional, `arduino_secrets.h`, CSV e configurações. Fazer `Verify` no Arduino IDE. A compilação na placa não foi executada pelo assistente.
2. **Confirmar versão** no Serial Monitor: `1.2.0-rc2a`. Em STA deve aparecer `Wi-Fi: recuperacao STA automatica desligada`.
3. Verificar `curl -s http://192.168.1.121/api/diagnostics`: `wifiAutoRecovery:0`; `wifiRecoveryAttempts:0`. Verificar `sdReady=1` e `sdLogging=1` em `/api/sd/status`, se houver cartão.
4. Observar o gráfico em uso normal 10-15 minutos, sem induzir falha da rede. Registar `maxHttpUs`, `maxLoopGapMs`, `queueDrops`, `skippedIrqPeriods`, e `wifiStatus` antes e após eventuais pausas. Estes máximos não medem a duração da ausência de comunicação com o navegador.
5. Só se for conveniente e sem gravação crítica: interromper a rede de propósito. **Não prometer reconexão**: pode ser necessário reiniciar o Arduino; o AP só é selecionado no arranque, não durante a sessão STA. Confirmar que os dados continuam no SD sem falhas.
6. Confirmar que não aparecem mensagens `STA reconnect attempt` originadas pelo sketch. A opção **não** controla comportamentos internos do coprocessador WiFiS3 nem reinícios externos.
7. O ensaio adaptativo já foi validado no ODL0045: 283 amostras, 16 eventos digitais, quatro #RATE, #END correto. Não repetir por obrigação.

**Congelamento**: só após este ensaio decidir se mantemos RC2a ou implementamos recuperação não-bloqueante com evidência concreta de falha.
