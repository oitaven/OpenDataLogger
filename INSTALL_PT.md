# OpenDataLogger 1.2.0 — Instalação e utilização

> **AVISO DE SEGURANÇA — leitura obrigatória:** Antes de ligar qualquer sensor, o utilizador tem de projectar e validar o condicionamento e isolamento adequados. **A0–A5: 0–5 V DC**; **D2/D3: 0–5 V DC** (ambos relativamente ao GND). **Nunca aplicar directamente 12/24 V, 230 V AC, tensões negativas ou sinais acima de 5 V aos pinos**. Nos GPIO usados como saídas, o valor indicado pela Arduino é **até 8 mA por pino**; não corresponde à corrente permitida numa entrada. O ESP32-S3 utiliza pinos de 3,3 V. Ler [Segurança eléctrica e limites dos pinos](HARDWARE_SAFETY_PT.md).

## Material

- Arduino UNO R4 WiFi, ligação USB para programação e alimentação adequada.
- Opcional: módulo microSD **compatível com sinais da UNO R4 e com adaptação de níveis eléctricos adequada**; cartão FAT16/FAT32. Ligações SPI de referência: CS D10, MOSI D11, MISO D12, SCK D13, GND e alimentação conforme o módulo.
- Sensores para entradas analógicas ou sinais digitais lógicos D2/D3 (nunca tensão de rede directa).

## Preparação

1. Instalar Arduino IDE 2 e o pacote de placas Arduino UNO R4 Boards; seleccionar UNO R4 WiFi.
2. Copiar `arduino_secrets.h.example` para `arduino_secrets.h`; substituir os campos de exemplo por credenciais privadas e uma palavra-passe forte do AP. Preencher `ODL_WEB_ADMIN_KEY` para as funções administrativas que o exigem.
3. Abrir `OpenDataLogger.ino`. Todos os ficheiros `.h` e `WebPage.ino` devem ficar na mesma pasta `OpenDataLogger`.
4. Executar **Verify** e **Upload** e abrir o Serial Monitor a 115200 baud. Abrir no navegador o endereço anunciado. Se o módulo microSD não for reconhecido logo após um Upload, um ciclo completo de desligar/ligar a alimentação poderá ser necessário em alguns módulos; não é uma função garantida de recuperação.

## Primeiro contacto

1. Em **Monitorização**, seleccionar DEMO se ainda não estiverem ligados sensores; escolher REAL para os pinos físicos.
2. Em **Canais**, escolher nomes, tipos, unidades e modos digitais. **Se o cartão estiver a gravar, o Arduino não permite gravar alterações**. A interface avisa e permite ir a **Sessões** para parar; os campos por guardar são mantidos enquanto a página não for recarregada.
3. Em **Sessões**, iniciar/parar gravações, consultar o catálogo, obter CSV bruto ou legível e consultar um ficheiro no gráfico.
4. Em **Sistema**, consultar NTP, erros de SD, falhas de aquisição e contadores `queueDropsBoot`, `queueDropsRuntime`, `missedSlots` e `edgesTotal`.
5. Em **Análise**, configurar triggers/alarmes e consultar resultados. Estes modos são funcionalidades experimentais e não devem ser usados para actuação de segurança.

## Modos digitais — escolha rápida

- **Registo integral de flancos:** guardar todas as transições detectadas com timestamp. Recomendado para impulsos ou investigação do sinal.
- **Estado digital:** lógica estável 0/1 com tempo de estabilização e inversão opcional; não preserva todos os ressaltos no CSV.
- **Presença de impulsos AC:** detecta actividade periódica (quatro flancos com intervalos 2–30 ms, desactiva após ~350 ms sem flancos), não mede directamente tensão AC. Uma entrada mantida a nível fixo não é um sinal de impulsos.

Para alterar modos ou calibração, parar primeiro a gravação SD.

## Saída e dados

Os ficheiros ODLnnnn.CSV contêm metadados e registos `S;` (amostras) e `E;` (eventos), com o tempo relativo preservado quando não existe hora NTP. Fechar uma sessão no separador Sessões antes de retirar o cartão. A transferência HTTP de ficheiros grandes pode ser lenta; leitura directa do cartão é uma alternativa.

Para limites e segurança: [LIMITACOES_PT.md](LIMITACOES_PT.md).
