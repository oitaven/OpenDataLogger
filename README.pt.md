# OpenDataLogger · Arduino UNO R4 WiFi

**Versão 1.2.0** · Código aberto · [Licença MIT](LICENSE)  
**Ricardo Oitavén (CT1EBQ)** com a colaboração da **Eyla (ChatGPT, OpenAI)** · [Créditos](AUTHORS.md)  
**[English](README.md)** · **Português** · [Instalação](INSTALL_PT.md) · [Segurança eléctrica](HARDWARE_SAFETY_PT.md)

> Registador de dados genérico com interface Web local: **seis entradas analógicas (A0–A5)**, **duas entradas digitais por interrupção (D2/D3)**, gravação em **microSD**, histórico, análise e visualização em tempo real.

![Interface de monitorização do OpenDataLogger](docs/images/live-acquisition.jpg)

*Monitorização no navegador. Algumas imagens são de versões de desenvolvimento anteriores e os controlos podem apresentar pequenas diferenças na v1.2.0.*

## Funcionalidades

| Área | Capacidade |
|---|---|
| Aquisição | Temporizador GPT, canais analógicos configuráveis e registo independente de flancos digitais. |
| Três modos digitais | Flancos integrais; estado com anti-ressalto e inversão; presença de impulsos periódicos. |
| Gravação | Sessões microSD em CSV, importação, exportação e reprodução. |
| Gráficos | Eixo temporal comum, faixas independentes, cursores, escalas e suavização visual opcional. |
| Análise | Canais calculados, alarmes, triggers, estatísticas e matriz LED. |
| Rede | Wi-Fi local, sincronização NTP e Access Point de contingência. |

### Sinais analógicos e digitais sincronizados

![Canais analógicos e digitais na mesma escala temporal](docs/images/synchronised-traces.jpg)

### Configuração e análise

| Configuração dos canais | Análise e alarmes |
|:--:|:--:|
| ![Configurar canais](docs/images/channel-settings.jpg) | ![Análise e alarmes](docs/images/analysis-and-alarms.jpg) |

### Sessões e reprodução

| Gestão das sessões | Reprodução de uma sessão |
|:--:|:--:|
| ![Sessões](docs/images/browser-sessions.jpg) | ![Reprodução](docs/images/session-replay.jpg) |

### Hardware e diagnóstico

| Arduino UNO R4 WiFi | Matriz LED |
|:--:|:--:|
| ![Placa UNO R4 WiFi](docs/images/uno-r4-wifi-hardware.jpg) | ![Matriz LED com sinal](docs/images/led-matrix-waveform.jpg) |

![Diagnóstico de aquisição e Wi-Fi](docs/images/system-and-wifi.jpg)

## Instalação rápida

1. Instalar o **Arduino IDE 2** e o pacote **Arduino UNO R4 Boards**; seleccionar **Arduino UNO R4 WiFi**.
2. Clonar o repositório ou descarregar o ZIP. Manter os ficheiros `.ino` e `.h` na pasta `OpenDataLogger`.
3. Copiar `arduino_secrets.h.example` para `arduino_secrets.h` e configurar a rede e as credenciais privadas. **Nunca publicar esse ficheiro.**
4. Abrir `OpenDataLogger.ino`, executar *Verify* e *Upload* e consultar o endereço IP no monitor série a **115200 baud**.
5. Abrir o endereço no navegador. Testar **DEMO** sem sensores; para medir sinais reais, construir primeiro as interfaces eléctricas apropriadas.

Manual: [INSTALL_PT.md](INSTALL_PT.md) · [Modos digitais e filtros](MODOS_E_FILTROS_PT.md) · [Limitações](LIMITACOES_PT.md).

## ⚠️ Segurança eléctrica: adaptação obrigatória das entradas

**Cabe ao utilizador conceber, dimensionar e validar o condicionamento de sinal, as protecções e o isolamento galvânico quando necessário. O software OpenDataLogger não protege electricamente o Arduino.**

- **Entradas analógicas A0–A5:** sinais entre **0 e 5 V DC**, referidos ao GND da placa.
- **Entradas digitais D2/D3:** níveis lógicos **0–5 V**, referidos ao GND da placa.
- **GPIO configurado como saída:** referência de **8 mA por pino**; isto não é uma corrente admissível para injectar nas entradas.
- **GPIO específicos do ESP32-S3:** lógica de **3,3 V**.
- **Nunca aplicar directamente** 230 V, tensões negativas, sinais industriais de 12/24 V ou qualquer tensão perigosa aos pinos do Arduino. Utilizar interfaces correctamente projectadas e isoladas, dimensionadas também para possíveis falhas.

Detalhes: [Segurança eléctrica](HARDWARE_SAFETY_PT.md) · [Ficha técnica oficial](https://docs.arduino.cc/resources/datasheets/ABX00087-datasheet.pdf).

## Publicação

**[Versão estável v1.2.0](https://github.com/oitaven/OpenDataLogger/releases/tag/v1.2.0)** · [Notas da versão](RELEASE_NOTES_1.2.0_PT.md) · [Autores](AUTHORS.md) · [Licença MIT](LICENSE).

O equipamento utiliza HTTP na rede local, sem TLS, e não é um instrumento metrológico ou industrial certificado. As transferências de ficheiros podem ficar nos 6–8 KB/s. Em modos digitais processados, o CSV pode não guardar todos os flancos; utilizar o modo integral quando isso for necessário.

**Melhorias futuras:** [ROADMAP.md](ROADMAP.md) · **Histórico técnico:** [docs/README.md](docs/README.md).

**Projecto concebido e mantido por Ricardo Oitavén (CT1EBQ), com colaboração de IA da Eyla (ChatGPT/OpenAI) no desenvolvimento, diagnóstico e documentação.**
