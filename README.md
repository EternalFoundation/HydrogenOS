# HydrogenOS

**Organização:** Eternal Foundation  
**Versão do sistema:** `HydrogenOS 0.2.0`  
**Kernel:** `ZeroKernel 0.2.0` (bare-metal `x86_64`, freestanding)  
**Bootloader:** `HyprSystem_Boot 1.0` (El-Torito ISO, sem GRUB)  
**Ambiente alvo:** Oracle VirtualBox  
**Repositório oficial de pacotes:** `https://github.com/EternalFoundation/HydrogenOS-Progams-Repository`

O **HydrogenOS** é um sistema operacional `x86_64` escrito do zero em Assembly, C e C++17 freestanding — sem Linux, sem `libc` e sem código GPL linkado no kernel. Ele combina um kernel próprio (**ZeroKernel**), gerenciador de pacotes binários **`.Hypr` v1**, pilha de rede TCP/IP sobre **Intel PRO/1000 MT Desktop**, navegador leve **HyWeb 0.1** e interface gráfica **HydrogenOS Shell 0.2.0**.
<img width="907" height="646" alt="image" src="https://github.com/user-attachments/assets/f312d017-f4ee-44f0-89ac-3afc3cabc63f" />

---

## Arquitetura do Sistema

```text
+-------------------------------------------------------------------+
|                     HydrogenOS Shell 0.2.0                        |
|   (C++17 freestanding: Theme, UiKit, Window Manager, Dock/Topbar) |
|   Kolfin (Terminal) | File Explorer | Configurações | HyWeb 0.1   |
+-------------------------------------------------------------------+
|   Subsistema Gráfico & Entrada                                    |
|   fb.c (BGA/VBoxVGA 800x600x32, backbuffer) | mouse.c | drivers.c |
+-------------------------------------------------------------------+
|   Serviços do Sistema                                             |
|   vfs.c (RAM) | events.c | package_manager.c | repository.c | hypr|
|   crypto/sha256.c (FIPS 180-4) | crypto/signature.c               |
+-------------------------------------------------------------------+
|   Pilha de Rede                                                   |
|   net.c (Eth II / ARP / IPv4 / UDP / DHCP / DNS / TCP / HTTP 1.1) |
|   e1000.c (Intel 82540EM / 82545EM / 82543GC / 82574L)            |
+-------------------------------------------------------------------+
|   Núcleo (ZeroKernel 0.2.0)                                       |
|   kernel.c | mm.c (PMM + kheap) | vbox.c (CPUID/PCI) | isr.s      |
+-------------------------------------------------------------------+
|   Boot & Handoff                                                  |
|   HyprSystem_Boot 1.0 (El-Torito @ LBA 23) -> boot.s -> kmain()   |
+-------------------------------------------------------------------+
```

### Mapa de Memória (x86_64)

| Região | Endereço / Tamanho | Descrição |
| --- | --- | --- |
| Kernel (`.boot`, `.text`, `.rodata`, `.data`, `.bss`) | `0x00100000` (1 MiB) .. `0x00141000` | Carregado por `HyprSystem_Boot 1.0` (`HYDROGEN.BIN`, limite atual de **448 KiB** em disco) |
| PMM (Physical Memory Manager) | 16 MiB a partir de `__kernel_end` | Alocador de frames de 4 KiB |
| `kheap` (Kernel Heap) | 1 MiB | Heap interno do kernel |
| Backbuffer Gráfico | `0x02000000` (32 MiB) | Buffer de composição `800×600×32bpp` antes da cópia para o LFB |
| Framebuffer Linear (LFB) | `BAR0` da placa PCI gráfica | Mapeado automaticamente via huge-page de 2 MiB se `BAR0 >= 1 GiB` |

---

## Como o Sistema Funciona

### 1. Boot e Handoff
1. O **HyprSystem_Boot 1.0** (gravado em El-Torito no setor `LBA 23`) carrega o binário `HYDROGEN.BIN` (`LBA 24`, até **448 KiB**).
2. `src/boot.s` prepara as tabelas de paginação, entra em modo longo `x86_64` e transfere o controle para `kmain()` com o magic Multiboot2 (`0x36D76289`).
3. O kernel é compilado estaticamente com `-mno-sse -mno-sse2 -mno-mmx -mno-3dnow -mgeneral-regs-only`, garantindo **0 instruções SSE** e **0 instruções x87** no ELF final.

### 2. Inicialização do ZeroKernel 0.2.0
Em `src/kernel.c`, `kmain()` inicializa em sequência:
- **Serial (`COM1 0x3F8`)** e console de fallback **VGA texto**.
- **IDT / PIC / PIT (100 Hz)** para exceções da CPU e interrupções `IRQ0` (timer), `IRQ1` (teclado) e `IRQ12` (mouse).
- **PMM (16 MiB)** e **kheap (1 MiB)**.
- **Detecção VirtualBox (`src/vbox.c`)**: verifica assinatura `VBox` via CPUID (`0x40000000`) e varre o barramento PCI para VMMDev, placa gráfica, rede Intel PRO/1000, IDE, SATA e AC'97.
- **Rede (`src/network/e1000.c` + `net.c`)**: reset de software (`CTRL.RST`), leitura do MAC (com fallback via EEPROM `EERD`), limpeza da tabela multicast (`MTA`), anéis DMA **RX=32 / TX=16 × 2048 B**, configuração `TCTL`/`TIPG`, velocidade/duplex via `STATUS`, contadores RX/TX e responder ARP automático para o gateway NAT (`10.0.2.2`).
- **VFS em RAM (`src/vfs.c`)** e **Event Package Manager (`src/events.c`, `src/package_manager.c`)**.
- **Shell gráfico**: se `fb_init()` detectar os registradores DISPI/BGA (`0x01CE`/`0x01CF`) e o `BAR0` da placa gráfica, o `HydrogenOS Shell 0.2.0` inicia automaticamente; caso contrário, cai no terminal `TTY0` (com comando `gui` disponível).

### 3. ABI C ↔ C++ e Subsistema de Entrada
- **`src/types.h`** define `typedef _Bool bool;` no lado C (**1 byte**), mantendo compatibilidade exata de ABI com o `bool` nativo do C++17 (**1 byte**).
- **Teclado (`src/drivers.c`)**: `IRQ1` verifica o bit 5 (`0x20`) do controlador `8042` antes de ler a porta `0x60` para nunca roubar bytes do mouse. Suporta alternância ao vivo entre **ABNT2 (no dead keys)** (padrão) e **US ANSI**.
- **Mouse PS/2 (`src/input/mouse.c`)**: executa reset `0xFF`, valida ACK `0xFA`, define taxa de 100 Hz, detecta pacotes de **3 bytes** (PS/2 padrão) ou **4 bytes** (IntelliMouse) via `0xF2`, decodifica deltas assinados de 9 bits com clamp em `±64`, protege leitura/escrita com `cli`/`popfq` e drena a fila via `mouse_poll_hw()` para evitar perda de bordas de `IRQ12`.
- **Relógio RTC (`src/drivers.c`)**: suporta fuso horário configurável (`UTC-5`, `UTC-3` padrão de Brasília, `UTC+0`, `UTC+1`, `UTC+9`).

### 4. HydrogenOS Shell 0.2.0 (C++17 Freestanding)
Implementado em `src/shell/shell_cpp.cpp` com `-fno-exceptions -fno-rtti -fno-threadsafe-statics`:
- Componentes modulares: `hydr::Theme`, `hydr::UiKit` e `hydr::Window`.
- Barra superior com relógio ajustado por fuso, título da janela ativa e pills de **layout de teclado**, **VirtualBox** e **rede**.
- Dock inferior flutuante translúcido com o launcher oficial (logo circular do HydrogenOS) e quatro aplicativos integrados:
  - **Kolfin**: terminal gráfico ligado diretamente ao parser de comandos do kernel (`help`, `about`, `vbox`, `net`, `date`, `mem`, `ticks`, `event ...`, `clear`, `exitgui`).
  - **File Explorer**: navegação real pelo VFS em RAM (criar pastas, criar arquivos `.txt`, excluir, pré-visualizar).
  - **Configurações**: abas de aparência (Dark/Light + 3 cores de destaque), sistema, memória, dispositivos, **Data/Teclado** (fuso horário e ABNT2/US ao vivo), aplicativos e sobre.
  - **HyWeb 0.1**: navegador leve sobre HTTP/1.1 (porta 80) com página `about:hyweb` e parser básico de HTML/texto.

### 5. Event Package Manager e Formato `.Hypr` v1
- Pacotes binários gerados por `tools/hypr_pack.py` com cabeçalho fixo de **68 bytes** (`hypr_header_t`), manifesto JSON (`name`, `version`, `architecture`, `dependencies`, `min_hydrogen`), payload e verificação **SHA-256** (`FIPS 180-4`).
- Pacotes embutidos verificados no cache offline: `sysinfo`, `calculator`, `clock` e `vboxcheck`.
- Comandos principais: `event list`, `event search <termo>`, `event info <pkg>`, `event installed`, `sudo event install <pkg>`, `event run <pkg>`, `sudo event update`.

---

## Estrutura do Projeto

```text
hydrogen_os/
├── Makefile                    # Build C + C++17 freestanding + linkagem estática
├── linker.ld                   # Layout de memória em 1 MiB (__kernel_start .. __kernel_end)
├── make_iso.py                 # Gera build/hydrogen-os.iso com HyprSystem_Boot 1.0
├── src/
│   ├── hyprsystem_boot.s       # Bootloader El-Torito (carrega até 448 KiB)
│   ├── boot.s / isr.s          # Entrada Multiboot2 e stubs ISR/IRQ
│   ├── kernel.c / kernel_info.h
│   ├── types.h / io.h / string.c / mm.c / drivers.c / vbox.c
│   ├── vfs.c / hypr.c / repository.c / package_manager.c / events.c
│   ├── crypto/                 # sha256.c, signature.c
│   ├── network/                # e1000.c, net.c
│   ├── graphics/               # fb.c, font8x8.h, logo_data.h
│   ├── input/                  # mouse.c
│   ├── apps/                   # hyweb.c
│   └── shell/                  # shell_cpp.cpp (ativo), shell.c (legado v0.1)
├── tools/hypr_pack.py          # Empacotador oficial .Hypr v1
├── tests/test_sha256_hypr.c    # 36 testes unitários (SHA-256 e validação .Hypr)
├── repo_release/               # Estrutura espelho do repositório oficial
└── docs/                       # Especificações técnicas e guia de criação de apps
```

---

## Compilação e Testes

Requisitos no host Linux: `gcc`, `g++`, `binutils` (`as`, `ld`, `objdump`) e `python3`.

```bash
# Compilar o kernel e gerar build/hydrogen-os.iso
make clean && make && python3 make_iso.py

# Executar testes unitários de SHA-256 e pacotes .Hypr v1
gcc -O2 -no-pie -Wall -Wextra -o build/test_runner \
    tests/test_sha256_hypr.c build/crypto/sha256.o build/hypr.o build/string.o
./build/test_runner
```

### Configuração Recomendada no VirtualBox
- **Placa gráfica:** `VBoxVGA` (com portas legadas BGA/DISPI habilitadas).
- **Dispositivo apontador:** `Mouse PS/2` (evite *Tablet USB* com integração de mouse ativa).
- **Rede (Adaptador 1):** `NAT` com placa **`Intel PRO/1000 MT Desktop (82540EM)`**.
- **Serial (opcional):** `COM1` (`0x3F8`, IRQ 4) para logs de boot e mouse.

---

## Limitações Conhecidas

- **Exclusivamente VirtualBox / x86_64:** não há drivers genéricos para hardware físico variado (NVMe, USB/xHCI, Wi-Fi 802.11, áudio HD moderno ou GPUs reais).
- **Sem HTTPS / TLS 1.3:** a pilha de rede atual suporta `ARP/IPv4/UDP/DHCP/DNS/TCP/HTTP/1.1` (porta 80). Sincronizações HTTPS (como `sudo event update` direto no GitHub) falham até que exista suporte a TLS 1.3; o cache offline `.Hypr` permanece funcional.
- **HyWeb 0.1 não executa sites modernos:** não há motor JavaScript, CSS3 completo, fontes vetoriais, vídeo ou compatibilidade com Chromium/WebKit.
- **Gráficos em software:** o **Shell 0.2.0** aplica alpha-blending, cantos arredondados e sombras em memória, mas a saída final continua sendo escrita pixel a pixel em ARGB32 no framebuffer `800×600` (sem aceleração de GPU).
- **Armazenamento volátil (RAM):** o VFS vive inteiramente em memória RAM; arquivos criados no File Explorer ou Kolfin são perdidos ao reiniciar ou desligar a VM.
- **Sem multitarefa preemptiva em userspace (ring 3):** os aplicativos oficiais e comandos rodam integrados ao espaço do kernel (`ring 0`). Pacotes `.Hypr` ainda não executam binários ELF isolados em processos separados.
- **Limite do kernel na ISO:** o `HyprSystem_Boot 1.0` carrega atualmente até **448 KiB** para `HYDROGEN.BIN` (o build atual ocupa ~74 KiB).
- **ABNT2 sem teclas mortas (dead keys):** acentos compostos (`á`, `ã`, `é`) não são gerados pela tabela atual; apenas o mapeamento direto de pontuação/símbolos ABNT2 (como `/` e `?` em `0x73`).
