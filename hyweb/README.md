# HyWeb 4.5 (Chromium Real via CEF)

**Licença:** Shell de integração HyWeb em `MIT`; motor **Chromium / CEF** em `BSD-3-Clause`.  
**Substitui completamente:** `src/apps/hyweb.*` e `src/hyweb/hyweb_v2.*` da geração 0.4.0.

## Por que CEF em vez de fork direto do Chromium?
- **Manutenibilidade:** o CEF fornece ABI C/C++ estável e releases alinhados às atualizações de segurança do Chromium.
- **Recursos reais:** HTML5, CSS3, JavaScript (V8), WebGL/aceleração via GPU (quando suportada), TLS/HTTPS via certificados do sistema, abas, histórico e downloads.
- **Integração:** janela nativa no **HydrogenShell** com tokens visuais próprios do HyWeb (barra de abas, omnibox, downloads).

## Estado Atual
- Este diretório contém a **arquitetura de integração e interfaces C++** (`hyweb_browser.hpp` e `hyweb_cef_main.cpp`).
- Os binários/fontes do **Chromium/CEF** não estão incluídos nem foram compilados neste ambiente.
