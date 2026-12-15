# Plano de ensaio 1.1.0 RC5 — HTTP e gestão SD

**Não é firmware estável.** A RC5 foi revista estaticamente e testada com simuladores de algumas rotinas; a compilação no UNO R4 WiFi e o comportamento real de `WiFiS3` permanecem por validar.

## Preparação

1. Fazer cópia de segurança dos CSV importantes, do firmware RC4 e do `arduino_secrets.h` privado.
2. Instalar a RC5 numa pasta `OpenDataLogger` separada. Copiar as credenciais locais, selecionar a placa UNO R4 WiFi e executar **Verify**, sem fazer logo Upload. Verificar Flash inferior ao limite de 262 144 bytes e RAM global inferior a 32 768 bytes, com margem para pilha/heap.
3. Só depois de compilar sem erros efetuar Upload. Se a porta USB desaparecer, **não** repetir Upload às cegas; selecionar novamente a porta e confirmar alimentação. Não formatar o microSD.
4. Confirmar que `/api/sd/status` indica `ready:1`, `logging:1`, `errors:0`, `droppedBytes:0`; se após Upload continuar `ready:0`, não presumir falha de firmware. O histórico mostrou que, por vezes, apenas um ciclo elétrico completo recupera o cartão.

## A. Latências HTTP

No Terminal do Mac, executar:

```sh
curl -s http://192.168.1.121/api/diagnostics
```

Campos RC5 adicionais:

- `httpSlowEndpoint`: **categoria do pedido mais lento** (0 outro, 1 status, 2 diagnostics, 3 binário, 4 catálogo SD, 5 histórico SD, 6 início download, 7 eliminar, 8 página Web, 9 estado SD, 10 outras operações SD, 11 dados, 12 controlo).
- `httpSlowestMs`: duração total do pedido mais lento; `httpSlowRequests`: contagem de pedidos que excederam 2 segundos.
- `httpMaxHandlerUs`, `httpMaxFlushUs`, `httpMaxStopUs`: máximos de **fases que podem pertencer a pedidos diferentes**; cada valor está em microssegundos.
- `httpLastEndpoint`, `httpLastHandlerUs`, `httpLastFlushUs`, `httpLastStopUs`: fases do último pedido. Atenção: consultar `/api/diagnostics` também constitui um pedido HTTP.

Testar consulta normal, troca Monitorização/Sessões, histórico e download de um ficheiro fechado. Quando ocorrer nova pausa, recolher os diagnósticos. Não tratar `maxHttpUs` como atraso atual: é máximo desde o arranque.

**Critério a verificar:** `queueDrops=0`, `skippedIrqPeriods=0`, `sdDroppedBytes=0`, `missedEdges=0`. A RC5 **não** elimina garantidamente as pausas, mas aponta a fase responsável para a revisão seguinte.

## B. Eliminação individual (num cartão de ensaio)

1. Em Sessões, aguardar que a listagem e o estado do cartão apareçam. Escolher apenas um CSV fechado de teste, depois de fazer uma cópia.
2. Tentar «Apagar» sem preencher código: deve apresentar uma mensagem imediata sem abrir confirmação e sem realizar pedido ao Arduino.
3. Introduzir um código incorreto (12+ caracteres) e confirmar: a mensagem deve indicar recusa de autorização, junto à operação, sem alegar que apagou.
4. Introduzir o código correto definido em `ODL_WEB_ADMIN_KEY`, confirmar e observar a consulta ao catálogo. **A lista só deve deixar de mostrar o ficheiro se o Arduino confirmar e a segunda consulta também confirmar a ausência.**
5. Nunca eliminar o ficheiro `A gravar`. Para «Apagar todos», usar exclusivamente um cartão de teste; o firmware pode criar imediatamente um CSV novo ao retomar a gravação, por isso uma lista com um ficheiro novo **não** significa falha.

O código de administração trafega por HTTP sem TLS: só operar numa rede privada de confiança; não o partilhar em chats, logs ou capturas.

## C. Regressão

- D2/D3 com impulsos de baixa tensão, 30 s, 5 min, 15 min, 1 h: os impulsos anteriores não devem mudar de estado retroativamente.
- Gravação contínua ao navegar ou exportar CSV; contadores SD e FIFO sem perdas.
- Navegação em direto / histórico entre CSV consecutivos e botão «Agora».
- Exportar uma sessão do Safari para JSON antes de recarregar ou fechar a página: os dados do navegador são voláteis.

**Para repetir testes locais:** `node tests/test_digital_graph.js`, `node tests/test_sd_delete_ui_rc5.js`, `python3 tests/test_sd_stream_cpp.py` e `python3 tests/test_csv_continuity.py ficheiro1.csv ficheiro2.csv`.
