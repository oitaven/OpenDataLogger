# OpenDataLogger 1.0.4b HTTP-history test — 27-11-2026

Esta revisão experimental parte da **1.0.4a** e preserva a inicialização SD com uma única chamada a `SD.begin()`; não recupera o cálculo de capacidade FAT da versão 1.0.4 original.

## Problema observado

Ao selecionar «Recuar», o Safari apresentava «The string did not match the expected pattern» e o gráfico histórico ficava vazio, embora o cartão estivesse a gravar. A causa exata ainda depende de confirmação com uma resposta real dos endpoints `/api/sd/catalog` e `/api/sd/history`.

## Alterações reduzidas

- `BufferedHttpPrint::flushBlock()` deixa de descartar silenciosamente os bytes de uma resposta HTTP se `WiFiClient::write()` devolver temporariamente zero ou menos bytes do que o pedido. Há novas tentativas com limite de inatividade de 1200 ms; se não for possível enviar, a ligação é abandonada em vez de declarar sucesso e perder bytes.
- `SDHistory.h` passa a emitir valores de 64 bits em decimal sem depender de suporte de `%llu` no `printf` da toolchain Renesas.
- Quando o NTP falha no arranque, mas o navegador acerta a hora mais tarde, `SDHistory.h` infere a âncora temporal a partir das últimas amostras datadas do mesmo ficheiro, para que o início da sessão não fique invisível no catálogo. Sem qualquer sincronização de hora, continua a ser impossível associar rigorosamente ficheiros de reinícios distintos.
- A interface Web identifica o endpoint e o tamanho, início e fim do corpo quando o JSON recebido é inválido. Isto permitirá localizar a falha se persistir.
- Os ciclos extensos de consulta SD deixam de processar o resto do ficheiro caso a ligação HTTP já esteja irrecuperável.

## Verificações

1. Preservar cópias da pasta 1.0.4a e de todos os CSV importantes. Parar primeiro a gravação em «Sessões» e aguardar confirmação, antes do Upload.
2. Copiar `arduino_secrets.h` da pasta original (nunca para o GitHub), abrir `OpenDataLogger.ino` no IDE e fazer **Verify** e, se OK, **Upload**.
3. Se o cartão não for detetado após Upload, testar um arranque sem alimentação (USB desligado, com alimentação alternativa também desligada), sem remover o cartão; foi o que recuperou a 1.0.4a.
4. Confirmar que `/api/sd/status` indica `ready:1, logging:1`, sem erros de gravação.
5. No Mac, verificar `curl --max-time 25 -sS http://192.168.1.121/api/sd/catalog | python3 -m json.tool` para confirmar JSON do catálogo. No Safari, selecionar 30 segundos, «Recuar» e depois «Agora».
6. Se a interface continuar a falhar, copiar a **mensagem completa** de erro: nesta revisão incluirá `/api/sd/catalog` ou `/api/sd/history`, o tamanho e os extremos da resposta JSON. Isto identifica o endpoint a corrigir.

## Limitações

Esta revisão **não foi compilada nem ensaiada numa UNO R4 WiFi real**, e não resolve ainda o modo AP, a recuperação automática de Wi-Fi/SD, a persistência automática dos canais, a indexação temporal de ficheiros sem NTP ou todas as pausas HTTP. Não efetuar ensaios de corte de energia durante escritas sem salvaguarda prévia.
