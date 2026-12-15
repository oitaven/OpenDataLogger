# OpenDataLogger 1.1.0 RC2 — revisão experimental dos canais digitais

Data: 27-11-2026. **Não foi ainda compilada na placa Arduino UNO R4 WiFi nem validada com impulsos físicos.** Base integral: 1.1.0 RC1 experimental. Firmware de aquisição, protocolo ODLB, pinos D2/D3 e inicialização SD mantidos; alteração funcional concentrada no JavaScript de visualização.

## Defeito observado

Na gravação do ecrã, as transições já desenhadas de D2/D3 desaparecem ou parecem reescrever o estado de outro canal ao gerar um novo impulso. Um flanco de descida isolado pode provocar a representação fictícia de todo o período anterior como ON.

## Alterações

1. Os flancos digitais recebidos deixam de ser descartados por uma atualização completa do **buffer analógico** (`packet.reset`). O histórico digital só reinicia com alteração real de geração, alteração de canais, recarregamento explícito ou reinício do Arduino detetado pelo relógio monotónico.
2. O navegador pode conservar até 12 000 flancos recentes / 62 min, em vez de impor 128 ao histórico Web; o anel físico de 128 flancos no Arduino permanece inalterado.
3. O estado no início da janela é determinado por um flanco anterior ou por uma amostra GPIO conhecida. Se não existir referência, a linha começa no primeiro evento conhecido — nunca se assume que todo o passado estava ON.
4. Quando o firmware deteta um intervalo de flancos perdido (`eventGap`), o navegador preserva as transições antigas, assinala a anomalia e deixa uma lacuna gráfica no intervalo incerto.
5. A memória estendida de uma hora já não é limpa apenas porque a RAM analógica circular foi atualizada integralmente.
6. Identificação visível alterada para `1.1.0 RC2`, sem modificar o comportamento de inicialização ou recuperação SD.

## Ensaios de código

- `node --check` da secção JavaScript incorporada: OK.
- `node tests/test_digital_graph.js`: isolamento entre canais, preservação após reset analógico, estado inicial desconhecido e lacuna: OK.
- Integridade do arquivo ZIP: verificar ao preparar a distribuição.

## Limitações

- **Não é uma correção comprovada de interferência elétrica**: fios soltos, contactos mecânicos e pull-ups fracos podem produzir flancos reais em ambos os canais. Para distinguir, exportar `CSV impulsos` ou observar os eventos registados por D2 e D3.
- Se o microcontrolador perder eventos por excesso de transições, a Web não os consegue inventar. O aviso de lacuna deve prevalecer.
- O SD pode continuar a precisar de um corte total de alimentação após Upload; problema independente ainda aberto.
- O novo processamento do navegador não garante preservação de todos os picos num zoom extremo nem validação temporal metrológica dos impulsos.
