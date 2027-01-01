# Especificação Técnica — Event Package Manager, Formato `.Hypr` v1 e Repositório Oficial

**Projeto:** HydrogenOS / ZeroKernel (Update `0.1.0`)  
**Organização:** Eternal Foundation  
**Repositório oficial:** `https://github.com/EternalFoundation/HydrogenOS-Progams-Repository` (mantém a grafia exata `Progams`, sem o segundo `r`).  
**Bootloader preservado:** `HyprSystem_Boot 1.0` (`src/hyprsystem_boot.s` intacto, SHA-256 verificado).

## 1. Arquitetura Geral

O gerenciamento de pacotes é integrado nativamente ao **Event Engine** (`event`), sem criar comando separado `hypr`. O objetivo é manter a arquitetura bare-metal do ZeroKernel (x86_64, Ring 0, sem Linux, sem libc e sem código GPL linkado).

### Comandos oficiais no shell

| Comando | Requer `sudo` | Comportamento na v0.1.0 |
| :--- | :---: | :--- |
| `sudo event update` | Sim | Tenta sincronizar o repositório oficial; sem pilha TCP/IP+TLS 1.3 pronta, preserva o catálogo local anterior e informa honestamente a falha de rede. |
| `sudo event upgrade` | Sim | Compara versões via semver entre pacotes instalados e catálogo local; pula pacotes já atualizados. |
| `sudo event install '<programa>'` | Sim | Executa o pipeline de verificação (catálogo, arquitetura `x86_64`, dependências, payload, SHA-256, status de assinatura e registro no VFS). |
| `sudo event delete '<programa>'` | Sim | Verifica dependências reversas e remove apenas os arquivos pertencentes ao pacote em `/apps`, preservando `/home` e arquivos do sistema. |
| `sudo event search '<termo>'` | Sim | Pesquisa offline no catálogo local exibindo versão instalada vs. disponível. |
| `event help` | Não | Exibe a ajuda completa dos comandos `event`. |
| `event run '<programa>'` | Não | Mantido compatível com os programas embutidos no Event Engine. |

## 2. Formato Binário `.Hypr` v1

Container binário versionado em little-endian com cabeçalho fixo de **68 bytes** (`hypr_header_t` em `src/hypr.h`):

| Offset | Tamanho | Campo | Descrição |
| :---: | :---: | :--- | :--- |
| `0` | 4 | `magic` | `"HYPR"` (`0x52505948`) |
| `4` | 2 | `format_version` | `1` |
| `6` | 2 | `arch` | `1` = `x86_64` |
| `8` | 4 | `flags` | Reservado (`0`) |
| `12` | 4 | `manifest_off` | Offset do `manifest.json` |
| `16` | 4 | `manifest_len` | Tamanho do `manifest.json` |
| `20` | 4 | `payload_off` | Offset do payload |
| `24` | 4 | `payload_len` | Tamanho do payload |
| `28` | 32 | `payload_sha256` | Hash SHA-256 real do payload (FIPS 180-4) |
| `60` | 4 | `sig_len` | Tamanho da assinatura (`0` se não assinado) |
| `64` | 4 | `reserved` | Reservado (`0`) |

Na validação (`hypr_validate_buffer`), o kernel verifica tamanho mínimo, magic, versão, arquitetura, limites de buffer (prevenção de overflow), nomes seguros contra path traversal (`hypr_is_safe_name`) e integridade real por **SHA-256**.

## 3. Rede no VirtualBox: Intel `E1000` vs. Wi-Fi

O VirtualBox **não emula um rádio PCI 802.11 (Wi-Fi)** diretamente para o guest: quando o host usa Wi-Fi, o hipervisor faz NAT/Bridge e expõe ao sistema operacional convidado uma placa Ethernet virtual **Intel PRO/1000 MT (`0x8086:0x100E`)**.

Na v0.1.0 foi implementado o driver base MMIO em `src/network/e1000.c` (habilita Bus Master e Memory Space no PCI, valida BAR0 abaixo de 1 GiB, lê o endereço MAC de `RAL0`/`RAH0`, ativa `SLU` e inicializa 8 descritores RX/TX).

## 4. Segurança e Assinaturas

- **SHA-256 real:** implementado em `src/crypto/sha256.c` (zero dependências externas) e testado contra vetores FIPS 180-4.
- **Assinatura digital (Ed25519):** interface preparada em `src/crypto/signature.c`, retornando explicitamente `SIG_UNPROVISIONED` até que a chave pública oficial da Eternal Foundation seja gerada e fixada no kernel.

## 5. Como Empacotar Novos Programas

```bash
python3 tools/hypr_pack.py repo_release/HydrogenOS-Progams-Repository
```

O script gera cada arquivo `.Hypr` v1, seu `manifest.json` e o `repository.json` na raiz com hashes SHA-256 reais (do payload e do pacote completo).

## 6. Matriz Honesta de Status (Update `0.1.0`)

| Recurso | Status |
| :--- | :--- |
| Bootloader `HyprSystem_Boot 1.0` intacto | Preservado (SHA-256 inalterado) |
| Driver PCI/MMIO Intel `E1000` (`0x8086:0x100E`) | Implementado e compilado |
| SHA-256 freestanding (FIPS 180-4) | Implementado, compilado e testado |
| Formato binário `.Hypr` v1 + `tools/hypr_pack.py` | Implementado, compilado e testado |
| Event Package Manager (`update`/`upgrade`/`install`/`delete`/`search`/`help`) | Implementado e compilado |
| Proteção contra path traversal e dependências reversas | Implementado, compilado e testado |
| Repositório pronto para push (`HydrogenOS-Progams-Repository`) | Gerado com hashes SHA-256 reais |
| Pilha TCP/IP + DNS + HTTPS/TLS 1.3 para download remoto | Pendente (próxima etapa) |
| Verificação criptográfica Ed25519 com chave oficial | Pendente (aguarda chave pública) |
| Filesystem persistente em disco IDE/AHCI (atualmente VFS em RAM) | Pendente |
| Loader ELF externo e isolamento em Ring 3 | Pendente |
