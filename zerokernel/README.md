# ZeroKernel 0.1 (Linux `7.3.11` modificado)

**Licença:** `GPL-2.0-only`  
**Base upstream:** Linux Kernel **`7.3.11`** estável (lançado em `2026-12-23`, EOL previsto `Oct 2028`, origem `https://www.kernel.org/`).

## Estado Atual
- Este diretório contém apenas o **fragmento de configuração** (`linux-7.3.11-hydrogenos.config`) e o **patch de identificação** (`patches/0001-hydrogenos-branding.patch`).
- A árvore completa do Linux `7.3.11` **não** está empacotada nem foi compilada aqui.
- Os hashes de contexto do patch (`000000000000..111111111111`) são placeholders ilustrativos até que a árvore oficial seja clonada no ambiente de build.

## Dependências de Firmware em Hardware Real
Para que **AMDGPU**, **Intel Graphics (`i915`/`xe`)** e placas **Wi-Fi** (`iwlwifi`, `ath11k`, `rtw89`) funcionem plenamente fora de VMs, a imagem final precisará incluir o pacote upstream **`linux-firmware`** (com seus respectivos avisos em `WHENCE`).

## Passos futuros (somente quando autorizado a compilar)
1. Baixar `linux-7.3.11.tar.xz` e verificar assinatura GPG em `https://www.kernel.org/`.
2. Aplicar os patches de `zerokernel/patches/`.
3. Mesclar `defconfig` com `linux-7.3.11-hydrogenos.config` via `scripts/kconfig/merge_config.sh`.
4. Compilar `bzImage` e módulos (`modules_install`) em máquina de build com toolchain x86_64.
