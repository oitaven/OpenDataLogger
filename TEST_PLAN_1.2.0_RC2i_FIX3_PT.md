# Ensaio curto Wi-Fi: rc2i FIX3

1. Conservar a FIX2. Extrair a FIX3 numa pasta separada, copiar o `arduino_secrets.h`, compilar (*Verify*) e instalar. A compilação local Arduino Renesas ainda não foi executada.
2. Abrir o monitor série a 115200 baud. Um arranque normal deve mostrar `Wi-Fi STA: rede RedePrincipal, tentativa 1`, depois `WiFi.begin: estado=3, duracao=... ms`, `Modo Station activo`, IP `192.168.1.121`.
3. Se a primeira tentativa falhar, observar o estado exacto devolvido e o tempo. A FIX3 repete primeiro `RedePrincipal`, reiniciando WiFiS3 entre tentativas, e só depois tenta `RedeSecundaria`.
4. Se acabar em AP (`192.168.4.1`), não precisa de reiniciar: sem clientes activos ou downloads, a cada 120 s fará uma tentativa de recuperação STA para a rede principal, interrompendo brevemente o AP.
5. Quando tiver `192.168.1.121`, enviar `/api/diagnostics`, em particular `wifiBootAttempts`, `wifiBootLastStatus`, `wifiBootLastBeginMs`, `wifiApRetryAttempts`, `wifiApRecoveries`, `queueDropsBoot` e `queueDropsRuntime`.
6. Não repetir gravações longas nem descargas para este ensaio. A velocidade de 6–8 KB/s não foi abordada nesta FIX3.

**Atenção:** `WL_CONNECTED=3`, `WL_NO_SSID_AVAIL=1`, `WL_CONNECT_FAILED=4`, `WL_IDLE_STATUS=0`. O resultado exacto na placa depende do firmware do coprocessador ESP32-S3.
