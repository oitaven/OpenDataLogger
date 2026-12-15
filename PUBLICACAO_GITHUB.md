# Publicação do OpenDataLogger 1.2.0 no GitHub

O repositório público já existe: <https://github.com/oitaven/OpenDataLogger>.

## Procedimento de publicação da versão 1.2.0

1. Descomprimir `OpenDataLogger_1.2.0_FINAL.zip` e entrar na pasta `OpenDataLogger`.
2. Confirmar que **não existe** `arduino_secrets.h`, nem ficheiros com passwords reais; conservar apenas `arduino_secrets.h.example`.
3. No clone Git local do repositório, copiar o conteúdo actualizado da pasta para o repositório, preservando a pasta `.git/`.
4. Executar `git status`, rever alterações, `git add -A`, `git commit -m "Release OpenDataLogger 1.2.0"` e `git push origin main`.
5. Aguardar o workflow GitHub Actions (compilação UNO R4 WiFi / Renesas).
6. Se a compilação tiver êxito, criar a etiqueta `v1.2.0` e publicar a Release no GitHub.

A identificação do sketch é `1.2.0`. A última alteração face à rc3 é de interface Web (aviso com botão de fecho e fecho automático após 10 s); GPT, interrupções, SD, NTP, Wi-Fi e buffers são idênticos à candidata RC3 testada em hardware.

Nunca publicar `arduino_secrets.h`. A ligação Web usa HTTP, recomendado apenas para LAN de confiança.
