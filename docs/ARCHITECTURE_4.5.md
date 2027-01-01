# Arquitetura — HydrogenOS 4.5

## Diagrama em Camadas

1. **Camada 0 — Bootloader (`HyprSystem_Boot` / GRUB 2)**
   - Alvo primário: **UEFI x86_64** (`grubx64.efi`).
   - Compatibilidade secundária: avaliação de fallback **Legacy BIOS (i386-pc)** para hardware antigo/VMs em modo CSM.
   - Responsável por carregar `vmlinuz-7.3.11-hydrogenos-4.5` e `initramfs-hydrogenos-4.5.img` com tema visual HydrogenOS.

2. **Camada 1 — Kernel (`ZeroKernel 0.1` / Linux `7.3.11`)**
   - Gerenciamento de memória, escalonamento, interrupções, segurança, namespaces e stack de rede nativos do Linux.
   - Drivers prioritários: x86_64 (Intel e AMD), **AMDGPU**, Intel Graphics (`i915` e `xe`), NVMe/AHCI/USB, áudio (ALSA/HDA/SOF), Ethernet/Wi-Fi, HID/evdev, ACPI e gerenciamento de energia.

3. **Camada 2 — Serviços Fundamentais & Componentes Próprios**
   - Serviços Linux padrão (gerenciador de dispositivos `udev`, áudio `PipeWire`, rede `NetworkManager`, barramento `D-Bus`).
   - `packages/event_pm/`: gerenciamento de pacotes `.Hypr`, validação SHA-256 e assinatura digital migrados do 0.4.0.

4. **Camada 3 — `HyprXGraphics`**
   - **Não** reimplementa drivers de GPU nem rasterizador de software completo.
   - Atua como camada fina de integração sobre **DRM/KMS**, **libdrm**, **GBM**, **Mesa (EGL / OpenGL / Vulkan)** e **Wayland**.
   - Detecta conectores, CRTCs, planos e drivers ativos (`amdgpu`, `i915`, `xe`, `virtio_gpu`, `simpledrm`).

5. **Camada 4 — `HydrogenShell` (100% Novo)**
   - Arquitetura modular orientada a compositor/shell **Wayland** moderno.
   - Componentes: `Topbar`, `Dock`, `AppMenu/Launcher`, `NotificationCenter`, `QuickSettings`, `ThemeManager`, motor de animações (curvas cúbicas e mola amortecida) e gerenciador multi-janelas responsivo (referência Full HD `1920×1080` com escala adaptativa HiDPI).

6. **Camada 5 — Aplicativos**
   - **HyWeb**: Chromium real via **CEF**, com V8, HTML/CSS/JS modernos, abas, histórico, downloads e TLS/HTTPS via certificados do sistema.
   - **Kolfin**: workspace criativo/documentos e produtividade (interface reformulada).
   - **Explorer**: gerenciador de arquivos moderno integrado ao VFS Linux/GIO/POSIX.
   - **Settings**: central de configurações (tela, resolução/escala, tema, áudio, rede, dispositivos, energia e sobre o sistema).
