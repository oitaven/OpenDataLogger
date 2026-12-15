# OpenDataLogger 1.1.0 RC5d — diagnóstico do arranque e persistência da linha inicial digital

**Candidata de teste, não uma versão estável.** Desenvolvida a partir da RC5c validada no Arduino (Flash 165 332 B, RAM global 18 972 B). O código 1.1.0 RC5d ainda não foi compilado e ensaiado fisicamente numa UNO R4 WiFi.

## Alterações

1. **Fases do arranque:** o endpoint `/api/diagnostics` disponibiliza oito marcas temporais relativas ao reset: GPT, Wi-Fi/DHCP, relógio/NTP, servidor HTTP disponível, tentativa de inicialização SD, início efetivo da gravação SD e primeiro pedido HTTP; inclui ainda uptime e indicação de NTP no arranque. Os tempos são observados em `millis()`, sem registos de debug contínuos, sem timers novos e sem armazenamento persistente.
2. **Separador Sistema:** os tempos são apresentados na área de diagnósticos já existente, sem novos pedidos HTTP periódicos.
3. **Monitorização:** mostra um aviso quando o navegador deixa de receber respostas de dados durante mais tempo do que o esperado para a taxa configurada. O aviso **não significa** que o Arduino deixou de adquirir; esta distinção é importante.
4. **D2/D3 antes do primeiro flanco:** a página conserva a primeira amostra realmente lida por canal através da rotação do buffer analógico. Só a utiliza como âncora do estado anterior ao primeiro flanco quando o nível é coerente com a direção da transição e o timestamp pertence à mesma aquisição. Não extrapola através de lacunas conhecidas ou de reinícios.
5. Preservados sem alterações funcionais: interrupções GPT, filas, gravação SD, rotação de ficheiros, Wi-Fi, leitura do histórico e transferência de CSV.
6. Página mantida comprimida com GZIP; `WebPage.html` é o ficheiro editável e `WebPageCompressed.h` é gerado pelo script `tools/build_webpage.py`.

## Restrições e limitações

- Os tempos apresentados são marcas de conclusão desde o reset, **não durações isoladas de cada operação**. A diferença entre dois marcos mede o intervalo correspondente.
- O aviso de frescura Web depende do JavaScript do navegador. Se o próprio Safari bloquear o seu thread principal, o aviso pode aparecer apenas depois de recuperar.
- O nível inicial dos digitais não é adivinhado quando não existe uma amostra anterior válida. Deve ficar uma lacuna em vez de um estado falso.
- A RC5d não resolve por si só o eventual estado elétrico do microSD após Upload, nem garante que todas as operações WiFiS3 sejam não bloqueantes.
- Não foram executados ensaios metrológicos, de falha abrupta de alimentação, nem teste de continuidade em hardware.

## Testes locais

- Sintaxe JavaScript com `node --check`.
- Testes dos flancos D2/D3, ancoragem, reinício e lacuna conhecida.
- Teste de alerta Web a taxas de amostragem curtas e longas.
- Teste de eliminação SD com respostas simuladas.
- Teste C++ do streaming SD com escritas TCP parciais, executado em mocks.
- CSV reais ODL0019 e ODL0020: 28 801 amostras consecutivas, 250 ms.
- Verificação de consistência dos bytes comprimidos e integridade do ZIP.
