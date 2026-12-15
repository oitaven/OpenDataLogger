# Teste breve rc2i — primeiro arranque

1. Guardar a rc2h. Extrair a rc2i para uma pasta independente e copiar o
   `arduino_secrets.h` privado. No IDE escolher UNO R4 WiFi e executar **Verify**.
2. Com o cartão SD desligado da gravação quando conveniente, efectuar Upload.
   Confirmar no Serial `OpenDataLogger 1.2.0-rc2i TEST`.
3. Sem abrir a página no Safari, observar a mensagem de sincronização NTP UDP.
   Se a rede bloquear UDP/123, a sincronização pode falhar: manter os dados de
   `/api/diagnostics`, nomeadamente `ntpMode`, `ntpUdpReplies`, `ntpUdpErrors`,
   `ntpUdpTimeouts`, `ntpQueries`, `ntpRetryDone`.
4. Abrir `/api/status`: `clockSource=1` significa hora de rede;
   `clockSource=2` significa hora do Safari; `clockSource=0` sem hora.
5. Abrir `/api/diagnostics` após o arranque e verificar `queueCapacity=127`,
   `queueDropsBoot` e `queueDropsRuntime`. Depois abrir a página principal e
   verificar se `queueDropsRuntime` aumenta. A 100 ms, a inicialização Wi-Fi
   (~11 s) deverá caber na FIFO, caso nenhum outro atraso relevante ocorra.
6. Confirmar monitorização e gravação SD normais. Não repetir descargas de 10 MB.

Se houver falha de compilação ou bloqueio inesperado, reverter à rc2h conservada.
