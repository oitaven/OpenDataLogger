# OpenDataLogger 1.1.0 RC5 — Estabilização experimental

**Data:** 27-11-2026. **Base:** pacote RC4, mantendo todas as correções dos canais D2/D3 da RC2–RC4 e as transferências cooperativas SD da RC3.

## Alterações realizadas

1. **Instrumentação HTTP por tipo de pedido.** O endpoint `/api/diagnostics` indica o tipo do pedido HTTP mais lento, quantos demoraram mais de 2 segundos e máximos de tempo nas fases de construção da resposta, `WiFiClient::flush()` e `WiFiClient::stop()`. A página Sistema traduz os códigos e apresenta os valores em milissegundos. Os contadores reiniciam com o Arduino.
2. **Apagar ficheiros SD com confirmação verificável.** A interface exige um código administrativo plausível e cartão disponível **antes** de mostrar a confirmação. Interpreta códigos HTTP 403, 404, 409 e 503 mesmo que o firmware devolva texto em vez de JSON. Dá feedback na zona dos ficheiros e junto ao ficheiro escolhido. Só anuncia sucesso depois de `deleted=1` e de uma nova consulta ao catálogo sem o nome apagado. Uma falha de catálogo é apresentada como não verificada, nunca como eliminação garantida.
3. **Apagar todos.** Mantém as duas confirmações; após operação, consulta novamente estado SD e catálogo. Um ficheiro novo pode surgir se o firmware retomar automaticamente a gravação. Em caso de erro (incluindo remoção parcial), volta a consultar o catálogo, em vez de deixar uma lista em cache.
4. **Versão coerente:** identificação firmware, página e cabeçalho CSV atualizados para `1.1.0-rc5`.

## O que **não** foi alterado

- Aquisição por GPT, anéis FIFO, D2/D3 e respetiva reconstrução no navegador, calibrações e trigger.
- `SD.begin()`, retentativas do SD, supervisor Wi-Fi, download CSV, formato de registos S/E e navegação histórica.
- O tratamento de `flush()` e `stop()` permanece intocado: **a RC5 identifica qual fase bloqueia, não promete eliminar o bloqueio**. Alterar a semântica de fecho de sockets sem ensaio real podia introduzir respostas truncadas ou perda de dados.

## Testes locais efetuados

- Sintaxe do JavaScript extraído de `WebPage.ino`: OK.
- Isolamento e estabilidade dos canais digitais (testes anteriores): OK.
- Fluxo de eliminação em teste simulado: sem chave, HTTP 403 texto, remoção confirmada, ausência no catálogo e cartão indisponível: OK.
- Streaming C++ com cliente simulado a aceitar escritas parciais e timeout: OK.
- `ODL0019.CSV` + `ODL0020.CSV`: **28 801 amostras** consecutivas de 250 ms, incluindo fronteira de ficheiros: OK.
- **Não efetuados**: Arduino IDE Verify/Upload nem ensaios físicos com UNO R4 WiFi. Ver plano de testes.

**Atenção:** com a RC3 já se mediram 92% de Flash. A compilação real é requisito obrigatório antes de instalar esta RC5. Conservar uma cópia da RC4 funcional e do `arduino_secrets.h`, que nunca deve ser publicado.
