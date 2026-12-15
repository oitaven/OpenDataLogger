# OpenDataLogger 1.1.0 RC5a — Flash / página gzip

**Candidato experimental — 27/11/2026. Não compilado/ensaiado fisicamente na UNO R4 WiFi.**

## Motivo

A compilação da RC5 no IDE do utilizador falhou ao ligar por `FLASH overflowed by 3772 bytes`. A página Web, incorporada em `WebPage.ino`, ocupava aproximadamente 125 kB de texto bruto, competindo com firmware e biblioteca WiFi/SD na Flash de 256 KiB do UNO R4.

## Alterações

- HTML/CSS/JavaScript completo movido sem perdas para **`WebPage.html`** (texto-fonte editável).
- A ferramenta **`tools/build_webpage.py`** gera `WebPageCompressed.h` com `gzip` determinístico, 9; a redução é aproximadamente 85 KiB de dados Flash antes de overhead e otimização do linker.
- `WebPage.ino` inclui apenas `WebPageCompressed.h`, evitando a incorporação de duas cópias da página no firmware.
- O servidor apresenta agora `Content-Encoding: gzip` e `Content-Length` preciso quando serve a página principal. O navegador (Safari, Chrome, iOS) faz a descompressão; o Arduino envia bytes sem descomprimir.
- Tratamento de escritas TCP parciais em blocos de 256 bytes para a página, com serviço de aquisição/SD entre blocos.
- Mantidos **inalterados** o firmware GPT/ADC/D2/D3, buffer de eventos, endpoints API, gravação e inicialização microSD e download CSV; diagnóstico HTTP da RC5 preservado.

## Verificações efetuadas

- Descompressão do ficheiro gerado igual aos bytes do `WebPage.html`.
- Extração/validação da sintaxe JavaScript com `node --check`.
- Regressão dos testes da RC5 (digitais e streaming SD simulado).
- Teste de integridade do pacote.

## Limitações

- **Não substitui o Verify do Arduino IDE**: a utilização final de Flash depende do núcleo e do linker reais. A poupança calculada diz respeito aos dados da página incorporada, não a uma medição `.elf` da placa.
- Não corrige por si só as pausas HTTP de ~12 s nem o SD que pode exigir desligar a alimentação após Upload. Instrumentação RC5 deve ser usada antes de modificar `flush()`/`stop()`.
- O HTML está no ficheiro `.html` em vez de um separador `.ino`; sempre que a página for editada, executar `python3 tools/build_webpage.py` e voltar a fazer Upload.
- Para clientes HTTP muito antigos que não aceitem gzip não há uma versão plaintext simultânea, a fim de poupar Flash. Browsers atuais suportam gzip.

## Segurança

Nunca incluir `arduino_secrets.h` no GitHub. Testar apenas em rede local. Guardar os CSV antes de atualizações e não usar operações de apagamento em dados importantes.
