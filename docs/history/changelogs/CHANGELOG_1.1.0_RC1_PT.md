# OpenDataLogger 1.1.0 RC1 — 27/11/2026

**Experimental. Não foi compilado no Arduino IDE nem ensaiado fisicamente.**

## Base
Renomeia a PREVIEW experimental 10.0.0 para 1.1.0 RC1, mantendo a interface unificada, histórico SD, importação múltipla, gestão de ficheiros e reprodução no gráfico principal. O firmware em produção no UNO R4 deve permanecer guardado até teste.

## Alterações novas nesta RC1
1. `sdFlush()` preserva o sufixo de um bloco de escrita parcialmente aceite e tenta-o novamente, em vez de descartar silenciosamente os bytes não escritos.
2. A proteção contra transbordo do buffer SD impede `memcpy()` para além dos 512 bytes se uma tentativa de escrita falhar. Se for necessário rejeitar um registo, `droppedBytes` aumenta e a interface sinaliza erro.
3. Ao fechar uma sessão, os bytes ainda pendentes após falha são contabilizados como não confirmados.
4. Se a inicialização SD falhar, o firmware experimenta novamente a cada 45 segundos, **apenas enquanto não existir cartão inicializado e sem abrir nenhum ficheiro**. Pode não recuperar um cartão que exija corte físico de alimentação.
5. `/api/sd/status` expõe `initAttempts`, `recoveries`, `partialWrites`, `droppedBytes` e `writeFault`. `/api/diagnostics` expõe contadores SD e estado Wi-Fi/IP.
6. A página apresenta estes sinais de erro para evitar um REC vermelho enganador.
7. Correção dos identificadores de versão para **1.1.0-rc1**. Nenhuma alteração ao formato bruto dos registos CSV, apenas ao cabeçalho de identificação da sessão.

## Fora desta RC1
Reconexão Wi-Fi automática sem bloqueio; recuperação SD por corte de alimentação; relógio RTC; proteção comprovada a corte brusco de energia; servidor HTTP assíncrono; aquisição adaptativa; índices min/máx; ensaios metrológicos. Estas tarefas permanecem abertas e não devem ser apresentadas como concluídas.

## Segurança de dados e teste
- Guardar o projeto anterior e descarregar os CSV importantes.
- Fazer Verify antes de Upload. Não incluir `arduino_secrets.h` no ZIP/repositório.
- Não testar eliminação de ficheiros no cartão de produção.
- Se não detetar SD após Upload, observar `initAttempts` e `recoveries`; caso não recupere, cortar alimentação e voltar a ligar como nos ensaios anteriores.
- Testar 2h a 250ms com dois CSV consecutivos e verificar períodos de 250ms sem lacunas, `errors=0`, `droppedBytes=0`, `queueDrops=0` e `missedEdges=0`.
