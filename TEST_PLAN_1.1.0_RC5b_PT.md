# Ensaio de estabilização — 1.1.0 RC5b

## Preparação

Conservar a RC5a instalada durante a recolha noturna. Guardar a pasta RC5a, as credenciais privadas e os CSV importantes. Antes de instalar RC5b, parar e finalizar a sessão em curso, fazer **Verify** no Arduino IDE, confirmar Flash e RAM e só depois efetuar Upload. Nunca testar «Apagar todos» em dados de valor.

## Verificações

1. Confirmar no Serial Monitor `OpenDataLogger 1.1.0-rc5b TEST`, endereço DHCP válido (ou aviso de DHCP pendente), `SD detectado` e início de gravação. Se o SD falhar após Upload, este problema continua por diagnosticar; não o atribuir automaticamente à RC5b.
2. Verificar `curl -s -D - -o /dev/null http://192.168.1.121/`: resposta 200, `Content-Encoding: gzip`, `Content-Length` correspondente ao pacote.
3. Recarregar a página 3 vezes, com pelo menos 10 s entre carregamentos. Após cada carregamento, consultar `/api/diagnostics` e registar `httpSlowEndpoint`, `httpSlowestMs`, `httpMaxHandlerUs`, `maxHttpUs`, `maxLoopGapMs` e `httpSlowRequests`. Comparar com a RC5a (**4,446 s** para a página). Os valores máximos só se reinicializam com o microcontrolador.
4. Permanecer na Monitorização 15 minutos sem recarregar e observar se as pausas se repetem. Se surgirem, consultar `/api/diagnostics` **e** `/api/sd/status`. Distinguir carregamento inicial (endpoint 8) de streaming (endpoint 3) e consultas SD (4/5/6).
5. Confirmar `queueDrops=0`, `skippedIrqPeriods=0`, `sdDroppedBytes=0`, `missedEdges=0`, e `frames`/`bytes` a crescer. Repetir com flancos curtos em D2 e D3, janelas de 30 s, 5 m e 1 h.
6. Confirmar navegação histórica, CSV legível e download CSV, e testar o relatório de `downloadsCompleted`/`downloadsAborted`.

## Código de categorias HTTP

- 1: status; 2: diagnostics; 3: bin; 4: catálogo SD; 5: histórico SD; 6: download; 7: eliminação; 8: página; 9: estado SD; 10: outros SD; 11: dados; 12: controlo.

Se qualquer controlo digital passar a reescrever acontecimentos anteriores, ou houver perdas na aquisição, regressar à RC5a guardada e manter os CSV preservados.
