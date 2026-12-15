# 1.2.0-rc2d — configuração opcional de servidor NTP

- Pedido: permitir escolher um servidor NTP num ficheiro de configuração, sem alterar o comportamento da RC2c1 quando a configuração está ausente.
- O macro **opcional** `ODL_NTP_SERVER` no `arduino_secrets.h` seleciona um cliente SNTP por UDP/123 com resposta assíncrona (poll esparso) e até cinco pedidos. Sem macro, `WiFi.getTime()` permanece como antes.
- O cliente verifica resposta de servidor NTP, stratum, porta de origem e nonce de 8 bytes; ignora respostas inválidas ou não correspondentes ao pedido.
- Novos campos em `/api/diagnostics`: `ntpMode` (1 coprocessador / 2 UDP); no modo 2, `ntpUdpReplies`, `ntpUdpTimeouts`, `ntpUdpErrors`, `ntpUdpLastRoundtripMs`.
- Continuação da proteção de aquisição: as consultas ocorrem fora da ISR, em intervalos limitados, e são abandonadas se o Safari já tiver sincronizado o relógio. DNS e envio UDP da biblioteca WiFiS3 podem ser síncronos; nunca prometer latência máxima para essas chamadas.
- Sem alterações ao código de aquisição, temporizadores, interrupções D2/D3, histórico, catálogo, SD ou reconexão Wi-Fi.
- Testes locais de lógica real do módulo NTP (`g++` com mocks), modo antigo e UDP, mais regressões do projeto. Ainda **sem Verify/Upload físico**.
