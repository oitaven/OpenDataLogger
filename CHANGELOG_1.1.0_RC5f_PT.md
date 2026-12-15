# OpenDataLogger 1.1.0 RC5f — Interrupções D2/D3 e proteção dos CSV

**Candidato experimental, 27/11/2026.** Base integral: 1.1.0 RC5e. Não foi compilado nem testado fisicamente numa UNO R4 WiFi neste ambiente.

## Falha reproduzida
Após desativar A3, o utilizador aplicou múltiplos impulsos D2/D3 a GND. `acquired` subiu de 6508 para 6569, mas `edgesSerial` manteve-se em 204; novos flancos não foram capturados. O firmware chamava `pinMode()` em D2/D3 depois de `attachInterrupt()`, perdendo `IRQ_ENABLE` no core Renesas 1.6.0.

## Correções
- `configurePins()` configura **só A0–A5**; `configureDigitalInputs()` é utilizado no arranque, antes dos `attachInterrupt()`.
- Se apenas A0–A5 mudam de tipo, `rebuildHistory(true)` preserva o anel de flancos digitais, o contador e as IRQs D2/D3. Não altera as definições dos próprios canais digitais.
- Se D2/D3 são ativados/desativados, `configureDigitalInterrupt()` faz `detachInterrupt`, configura o pino e volta a associar a interrupção quando necessário.
- No Safari, alteração exclusivamente analógica já não limpa os flancos guardados; a atualização analógica pode reiniciar a sua própria memória circular sem invalidar a história digital.
- **Enquanto `sdLogging==true`, são recusadas as alterações de canais** com HTTP 409. São também recusadas alterações da frequência, fonte de aquisição e calibração que mudariam metadados. O Safari avisa antes de pedir a alteração; a API também protege independentemente do navegador.
- Com a gravação já parada, alterações continuam possíveis e **não a reiniciam**. O próximo `Iniciar gravação` cria outro CSV com o novo esquema. Não se alteram colunas dentro de um ficheiro existente.
- Identificação RC5f no Serial, no HTML e nos novos CSV. O microSD, Wi-Fi, leitura do histórico e compactação gzip continuam com a lógica da RC5e.

## Limites
- A alteração analógica ainda cria um novo segmento do histórico analógico em RAM; o histórico SD anterior permanece intacto. A integração de múltiplas alterações numa operação atómica continua pendente.
- Ao ativar/desativar o **próprio canal D2/D3**, o histórico digital é redefinido intencionalmente. O desempenho elétrico de pull-ups/interrupções deve ser validado na placa real.
- O problema intermitente do SD após Upload continua independente; não executar o comando manual `S` com SD operacional.
