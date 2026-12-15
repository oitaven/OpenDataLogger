# OpenDataLogger 1.1.0 RC5c — estado inicial dos canais digitais

## Correção
Na RC5b, o primeiro flanco captado num canal fazia desaparecer o nível estável anteriormente desenhado por amostras periódicas. No gráfico, a existência de qualquer flanco saltava diretamente para esse instante, sem aproveitar amostras válidas anteriores.

A RC5c preserva o nível anterior somente quando existe pelo menos uma amostra anterior ao primeiro flanco visível, dentro do segmento, e **todas as amostras prévias disponíveis** concordam com o nível implícito da direção desse flanco. Se não há amostras ou se são contraditórias, o passado fica sem traço até ao primeiro flanco conhecido; evita-se inventar estados.

Os canais D2/D3 continuam independentes. Não há alterações ao registo real, temporização GPT, SD, Ethernet/Wi-Fi, HTTP ou estrutura dos CSV. É uma alteração de apresentação em `WebPage.html` e respetiva página gzip gerada.

## Teste sugerido
1. Confirmar que D2 e D3 estão em modo real com `INPUT_PULLUP`, fios curtos e sem aplicação direta de tensões de rede.
2. Manter D2 e D3 sem ligação a GND durante 20–30 s. As linhas de ambos devem manter-se em OFF.
3. Encostar momentaneamente D3 a GND, várias vezes. A linha OFF anterior de D3 deve permanecer no gráfico, e D2 deve continuar inalterado.
4. Repetir com D2, e nas escalas 30 s, 2 min, 5 min. O eixo no período sem amostras válidas deve mostrar uma lacuna, nunca um nível fictício.
5. Confirmar `queueDrops=0`, `sdDroppedBytes=0`, gravação SD e ausência de alterações na recuperação Wi-Fi.

**RC experimental**. Testes automatizados JavaScript executados; compilação UNO R4 e ensaio em hardware por validar.
