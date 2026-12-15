# OpenDataLogger 1.0.4 (experimental) — Histórico microSD

**Made by Ricardo Oitavén & Eyla IA**

## O que muda

- Separação entre **Em directo** (RAM) e **Histórico microSD** (registos gravados), com uma janela temporal fixa quando se usa **Recuar** ou **Consultar microSD**.
- Navegação em intervalos de 30 s, 2 min, 5 min, 15 min ou 1 h, atravessando diferentes ficheiros `ODLxxxx.CSV`.
- O botão **Agora** regressa aos dados mais recentes, sem reiniciar ou parar a aquisição.
- Consulta histórica por endpoints `/api/sd/catalog` e `/api/sd/history`. Os valores são lidos dos ficheiros reais; a visualização de janelas longas reduz a quantidade de pontos transmitidos, mas **não altera os CSV originais**. Os flancos digitais são transmitidos por acontecimento até ao limite da resposta.
- Actualização periódica do estado da gravação, com contadores adicionais: amostras recebidas, bytes em fila, bytes escritos e idade da última escrita.
- Uma mudança de tipo de canal ou DEMO/AQUISIÇÃO REAL que interrompa uma gravação activa prepara a abertura automática de novo ficheiro. A paragem manual permanece manual.
- Rotação automática por hora ou antes de 1 GB por ficheiro, o que ocorrer primeiro.
- Consulta no Sistema da capacidade do volume FAT, calculada no arranque, e uma **autonomia máxima teórica** a partir do número de canais e intervalo.

## Cuidados e limitações conhecidos

1. Esta versão **não está validada fisicamente** na UNO R4 WiFi. Conservar a versão anterior e uma cópia dos ficheiros gravados. O teste de sintaxe JavaScript e dos componentes novos em C++ não substitui a compilação com o core Renesas e testes de escrita/leitura em simultâneo.
2. A biblioteca `SD.h` não expõe facilmente os clusters livres. A capacidade apresentada é a **capacidade total da área de dados FAT**, não o espaço livre real. A autonomia é uma estimativa máxima para um cartão praticamente vazio e dedicado ao equipamento.
3. O catálogo lista até 300 ficheiros por consulta. Cada pedido de histórico é limitado a 24 horas e a 2200 registos transmitidos; aparecerá um aviso se a resposta for parcial.
4. A redução de amostras utilizada para janelas grandes pode ocultar picos analógicos curtos **na visualização**, embora estejam preservados nos ficheiros CSV. Os impulsos digitais são lidos do registo de flancos, sujeitos ao limite acima. A futura evolução deverá implementar agregação mínimo/máximo sem perdas de picos.
5. Só é possível alinhar ficheiros de reinícios distintos quando os registos têm uma hora absoluta válida (NTP ou sincronização Web). Ficheiros gravados sem sincronização não podem ser associados com rigor numa linha temporal única.
6. O tratamento dos transbordos de `millis()`/temporização em gravações de muitas semanas ainda exige ensaios e aperfeiçoamento. Não interpretar a autonomia teórica do cartão como garantia de funcionamento durante anos.
7. Um ficheiro actualmente em escrita pode não conter o último bloco até ocorrer o `flush`. A consulta histórica é menos imediata do que a visualização ao vivo.
8. O cálculo dos canais continua a usar a configuração activa. Quando as definições de canal/calibração mudam entre ficheiros, a visualização comparativa requer futuramente perfis por segmento, para não reinterpretar as leituras antigas com parâmetros novos.
9. O Arduino continua a servir pedidos HTTP de modo sequencial; consultas longas podem reduzir a fluidez da Web ou da matriz. Monitorizar **Perdas FIFO**, **Períodos IRQ saltados** e **Erros SD** durante o ensaio.

## Procedimento sugerido

1. Fazer cópia de `arduino_secrets.h`, guardar a versão funcional anterior e preservar os ficheiros do cartão.
2. Instalar o conjunto completo da versão 1.0.4 (todos os ficheiros `.ino` e `.h`). Compilar no Arduino IDE para **UNO R4 WiFi**.
3. Confirmar `GET /api/sd/status`. Após 30 segundos, o campo `frames` deve aumentar; `bytes` também deve aumentar após esvaziar o buffer, mesmo com `logging:1`.
4. Confirmar `GET /api/sd/catalog`: devem aparecer os ficheiros e os respectivos intervalos temporais.
5. Na Monitorização seleccionar 30 segundos, carregar em **Recuar**, confirmar que o gráfico fica imóvel, e voltar a **Agora**. Depois seleccionar 5/15 minutos e testar a travessia entre ficheiros.
6. Alterar um tipo de canal com a gravação activa e verificar se surge um **novo ficheiro** e a gravação recomeça.
7. Realizar uma sessão de 10–15 minutos, verificar os CSV no computador e os contadores de desempenho, sem ligar circuitos de rede não isolados.

## Requisitos antigos ainda não concluídos

- Medição exacta do espaço livre do cartão (SdFat ou leitura FAT incremental), reserva de espaço e avisos reais de cartão cheio.
- Histórico indexado por tempo e agregação mínimo/máximo para consultas eficientes a dias/semanas e preservação visual de picos.
- Continuidade temporal robusta através de transbordos de `millis()` e reinícios sem sincronização de relógio.
- Perfiles de calibração associados a cada ficheiro, análise de eventos sobre todo o histórico e exportação combinada de múltiplos ficheiros.
- Testes de falha de energia, escrita incompleta, integridade e desgaste do microSD.
- Comentários de código legado ainda por uniformizar integralmente em inglês; documentação bilingue e portabilidade para UNO Q.
