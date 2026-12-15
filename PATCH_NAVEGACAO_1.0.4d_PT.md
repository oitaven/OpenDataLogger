# OpenDataLogger 1.0.4d — salto de navegação por janela completa

**27-11-2026. Base integral: 1.0.4c Janelas em Directo TESTE.**

## Problema
No modo Histórico SD, o botão «Recuar» e «Avançar» deslocava o gráfico apenas por metade do período escolhido, uma escolha de sobreposição que não corresponde à expectativa de navegação por períodos inteiros. Para 1h, o salto era 30m; para 15m, 7m30s (os rótulos podiam sugerir 5m).

## Correção
Em `WebPage.ino` na função `move(direction)`:
- Ao entrar em histórico a partir do modo direto: `historyEndMs = liveEpochMs() - Math.max(1000, ms)`.
- Na navegação subsequente: `historyEndMs += direction>0 ? -ms : ms`.
- Exemplos: janela 30s → salto 30s; 2m → 2m; 5m → 5m; 15m → 15m; 1h → 1h.
- «Agora» mantém o regresso à monitorização em direto.
- «Ir para data/hora» continua a fixar a extremidade direita da janela no instante escolhido.

## Ficheiros modificados
- `WebPage.ino`: apenas navegação e texto de versão no cabeçalho.
- `OpenDataLogger.ino`: apenas mensagem de identificação de versão no Serial Monitor.

**Sem alterações** ao SD/SPI, aquisição GPT, Wi-Fi, leitura do histórico, escrita CSV, configuração dos canais ou tratamento dos gráficos. A melhoria de apagar ficheiros permanece pendente.

## Instalação
Guardar cópia da versão funcional, fechar a sessão SD com segurança, copiar `arduino_secrets.h` para uma pasta local da nova versão (nunca para GitHub), executar Verify e Upload na UNO R4 WiFi. Se o cartão ficar não-detetado após Upload, testar o ciclo completo de alimentação, como nos ensaios anteriores.

## Teste rápido
1. No gráfico direto, selecionar «15 minutos» e clicar «Recuar» uma vez: período de 15m a 30m antes do presente; segundo clique: 30m a 45m.
2. Escolher «1 hora» no modo direto e clicar «Recuar»: período de 1h a 2h antes do presente. Clicar «Avançar» deve aproximar-se exatamente 1h; «Agora» regressa ao presente.
3. Verificar no separador «Sessões» que `frames`/`bytes` aumentam e `errors=0`.

**Nota de avaliação:** alteração validada por inspeção estática e verificação sintática do JavaScript. Não foi ensaiada na placa Arduino; verificar antes de considerar estável.
