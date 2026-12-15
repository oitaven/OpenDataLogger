# OpenDataLogger 1.2.0 RC2b — consultas SD a pedido (ensaio)

**Objetivo:** eliminar a leitura repetida do catálogo do microSD que podia ocupar ~5,3 s durante Monitorização com janelas >= 2 minutos. Sem alterações ao GPT, FIFO, interrupções D2/D3, escrita SD, histórico/CSV, reconexão Wi-Fi (continua opt-out RC2a) ou NTP.

## Alterações

1. A rotina de atualização normal dos gráficos Web deixa de invocar `backfillExtendedLive()` automaticamente. Não há pedidos ao catálogo desencadeados pelo polling de aquisição.
2. A leitura SD continua possível **ao escolher uma janela longa**, **ao voltar manualmente a Agora**, **ao navegar no Histórico** e **ao entrar em Sessões**. Quando a página abre com janela longa predefinida, pode completar uma vez o histórico.
3. Cache do catálogo e da tabela de ficheiros no Safari aumentada para 5 minutos. «Atualizar ficheiros» continua a forçar nova leitura; eliminar/criar ficheiros pela interface invalida a cache aplicável.
4. A operação `/api/sd/catalog` em si mantém custo de vários segundos se for solicitada (não existe nesta revisão índice firmware em RAM). Esta revisão reduz a **frequência** das chamadas automáticas, não o tempo por chamada.
5. O `WiFi.getTime()` mantém-se como **uma única chamada** no arranque. Uma falha rápida significa que o módulo ainda não disponibilizou hora; o navegador continua a poder sincronizar o relógio. Não foi introduzida espera ativa, loop de NTP ou outro bloqueio do caminho de aquisição.

## Riscos e limitações

- Se o browser não tiver dados antigos suficientes numa janela longa após falha do SD, deixa de fazer tentativas automáticas de completar o passado. O utilizador pode voltar a selecionar a janela ou clicar em «Agora». Esta limitação é intencional para privilegiar a fluidez.
- A tabela em «Sessões» pode mostrar um snapshot até 5 minutos; o botão «Atualizar ficheiros» força leitura real. Mudar de sessão em gravação pode exigir atualização para ver metadados finais.
- O SD continua a suportar navegação por ficheiros e períodos; nenhum CSV é modificado.
- Flash/RAM e comportamento real da placa UNO R4 ainda dependem do Verify/Upload físicos.
