# OpenDataLogger 1.0.4a — teste de inicialização microSD

**Patch mínimo de diagnóstico** sobre o ZIP 1.0.4 experimental, não validado fisicamente.

- Em `OptionalSD.h`, removida a sondagem directa `Sd2Card` / `SdVolume` que precedia `SD.begin()` na 1.0.4. Agora é executado apenas `SD.begin(ODL_SD_CS_PIN)` (como na 1.0.3).
- A capacidade (`volumeKiB`) fica a 0 / indisponível neste ensaio, **não** significa cartão com 0 bytes.
- Novo texto no Serial Monitor: `OpenDataLogger 1.0.4a SD-test` e `SD init: 1.0.4a single SD.begin test`.
- Todo o restante código da 1.0.4 foi mantido. A correção é uma hipótese técnica a validar; não comprova a causa da falha.

## Instalação

1. Conservar cópia do projecto 1.0.4 actual e dos CSV importantes. Antes de reprogramar, copiar eventuais sessões do navegador.
2. Descompactar este ZIP numa **pasta separada**, mantendo a pasta de sketch com o nome `OpenDataLogger`.
3. Copiar o `arduino_secrets.h` **do Mac**, que não é distribuído no ZIP e não deve ser publicado.
4. Abrir `OpenDataLogger.ino`, Verify e depois Upload para UNO R4 WiFi.
5. Consultar Serial Monitor 115200 baud e `http://192.168.1.121/api/sd/status`; procurar `ready:1, logging:1`, novo nome de ficheiro e crescimento de `frames`/`bytes`.
6. Se continuar `ready:0`, não presumir avaria do cartão: investigar alimentação, ligação SPI, inicialização, biblioteca e estado FAT com a placa desligada.

**Advertência:** Upload reinicia a placa; perde os dados ainda só em RAM. Não retirar/ligar cartão ou fios com a placa alimentada.
