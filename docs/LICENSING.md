# Política de Licenciamento — HydrogenOS 4.5

Com a transição para o modelo **Open Source** no HydrogenOS 4.5, o sistema passa a combinar código autoral da Eternal Foundation com projetos consolidados de código aberto.

## Separação de Fronteiras de Licença

### 1. Kernel (`zerokernel/` — `GPL-2.0-only`)
O **ZeroKernel 0.1** deriva do **Linux 7.3.11**. Todos os patches aplicados diretamente sobre a árvore do kernel (`zerokernel/patches/`) são licenciados sob `GPL-2.0-only`, em conformidade com o Linux Kernel. O código userspace comunica-se com o kernel exclusivamente via syscalls e ABIs padrão (`DRM`, `evdev`, `sysfs`, `/proc`).

### 2. Bootloader (`boot/grub/` — `GPL-3.0-or-later`)
O **HyprSystem_Boot** desta geração é baseado no **GNU GRUB 2**. Configurações (`grub.cfg`), módulos modificados e temas distribuídos com o bootloader respeitam a `GPL-3.0-or-later`.

### 3. Navegador (`hyweb/` — `BSD-3-Clause` + `MIT`)
O motor de renderização real do **HyWeb** utiliza **Chromium** via **CEF (Chromium Embedded Framework)** (`BSD-3-Clause`). O shell de janela e a camada de integração visual do HyWeb permanecem sob `MIT` com preservação integral dos avisos `BSD-3-Clause` do CEF/Chromium.

### 4. Userspace Próprio (`hydrogenshell/`, `hyprxgraphics/`, `apps/`, `packages/event_pm/` — `MIT`)
Os componentes originais escritos pela Eternal Foundation para a interface, integração gráfica de alto nível, gerenciador de pacotes `.Hypr` e aplicativos próprios são licenciados sob `MIT`.

## Regras para Contribuidores
- Mantenha cabeçalhos `SPDX-License-Identifier` em novos arquivos.
- Nunca misture trechos `GPL-3.0` dentro de patches do kernel `GPL-2.0-only`.
- Não versione blobs proprietários ou árvores upstream inteiras neste repositório; use patches e manifestos reproduzíveis.
