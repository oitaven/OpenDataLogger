# OpenDataLogger 1.2.0-rc2e — revisão experimental de estabilidade

**Base:** código local 1.2.0-rc2d, fornecido em 11-12-2026. **Sem alterações ao algoritmo das interrupções digitais ou à aquisição GPT.**

## Correcções

1. **Rotação de ficheiros:** `sdStart(bool preserveEdgeCursor=false)` conserva o cursor dos eventos digitais apenas na rotação automática (`sdStart(true)`). Um início manual, uma recuperação ou uma nova sessão mantém o comportamento anterior de começar com os eventos actuais. Corrige a possibilidade de saltar eventos capturados entre o encerramento de um CSV e a abertura do seguinte.
2. **Sincronização FAT independente:** `sdFlush()` continua a enviar buffers de 512 bytes quando necessário. `sdSyncIfDue()` chama `File.flush()` aproximadamente a cada 5 segundos durante escrita contínua, sem reiniciar o relógio de sincronização por causa dos frequentes `File.write()`. Um `sdStop()` força a sincronização final. Uma escrita parcial conserva o sufixo pendente e não o apresenta como sincronizado.
3. **Diagnóstico SD:** `/api/sd/status` expõe `lastSyncAgeMs`, `syncCount`, `maxSdWriteUs`, `maxSdSyncUs`, `sdNeedsSync` e `downloadMaxWriteUs`. A interface apresenta o tempo máximo de escrita e sincronização, em milissegundos.
4. **Transferência CSV:** blocos do download aumentados de 256 para 512 bytes, mantendo um único envio por iteração e o tratamento de escritas parciais. O impacto sobre a responsividade Web **tem de ser medido na placa**; caso piore, voltar a 256 bytes.
5. **Versão unificada:** `ODL_FIRMWARE_VERSION` é a referência do Serial Monitor, `/api/status` e cabeçalho dos CSV. O HTML obtém a versão da API, em vez de mostrar uma etiqueta antiga. `WebPageCompressed.h` foi regenerado a partir de `WebPage.html`.

## Fora do âmbito (planeado)

- Modos digitais configuráveis de presença AC, estado DC e contador/frequência.
- Filtros analógicos, supressão de ruído e amplitude mínima de escala automática.
- Datas FAT correctas (a biblioteca SD pode apresentar 01/01/2000 apesar dos timestamps internos válidos).
- Optimizações maiores do servidor TCP, downloads paralelos e testes de longa duração.

## Segurança e limitações

Versão de **ensaio**. Foi testada com verificações estáticas, testes host C++ e JavaScript; **não foi compilada nem ensaiada numa UNO R4 WiFi real neste ambiente**. Preservar a 1.2.0-rc2d e os dados existentes. Nunca ligar directamente 230 V às entradas. O ZIP de distribuição não contém `arduino_secrets.h`; copiar o privado existente somente na instalação local.
