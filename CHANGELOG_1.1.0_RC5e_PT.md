# OpenDataLogger 1.1.0 RC5e — recuperação SPI: experiência controlada

## Contexto verificado em 27 de novembro de 2026

Após o Upload de várias revisões, o Arduino UNO R4 WiFi manteve o microSD indisponível (`ready=0`, `logging=0`) sem desligar a alimentação. Duas verificações mostraram `initAttempts=3` e depois `initAttempts=5`, `recoveries=0`; cada tentativa demorou aproximadamente 2100 ms. Cortar completamente a alimentação permitiu voltar a detetar o cartão, sem o retirar.

A biblioteca Arduino SD já executa na própria inicialização os impulsos de relógio SPI com CS inativo e os comandos de entrada em SPI. Repetir `SD.begin()` não é, portanto, um mecanismo de reinicialização elétrica.

## Mudanças de código, partindo da RC5d

1. Conservado o arranque normal, com uma única chamada inicial a `SD.begin(D10)`. Mantida a aquisição GPT, as interrupções digitais, a gravação CSV e a interface da RC5d.
2. **Limitadas as tentativas automáticas a três no total** (a inicial e duas retentativas a cada 45 segundos, quando não existem acessos Web recentes). Depois disso, deixam de ocorrer as pausas repetitivas de cerca de 2,1 s. Trade-off: um cartão introduzido posteriormente não será detetado automaticamente depois deste limite, até nova intervenção/reinício.
3. Criado um teste manual pela porta série: enviar `S` a 115200 baud. Apenas se `sdReady=0`, sem gravação e sem transferência, efetua `SPI.end()`, mantém D10/CS a HIGH, executa `SPI.begin()` e tenta **uma só vez** `SD.begin()`. Não comuta a alimentação física.
4. Se a tentativa manual resultar, o firmware cria automaticamente uma nova sessão SD. Se falhar, informa da duração e da possibilidade de precisar de cortar completamente a alimentação.
5. Novos campos em `/api/sd/status`: `retryHalted`, `spiRearmAttempts`, `spiRearmSuccesses`, `lastSpiRearmDurationMs`. Em `/api/diagnostics`: `sdRetryHalted`, `sdSpiRearmAttempts`, `sdSpiRearmSuccesses`.
6. A página Sessões distingue `retryHalted=1` de uma nova tentativa automática ainda pendente.
7. O monitor série é interrogado apenas a cada 100 ms para evitar sobrecarga do loop.

## O que **não** está resolvido

- Não há prova de que `SPI.end()/begin()` consiga recuperar o cartão. Esse é o propósito do ensaio no Arduino real.
- O firmware não pode cortar fisicamente a alimentação do leitor SD na ligação atual.
- O SD continua a não ser protegido contra perda da alimentação durante uma escrita.
- Não há recuperação garantida se a biblioteca bloquear, se o leitor for retirado a quente, ou se o cartão falhar durante uma sessão.
- Ainda falta compilar com a Arduino IDE/CLI e validar a RC5e na placa.

## Testes locais

- Testes JavaScript da reconstrução digital, frescura Web, interface de eliminação SD: passaram.
- Teste de streaming C++ com escritas TCP parciais: passou.
- Teste C++ da lógica **real** de recuperação (mock de SPI/SD/Serial), incluindo retentativas limitadas, recusa durante gravação e reinício após sucesso: passou.
- 28 801 amostras consecutivas nos CSV reais `ODL0019`/`ODL0020`: passaram.
- GZIP reconstruído e validado por descompressão exata: passou.

A RC5e é estritamente **experimental**. Não substitui a RC5d operacional até Verify e ensaio físico.
