# OpenDataLogger 1.2.0-rc2f TEST — modos digitais e visualização analógica

Base: 1.2.0-rc2e. **Versão experimental, requer Verify e testes físicos no Arduino UNO R4 WiFi.**

1. `DigitalProcessing.h`: modo por canal D2/D3, guardado numa nova secção EEPROM sem modificar os formatos existentes. Padrão 0 (todos os flancos); modo 1 (presença AC). O modo 1 requer 4 flancos sucessivos com intervalos entre 2 e 30 ms; passa a OFF 350 ms após o último flanco. Os impulsos originais continuam a ser observados pela ISR e pelo anel RAM; no CSV são registados os estados derivados, mais amostras periódicas do estado. **Não utilizar esta detecção como dispositivo de segurança.**
2. Web: selector de modo nos canais digitais. Tem de parar o SD para alterar. A mudança é guardada na EEPROM, sem migrar as calibrações existentes. O modo 1 evita transmitir os flancos AC brutos pelo protocolo binário Web; a curva usa as amostras temporizadas do estado filtrado.
3. Visualização: filtro exponencial opcional de 1, 3 ou 10 s, sem alterar amostras nem CSV; amplitude automática mínima de 1/3/5 °C para NTC. A opção padrão é suavização desligada e amplitude 3 °C; para procurar picos escolher 'Desligado'.
4. CSV Wi-Fi: transferência em blocos de 1024 bytes (antes 512), com medição de tempos e escrita parcial. Continua a ser experimental: é necessário medir desempenho real e perdas FIFO no hardware. O leitor SD no Mac continua recomendado para ficheiros grandes.
5. A aquisição GPT e a ISR de flancos **não foram substituídas**, mas foi acrescentada contagem/temporização leve para detecção AC na ISR; não existe medição de RMS nem da tensão de rede.

## Restrições e verificações
- Fazer cópia de segurança da rc2e e do cartão. Nunca copiar `arduino_secrets.h` para GitHub.
- Executar Verify no Arduino IDE. Testar primeiro sem 230 V e usar gerador isolado de 50 Hz para ensaiar o modo de presença.
- Medir `queueDrops`, `skippedIrqPeriods`, `sdMissedEdges`, `maxSdWriteUs` e `downloadMaxWriteUs` antes e durante o download.
- Configurar o modo enquanto o SD estiver parado, iniciar uma nova sessão e validar o cabeçalho `# D;...;mode=1`.
- Os registos `E` em modo 1 são estados lógicos derivados: os números de sequência podem saltar intencionalmente porque os flancos físicos intermédios não são gravados. O formato mantém os campos originais para os leitores de histórico.
- Se o modo de presença falhar impulsos reais do optoacoplador, voltar ao modo 0 e recolher os intervalos dos flancos; os limiares actuais são valores iniciais para testes de 50 Hz.
