# Ensaio guiado — 1.1.0 RC2

**Antes do upload:** guardar a pasta funcional RC1, `arduino_secrets.h` em local privado e os CSV importantes. Parar a gravação no separador Sessões e fechar o ficheiro atual. Não testar eliminação no cartão de produção.

1. Abrir o `OpenDataLogger.ino` desta pasta no Arduino IDE. Selecionar UNO R4 WiFi. Fazer Verify; só prosseguir para Upload se compilar sem erros.
2. Abrir Serial Monitor 115200 baud. Se o cartão não for reconhecido depois do Upload, registar a falha. Um corte *total* de alimentação pode recuperar o cartão, como nos ensaios anteriores; não retirar nem inserir cartão sob tensão.
3. Confirmar no separador Sessões `ready=1`, `logging=1`, `errors=0` e verificar que `frames` e `bytes` aumentam. Antes de interpretar os gráficos, confirmar que a gravação está a funcionar.
4. Utilizar somente sinais de baixa tensão: D2/D3 são entradas digitais configuradas com `INPUT_PULLUP`, estado lógico ON quando ligadas a GND. Ligar D2 momentaneamente a GND, mantendo D3 sem fios longos ou contactos. Repetir invertendo os canais. **Nunca ligar 230 V aos pinos.**
5. Monitorizar uma janela de 30 s a 2 min. Fazer vários impulsos curtos e longos em D2 e D3. Confirmar que os picos anteriores não desaparecem e que atuar D2 não muda retroativamente a forma de onda de D3.
6. Exportar `CSV impulsos`; confirmar se há transições efetivas no canal oposto. Se houver, investigar *ruído/interferência elétrica*, não atribuir automaticamente ao gráfico.
7. Se possível, provocar um atraso HTTP longo com um download (sem desligar o cartão). Os flancos já recebidos não devem desaparecer depois de o histórico analógico se atualizar. Verificar os contadores `queueDrops`, `edgesOverwritten`, `missedEdges` e `errors` em `/api/diagnostics` e `/api/sd/status`.
8. Recuar no histórico SD e regressar a Agora. Confirmar que a visualização dos flancos continua coerente e que o registo SD não foi interrompido.

**Aceitação:** nenhum pico passado desaparece apenas por chegar um evento novo; as duas linhas digitais mantêm estados independentes; o navegador não representa como ON períodos sem dados suficientes; aquisição e gravação mantêm-se estáveis. Caso haja novas falhas, preservar o CSV dos flancos e o relatório de diagnósticos.
