# OpenDataLogger 1.2.0-rc3 — Notas de publicação

**Data:** 15 de Dezembro de 2026. **Base:** 1.2.0-rc2i FIX4-UI.

Esta versão é uma candidata à publicação estável, não uma afirmação de certificação técnica.

## Alterações desde FIX4-UI

- **Navegação desbloqueada:** ao sair de **Canais** com alterações pendentes e SD a gravar, não tenta forçar a modificação de um ficheiro aberto. Continua a navegação para Monitorização, Sessões ou outros separadores; mantém os campos na página e assinala que nada foi aplicado.
- **Aviso de SD persistente:** o motivo de recusa surge num elemento `role=alert` separado do indicador «Online» e permanece visível após novas consultas HTTP. O botão de aplicação individual apresenta a mesma informação.
- **Falhas reais mantêm a protecção:** se houver outro erro ao aplicar canais, o separador não fecha e os campos são preservados para correcção.
- **Documentação consolidada:** novo README, manual de instalação, descrição de filtros, limitações e notas da versão.
- A identificação do firmware mudou para `1.2.0-rc3`.

## Fora do âmbito (sem alterações)

**Sem alterações** às rotinas GPT, IRQ D2/D3, processamento dos três modos digitais, buffers, SD, NTP, inicialização Wi-Fi, protocolos, formatos CSV, download e tempos de polling/draw. Congelamentos ocasionais da interface e velocidades de download reduzidas são limitações documentadas.

## Estado de validação

Compilação real Arduino Renesas e ensaio no equipamento **a efectuar**. Testes automatizados JavaScript, testes do projecto e verificação de integridade da página comprimida executados no ambiente de desenvolvimento, sem hardware.

Antes de etiquetar `v1.2.0` no GitHub, recomenda-se uma passagem única de `Verify/Upload` e teste da navegação **Canais → Sessões** com SD em gravação. Não é necessária nova bateria de testes aos sensores.
