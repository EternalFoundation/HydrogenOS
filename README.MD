# HydrogenOS 4.5 — Reconstrução da Nova Geração

**Mantenedor:** Eternal Foundation  
**Modelo:** Open Source (licenças separadas por camada — veja a seção [Licenças](#licenças) e a pasta `LICENSES/`)  
**Status atual:** Base arquitetural, código-fonte inicial, configurações e pipeline de CI/CD prontos para **GitHub Actions**.

---

## Situação Atual do Projeto (Honesta e Transparente)

| Camada / Componente | Estado Atual | Observações |
| :--- | :--- | :--- |
| **Pipeline GitHub Actions (`.github/workflows/build-iso.yml`)** | **Pronto** | Validação YAML/Bash feita; dispara em `main`/`master` ou manualmente e gera `HydrogenOS-4.5-x86_64.iso` + `.sha256`. |
| **Script de Build (`scripts/build_hydrogenos_4_5.sh`)** | **Pronto (ISO mínima)** | Baixa Linux `7.3.11`, compila `ZeroKernel 0.1` sem símbolos de debug (`CONFIG_DEBUG_INFO_NONE=y`), compila esqueletos de `hyprxgraphics`/`hydrogenshell` e empacota com GRUB 2. |
| **ZeroKernel 0.1 (`zerokernel/` — Linux `7.3.11`)** | **Configuração + Patch** | Fragmento `.config` para `x86_64` (`AMDGPU`, Intel `i915`/`xe`, NVMe, USB, áudio, Wi-Fi, ACPI). Árvore upstream é baixada no build. |
| **HyprSystem_Boot (`boot/grub/` — GRUB 2)** | **Configuração + Tema** | `grub.cfg` (UEFI primário + modo seguro/`simpledrm` + recuperação) e tema visual escuro. |
| **HyprXGraphics (`hyprxgraphics/`)** | **Código inicial (C)** | Probe real via `libdrm`/DRM-KMS para `amdgpu`, `i915`/`xe`, `virtio_gpu` e `simpledrm`. Falta integrar compositor EGL/GBM/Vulkan completo. |
| **HydrogenShell 4.5 (`hydrogenshell/`)** | **Arquitetura inicial (C++20)** | Design tokens (`ObsidianDark`/`QuartzLight`), curvas de animação e cálculo de layout Full HD (`1920×1080`). Ainda **não** é um compositor Wayland funcional com janelas reais. |
| **HyWeb 4.5 (`hyweb/`)** | **Harness C++** | Interfaces definidas para **Chromium real via CEF**. Binários/headers do CEF ainda não estão integrados no build automático. |
| **Apps (`Kolfin`, `Explorer`, `Settings`)** | **Especificação** | Documentados em `apps/`; GUIs reais serão desenvolvidas sobre o compositor Wayland do `HydrogenShell`. |
| **Event PM / `.Hypr` (`packages/event_pm/`)** | **Migrado do 0.4.0** | 14 arquivos reutilizáveis (`sha256`, `signature`, `hypr`, `package_manager`, `repository`, ferramentas e testes). |
| **Rootfs gráfico & `linux-firmware`** | **Pendente** | Próximo marco para transformar a ISO mínima de boot em sistema desktop completo (Wayland, Mesa, PipeWire, NetworkManager, firmware AMDGPU/Intel/Wi-Fi). |

---

## Arquitetura em Camadas

```text
Aplicativos (HyWeb, Kolfin, Explorer, Settings, Event PM)
        ↓
HydrogenShell 4.5 (compositor/shell Wayland 100% novo — MIT)
        ↓
HyprXGraphics (integração DRM/KMS, Mesa, EGL/GBM, OpenGL, Vulkan, Wayland — MIT)
        ↓
Componentes próprios HydrogenOS (Event PM / .Hypr — MIT)
        ↓
Drivers & serviços fundamentais (udev, PipeWire, NetworkManager, D-Bus, linux-firmware)
        ↓
ZeroKernel 0.1 (Linux 7.3.11 estável modificado — GPL-2.0-only)
        ↓
HyprSystem_Boot (GRUB 2 personalizado UEFI + avaliação BIOS — GPL-3.0-or-later)
```

---

## Como Compilar a ISO pelo GitHub Actions

1. Crie um repositório no GitHub (**público** recomendado: runner `ubuntu-24.04` com 4 vCPUs, 16 GB RAM e mais espaço livre).
2. Extraia o conteúdo deste `.zip` diretamente na **raiz do repositório** e faça push para `main` ou `master`.
3. Acesse **Actions → Build HydrogenOS 4.5 ISO** (executa no push ou manualmente em **Run workflow**).
4. Ao finalizar, baixe o artefato **`HydrogenOS-4.5-x86_64-iso`** (contém `HydrogenOS-4.5-x86_64.iso` e o arquivo `.sha256`).

### Otimizações de espaço já incluídas
- `CONFIG_DEBUG_INFO_NONE=y` e `CONFIG_DEBUG_INFO_BTF` desativado em `zerokernel/linux-7.3.11-hydrogenos.config`.
- `INSTALL_MOD_STRIP=1` nos módulos do kernel e remoção do `linux-7.3.11.tar.xz` após extração.
- Limpeza automática de SDKs pré-instalados não usados no runner caso o disco livre seja `< 35 GB`.

---

## Licenças

O HydrogenOS 4.5 **respeita rigorosamente as licenças de cada componente upstream**, mantendo fronteiras claras entre código `GPL-2.0-only`, `GPL-3.0-or-later`, `BSD-3-Clause` e `MIT`.

| Componente / Diretório | Projeto Base | Licença SPDX | Arquivo de Referência |
| :--- | :--- | :--- | :--- |
| **`zerokernel/`** (patches e config do kernel) | **Linux Kernel `7.3.11`** | **`GPL-2.0-only`** | `zerokernel/LICENSE` · `LICENSES/GPL-2.0-only.txt` |
| **`boot/grub/`** (`grub.cfg`, tema, modificações) | **GNU GRUB 2** | **`GPL-3.0-or-later`** | `boot/grub/LICENSE` · `LICENSES/GPL-3.0-or-later.txt` |
| **`hyweb/`** (motor de navegação) | **Chromium / CEF** | **`BSD-3-Clause`** (motor) / `MIT` (shell HyWeb) | `hyweb/LICENSE` · `LICENSES/BSD-3-Clause.txt` |
| **`hydrogenshell/`, `hyprxgraphics/`, `apps/`, `packages/event_pm/`, `scripts/`** | **HydrogenOS 4.5 (autoral)** | **`MIT`** | `LICENSE` · `LICENSES/MIT.txt` |

### Obrigação GPL do Kernel Linux (`GPL-2.0-only`)
O **ZeroKernel 0.1** deriva do **Linux Kernel `7.3.11`**, licenciado sob **`GPL-2.0-only`**. Conforme a licença do Linux:
- Todos os patches diretos sobre a árvore do kernel (`zerokernel/patches/`) são licenciados exclusivamente sob **`GPL-2.0-only`** (nunca sob `GPL-3.0` nem sob licença proprietária).
- Ao distribuir binários/ISOs compiladas do HydrogenOS 4.5, deve-se disponibilizar o código-fonte completo correspondente do kernel (incluindo patches aplicados e o `.config` final usado no build).
- Os componentes userspace próprios do HydrogenOS comunicam-se com o kernel apenas pelas interfaces/ABIs públicas padrão (`syscalls`, `DRM`, `evdev`, `sysfs`, `/proc`), mantendo-se independentes sob **`MIT`**.

Consulte também `THIRD_PARTY_NOTICES.md` e `docs/LICENSING.md` para detalhes completos de conformidade.
