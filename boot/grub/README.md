# HyprSystem_Boot (GRUB 2)

**Licença:** `GPL-3.0-or-later`  
**Base upstream:** GNU GRUB 2 (`https://www.gnu.org/software/grub/`).

## Estratégia UEFI e Legacy BIOS
- **Primário (UEFI x86_64):** `grub-mkimage` / `grub-install --target=x86_64-efi` gerando `grubx64.efi` (compatível com sistemas modernos e VMs OVMF).
- **Fallback (Legacy BIOS / CSM):** avaliação de instalação adicional `--target=i386-pc` em MBR híbrido caso seja necessário suporte a máquinas antigas sem UEFI.

## Estado Atual
Apenas arquivos de configuração (`grub.cfg`) e tema visual (`theme/hydrogenos/theme.txt`) foram criados. Nenhum binário EFI ou MBR foi gerado.
