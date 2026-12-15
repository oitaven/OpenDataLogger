# OpenDataLogger 1.1.0 RC1 (experimental) — 27/11/2026

> **RC1, NÃO uma versão estável.** Derivada do ZIP experimental **1.0.4d**. Não foi compilada no Arduino IDE para Renesas UNO R4 nem validada na placa real. Preserva a versão conhecida a trabalhar antes do Upload. Não deve ser utilizada como instrumento de segurança industrial.

## CSV de ensaio (ficheiros recebidos)
- `ODL0019.CSV`: 14 401 amostras, 250 ms exatos, 1 hora.
- `ODL0020.CSV`: 14 400 amostras, 250 ms exatos, 59 min 59,75 s.
- 28 801 amostras totais; os timestamps consecutivos atravessam a fronteira sem intervalos perdidos; 0 flancos digitais em ambos.
- Valores brutos originais **intocados**. Gravação por fonte em 250 ms, modelo de metadados herdado do v1.0.4.

## Alterações nesta PREVIEW (a validar no hardware)
- Foco na Monitorização: gráfico principal acima de aquisição/trigger; eixo X mostra hora do evento e segunda linha de distância relativa.
- Responsive melhorado em telemóvel (navegação rolável, controlos, cartões).
- Indicador amarelo: RAM/SD indisponível; vermelho: estado SD comunicado como operacional; congelamento de captura explicitamente indicado; botão de arranque/paragem SD. Indicador remoto sujeito a cadência de atualização.
- Aplicar/alterar canais e sair de Canais grava na EEPROM **apenas se houver alterações**. Alterar intervalo ou calibrar também guarda.
- Importação de sessão CSV/JSON: reprodução deslocada para o gráfico principal; comparação relativa continua disponível em Sessões, mas sem segundo osciloscópio. Exportação legível (hora UTC, relativo, valor convertido) e conservação do CSV bruto.
- Ficheiros SD: detalhes por pedido expresso com início/fim/duração/tamanho, acesso ao gráfico; importação em conjunto de CSV consecutivos (até 100 000 amostras); metadados de nomes dos canais apenas nos novos CSV; eliminação individual ou coletiva **por POST autenticado** (sem opção de formatar cartão), com confirmação. Atualmente elimina no máximo 300 ficheiros por comando; após operação coletiva procura retomar gravação. Exige `ODL_WEB_ADMIN_KEY` configurada no ficheiro privado `arduino_secrets.h`, usando LAN confiável (HTTP sem TLS).
- Download CSV: gestão de escritas parciais e chamada periódica `sdService()` durante transferências; ainda é servidor sequencial e pode atrasar a UI.

## Funcionalidades expressamente não concluídas / validação pendente
- Wi-Fi STA/AP/AUTO, watchdog e recuperação automática durante falhas de rádio, SD e DHCP.
- Garantias de integridade após perda abrupta de energia; relógio RTC hardware, tratamento de `millis()` >49 dias e NTP pós-arranque.
- Índice permanente, min/max no servidor, retenção de picos em todas as consultas de horas/dias, multi-upload de CSV e exportação avançada por intervalos/canais.
- Aquisição adaptativa com taxa variável e triggers, autodeteção de sondas avariadas, perfis, anotações e relatórios PDF.
- Concorrência HTTP de verdade e integração assíncrona de downloads; eliminação de centenas de ficheiros pode ser lenta.
- Testes de precisão, exatidão, isolamento e robustez de medições.

## Instalação / precauções
1. Salvar ZIP e dados da versão 1.0.4c funcional, incluindo configuração dos sensores e CSV relevantes.
2. Parar gravação e preservar CSV atuais antes do Upload; o cartao pode exigir corte elétrico completo depois do Upload, como foi observado experimentalmente.
3. Copiar **apenas localmente** o teu `arduino_secrets.h` para esta pasta `OpenDataLogger`; nunca publicar esse ficheiro.
4. Executar **Verify** no Arduino IDE 2 e UNO R4 WiFi antes de Upload. Se a compilação falhar, **não instalar** e guardar os erros.
5. Primeiro verificar `GET /api/status`, `GET /api/sd/status`, avanço de `frames`/`bytes` e `errors=0`.
6. Importar os CSV de ensaio, abrir no gráfico principal, testar reproduzir/pausa, navegar 15m/1h, regressar ao presente sem interromper captura.
7. Antes de usar apagar, testar com um cartão de cópia / ficheiros descartáveis, em LAN isolada. A eliminação é irreversível.

## Política de versões
A designação **1.1.0 RC1** substitui a etiqueta provisória e humorística 10.0.0 PREVIEW; não assegura compatibilidade/estabilidade. A série 1.0.4c permanece a referência testada pelo utilizador, 1.0.4d contém o salto por janela ainda por validar, e o GitHub `main` continua em 1.0.3 até publicação separada.
