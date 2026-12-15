# OpenDataLogger 1.1.0 RC4 — interface e estabilidade (experimental)

- Feedback visual de clique/tap em botões, incluindo acessibilidade para movimento reduzido.
- «Sessões»: catálogo único e automático, com ficheiro, período, tamanho, visualização, descarregamento bruto, conversão legível no navegador e eliminação com confirmação. Foi removida a listagem redundante.
- Conversão legível limitada a CSV bruto com até 8 MB / 100 000 linhas pelo parser atual; nunca modifica o CSV guardado no cartão.
- Gráfico digital: os flancos registados têm prioridade sobre amostras digitais periódicas no estado inicial; deduplicação de flancos históricos recuperados do SD. Reduz risco de representar ON fictício e cintilação em janelas longas.
- Supervisão Wi-Fi e retentativa SD: não executar consultas/reinicializações de periféricos quando o servidor recebeu pedidos HTTP nos últimos 20 s. A retentativa SD continua de 45 em 45 s **apenas em períodos sem atividade Web** se o cartão não tiver sido reconhecido; a gravação ativa não é reinicializada.
- Diagnósticos: idade do último pedido Web e tempo gasto na última retentativa SD.

**Limitações:** esta revisão NÃO prova que as pausas ou cintilação estejam resolvidas; é necessário testar no Arduino real. Não foi feita compilação Renesas nesta execução. A memória Flash é limitada, a robustez em cortes de energia e após Upload continua pendente.
