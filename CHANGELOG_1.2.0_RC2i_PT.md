# OpenDataLogger 1.2.0-rc2i TEST — 14 de Dezembro de 2026

Revisão incremental sobre a **rc2h**, sem alterações à aquisição GPT,
às interrupções de D2/D3, aos filtros digitais e analógicos ou à estrutura CSV.

## Correcções entregues

1. **NTP independente do navegador**: quando o Safari fornece a hora (`clockSource=2`),
   o firmware deixa de cancelar as restantes tentativas de NTP. Uma resposta NTP
   válida (`clockSource=1`) passa a ser preferida; a mudança fica registada
   num marcador `# CLOCK` no CSV já aberto. Nenhum registo anterior é alterado.
2. **SNTP/UDP por omissão**: `pool.ntp.org` por UDP/123 é agora a origem preferida,
   em vez de depender exclusivamente de `WiFi.getTime()` do coprocessador.
   O servidor pode ser personalizado em `arduino_secrets.h`, por exemplo
   `#define ODL_NTP_SERVER "192.168.5.10"` (apenas se houver um servidor real nesse IP).
   Para regressar ao comportamento antigo, acrescentar
   `#define ODL_NTP_USE_COPROCESSOR` e **não** definir `ODL_NTP_SERVER`.
   DNS e envio UDP podem bloquear no WiFiS3; as retentativas continuam limitadas.
3. **FIFO duplicada**: 128 elementos, dos quais 127 úteis, aproximadamente
   12,7 segundos de autonomia a 100 ms. Ocupa mais **1 280 bytes de RAM**
   que a rc2h (cada `CaptureFrame` ocupa 20 bytes).
4. **Diagnósticos de perdas**: novos campos `queueCapacity`, `queueDropsBoot`
   e `queueDropsRuntime` em `/api/diagnostics`. O valor `queueDropsBoot`
   é capturado no fim de `setup()`, depois do arranque SD; não inclui os bloqueios
   de carregamento do HTML, que passam a `queueDropsRuntime`.

## Limitações e precauções

- **Não é uma correcção da velocidade de downloads.** Os 6–8 KB/s observados
  continuam um ponto de trabalho separado. Não foi alterado o tamanho dos blocos.
- A FIFO maior absorve bloqueios mais longos, mas não garante ausência de perdas
  acima da sua capacidade. Em taxas de aquisição superiores, a autonomia diminui.
- O NTP por UDP só funciona quando a rede permite UDP/123 e resolução DNS.
  O Safari permanece como fallback, mas a interface não substitui SNTP verdadeiro.
- Testes host C++ e JS/Python executados; **não houve Verify com o Arduino Renesas
  nem ensaio no UNO R4 WiFi neste ambiente**.
- O ficheiro `arduino_secrets.h` privado não está no ZIP: copiar o existente.
- Não publicar no GitHub antes da validação física.
