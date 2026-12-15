# Plano de aceitação 1.2.0 RC1 e congelamento funcional

**Objetivo:** após validação destes quatro desenvolvimentos, congelar o desenvolvimento funcional e iniciar ensaios reais (frigorífico, outras experiências). A 1.1.0 RC5g é o firmware de referência para rollback.

## Antes de qualquer Upload

1. Guardar a pasta completa da RC5g, `arduino_secrets.h`, uma cópia dos ficheiros do cartão e as sessões JSON importantes do Safari.
2. Verificar no Arduino IDE placa **UNO R4 WiFi**, compilação `Verify`, Flash e RAM. Interromper se existirem erros; o ZIP não foi compilado fisicamente pelo autor.
3. Nunca ligar os 230 V das máquinas diretamente a D2/D3 ou A0–A5. Usar isolamento apropriado e sinais de teste de baixa tensão.

## Teste A — relógio

- Arrancar sem Internet e com cartão de ensaio. Confirmar que os campos de hora desconhecida não inventam datas e que amostras/intervalos continuam.
- Restabelecer a ligação; definir hora pelo navegador. Confirmar que o CSV passa a incluir Unix seconds e que a consulta histórica recupera a referência dentro do mesmo ficheiro, se aplicável.
- Confirmar `healthEvents` e o evento de relógio em `/api/events`.
- Passagem real de 49,7 dias não é exigida em bancada; testar a matemática de rollover e o comportamento prolongado numa revisão posterior se necessário.

## Teste B — diário de ocorrências

- Consultar `/api/events` antes e após interromper e recuperar Wi-Fi. Confirmar ordenação, códigos e contador de eventos.
- Com SD a gravar, inspecionar comentários `# EV` no ficheiro depois de o fechar.
- Confirmar que `queueDrops`, `missedSlots`, `skippedIrqPeriods` e `sdDroppedBytes` permanecem a zero sob uso normal.

## Teste C — falha de alimentação (SÓ com cartão descartável/cópia)

- Gravar normalmente por alguns minutos, executar `Parar gravação`, verificar `# END` no ficheiro.
- Iniciar nova gravação e cortar a alimentação inesperadamente uma vez, sem tocar no cartão. Voltar a ligar e verificar `previousIncomplete:1` e nome do ficheiro anterior. O ficheiro anterior deve permanecer intacto (a última linha pode estar incompleta).
- Verificar se abre novo CSV com novo nome e marcador de aviso. **Não interpretar este teste como garantia de FAT íntegro ou zero perda dos últimos segundos.** Guardar resultados reais de perdas e eventual corrupção.

## Teste D — aquisição adaptativa

- Com cartão parado, definir intervalo base 1000 ms, rápido 250 ms, duração 10 s e limiar ADC adequado, ativar adaptação. Iniciar gravação.
- Aplicar contactos isolados a D2/D3 em baixa tensão, depois provocar uma variação analógica. Confirmar `status.adaptive.burst`, a alteração da frequência e o retorno à taxa base após 10 s sem novos eventos.
- Confirmar que o ficheiro preserva timestamps de cada linha, contém `# RATE` e que as amostras **anteriores** ao trigger permanecem à taxa base.
- Enquanto grava, as mudanças estruturais dos canais devem continuar bloqueadas. Testar com no mínimo 4 canais ativos e gravação SD em curso.
- Confirmar `queueDrops=0`, `missedEdges=0`, `sdDroppedBytes=0`, `skippedIrqPeriods=0`. Se qualquer contador aumentar, considerar o teste reprovado e regressar à RC5g.

## Regressões obrigatórias

- Gráficos D2/D3 após ativar/desativar A2 com SD parado: nunca perder IRQs; época gráfica comum.
- Consulta histórica entre ficheiros, exportação CSV bruto/legível, eliminação individual e recuperação Wi-Fi.
- Comparar espaço Flash/RAM e tempos HTTP da RC5g com os da candidata.

## Critérios para congelar

Congelar funcionalidades **apenas** se os ensaios A–D e regressões forem satisfatórios em hardware; depois testar em condições reais e corrigir somente defeitos comprovados, sem novas funções ou migração de placa nesta fase.
