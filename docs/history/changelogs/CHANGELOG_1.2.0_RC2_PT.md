# OpenDataLogger 1.2.0 RC2 — Correções de estabilização

**Base exclusiva:** 1.2.0 RC1 experimental, que incorpora a 1.1.0 RC5g validada fisicamente. A 1.1.0 RC5g deve continuar disponível como versão de recuperação.

## Prioridade inalterável

O temporizador GPT e as interrupções D2/D3 são prioritários. As alterações desta RC2 não introduzem leitura de rede, escrita SD, formatação de strings ou mudança de taxa dentro das ISR. Todos os registos e diagnósticos adicionais são tratados fora das interrupções. Afirmar «sem perdas» exige verificar os contadores no equipamento real.

## Correções

1. **Nomes dos CSV:** ao montar o cartão, procura o maior sufixo `ODLxxxx.CSV` existente e abre `maior+1`, em vez do primeiro número vazio. Conserva o próximo número em RAM durante rotações e arranques de sessões. Não sobrescreve nomes existentes: se houver colisão, avança. A inspeção do último ficheiro usa o maior número existente. Se falhar a leitura do diretório ou os IDs chegarem a 9999, recusa criar ficheiro em vez de arriscar sobrescrita. A política não é um contador persistente independente do cartão: após apagar o ficheiro de maior número e reiniciar, pode voltar a ser utilizado um número que deixou de existir.
2. **Recuperação da hora:** quando o firmware arranca sem NTP, a página envia uma âncora do relógio do navegador. Se o Arduino reiniciar enquanto o separador permanece aberto, a página deteta a alteração do tempo de funcionamento e volta a enviar a hora. Em falhas transitórias, tenta novamente no máximo uma vez a cada 30 s até ter uma hora válida. Não adiciona pedidos em situação normal. `setClockAnchor()` acrescenta `# CLOCK;uptime_ms;unix_s;source` à gravação SD se esta já estiver em curso.
3. **Histórico sem hora anterior:** se a sessão começou sem relógio, só as amostras **a partir da âncora posterior** podem ser convertidas para hora absoluta. A parte anterior permanece sem data. O catálogo disponibiliza `timePartial` para indicar esse estado. A consulta detalhada ao histórico pode procurar a primeira sincronização ao longo de todo o ficheiro, atendendo a aquisição entre blocos; o catálogo mantém leitura limitada para evitar atrasos. Continua possível guardar amostras relativas sem Internet; não se altera retroativamente os registos originais.
4. **Diário por sessão:** na abertura do novo CSV, eventos que pertenciam à sessão anterior deixam de ser reescritos no ficheiro novo. O diário RAM de 32 entradas é preservado para consulta. A sequência `# SESSION_BEGIN`, `# EV`, `# END` permanece.
5. **Aquisição adaptativa visível:** ODLB/v2 usa os dois bytes livres do cabeçalho (offset 62: flags; 63: contador módulo 256) para indicar «ativada» e «taxa rápida» em cada resposta binária já existente. A página apresenta a taxa de aquisição efetiva e as transições enquanto o gráfico se atualiza. Nenhuma consulta adicional é necessária. Após reiniciar o Arduino a aquisição adaptativa continua desligada, por decisão de segurança. A informação antiga de amostras mantém o intervalo em vigor no instante da medição.

## Limitações assumidas

- A hora não é persistentemente obtida se não existir NTP no arranque **e nenhum navegador local ligar-se depois**. A RC2 não acrescenta um cliente NTP periódico bloqueante nem um RTC externo, para proteger a prioridade da aquisição.
- `# SESSION_BEGIN` e `# END` permitem identificar **possível** corte anormal num CSV legível; não tornam o FAT transacional, não recuperam dados apenas em RAM e não reparam um cartão corrompido.
- A numeração por maior ficheiro existente não prova a ordem cronológica de ficheiros produzidos por versões anteriores que reutilizavam lacunas. A partir da RC2, o número progride enquanto os ficheiros existirem.
- A aquisição adaptativa altera a cadência apenas após detetar o evento; não cria pré-evento na taxa rápida. A paragem/rearme do GPT exige medição do intervalo efetivo em hardware.
- **Não se fez Verify/Upload na placa nesta preparação.** A referência de produção continua a RC5g até validação real da RC2.

## Ensaios realizados fora da placa

- C++ real de `sdStart()` compilado com mocks: maior+1, colisões, sequência esgotada e diretório não indexado.
- C++ real de `sdHistoryReadMeta()`/`sdHistoryParseTime()` com mocks: âncora adquirida a meio da sessão, dados anteriores sem data, sessões legadas sem tempo.
- C++ de relógio/algoritmo adaptativo e recuperação SD compilado com mocks; regressões digitais, streaming TCP parcial, UI de eliminação, teste de CSV reais (28 801 amostras consecutivas) e sintaxe JavaScript.
- ODLB/v2 decodificado com flags adaptativas e âncora de tempo reposta pelo navegador em simulação JavaScript.
- GZIP regenerado e confirmado por descompressão exata.
