# OpenDataLogger 1.2.0-rc2i-fix1 TEST — 14 de dezembro de 2026

## Correcção de ligação (RAM)

Na rc2i, o aumento da FIFO para 128 elementos (128 × 20 bytes) provocou um erro do linker no Arduino UNO R4 WiFi: sobreposição entre `.heap` e `.stack_dummy`.

**Correcção única de memória:** o histórico circular *em RAM destinado à interface Web* passa de **4096 para 3072 bytes** (liberta 1024 bytes). A FIFO de aquisição mantém **128 elementos / 127 úteis**, suficientes para armazenar cerca de **12,7 segundos de amostras a 100 ms** se não forem consumidas. O registo histórico de longa duração continua no cartão SD, sem qualquer alteração ao formato CSV, blocos de escrita de 512 bytes ou blocos de download de 1024 bytes.

Com dois canais NTC activos e dois digitais (12 bytes/registo), a janela instantânea em RAM passa de ~34,0 s para ~25,5 s a 100 ms. O separador Sessões e os dados SD não são apagados por esta alteração.

O erro reportado na rc2i: `.stack_dummy` [0x20007b00..0x20007eff] e `.heap` [0x20005b78..0x20007b77] sobrepostos por 120 bytes. Reduzir 1024 bytes de dados globais deve, **assumindo a mesma configuração do Arduino IDE e bibliotecas**, criar aproximadamente **904 bytes de folga** entre estas áreas reservadas. Esta é uma previsão do mapa de memória, **não uma compilação Renesas efectuada neste ambiente**.

O NTP por UDP, a separação `queueDropsBoot`/`queueDropsRuntime`, os três modos digitais e a aquisição por GPT permanecem inalterados.

## Instalação

Substituir a pasta do sketch pela do ZIP (ou aplicar as duas alterações de configuração em `OpenDataLogger.ino`), copiar o `arduino_secrets.h` e executar **Verify**. Esta correcção só resolve a ocupação RAM; não altera a velocidade dos downloads.

## Validação

Testes unitários disponíveis no projecto executados; não foi possível fazer ligação com o core `arduino:renesas_uno:unor4wifi` neste ambiente. Confirmar compilação na placa antes de instalar.
