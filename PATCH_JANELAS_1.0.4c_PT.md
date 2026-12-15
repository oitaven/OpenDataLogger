# OpenDataLogger 1.0.4c — janelas temporais reais em direto

**Revisão experimental, 27-11-2026. Base: 1.0.4b HTTP-history test.**

## Objetivo

A seleção «Janela» passa a representar efetivamente **30 segundos, 2 minutos, 5 minutos, 15 minutos ou 1 hora** na Monitorização **Em directo**, sem limitar a escala à memória circular de 4096 bytes do Arduino.

## Alterações nesta revisão

1. A função `plotWindowMs()` utiliza a duração escolhida como escala real. Apenas **Automática** continua a seguir a janela da RAM.
2. Para janelas de pelo menos 2 minutos, o Safari retém as novas amostras recebidas num histórico local até cerca de 62 minutos, limitado a 42 000 amostras e 12 000 flancos.
3. Se a memória local não cobre a janela solicitada, a página consulta, em segundo plano, os CSV no microSD através das APIs **já existentes** `/api/sd/catalog` e `/api/sd/history`; não altera nem reescreve os ficheiros. As consultas são espaçadas para não sobrecarregar continuamente a placa.
4. As amostras SD são alinhadas com a escala temporal do Arduino usando a âncora UTC conhecida. As entradas reais da RAM continuam a ser atualizadas normalmente.
5. Na representação de muitas amostras, cada coluna pode preservar os pontos primeiro, mínimo, máximo e último das **amostras efetivamente recebidas**. Há uma descontinuidade no traço analógico quando a diferença temporal entre amostras excede um limite de intervalo.
6. O botão «Recuar» continua a entrar em **HISTÓRICO SD · VISTA FIXA**, e «Agora» continua a regressar à visualização em direto.
7. O firmware imprime `OpenDataLogger 1.0.4c live-window test` no arranque; a aquisição, a gravação, o código SPI/SD e o funcionamento dos canais permanecem iguais aos da 1.0.4b.

## Limitações

- O servidor da 1.0.4b reduz o número de amostras transmitidas em intervalos longos. A preservação mínimo/máximo **no Safari** não recupera picos que o servidor já não tenha enviado. A agregação por mínimos e máximos **no microcontrolador** continua pendente.
- Para compor dados de diferentes arranques é indispensável uma referência temporal UTC fiável. Ficheiros sem tempo absoluto não poderão ser alinhados corretamente.
- A leitura do SD num pedido HTTP longo poderá tornar a interface temporariamente menos responsiva. A aquisição GPT permanece separada, mas devem verificar-se os contadores FIFO/IRQ. A consulta é limitada por ficheiro a 2200 registos e pode ser parcial.
- A memória histórica adicional vive no Safari; ao fechar ou recarregar a página perde-se essa cache, mas os CSV continuam no cartão. A página pode voltar a consultá-los.
- A eliminação individual/total de ficheiros SD, o sinalizador **amarelo RAM / vermelho SD**, a recuperação automática de Wi-Fi/SD e a persistência automática dos canais **não foram introduzidos nesta revisão**.
- Tal como nas versões anteriores, testes com falha de energia e escrita SD simultânea ainda estão pendentes. Não retirar cartão nem cortar alimentação durante escrita ativa sem salvaguarda prévia.

## Instalação / testes

1. Guardar a 1.0.4b funcional e as sessões importantes do SD. Não formatar o cartão.
2. Extrair o ZIP para uma pasta nova. Copiar **apenas localmente** o ficheiro privado `arduino_secrets.h` do projeto em uso (este ZIP inclui só `.example`).
3. Abrir `OpenDataLogger.ino` na Arduino IDE, selecionar **UNO R4 WiFi** e executar **Verify**, depois **Upload** se a compilação tiver sucesso.
4. Se o cartão não for reconhecido logo após Upload, testar o arranque com corte completo de alimentação, como já se verificou nas versões anteriores, salvaguardando previamente os dados.
5. Verificar `GET /api/sd/status`: `ready=1`, `logging=1`, `frames`/`bytes` aumentam, erros=0.
6. Em **Em directo**, alternar entre **30 s, 2 m, 5 m, 15 m e 1 h**. O eixo horizontal e o campo «Janela» têm de apresentar a duração selecionada; os dados mais antigos devem ser preenchidos do microSD, se existirem. A aquisição ao vivo e a matriz LED devem continuar.
7. Em 5 m, usar **Recuar**, verificar a vista fixa e depois **Agora**. Confirmar que os registos SD continuam a aumentar, e em Sistema consultar `queueDrops`, `skippedIrqPeriods`, `maxHttpUs` e `maxLoopGapMs`.

## Verificações efetuadas antes da entrega

- Validação de sintaxe JavaScript com Node.js.
- Testes simulados: cinco janelas fixas, consulta e alinhamento de dados SD, retenção de amostras novas no navegador, aumento de janela de cinco minutos para uma hora, retorno a 30 s, modo de histórico fixo e desenho básico do gráfico.
- **Não foram realizados** compilação com toolchain Arduino Renesas, Upload ou ensaios na placa real. Validar fisicamente antes de considerar a revisão estável.
