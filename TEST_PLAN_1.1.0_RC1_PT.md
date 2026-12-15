# Plano de ensaio — 1.1.0 RC1

Esta revisão ainda **não foi compilada nem ensaiada numa UNO R4 WiFi**.

## Antes de qualquer Upload
1. Preservar a versão de firmware em serviço, o `arduino_secrets.h` e uma cópia dos ficheiros SD importantes.
2. Utilizar uma pasta de sketch separada com nome `OpenDataLogger` e ficheiros `.ino` / `.h` da mesma versão.
3. Fazer Verify com o pacote Arduino UNO R4 Boards instalado. Se falhar, não fazer Upload.
4. Testar operações de eliminação somente num cartão de cópia, sem dados importantes.

## Ensaio 1 — arranque e persistência
- Confirmar o registo série `OpenDataLogger 1.1.0-rc1 TEST`, a aquisição GPT e o Wi-Fi.
- Validar a deteção SD e o início de uma nova sessão CSV.
- No `/api/sd/status`, verificar `ready`, `logging`, `file`, `bytes`, `frames`, `errors`, `droppedBytes`, `partialWrites`, `writeFault` e `initAttempts`.
- Verificar **frames e bytes a aumentar**, `errors=0` e `droppedBytes=0`, com matriz ativa.

## Ensaio 2 — arranque falhado do cartão
- Se após Upload o SD não for detetado, deixar a placa alimentada e observar `/api/sd/status` durante pelo menos 90 segundos.
- `initAttempts` deverá subir com uma cadência mínima de 45 segundos, **sem tocar num cartão ativo**.
- Se recuperar, `recoveries` sobe e a gravação reinicia automaticamente. Se não recuperar, é possível que o cartão necessite de corte elétrico completo; não há garantia de recuperação por software.
- Não executar operações de inserção/remoção do cartão com o módulo alimentado.

## Ensaio 3 — integridade do histórico
- Gravar duas ou mais sessões com rotação horária. Copiar apenas ficheiros fechados.
- Analisar `S;uptime_ms` em todos os CSV; comparar `delta_ms` com `sample_ms`, incluindo fronteiras entre ficheiros.
- Testar diretamente 30 segundos, 2/5/15/60 minutos e navegação Recuar / Avançar / Agora.
- Importar CSV consecutivos no Safari; reproduzir no gráfico principal e verificar horas reais e cursores.

## Ensaio 4 — carga HTTP
- Descarregar alguns CSV fechados e consultar simultaneamente `/api/status` e `/api/diagnostics`.
- Monitorizar `queueDrops`, `skippedIrqPeriods`, `sdDroppedBytes`, `sdPartialWrites`, `missedEdges`, `maxHttpUs` e a matriz.
- Se existirem perdas, interromper o ensaio e preservar os ficheiros. O servidor continua **sequencial**: atrasos HTTP durante downloads não foram eliminados nesta RC.

## Limitações de segurança
- O servidor HTTP não utiliza TLS. O código de administração do cartão nunca deve ser enviado por redes não confiáveis.
- A gravação é experimental; interrupções bruscas de energia podem danificar o último ficheiro.
- As entradas devem ser isoladas de tensões de rede. Calibração e exatidão industrial não foram certificadas.
