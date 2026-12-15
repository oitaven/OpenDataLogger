# OpenDataLogger 1.1.0 RC5g — estabilização da época gráfica e da porta série

## Motivo

Na RC5f, a alteração de A2/A3 reiniciava o histórico analógico, mas os gráficos D2/D3 continuavam a mostrar flancos da configuração anterior. Num novo arranque, o Serial Monitor passou também a emitir repetidamente `SD SPI test refused: card or transfer active`, sem comando intencional. Num vídeo de ~115 s observaram-se intervalos prolongados de ausência de atualização da Web, além de uma reconexão Wi-Fi reportada pelo firmware.

## Alterações

1. `rebuildHistory()` assinala `layoutEpochMs` (milissegundos desde o arranque) para delimitar cada configuração da aquisição.
2. `/api/status` comunica `layoutEpochMs` ao Safari. A vista **em direto** não desenha linhas analógicas nem flancos digitais anteriores à nova época. As IRQ D2/D3 continuam ativas, com contadores físicos e histórico do microcontrolador preservados. O histórico SD e as importações mantêm acesso a segmentos antigos.
3. Se a composição dos canais for alterada por outra página/API e `historyGeneration` mudar, o navegador consegue atualizar a referência temporal a partir do primeiro registo do novo bloco.
4. A importação automática de dados SD para uma janela longa em direto respeita o novo limite temporal. Os ficheiros anteriores continuam disponíveis na vista **Histórico**.
5. O teste experimental SPI do comando série `S` fica **desativado por defeito** (`ODL_SD_SPI_SERIAL_DIAG=0`), impedindo o spam de recusas. Pode ser reativado **apenas para ensaio de bancada**, alterando a macro para `1` e recompilando. A origem dos caracteres inesperados no Serial Monitor ainda não foi identificada; não atribuir falsamente a causa à biblioteca ou ao utilizador.
6. Versão atualizada para 1.1.0-rc5g nos identificadores do firmware e da página HTML, e no cabeçalho dos novos ficheiros CSV. Mantém página comprimida em GZIP.

## O que não foi alterado

- Aquisição GPT, ISR dos canais digitais, FIFO, formato CSV e rotação por ficheiros.
- Bloqueio de alterações estruturais durante uma gravação SD ativa, já introduzido na RC5f.
- Recuperação Wi-Fi, ainda sujeita à latência da biblioteca WiFiS3.
- Recuperação elétrica do microSD: continua em estudo.

## Estado dos testes

Foram executados testes locais JavaScript, história digital, manipulação SD simulada e continuidade dos CSV reais. **Não foi efetuada compilação Arduino IDE nem um ensaio físico da RC5g na placa.** Validar primeiro com Verify.
