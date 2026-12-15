# OpenDataLogger 1.2.0 — Notas de publicação

**15 de Dezembro de 2026 · primeira versão 1.2.0 estável do código público**

Versão de consolidação do OpenDataLogger para Arduino UNO R4 WiFi, derivada da `1.2.0-rc3` validada na placa.

## Principais funcionalidades

- Aquisição A0–A5 por GPT e entradas D2/D3 por interrupções.
- Três modos digitais: registo integral dos flancos, estado estável com inversão/anti-ressalto e detecção de presença de impulsos periódicos.
- Filtros de suavização analógica **apenas para visualização**, sem modificar valores medidos nos CSV.
- Gravação de sessões no microSD, consulta e exportação, interface Web e histórico.
- FIFO de 128 posições, NTP por UDP e diagnóstico de perdas.

## Ajustes finais da interface

- Alterações de canais não podem ser aplicadas durante uma gravação microSD em curso.
- Ao tentar fazê-lo, surge aviso com **X** e fecho automático após **10 segundos**.
- Um indicador discreto continua a avisar de **alterações por aplicar**; o utilizador pode navegar para Sessões e parar a gravação, regressando depois a Canais.
- Nenhuma alteração à aquisição ou ao protocolo SD/Wi-Fi/NTP em relação à rc3.

## Limitações aceites

- Downloads pela WiFiS3 podem ficar aproximadamente nos 6–8 KB/s.
- A interface Web pode ter pausas ocasionais por chamadas HTTP bloqueantes.
- Em modos digitais processados, o CSV não preserva necessariamente cada flanco físico; usar **Registo integral** para essa finalidade.
- Sem certificação metrológica; uso local, sem exposição directa à Internet e sem ligações de rede eléctrica aos pinos.

Consultar `INSTALL_PT.md`, `MODOS_E_FILTROS_PT.md` e `LIMITACOES_PT.md`.

## Segurança eléctrica e créditos

Documentados expressamente os limites 0–5 V nas entradas A0–A5 e D2/D3, a corrente máxima de 8 mA por GPIO de saída e os cuidados de isolamento para circuitos perigosos. Ver `HARDWARE_SAFETY_PT.md`, `HARDWARE_SAFETY_EN.md` e `AUTHORS.md`. Crédito a Ricardo Oitavén (CT1EBQ) e Eyla (ChatGPT, OpenAI).
