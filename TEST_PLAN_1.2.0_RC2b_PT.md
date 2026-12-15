# Plano de aceitação — RC2b

1. Guardar a RC2a e o `arduino_secrets.h`, copiar apenas as credenciais privadas para a pasta RC2b; fazer Verify no Arduino IDE. Registar Flash e RAM e confirmar no Serial Monitor `1.2.0-rc2b`.
2. Com a Monitorização em 2 ou 5 minutos, deixar 10 minutos em direto sem mudar a janela. A página deve continuar a avançar e não deve haver pedidos de catálogo disparados repetidamente pelo seu polling. Capturar `/api/diagnostics` antes/depois; comparar `maxLoopGapMs`, `httpSlowEndpoint`, `queueDrops` e `sdDroppedBytes`. Números `max*` são máximos desde o arranque, não resetam ao mudar de vista.
3. Entrar em «Sessões»: uma leitura do catálogo pode demorar ~5 s. Carregar «Atualizar ficheiros»: deve forçar outra leitura. Regressar à Monitorização; não deverá haver leituras automáticas subsequentes.
4. Selecionar janela longa / Recuar / consultar microSD, confirmar que a leitura histórica continua funcional. Se quiser dados anteriores após a primeira consulta, repetir ação explicitamente.
5. NTP: não foi alterado; se falhar no arranque, confirmar `clockSource=2` depois de o Safari fornecer a hora. Não tratar uma resposta NTP rápida e vazia como falha de aquisição.
6. Se a rede ficar indisponível, a RC2b herda a recuperação STA automática DESLIGADA da RC2a. A aquisição e SD devem continuar, mas a interface pode exigir reset em caso de perda real de ligação.
