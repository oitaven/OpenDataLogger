# OpenDataLogger 1.2.0-rc2h TEST — manutenção da aquisição e das transferências

Base: **rc2g TEST FIX1**, sem modificações à ISR de temporizador GPT, à arquitectura de amostras e aos três modos de processamento digital.

## Alterações

1. **Timestamps D2/D3:** `DigitalTimestamp.h` reconcilia a leitura de `millis()` e `micros()` quando uma transição acontece na fronteira entre milissegundos. Os cálculos são em aritmética modular para sobreviver à rotação de `micros()` (~71,6 min). O contador `timestampUnaligned` nos diagnósticos identifica casos que não puderam ser reconciliados (diferença >1 ms); nesses casos o firmware conserva o comportamento anterior. Não é uma garantia de exactidão de microssegundos sem calibração física.
2. **Download adaptativo (ensaio):** mantém o máximo de 1024 bytes por escrita, mas reduz automaticamente o bloco (até 128 bytes) após escritas superiores a 500 ms e recupera progressivamente após várias escritas rápidas. Se a FIFO GPT já tiver pelo menos 8 amostras pendentes, adia o início da próxima escrita. **Não consegue interromper uma chamada WiFiS3 que já esteja bloqueada**. Por isso, downloads continuam a poder provocar perdas, especialmente a 100 ms.
3. **Diagnóstico SD:** `/api/sd/status` adiciona `downloadChunkBytes`, `downloadDeferrals`, `downloadLastWriteUs`. A página Sistema apresenta o bloco corrente e o número de adiamentos.
4. **Menos tráfego no separador Sessões:** consultas de aquisição passam a cadência reduzida quando não há canais em registo integral. Com um canal integral, mantém-se no máximo um intervalo-alvo de 200 ms; com dois, 140 ms, para limitar o risco de perder flancos da RAM circular. A aquisição GPT e as interrupções nunca são desligadas por mudar de separador.
5. **Interface:** reparado o indicador `undefined bytes/registo` do descodificador binário e distinguido o número de flancos integrais presentes no histórico Web dos contadores físicos em Sistema.

## Limitações

- A velocidade real só pode ser comprovada no UNO R4 WiFi. **Esta revisão não garante aumento de KB/s.** A adaptação de blocos pode reduzir a velocidade ao tentar preservar dados.
- O ring buffer de flancos (128) continua a ter capacidade limitada; não garante preservar na Web todos os flancos de uma entrada AC contínua se a comunicação demorar demais. Se a integridade é crítica, usar SD e evitar downloads durante gravação.
- Não foi possível fazer **Verify** Renesas nem ensaio físico neste ambiente. O pacote inclui testes de host e requer Verify/Upload no Arduino IDE.
