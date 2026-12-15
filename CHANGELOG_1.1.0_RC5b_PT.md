# OpenDataLogger 1.1.0 RC5b — ensaio de HTTP comprimido e DHCP

**Data:** 27-11-2026. **Estado:** candidato experimental; **não compilado no Arduino IDE nem ensaiado na placa**. Base: ZIP 1.1.0 RC5a, com a página comprimida em gzip.

## Evidência do ensaio com RC5a

- HTTP da página: `Content-Encoding: gzip`, `Content-Length: 40228`.
- `httpSlowEndpoint=8` corresponde ao carregamento de `/` ou `/index.html`.
- `maxHttpUs=4446266` e `httpMaxHandlerUs=4436315`: o tempo maior decorreu durante processamento/envio da página, não sobretudo no `flush()`/`stop()` (respetivos máximos: 5874 e 7748 µs; **podem pertencer a pedidos distintos**).
- Aquisição a 250 ms e SD ativo: `queueDrops=0`, `skippedIrqPeriods=0`, `sdDroppedBytes=0`, `sdPartialWrites=0`, `sdReady=1`, `sdLogging=1`, `sdInitAttempts=1`.
- A página em direto pareceu mais fluida no ensaio do utilizador, mas **as pausas periódicas não estão demonstradamente eliminadas**.

## Alterações exclusivamente dirigidas

1. O HTML gzip é transmitido em blocos de **512 bytes**, em vez de 256. Para 40228 bytes são 79 blocos em vez de 158. Mantém a conservação de sufixos em escritas TCP parciais, a saída HTTP com `Content-Length`, e a execução de manutenção de aquisição/microSD entre blocos.
2. Depois de o WiFiS3 declarar `WL_CONNECTED`, o arranque permite até **4 s adicionais** para o endereço IPv4 DHCP ser conhecido. Serve FIFO/matriz durante a espera. Se ainda não houver IP, indica-o de forma explícita, em vez de anunciar um URL `http://0.0.0.0` como se fosse válido. O modo AP não foi alterado.
3. Identificação de versão coerente `1.1.0-rc5b` no firmware, na página, API e cabeçalho CSV. Os formatos de registos **não foram alterados**.

## Não alterado

- GPT e ADC, interrupções D2/D3, correções de apresentação digital, conversões NTC.
- Inicialização e escrita do microSD, rotação de ficheiros, tentativas espaçadas de recuperação, exportações e eliminação.
- Reconexão STA depois do arranque; transferências CSV cooperativas.

## Riscos e limites

- Chamadas `WiFiClient::write()` continuam a poder bloquear no firmware WiFiS3; usar blocos maiores não garante que o tempo de resposta seja menor, tem de ser medido na placa.
- Não existe garantia de recuperação do microSD após Upload ou corte de energia; não retirar nem apagar ficheiros ativos.
- A nova espera de DHCP ocorre **apenas no arranque após associação Wi-Fi** e termina no máximo após 4 s, para não impedir a aquisição indefinidamente.
- Compilação real Arduino Renesas UNO R4 ainda pendente; não substituir uma versão funcional só porque os testes de sintaxe passaram.
