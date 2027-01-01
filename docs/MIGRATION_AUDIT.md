# Auditoria de Migração — HydrogenOS 0.4.0 → 4.5

Classificação integral dos arquivos e subsistemas existentes em `hydrogen_os/` (geração bare-metal 0.4.0) nas 4 categorias obrigatórias.

## 1. Reutilizáveis tecnicamente (migrados com ajustes mínimos)

| Arquivo / Módulo (0.4.0) | Destino no 4.5 | Motivo |
| :--- | :--- | :--- |
| `src/crypto/sha256.{c,h}` | `packages/event_pm/src/` | Algoritmo SHA-256 puro em C, independente de hardware bare-metal. |
| `src/crypto/signature.{c,h}` | `packages/event_pm/src/` | Lógica de verificação de integridade/assinatura de pacotes `.Hypr`. |
| `src/hypr.{c,h}`, `tools/hypr_pack.py` | `packages/event_pm/` | Especificação e empacotamento `.Hypr` aproveitáveis em userspace Linux. |
| `src/package_manager.{c,h}`, `src/repository.{c,h}`, `src/repo_builtin_pkgs.h` | `packages/event_pm/` | Regras de instalação/consulta de repositório (`HydrogenOS-Progams-Repository`). |
| `tests/test_sha256_hypr.c` | `packages/event_pm/tests/` | Base de testes unitários de SHA-256 e formato `.Hypr`. |
| `docs/EVENT_PM_HYPR_SPEC.md` | `docs/` (referência) | Especificação do formato de pacotes Event PM / `.Hypr`. |

## 2. Precisam de modificação (adaptação estrutural para Linux/Wayland)

| Arquivo / Módulo (0.4.0) | Destino no 4.5 | Modificação necessária |
| :--- | :--- | :--- |
| `src/hyprx/{hyprx_backend,hyprx_cmd,hyprx_types}.*` | `hyprxgraphics/` | Reorientado para consumir **DRM/KMS**, **Mesa/EGL/GBM/Vulkan** e **Wayland** em vez de framebuffer linear direto. |
| `src/hyweb/hyweb_types.h` | `hyweb/include/` | Apenas tipos de alto nível (abas, histórico, downloads) adaptados para o wrapper **CEF/Chromium**. |
| `docs/GUIA_DESENVOLVIMENTO_APPS_HYDROGENOS.md` | `docs/` | Atualizar SDK para C/C++ userspace POSIX + Wayland + Event PM. |
| `README.md` | `README.md` | Reescrito para arquitetura Open Source 4.5 (Linux/GRUB/CEF). |
| `src/graphics/logo_data.h` | `boot/grub/theme/` / assets | Converter paleta/logo para PNG/assets de alta resolução no GRUB e no shell. |

## 3. Completamente substituídos

| Arquivo / Módulo (0.4.0) | Substituto no 4.5 | Motivo |
| :--- | :--- | :--- |
| `src/shell/{shell.c,shell.h,shell_cpp.cpp,hs_layout.hpp,hs_theme.hpp}` | `hydrogenshell/` | Nova geração exige interface e compositor **100% novos** (abandono total do layout antigo). |
| `src/apps/hyweb.*`, `src/hyweb/hyweb_v2.*` | `hyweb/` (Chromium / CEF) | Substituição do parser simplificado por navegador moderno real com V8, CSS3, TLS/HTTPS e abas. |
| `src/hyprsystem_boot.s`, `src/iso_boot.s`, `src/loader/*` | `boot/grub/` (GRUB 2) | Substituídos pelo **GRUB 2** com suporte UEFI primário e avaliação de fallback BIOS. |
| `src/kernel.c`, `src/kernel_v4.c`, `src/boot.s`, `src/zk04_entry.s` | `zerokernel/` (Linux `7.3.11`) | Substituídos pelo **ZeroKernel 0.1** baseado em Linux `7.3.11` estável. |
| `src/graphics/{fb.*,font8x8.h}` | DRM/KMS + Mesa + FreeType/Pango | Renderização acelerada por GPU e fontes vetoriais substituem framebuffer 8×8. |
| `src/input/mouse.*` | `libinput` / `evdev` | Pilha padrão Linux para mouse, touchpad, teclado e gestos. |
| `src/network/{e1000,net}.*` | Stack TCP/IP do Linux + `NetworkManager` | Substituído pelos drivers nativos de Ethernet e Wi-Fi do Linux. |

## 4. Abandonados (obsoletos na arquitetura baseada em Linux)

| Arquivo / Módulo (0.4.0) | Motivo do abandono |
| :--- | :--- |
| `src/arch/x86_64/{cpuid,gdt,idt,paging}.*` | Gerenciados nativamente pelo kernel Linux `7.3.11`. |
| `src/mm/{pmm,kheap}.*`, `src/mm.{c,h}` | Substituídos pelo alocador físico/virtual (`buddy`, `slub`, `vmalloc`) do Linux. |
| `src/core/event_queue.*`, `src/events.{c,h}`, `src/isr.s` | Substituídos por IRQs do Linux, `evdev` e event loops Wayland/epoll. |
| `src/drivers/{device,pci}.*`, `src/drivers.{c,h}`, `src/vbox.{c,h}`, `src/io.h` | Substituídos pelos subsistemas PCI/USB/ACPI/DRM/VirtIO do Linux. |
| `src/vfs.{c,h}` | Substituído pelo VFS nativo do Linux (ext4, btrfs, vfat, tmpfs). |
| `src/string.{c,h}`, `src/types.h` | Substituídos por `glibc`/`musl` e cabeçalhos padrão `<stdint.h>`/`<string.h>`. |
| `linker.ld`, `linker_v4.ld`, `make_iso.py`, `tools/pack_zk04.py`, `Makefile` (0.4.0) | Ferramentas específicas do binário `ZERO04.BIN` e bootloader próprio bare-metal. |
