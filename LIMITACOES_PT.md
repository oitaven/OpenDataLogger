# OpenDataLogger 1.2.0 — Limitações conhecidas e segurança

Este é um instrumento experimental open-source, não certificado para medições metrológicas, controlo industrial ou funções de segurança.

## Responsabilidade pelo hardware externo

O software não protege fisicamente as entradas. O utilizador deve criar o circuito externo necessário para respeitar os limites do UNO R4 WiFi: **A0–A5 e D2/D3: 0–5 V DC em operação normal**, sem tensões negativas ou sobretensões; GPIO de saída **até 8 mA por pino**. Ligar 230 V AC directamente às entradas ou ao GND é proibido; usar isolamento adequado e módulos certificados para tensões perigosas. Os pinos do ESP32-S3 são de **3,3 V**. Ver [HARDWARE_SAFETY_PT.md](HARDWARE_SAFETY_PT.md) e a [documentação oficial Arduino](https://docs.arduino.cc/hardware/uno-r4-wifi/).


1. **Wi-Fi / Web:** a biblioteca WiFiS3 pode bloquear temporariamente pedidos HTTP. A interface pode parecer congelada durante 1–2 s ou mais sem que isso, por si só, prove falha da interrupção de aquisição. Verificar os contadores de diagnóstico antes de afirmar que não houve perdas.
2. **Velocidade de download:** foram observados valores em torno de 6–8 KB/s com e sem gravação SD. É uma limitação aceite para esta versão. Para ficheiros volumosos, recomenda-se acesso directo ao cartão.
3. **RAM e retenção:** FIFO de 128 posições (127 úteis) e histórico Web local de 3072 bytes. A memória circular de flancos é limitada; em ráfagas ou pausas de comunicação, eventos podem ser substituídos antes de o navegador os receber.
4. **Perdas:** os contadores `queueDropsBoot` e `queueDropsRuntime` distinguem perdas no arranque e depois do arranque. A ausência de perdas num ensaio específico não implica garantia absoluta de ausência de perdas em todos os cenários.
5. **NTP:** a aquisição pode começar antes da sincronização. Mantém-se tempo monotónico desde o arranque; a hora absoluta pode ser reconstruída após uma sincronização posterior na mesma sessão, quando houver uma âncora válida. Não inventar datas quando nunca houve sincronização.
6. **microSD:** alguns leitores/cartões podem não recuperar imediatamente após um Upload; um ciclo completo de alimentação foi eficaz nos ensaios. Não retirar cartão durante escrita. Uma interrupção abrupta de energia pode deixar o último CSV incompleto.
7. **Filtros:** a suavização analógica é só gráfica. Modos digitais filtrados não exportam necessariamente todos os flancos, e pulsos breves podem não surgir no gráfico em tempo real. Usar modo integral quando a integridade de cada flanco importa.
8. **Web local e segurança:** HTTP sem TLS; endpoints de configuração sem autenticação geral. Não expor a porta HTTP directamente à Internet. Criar credenciais fortes; manter `arduino_secrets.h` fora do controlo de versões; as credenciais na EEPROM não estão cifradas contra acesso físico.
9. **Isolamento eléctrico:** nunca aplicar tensão de rede a D2/D3, A0–A5 ou GND. Os módulos de entrada isolados devem ser adequados à tensão e à categoria de instalação; usar protecções, invólucro e montagem segura. O cartão SD requer adaptação de níveis eléctricos adequada.
10. **Compatibilidade:** firmware direccionado ao Arduino UNO R4 WiFi. Não é uma compilação para outras placas. O código requer testes de compilação e ensaios físicos com a versão exacta do núcleo Arduino utilizado.

Melhorias para outra versão: interface gráfica mais rápida e moderna, zoom histórico, navegação mais ergonómica, downloads optimizados, eventuais periféricos RTC, expansão do hardware e maior observabilidade de perdas.
