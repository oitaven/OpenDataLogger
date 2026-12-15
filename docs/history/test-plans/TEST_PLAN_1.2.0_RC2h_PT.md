# Teste rc2h no Arduino UNO R4 WiFi

1. Guardar a rc2g FIX1 e a rc2d. Copiar `arduino_secrets.h` para uma pasta nova. Arduino IDE > UNO R4 WiFi > **Verify**. Não instalar se não compilar.
2. Em `/api/status`, confirmar `1.2.0-rc2h`. Em `/api/diagnostics`, observar `timestampUnaligned` após algumas comutações isoladas em D2/D3. Não usar ligações de rede expostas.
3. Na página Monitorização verificar que aparece o número de **bytes/registo** e que os estados digitais acompanham o sinal. Na página Sessões verificar que os flancos só são contados como históricos no modo integral; os contadores físicos continuam em Sistema.
4. Comparar um CSV de ~500 KB e outro de ~10 MB na rc2g e na rc2h, com e sem gravação SD, anotando KB/s e os valores antes/depois de `queueDrops`, `maxQueueDepth`, `downloadMaxWriteUs`, `downloadChunkBytes`, `downloadDeferrals`, `downloadsCompleted`. *O ensaio longo pode perder amostras; não usar para medições críticas.*
5. Gravar 2 minutos a 100 ms, parar, confirmar `# END`, contagem de linhas S e E e `sdDroppedBytes=0`. Comparar os timestamps dos eventos físicos; devem ser não decrescentes salvo ressalvas reais de clocks.
6. Se houver regressão de aquisição ou falha SD, regressar à rc2g FIX1 e enviar o diagnóstico.
