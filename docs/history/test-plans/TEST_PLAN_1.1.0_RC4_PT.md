# Ensaios mínimos — 1.1.0 RC4

1. Fazer cópia de todos os CSV importantes, credenciais locais e RC2/RC3. Não apagar ficheiros de trabalho.
2. Arduino IDE > Verify antes do Upload; confirmar tamanhos Flash/RAM e ausência de erros. Se não existir a porta USB, confirmar a porta antes de continuar.
3. Verificar que SD é detetado e que frames/bytes aumentam; em caso de falha após Upload, observar antes de reiniciar.
4. Abrir Sessões: tabela deve carregar automaticamente; não deve existir a lista simples redundante. Converter um CSV fechado para legível e comparar número de linhas e primeiro/último timestamps, sem alterar o bruto.
5. Testar com rato, trackpad e iPhone; os botões devem responder visualmente a cada clique/tap, sem alterar estado de outras opções.
6. Em direto, gerar um flanco curto em D2 com D3 estável, depois o inverso; testar janelas 30 s, 2/5/15/60 min. Os flancos antigos não podem desaparecer. Exportar «CSV impulsos» e comparar com gráfico.
7. Esperar 2 minutos com o navegador aberto; acompanhar /api/diagnostics e /api/sd/status em dois momentos. Importante: se sdReady=1, sdInitAttempts não deve aumentar; se wifiRecoveryAttempts aumentar durante pedidos HTTP recentes, investigar.
8. Desligar o navegador por 2 min, sem cortar alimentação; observar se Wi-Fi e SD mantêm aquisição, e se apenas ocorrem retentativas quando indisponíveis.
9. Verificar que downloads de CSV grandes não fazem crescer queueDrops, skippedIrqPeriods, sdDroppedBytes ou missedEdges.

Comandos:

```bash
curl -s http://192.168.1.121/api/sd/status
curl -s http://192.168.1.121/api/diagnostics
```
