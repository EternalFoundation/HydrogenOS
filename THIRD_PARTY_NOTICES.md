# Third-Party Notices — HydrogenOS 4.5

Este arquivo documenta os projetos de terceiros cuja integração é prevista na construção do **HydrogenOS 4.5**. Nenhum código-fonte completo desses projetos está embutido neste pacote.

| Componente | Projeto Upstream | Versão Alvo | Licença | Origem |
| :--- | :--- | :--- | :--- | :--- |
| ZeroKernel 0.1 | Linux Kernel | `7.3.11` (stable, lanç. `2026-12-23`, EOL previsto `Oct 2028`) | `GPL-2.0-only` | `https://www.kernel.org/` |
| HyprSystem_Boot | GNU GRUB 2 | `2.x` (UEFI x86_64 + BIOS fallback) | `GPL-3.0-or-later` | `https://www.gnu.org/software/grub/` |
| HyWeb Engine | Chromium / CEF | Branch estável compatível com Linux x86_64 | `BSD-3-Clause` | `https://bitbucket.org/chromiumembedded/cef` |
| Pilha Gráfica | Mesa 3D / libdrm / Wayland | Estável da distribuição/build | `MIT` / `BSD` / `Expat` | `https://www.mesa3d.org/` / `https://wayland.freedesktop.org/` |
| Firmware | `linux-firmware` | Atualizado para AMDGPU/Intel/Wi-Fi | Licenças redistribuíveis de fabricantes (ver arquivo `WHENCE` upstream) | `https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git` |

## Obrigações na distribuição de binários/ISOs

1. **ZeroKernel (`GPL-2.0-only`)**: Qualquer distribuição de imagem compilada deve disponibilizar o código-fonte completo correspondente do kernel, incluindo os patches em `zerokernel/patches/` e o `.config` efetivamente usado.
2. **HyprSystem_Boot (`GPL-3.0-or-later`)**: Quaisquer modificações no GRUB 2 e scripts de instalação devem acompanhar o código-fonte correspondente e aviso de licença GPL-3.0.
3. **Chromium / CEF (`BSD-3-Clause`)**: Preservar avisos de copyright e condições de redistribuição; codecs proprietários (se habilitados) possuem requisitos próprios de licenciamento.
4. **`linux-firmware`**: Preservar avisos e licenças individuais descritos no arquivo `WHENCE` do pacote upstream.
