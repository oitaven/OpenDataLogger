# Ensaio da rc2g — plano de verificação no UNO R4 WiFi

## Preparação

1. Guardar as pastas da **rc2d** e **rc2f** sem alterações. Descomprimir esta rc2g noutra pasta `OpenDataLogger`.
2. Copiar apenas o **`arduino_secrets.h` local** do Mac para esta nova pasta; o pacote não inclui SSID, palavras-passe nem chaves reais.
3. No Arduino IDE, seleccionar **UNO R4 WiFi**, fazer **Verify** e só depois **Upload**. Confirmar no Serial `OpenDataLogger 1.2.0-rc2g TEST` e IP. Depois de Upload, se o SD não for reconhecido, parar e desligar totalmente a placa antes de voltar a alimentá-la. Não retirar cartão com energia.
4. Primeiros testes **sem 230 V**, idealmente em DEMO ou com gerador isolado de impulsos 0–5 V com referência apropriada.

## Teste A: funcionamento base

- Com SD detectado, confirmar `/api/status` e `/api/diagnostics`.
- Comparar `queueDrops`, `maxQueueDepth`, `maxLoopGapMs`, `sdMissedEdges` antes/depois de 5 minutos sem descargas, com aquisição a 1000 ms; esperar que os contadores de perdas não aumentem.
- Em **Sessões**, parar gravação antes de alterar o modo de D2/D3. Alterações de modo são rejeitadas com SD activo para preservar a semântica do CSV.

## Teste B: três modos digitais

- **Estado digital (D2)**: seleccionar `Estado digital`, 100 ms e inversão desligada. Fazer 0/1 com gerador/interruptor isolado; confirmar nível no gráfico, e em `/api/diagnostics` `digital[0].raw`, `.state` e `.edgesPerSecond` (normalmente zero sem comutação). Confirmar que o estado pode mudar na Web mesmo com aquisição analógica a 10 s.
- Ligar **Inverter 0 ↔ 1**: confirmar a troca do valor processado com o mesmo nível físico. A inversão aplica-se ao modo Estado, não ao modo AC nem ao registo integral.
- **Presença de impulsos AC**: aplicar um sinal de teste isolado com flancos a cada ~10 ms durante 5 s; confirmar estado 1 depois da confirmação e estado 0 após ~350 ms sem impulsos. Não simular rede a 230 V nos pinos do Arduino.
- **Registo integral de flancos**: confirmar incremento da numeração física e das linhas `E` nos CSV. Com gerador a 50 Hz, verificar frequência efectiva no diagnóstico e comparar com o instrumento de referência.
- Parar e iniciar a gravação SD em cada configuração. Verificar os marcadores `# D;...;mode=...;invert=...;debounce_ms=...` nos CSV.

## Teste C: qualidade analógica

- Seleccionar NTC, visualizar os dados originais e comparar com filtro exponencial 1/3/10 s. Os CSV devem manter os valores brutos.
- Verificar escala automática com amplitude mínima de 3 °C. Confirmar que os picos reais continuam acessíveis desactivando o filtro.

## Teste D: transferências

- Primeiro descarregar um CSV de menos de 1 MB. Confirmar igualdade de tamanho e contadores SD de transferência.
- Acima de 1 MB, o browser pede confirmação antes de continuar. O aviso não elimina perdas possíveis; evitar esta operação durante ensaios que precisem de integridade rigorosa.
- Comparar `queueDrops` e `downloadMaxWriteUs` antes e depois. Se os valores aumentarem, recolher o diagnóstico e usar um leitor SD para ficheiros grandes.

## Teste E: regresso seguro

- Verificar que o arranque mantém as configurações digitais; testes de reboot com SD parado.
- Se Verify falhar, ou se houver regressões, **não alterar o circuito eléctrico**: recolocar a rc2d ou rc2f guardada e reportar saída completa de compilação/diagnóstico.

## Critérios de aceitação

- Compilação Renesas sem erros; 3 modos funcionais, migrados e persistentes; zero novas perdas na aquisição normal sem descarga; SD detectado e CSV fechado correctamente; filtros sem alteração dos valores brutos. **Uma grande transferência HTTP ainda não tem garantia de zero perdas.**
