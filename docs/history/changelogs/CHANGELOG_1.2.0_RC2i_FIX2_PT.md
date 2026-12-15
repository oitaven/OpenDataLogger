# OpenDataLogger 1.2.0-rc2i-fix2 TEST — 14 de dezembro de 2026

Correcção incremental, baseada na rc2i FIX1 validada no Arduino:

- **Catálogo e histórico:** se a sessão SD começou antes de existir hora absoluta,
  uma amostra posterior ou marcador `# CLOCK` pode fornecer uma referência
  fiável do tempo dentro do *mesmo arranque*. O catálogo reconstrói os instantes
  anteriores, em vez de mostrar `Hora não sincronizada` até ao instante do NTP.
  Os ficheiros CSV brutos não são alterados; as linhas iniciais continuam a
  guardar o tempo monotónico desde o arranque (`uptime_ms`) e `unix_s=0`.
- **Ordenação das sessões:** por número sequencial `ODLxxxx.CSV`, que corresponde
  à ordem de criação neste cartão, mesmo quando não há hora UTC disponível.
- **Actualização da lista:** uma sessão corrente ainda sem data deixa de ficar
  retida em cache durante cinco minutos. Ao abrir o separador novamente, a
  informação temporal é actualizada.
- **Mantidos da FIX1:** FIFO de 128 posições, NTP por UDP, modos digitais,
  aquisição GPT e gravação SD. Sem alterações às interrupções ou à ligação Wi-Fi.

## Limitações / próximos trabalhos

- A ligação Wi-Fi STA pode ocasionalmente falhar no arranque e cair em AP.
  Ainda não há reconexão automática a partir do modo AP. Esta revisão não
  altera os tempos de ligação para não pôr em risco a FIFO.
- A transferência CSV continua a 6–8 KB/s; esta revisão não a acelera.
- Se um ficheiro nunca obteve hora fiável em nenhum instante, a lista ainda
  indicará `Hora não sincronizada`. A sua sequência relativa de amostras existe
  no CSV (`uptime_ms`) e pode ser analisada sem relógio absoluto.

Validação: testes do projecto e testes adicionais de ordenação/retrodatação.
**Compilação real Arduino Renesas e ensaio na placa ainda pendentes.**
