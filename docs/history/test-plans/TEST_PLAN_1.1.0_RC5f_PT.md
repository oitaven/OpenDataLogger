# Teste rápido da RC5f — UNO R4 WiFi

1. Guardar a RC5e e exportar CSV ou sessão Safari que seja importante. Fazer **Verify** na Arduino IDE, confirmar Flash/RAM e depois Upload, sem exigir corte de alimentação.
2. Abrir **Serial Monitor 115200 baud** e verificar arranque. O SD pode ou não ser detetado após Upload (limitação conhecida). Se estiver a gravar, antes de alterar os canais, selecionar **Sessões → Parar gravação**.
3. Com D2 e D3 ativos e sem gravação, consultar `/api/diagnostics`. Aplicar **duas ou três ligações momentâneas de D2 a GND** e depois de D3 a GND, uma entrada de cada vez (apenas baixa tensão). Consultar novamente `/api/diagnostics`: `edgesSerial` deve aumentar; cada contacto completo pode registar pelo menos uma subida e uma descida, sujeito a bouncing.
4. Na interface «Canais», com gravação parada, **desativar A3** ou ativá-lo de novo. Voltar à «Monitorização» e repetir os contactos digitais. `edgesSerial` deve **continuar a aumentar** e os impulsos anteriores não devem desaparecer em janelas de 30 s/2 min.
5. Iniciar gravação SD e tentar alterar A2/A3: **a interface deve recusar a alteração** e pedir para parar a gravação; a API deve devolver HTTP 409, sem modificar o ficheiro atual.
6. Parar gravação; alterar A3, iniciar nova gravação e comparar cabeçalhos CSV antigo/novo. Devem ser segmentos separados e manter os metadados corretos.

Terminal (não colar linhas de comentário no zsh):

```bash
curl -s http://192.168.1.121/api/diagnostics
curl -s http://192.168.1.121/api/sd/status
```

**Aceitação:** o contador `edgesSerial` cresce com impulsos antes e depois da alteração de A3; `queueDrops=0`; nenhuma alteração de canais ocorre durante gravação SD; o histórico digital não é apagado por mudança apenas analógica.

**Importante:** se os flancos não aparecerem, enviar as duas respostas de diagnóstico sem voltar a modificar os canais. Não testar com 230 V nem ligar saídas ativas diretamente às entradas.
