# Plano de ensaio 1.2.0-rc2f — sem tensão de rede directa

1. Salvar rc2e e copiar `arduino_secrets.h` exclusivamente na pasta local 1.2.0-rc2f. Verify/Upload e confirmar `OpenDataLogger 1.2.0-rc2f TEST` no Serial.
2. Com o cartão SD, sem gerador de impulsos, verificar uma sessão com timestamps e amostras. Ligar/desligar SD apenas pelo Web; a deteção SD após Upload pode exigir ciclo de alimentação (problema hardware/boot ainda em estudo).
3. Em **Canais**, com SD parado: configurar D2 para «Presença AC». Confirmar modo 1 depois de recarregar e depois de reiniciar o Arduino; os canais analógicos e calibrações devem manter a configuração anterior.
4. Com fonte isolada de impulsos de 50 Hz, testar alternância ON/OFF e verificar CSV: `# D;6;mode=1`, eventos E apenas nas mudanças de estado, amostras S a 250 ms. D3 mantém eventos integrais se estiver no modo 0. Comparar contadores de FIFO, perdas e tempos SD.
5. No Web seleccionar Filtro 0/1/3/10 s e amplitudes 0/1/3/5 °C; confirmar que o CSV guarda os valores originais, sem alteração.
6. Parar a gravação, iniciar descarga de um CSV pequeno (p.ex. 50 KB) e verificar integridade e contadores. Testar 1 MB só se o primeiro não causar perdas. Não tentar 10 MB durante uma aquisição importante nesta versão.
7. Restituir D2 para modo 0, confirmar que os flancos brutos regressam à Web e ao CSV.
8. Recolher diagnostics e SD status para comparar com rc2e. Monitorizar acima de tudo `queueDrops`, `skippedIrqPeriods`, `maxLoopGapMs`, `downloadSlowWrites`, `sdMissedEdges`.
