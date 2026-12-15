# OpenDataLogger 1.2.0-rc2g TEST — Modos digitais e protecção dos ensaios

**Base:** código local completo 1.2.0-rc2f TEST. **Não publicado no GitHub.**

## Evoluções integradas

1. **Três modos por entrada digital D2/D3**, com os valores numéricos mantidos para compatibilidade da EEPROM:
   - `0`: **Registo integral de flancos** — todos os flancos físicos captados por IRQ continuam disponíveis na memória circular e no CSV; não aplica filtragem de registo.
   - `1`: **Presença de impulsos AC** — quatro flancos confirmados com intervalos entre 2 e 30 ms; perde presença após 350 ms sem novos flancos. CSV de estados derivados, além das amostras periódicas. Mantém os flancos físicos na RAM limitada, mas não os transmite individualmente no modo 1.
   - `2`: **Estado digital** — nível lógico estabilizado por período seleccionável (0/25/100/250/500/1000 ms), com opção de inversão lógica de saída. O CSV regista transições de estado confirmadas, não todos os ressaltos.
2. **Diagnóstico independente da visualização:** contador bruto de flancos por canal, taxa de flancos por segundo, nível bruto, nível processado, polaridade e duração desde o último flanco; incluído em `/api/diagnostics`. A contagem estatística é calculada no `loop()`, nunca na ISR.
3. **Actualização digital Web independente do intervalo analógico**: os bits livres 2–7 de `ODLB v2` byte 62 transportam os estados digitais processados e brutos, preservando bits 0–1 da aquisição adaptativa e o byte 63 da sequência adaptativa. A página actualiza a apresentação do estado digital nas consultas binárias já existentes, sem criar um novo pedido HTTP. Não inventa amostras nos CSV.
4. **Escala digital**: etiquetas apenas para 0 e 1, evitando repetições no eixo.
5. **Downloads acima de 1 MiB com confirmação explícita**: por defeito, a API recusa o início de uma transferência desse tamanho; a página oferece confirmação e envia `allowSlow=1` quando o utilizador aceita os riscos. Os downloads pequenos permanecem directos. O tamanho do bloco de 1024 bytes da rc2f foi preservado, para não introduzir outra variável nos ensaios.
6. **Diagnóstico Wi-Fi**: `wifiUnhealthyMs` deixa de contar ficticiamente a indisponibilidade quando a recuperação automática está desactivada.
7. **EEPROM**: migração controlada da configuração digital versão 1 (rc2f) para 2; preserva os modos 0/1 anteriores e acrescenta inversão e temporização. Não reescreve automaticamente a EEPROM no arranque.
8. **CSV**: os cabeçalhos `# D` passam a incluir `mode`, `invert`, `debounce_ms`; as linhas S e E antigas mantêm-se legíveis, incluindo as sessões do Soutelinho.

## Preservado

- Interrupções D2/D3 por `CHANGE`, aquisição temporizada GPT, buffers e contadores de perda da rc2f. Na interrupção foram acrescentadas apenas duas actualizações de contadores/timestamps por flanco; **não há divisão, EEPROM, operações SD ou HTTP na ISR**.
- Filtro exponencial do gráfico analógico e amplitude mínima de escala, sem alterar os valores originais dos CSV.
- Rotação CSV, relógios separados para escrita/sincronização, índices e pesquisa SD, NTP, Wi-Fi sem reconexão automática experimental, configuração de segurança e credenciais locais.

## Limitações e comportamento deliberado

- **WiFiS3 `write()` continua bloqueante.** Um único bloco pode atrasar o `loop()` durante segundos e provocar `queueDrops` mesmo com GPT activo. A confirmação de download >1 MiB protege contra descargas acidentais; **não torna a transferência não-bloqueante nem a acelera**. Para CSV de ~10 MB, recomenda-se parar a gravação, retirar o cartão com o Arduino desligado e usar um leitor no Mac.
- O estado digital em directo actualiza-se à cadência de consultas Web, não à cadência das IRQ: um impulso mais curto do que o período entre pedidos pode não aparecer na página; os eventos derivados ficam no CSV quando o SD está activo. Uma alteração de estado no modo 2 é confirmada apenas após a janela de estabilização.
- O modo 1 assume um sinal de impulsos repetidos compatível com os parâmetros fixos. Não identifica por si só se um compressor está a receber alimentação ou efectivamente a funcionar. Não foi feita análise eléctrica do controlador do frigorífico.
- Os ficheiros CSV armazenam eventos digitais derivados com referências à sequência física subjacente; não é correcto interpretar lacunas deliberadas nessas sequências como perda de flancos quando o modo não é integral.
- A primeira inicialização do SD após Upload continua a poder exigir um ciclo completo de alimentação, por uma causa ainda não identificada.
- É uma versão **TEST**: a compilação com as bibliotecas Renesas e os ensaios físicos no UNO R4 WiFi são obrigatórios. Foram efectuados apenas testes locais de código/simulações.
