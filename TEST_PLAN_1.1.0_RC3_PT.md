# Plano de ensaio — 1.1.0 RC3 (UNO R4 WiFi)

**Atenção:** candidata experimental sem compilação real na placa. Preservar cópia completa da RC2 funcional, do ficheiro privado `arduino_secrets.h` e de todas as sessões microSD importantes. Não usar a função «Apagar todos» no cartão de produção.

## 1. Instalação

1. Guardar os CSV importantes. Em «Sessões», parar a gravação e aguardar confirmação. Desligar o cartão apenas depois de desligar toda a alimentação.
2. Descompactar a RC3 em pasta separada `OpenDataLogger`, copiar o ficheiro privado `arduino_secrets.h` a partir da instalação local (não está no ZIP), abrir `OpenDataLogger.ino` no Arduino IDE 2 e selecionar `UNO R4 WiFi`.
3. Executar **Verify**. Só se compilar sem erros efetuar **Upload**. Guardar a saída do Serial Monitor (115200 baud).
4. Observar o SD logo após Upload; caso não detete, manter o registo do insucesso. Pode ser necessário corte total de alimentação, como nos ensaios anteriores. Não retirar/colocar microSD alimentado.

## 2. Aquisição e registo

1. Confirmar `ready=1`, `logging=1`, `errors=0`, `droppedBytes=0`, `missedEdges=0` em `/api/sd/status`; `frames`/`bytes` aumentam.
2. Confirmar estado vermelho **REC SD** e amarelo **RAM** em condições controladas sem dados importantes. Matriz e gráficos mantêm a atualização normal.
3. Repetir ensaio D2→GND e D3→GND em baixa tensão, independentemente, incluindo impulsos separados. Os eventos históricos não devem desaparecer quando chega um flanco novo.
4. Confirmar que `/api/diagnostics` mostra `queueDrops=0` e `skippedIrqPeriods=0` em condições normais; guardar a resposta antes e depois de testes de carga.

## 3. Downloads cooperativos (principal teste da RC3)

1. Com a gravação automática ativa, abrir «Sessões» e descarregar um ficheiro **antigo/fechado** com dimensão de pelo menos 500 KiB. O ficheiro em escrita deve continuar protegido contra download.
2. Em paralelo executar repetidamente `curl -s -o /dev/null -w 'HTTP:%{http_code} tempo:%{time_total}s\\n' --max-time 20 http://192.168.1.121/api/status`.
3. Confirmar que a Monitorização e a matriz não ficam imóveis durante toda a transferência. `downloadActive=1` enquanto transfere, depois `downloadsCompleted` aumenta. O download deve ter exatamente o mesmo tamanho e conteúdo do ficheiro original.
4. Em «Sessões», tentar outro download enquanto o primeiro está ativo: deve devolver HTTP 409. As funções de apagamento também devem devolver HTTP 409 enquanto há uma transferência.
5. Verificar os contadores: sem perda de amostras (`queueDrops`), sem flancos perdidos (`missedEdges`) e sem `droppedBytes` no SD. Se o servidor continuar lento, registar tempos e versões do core/firmware ESP32-S3.

## 4. Recuperação Wi-Fi

1. Executar apenas quando o SD já estiver estável. Não desligar a alimentação do Arduino: desativar temporariamente o SSID no ponto de acesso (num ambiente controlado), aguardar 30–60 s e voltar a ativá-lo.
2. O Serial Monitor deve anunciar tentativas STA espaçadas e, ao obter IP válido, recuperação do serviço Web. Confirmar `/api/diagnostics` com `wifiRecoveryAttempts>0`.
3. A gravação no microSD deve continuar durante a indisponibilidade. Verificar contadores, timestamps e possíveis lacunas no CSV.
4. Em modo AP permanente, não deverão ocorrer novas tentativas de ligação STA — **nota: a configuração permanente explícita de AP ainda não foi implementada**, apenas o comportamento de não tentar STA enquanto o firmware se encontrar em AP.

## 5. Critérios para aceitar/rejeitar RC3

Aceitar apenas se a compilação UNO R4 WiFi for bem-sucedida e os testes mostrarem estabilidade na aquisição, gravação e consulta sem perda. Rejeitar/reverter para RC2 se surgir falha de compilação, corrupção de CSV, desaparecimento de eventos digitais ou agravamento de tempos/respostas de rede.

**Não testar cortes elétricos enquanto estiver a gravar dados importantes**: ainda não implementámos um mecanismo transacional de recuperação de energia.
