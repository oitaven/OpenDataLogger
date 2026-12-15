# OpenDataLogger 1.2.0-rc2i FIX4-UI TEST

**Alcance:** correcção exclusivamente da interface Web (excepto identificação da versão).

- A navegação entre separadores conserva o último clique efectuado durante uma gravação de configuração pendente, em vez de o ignorar.
- Quando se sai de «Canais» com alterações, a barra de separadores apresenta imediatamente «A guardar alterações dos canais…». Caso a gravação não possa ser efectuada (por exemplo, sessão SD activa), mantém «Canais» e mostra um aviso visível.
- O desenho periódico do gráfico é agendado por `requestAnimationFrame` e pedidos redundantes de desenho são agregados. As transições de separador ganham oportunidade de aparecer antes do desenho mais pesado.
- A linha de telemetria Web indica os milissegundos gastos no último desenho do gráfico, sem mais pedidos HTTP.
- **Não altera** código de aquisição, temporizador GPT, interrupções D2/D3, formatos CSV, processamento de filtros, buffers, SD, NTP, Wi-Fi ou endpoints HTTP.

## Limitações deliberadamente mantidas

- A WiFiS3 pode bloquear transferências; esta revisão não muda a velocidade de downloads nem garante eliminação de pausas na transmissão.
- Uma transição filtrada em «Presença de impulsos AC» pode não aparecer na monitorização se ocorrer entre actualizações ou fora da resolução das amostras digitais. O registo sintético do SD é separado da apresentação Web e merece verificação pelo CSV se houver dúvidas. O modo «Flancos integrais» é o indicado para documentar cada impulso detectado.
- Testes de JavaScript em Node.js e compilação da página comprimida não equivalem a `Verify` do core Renesas nem a ensaios reais na placa.
