# OpenDataLogger 1.2.0 RC2c1 — correção de compilação

Base: RC2c original. Erro observado no Arduino IDE UNO R4 WiFi: quatro variáveis NTP referidas na função `sendDiagnostics()` antes de serem declaradas no mesmo `.ino`.

## Correção
- Acrescentar declarações antecipadas com `extern` para os quatro contadores usados por `sendDiagnostics()` (`ntpQueries`, `ntpRetryDone`, `ntpLastQueryDurationMs` e `ntpMaxQueryDurationMs`). As definições com valores iniciais e `ntpNextQueryMs` ficam junto da lógica NTP, no seu local original.
- Identificar o build como `1.2.0-rc2c1` no Serial Monitor, `/api/status` e nos novos CSV, para evitar confusão com a RC2c não compilável.
- Adicionar um teste de regressão que verifica a ordem das declarações.

Não foram alteradas as rotinas de aquisição GPT, IRQ D2/D3, FIFO, Wi-Fi, leitura do cartão, lógica NTP ou conteúdo Web.

## Limitação de validação
Foram executados testes locais, incluindo um teste do código real da rotina NTP com mocks `g++`, mas não há `arduino-cli`/toolchain Renesas disponível neste ambiente para realizar **Verify real**. A compilação completa deve ser verificada pelo Arduino IDE antes do Upload.
