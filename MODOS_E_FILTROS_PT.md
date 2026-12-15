# OpenDataLogger 1.2.0 — Filtros e modos

## Cadeia de aquisição

O temporizador GPT recolhe leituras A0–A5 através de uma fila; D2 e D3 utilizam interrupções de flanco. O processamento posterior, o gráfico e a gravação são operações distintas. Um filtro de **visualização** não altera a amostra original no CSV; um **modo digital processado** pode reduzir os eventos exportados.

## A0–A5 — visualização analógica

- **Condensador virtual:** desligado, 1, 3 ou 10 segundos; suavização exponencial aplicada apenas às séries desenhadas. Não é uma filtragem eléctrica do ADC nem altera valores no CSV. Atenua picos visualmente, pelo que deve ser desligada para inspeccionar transientes.
- **Amplitude mínima de temperatura:** sem limite/1/3/5 °C; define a amplitude mínima do eixo automático, não corrige nem filtra a medição.
- **Calibração e escalas:** ganho, offset e opções NTC são operações de conversão/configuração, não o filtro visual. Para estudos rigorosos, conservar e documentar os parâmetros da sessão.

## D2 e D3 — três modos

| Modo | Processamento e histórico | Exemplo |
|---|---|---|
| Registo integral de flancos (0) | Guarda todos os flancos detectados pela IRQ para histórico e SD; apresenta nível lógico actual. | Oscilações, largura de impulso, análise temporal |
| Presença de impulsos AC (1) | Identifica actividade periódica: quatro flancos sucessivos com intervalos 2–30 ms e desactiva após cerca de 350 ms sem flancos. Regista estados de presença, não cada transição física. | Sensores que entregam impulsos regulares |
| Estado digital (2) | Apresenta 0/1 após estabilização, com tempo configurável de 0, 25, 100, 250, 500 ou 1000 ms, inversão opcional. Regista mudanças processadas. | Contactos, relés e estados ON/OFF |

Os contadores físicos de flancos (`edgesTotal`) aumentam nos três modos. A página Web pode não mostrar uma actividade curta que comece e termine entre consultas. Para preservar todos os flancos que o firmware detectou, usar o modo integral; não confundir contadores físicos com eventos visíveis em RAM Web.

**Entradas eléctricas:** D2/D3 são lógicas. Não ligar 230 V directamente. Utilizar isolamento e níveis compatíveis para sinais de rede. «Presença de impulsos AC» refere-se à periodicidade lógica vista pelo Arduino, não à tensão admissível no pino.
