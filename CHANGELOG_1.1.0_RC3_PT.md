# OpenDataLogger 1.1.0 RC3 — ensaio experimental (27-11-2026)

**Base:** versão 1.1.0 RC2, cujo problema de representação dos canais digitais D2/D3 foi confirmado como resolvido no ensaio do utilizador. A RC3 preserva a lógica de eventos digitais, o histórico temporal, os gráficos e o formato compacto dos CSV.

## Alterações de integração

1. **Downloads CSV cooperativos:** um ficheiro fechado passa a ser transmitido em blocos de até 256 bytes distribuídos por iterações de `loop()`, sem monopolizar `handleWeb()` durante toda a transferência. A parte ainda não transmitida é conservada para nova tentativa. Mantém-se um único download simultâneo, com limite de 15 s sem progresso. A interface e a API de gravação continuam disponíveis durante o download. Os endpoints de eliminação recusam operações destrutivas enquanto existir uma transferência ativa.
2. **WiFiS3:** uso de `server.accept()` para aceitar novas ligações enquanto a transferência CSV mantém o seu próprio socket. Esta API está presente no core `arduino:renesas_uno` 1.6.0 e evita reutilizar o cliente em cache da função `available()`.
3. **Prioridade ao registo:** o serviço chamado durante respostas HTML/JSON inclui `sdService()` para descarregar eventos digitais e tratar as escritas pendentes, além do esvaziamento da FIFO.
4. **Supervisão Wi-Fi STA:** verifica estado e endereço IPv4 de 5 em 5 segundos. Só após 15 s de indisponibilidade tenta uma reconexão, com intervalo mínimo de 30 s entre tentativas; alterna entre SSID primário/secundário configurados. Reabre o servidor quando o IP volta a estar válido. Em **AP** não faz tentativas STA. `WiFi.begin()` pode bloquear internamente; medir perdas reais.
5. **Arranque SD:** coloca CS D10 em nível alto logo no início de `setup()` para não o deixar flutuante durante a inicialização. Não se considera esta alteração uma solução comprovada para a necessidade de corte total de alimentação após Upload.
6. **Diagnósticos:** acrescenta tentativas e recuperações Wi-Fi, download ativo, bytes enviados na transferência atual, downloads concluídos e interrompidos. A interface mostra download em curso sem o confundir com falha de aquisição.

## Verificações locais

- Teste C++ da rotina de streaming real com `g++` e classes WiFiClient/File simuladas: envio integral de 10 001 bytes com escritas parciais e encerramento após 15 s sem progresso. **Passou**.
- Testes JavaScript da reconstrução digital RC2, conservados na RC3: **passaram**.
- Verificação de sintaxe JavaScript e integridade do ZIP: **passaram**.
- As APIs `WiFiServer.accept()` e `WiFiServer.end()` existem no core Arduino Renesas 1.6.0; a compilação nativa e o comportamento sobre hardware continuam pendentes.

## Limitações e riscos

- **Não é uma versão estável; a compilação nativa UNO R4 WiFi e ensaios físicos continuam pendentes.** Não substituir a RC2 funcional sem backup e teste do cartão.
- O envio de cada bloco depende ainda da biblioteca WiFiS3, que poderá demorar a responder: trata-se de **cooperação ao nível da aplicação, não de rede verdadeiramente não bloqueante**.
- O hardware Wi-Fi pode ficar ligado mas sem responder às chamadas de modem. Só há deteção automática se `WiFi.status()`/DHCP indicarem falha. Não há watchdog independente do ESP32-S3.
- O microSD pode exigir corte elétrico do leitor/cartão após Upload; CS alto e novas tentativas de `SD.begin()` **não** equivalem a desligar a alimentação.
- Não existe garantia de integridade após corte de alimentação ou confirmação física de todas as escritas. Os novos contadores devem ser acompanhados.
- O HTTP não é cifrado. O dispositivo deve permanecer numa rede LAN isolada e de confiança. Nunca expor os endpoints de eliminação à Internet.

## Decisões preservadas

- Por defeito, iniciar aquisição e gravação SD automaticamente (se o cartão estiver disponível).
- Vermelho: gravação no SD; amarelo: aquisição apenas em RAM; falha sinalizada em separado.
- Não apagar automaticamente ficheiros sem ação explícita e confirmada.
- Não misturar modos de reprodução e aquisição na mesma noção de «gravar».
- Alterações futuras de aquisição adaptativa, RTC, preservação min/máx e recuperação de alimentação requerem ensaios específicos.
