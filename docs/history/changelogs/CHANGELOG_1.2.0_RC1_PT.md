# OpenDataLogger 1.2.0 RC1 — integração das quatro melhorias

**Candidato experimental, não versão estável.** Base: código da 1.1.0 RC5g validada em bancada pelo utilizador, sem alterar a arquitetura GPT/FIFO/D2/D3 nem a apresentação das épocas dos canais. A RC5g continua a ser a versão de recuperação (*rollback*).

## 1. Referência temporal

- Contador monotónico de 64 bits, atualizado na `loop()`, para atravessar o `millis()` de 32 bits (~49,7 dias); a ISR mantém os timestamps de 32 bits e não executa cálculos de 64 bits.
- Cada CSV novo recebe âncora temporal válida no **início desse ficheiro**, evitando deltas ambíguos em sessões abertas após vários dias.
- Sem NTP/navegador não é inventada hora absoluta. Quando a hora for definida, as amostras passam a incluir Unix seconds; o leitor histórico pode inferir uma âncora do próprio ficheiro.
- Um evento de sincronização é acrescentado ao diário de ocorrências.
- **Não inclui RTC físico** nem garante hora absoluta durante arranques completamente offline.

## 2. Diário de ocorrências

- Fila circular RAM de 32 entradas com eventos de arranque, relógio, início/fim SD, falha de escrita, reconexões Wi-Fi, reconfiguração, mudança de taxa e perdas da FIFO.
- Endpoint de leitura `/api/events`; no separador Sistema existe botão para consultar o diário, sem polling adicional.
- Se existir gravação SD, até quatro eventos pendentes por ciclo são acrescentados ao CSV como comentários `# EV;uptime_ms;unix_s;code;detail`, no buffer **já utilizado** pela gravação, sem nova abertura de ficheiro e sem I/O na ISR.
- Em modo RAM os eventos são **voláteis**. Se a fila de 32 transbordar antes de ser descarregada para SD, apenas os mais recentes sobrevivem; `healthOverwrites` contabiliza o ocorrido.

## 3. Integridade e interrupção de energia

- Novos ficheiros recebem `# SESSION_BEGIN=1;CLEAN_END_REQUIRED=1`.
- No fecho normal, após drenar e verificar escrita, o sistema tenta escrever `# END;uptime;frames` e fazer `flush()` antes de fechar.
- Após reinício, é inspecionado **sem modificar** o ficheiro ODL mais recente. Se for da nova versão e não tiver marcador de fecho no final, `previousIncomplete=1` e `previousFile` identificam uma **possível** sessão interrompida. O novo CSV contém um marcador de aviso.
- Não existe reparação automática do FAT, reconstrução de ficheiros corrompidos nem recuperação de bytes que estavam apenas em RAM. Mesmo `flush()` não garante resistência a cortes durante operações físicas do cartão; testar com cópias e energia controlada.

## 4. Aquisição adaptativa — opt-in

- Desativada por defeito em cada arranque. Configuração na Monitorização, apenas com SD parado e trigger clássico em modo contínuo.
- A taxa de base é a taxa atual de aquisição. Uma transição D2/D3 ou variação A0–A5 maior que o limiar, medido em **contagens ADC brutas**, solicita taxa rápida (100–500 ms, inferior à base) durante 5–30 s ou outros valores validados até 60 s.
- Mudanças de taxa **ocorrem apenas na `loop()`**: pára temporariamente GPT, drena toda a FIFO, altera a frequência e reabre GPT. A gravação pode permanecer ativa; cada alteração produz um `# RATE;uptime_ms;interval_ms;reason` e um evento no diário. As linhas de amostras continuam com timestamp individual, preservando a sequência.
- Os dados pré-evento já gravados continuam à cadência de base. Não existem amostras rápidas «retroativas» antes de detetar o evento. O modo trigger congelável existente não funciona simultaneamente com a adaptação.
- Não se altera automaticamente o intervalo se a placa não conseguir rearmar GPT; nesse caso, o modo adaptativo é desativado e fica registado diagnóstico. Esta situação exige ensaio real.

## Garantia de desenho — aquisição primeiro

1. A callback GPT só recolhe dados e publica na FIFO; a IRQ digital só acrescenta transições ao seu anel.
2. A `loop()` drena a FIFO antes de fazer operações Web/SD mais longas.
3. As mudanças de configuração adaptativa são pedidas pela Web mas executadas fora das interrupções.
4. Faltas de dados e perdas são assinaladas; não são geradas amostras fictícias.

## Validações locais

- Ensaios de regressão da RC5g sobre cronologia, digitais, eliminação de ficheiros e transferência SD.
- `test_120_time_adaptive.py` compila e executa as funções C++ reais de relógio e adaptação contra mocks de hardware, incluindo passagem de `millis()` de `0xffffffff` para `0x00000000` e transições da taxa.
- Verificação de sintaxe JavaScript e integridade GZIP.

**Pendente obrigatório:** `Verify` Arduino IDE/UNO R4 WiFi, validação de memória Flash/RAM e testes físicos de aquisição sob carga, corte de energia e adaptação. Não instalar em equipamento que contenha registos críticos sem cópias de segurança.
