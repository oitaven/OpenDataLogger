# Plano de ensaio — OpenDataLogger 1.1.0 RC5d

## Preparação

1. Preservar a versão RC5c que funcionou e uma cópia dos ficheiros SD importantes. Não apagar nem formatar o cartão original.
2. Copiar **localmente** `arduino_secrets.h` para a pasta RC5d, sem o incluir no ZIP, e abrir `OpenDataLogger.ino` no Arduino IDE.
3. Selecionar Arduino UNO R4 WiFi, fazer **Verify** e anotar o consumo de Flash/RAM. Só fazer Upload depois de Verify passar e de finalizar sessões importantes.
4. Após Upload, verificar SD e DHCP no Serial Monitor. O problema de reconhecimento do SD após Upload continua aberto; um power-cycle pode ser necessário.

## Diagnóstico do arranque

Abrir o separador **Sistema → Desempenho e latência**. Confirmar os marcos GPT, Wi-Fi/DHCP, relógio, HTTP, SD, gravação e primeiro HTTP. Também é possível recolher os valores diretamente com:

```bash
curl -s http://192.168.1.121/api/diagnostics
curl -s http://192.168.1.121/api/sd/status
```

Verificar que `bootSdRecordingMs=0` quando o cartão não está a gravar, e positivo após um arranque com gravação automática. Os máximos HTTP são históricos, não o tempo da última requisição.

## Gráfico digital

1. Depois de recarregar a página no Safari, deixar D2 e D3 em repouso 20–30 s (entradas com pull-up e sem ligações longas).
2. Aplicar impulsos curtos, **apenas entre D2 e GND** e depois **entre D3 e GND**, sem misturar cabos de sensores de tensão de rede.
3. Verificar que a linha OFF dos instantes anteriores não desaparece quando aparece o primeiro flanco; testar depois de passar o tempo de retenção RAM (~85 s com quatro canais a 250 ms) e em janela de 2/5 minutos.
4. Quando se conhece uma lacuna nos flancos, o traço deve interromper-se; não deve pintar retroativamente HIGH.
5. Confirmar que os flancos do outro canal não se alteram e comparar com `CSV impulsos`.

## Pausas do Safari / registo SD

1. Deixar o sistema a adquirir e gravar com a Monitorização aberta; confirmar que o aviso **Web sem resposta** apenas surge quando a idade da última resposta excede o limite escolhido pela taxa de amostragem. O aviso não implica perda de amostras.
2. Capturar `/api/diagnostics` depois de uma pausa. Anotar `httpSlowEndpoint`, `httpMaxHandlerUs`, `httpMaxFlushUs`, `httpMaxStopUs`, `maxLoopGapMs`, `queueDrops` e `skippedIrqPeriods`.
3. Confirmar no `/api/sd/status`: `ready=1`, `logging=1`, contagem `frames` crescente, `errors=0` e `droppedBytes=0`.
4. Verificar uso de `Content-Encoding: gzip` ao abrir a página no Safari.

**Rollback:** se Verify falhar, surgir instabilidade nova ou ocorrerem perdas de aquisição, conservar os diagnósticos e regressar à pasta RC5c previamente guardada.
