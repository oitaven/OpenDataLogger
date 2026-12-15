# Segurança eléctrica e dimensionamento das entradas — OpenDataLogger 1.2.0

**ATENÇÃO: O UTILIZADOR É RESPONSÁVEL POR PROJECTAR, MONTAR E VALIDAR O HARDWARE DE CONDICIONAMENTO E ISOLAMENTO** necessário para que todos os sinais aplicados às entradas do Arduino UNO R4 WiFi respeitem as especificações eléctricas da placa. O OpenDataLogger é software de aquisição: **não inclui protecção de sobretensão, isolamento galvânico nem adaptação universal de sensores**.

## Limites eléctricos dos pinos utilizados

| Entradas do OpenDataLogger | Gama de sinal admissível em utilização normal | Observações |
|---|---|---|
| **A0–A5 (analógicas)** | **0 a 5 V DC**, relativamente a GND | Gama nominal de medição com a referência analógica de 5 V por defeito. Não aplicar tensões negativas nem superiores à alimentação lógica de 5 V. |
| **D2 e D3 (digitais)** | **0 a 5 V DC**, relativamente a GND | Entradas lógicas do microcontrolador RA4M1 de 5 V, não entradas de rede eléctrica. O estado HIGH/LOW depende dos níveis lógicos; não introduzir tensões negativas nem superiores a 5 V. |
| **GPIO do RA4M1 usados como saídas, quando aplicável** | **Até 8 mA por pino** | Limite de corrente por GPIO indicado pela Arduino. **Não** significa que uma entrada possa absorver 8 mA de uma fonte externa, nem autoriza alimentar cargas directamente. |
| **Pinos do ESP32-S3 (conectores próprios)** | **Lógica de 3,3 V** | Não aplicar 5 V directamente aos pinos do ESP32-S3. Não confundir com os pinos A0–A5 / D2/D3 do RA4M1. |

**IMPORTANTE:** 0–5 V é a gama **normal de operação** das entradas da placa; não deve ser interpretada como especificação de tolerância a picos, transitórios ou tensão máxima absoluta. Os limites de alimentação **VIN (6–24 V)** referem-se à alimentação da placa, **nunca** às entradas de medição. O ADC pode usar outras referências, mas uma referência menor não torna a entrada tolerante a tensões maiores.

## Requisitos para ligar sensores e circuitos externos

- **Dimensionar** divisores resistivos, amplificadores de condicionamento, buffers, resistências de limitação, filtragem e protecções conforme a tensão, corrente, impedância, polaridade, frequências e transitórios que possam existir no circuito de origem.
- Para sinais de 12 V, 24 V ou qualquer nível acima de 5 V, usar interface apropriada de **redução de tensão e protecção**. Um divisor resistivo sozinho não é isolamento galvânico nem garante segurança em ambiente ruidoso ou de rede eléctrica.
- Para tensões de rede (por exemplo **230 V AC**) e outros circuitos perigosos, utilizar **módulos isolados e adequadamente certificados**, com isolamento, distâncias de segurança, caixa protectora e instalação em conformidade com normas aplicáveis. **Nunca ligar fase, neutro ou quaisquer terminais de 230 V directamente a A0–A5, D2/D3 ou GND.** O lado de alta tensão e o lado Arduino devem permanecer separados por barreira adequada.
- Verificar os **níveis reais de saída** de optoacopladores e outros módulos, incluindo resistências de pull-up, corrente, picos e comportamento durante o arranque. A menção «12/24 V» num módulo não implica compatibilidade automática com a entrada de 5 V do Arduino.
- Os circuitos de origem podem produzir **picos negativos ou positivos**, ESD e impulsos de comutação. Projectar protecção suficiente mesmo quando a tensão nominal está dentro da gama.
- **Desligar totalmente a alimentação** antes de montar ou modificar ligações, sobretudo em circuitos com tensão perigosa. Não ligar pontas ou fios soltos a condutores energizados.
- O módulo microSD deve ter alimentação e **adaptação de níveis lógicos** compatíveis com o módulo e com a interface SPI de 5 V da placa.

O OpenDataLogger **não é um equipamento de segurança, isolamento certificado, protecção de pessoas ou instrumento metrológico certificado**. A responsabilidade pelo desenho eléctrico, montagem, adequação e verificação do hardware externo é do utilizador.

**Fontes oficiais:** [Arduino UNO R4 WiFi](https://docs.arduino.cc/hardware/uno-r4-wifi/) · [Datasheet UNO R4 WiFi — secções sobre tensões dos pinos e corrente GPIO](https://docs.arduino.cc/resources/datasheets/ABX00087-datasheet.pdf) · [Guia de utilização UNO R4 WiFi](https://docs.arduino.cc/tutorials/uno-r4-wifi/cheat-sheet).
