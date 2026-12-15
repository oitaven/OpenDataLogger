# Plano de ensaio 1.1.0 RC5a

1. Guardar ZIP/backup da RC4 funcional, configuração local `arduino_secrets.h` e CSV relevantes.
2. Abrir **`OpenDataLogger.ino`** no Arduino IDE com os ficheiros da RC5a; selecionar UNO R4 WiFi e executar **Verify**, sem Upload.
3. Anotar o relatório: Flash usado / 262144; RAM global usada / 32768. Se falhar, enviar **toda** a mensagem. Esperado: redução substancial da Flash, mas ainda não medido na placa.
4. Se Verify passar, executar Upload. A página deve abrir no Safari (Mac e iPhone), sem erros de script; confirmar que a página é enviada com gzip: `curl -s -D - -o /dev/null http://192.168.1.121/` e procurar `Content-Encoding: gzip`.
5. Confirmar endpoints `/api/status`, `/api/sd/status`, `/api/diagnostics`, e retorno normal ao clicar em Sessões, Canais, Histórico e Monitorização.
6. Verificar que CSV continuam a ser produzidos no SD, sem perdas (`queueDrops`, `missedEdges`, `sdDroppedBytes`, `writeFault`).
7. Se houver pausa HTTP, ler `/api/diagnostics`; conferir especialmente `httpSlowEndpoint`, `httpMaxHandlerUs`, `httpMaxFlushUs`, `httpMaxStopUs`, `maxLoopGapMs` e `queueDrops`.
8. Regressão digital: transições D2 e D3, janelas 30s/5min/15min, picos não desaparecem.
9. Verificar o SD após Upload: o problema de `SD.begin()` não foi alterado; se falhar, um corte elétrico do SD pode continuar necessário.
10. Não testar «Apagar todos» em cartão com dados importantes.

## Nota

Se alterar a interface Web, editar `WebPage.html`, executar `python3 tools/build_webpage.py`, e só então Verify/Upload. O ficheiro `WebPageCompressed.h` é gerado automaticamente.
