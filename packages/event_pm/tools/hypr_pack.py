#!/usr/bin/env python3
"""
hypr_pack.py — Empacotador oficial do formato .Hypr v1 para o HydrogenOS.
Gera:
  1. Pacotes binarios .Hypr v1 verificaveis com SHA-256 real + manifest.json
     + repository.json + README.md em repo_release/HydrogenOS-Progams-Repository/
  2. Header C (src/repo_builtin_pkgs.h) com os bytes reais dos pacotes .Hypr v1
     embutidos no cache offline do kernel para validacao real via hypr_validate_buffer().
"""
import hashlib
import json
import os
import struct
import sys

HYPR_MAGIC = 0x52505948  # "HYPR" little-endian
HYPR_FORMAT_VERSION = 1
HYPR_ARCH_X86_64 = 1
HEADER_FMT = "<IHHIIIII32sII"
HEADER_SIZE = struct.calcsize(HEADER_FMT)
assert HEADER_SIZE == 68, f"Expected 68-byte header, got {HEADER_SIZE}"

REPO_URL = "https://github.com/EternalFoundation/HydrogenOS-Progams-Repository"

SPECS = [
    {
        "name": "sysinfo",
        "title": "Hydrogen System Information",
        "version": "1.0.0",
        "architecture": "x86_64",
        "entrypoint": "sysinfo",
        "description": "System information utility for HydrogenOS",
        "author": "Eternal Foundation",
        "dependencies": "",
        "min_hydrogen": "0.1.0",
        "payload": b"HYPR_PAYLOAD_V1:sysinfo:builtin_event_entry\n",
    },
    {
        "name": "calculator",
        "title": "Hydrogen Calculator",
        "version": "1.0.0",
        "architecture": "x86_64",
        "entrypoint": "calculator",
        "description": "Simple integer calculator for the terminal shell",
        "author": "Eternal Foundation",
        "dependencies": "",
        "min_hydrogen": "0.1.0",
        "payload": b"HYPR_PAYLOAD_V1:calculator:builtin_event_entry\n",
    },
    {
        "name": "clock",
        "title": "Hydrogen System Clock",
        "version": "1.0.0",
        "architecture": "x86_64",
        "entrypoint": "clock",
        "description": "Displays BIOS RTC date/time and PIT uptime",
        "author": "Eternal Foundation",
        "dependencies": "",
        "min_hydrogen": "0.1.0",
        "payload": b"HYPR_PAYLOAD_V1:clock:builtin_event_entry\n",
    },
    {
        "name": "vboxcheck",
        "title": "VirtualBox Diagnostics",
        "version": "1.0.0",
        "architecture": "x86_64",
        "entrypoint": "vboxcheck",
        "description": "Reports VirtualBox CPUID, PCI devices and E1000 status",
        "author": "Eternal Foundation",
        "dependencies": "sysinfo",
        "min_hydrogen": "0.1.0",
        "payload": b"HYPR_PAYLOAD_V1:vboxcheck:builtin_event_entry\n",
    },
]


def build_hypr_bytes(manifest_dict: dict, payload_bytes: bytes) -> tuple[bytes, str]:
    manifest_bytes = json.dumps(manifest_dict, indent=2, ensure_ascii=True).encode("utf-8")
    payload_sha = hashlib.sha256(payload_bytes)
    payload_digest = payload_sha.digest()
    payload_hex = payload_sha.hexdigest()

    manifest_off = HEADER_SIZE
    manifest_len = len(manifest_bytes)
    payload_off = manifest_off + manifest_len
    payload_len = len(payload_bytes)

    header = struct.pack(
        HEADER_FMT,
        HYPR_MAGIC,
        HYPR_FORMAT_VERSION,
        HYPR_ARCH_X86_64,
        0,             # flags
        manifest_off,
        manifest_len,
        payload_off,
        payload_len,
        payload_digest,
        0,             # sig_len (0 = nao assinado)
        0,             # reserved
    )
    return header + manifest_bytes + payload_bytes, payload_hex


def format_c_array(name: str, data: bytes) -> str:
    lines = [f"static const uint8_t builtin_pkg_{name}_hypr[] = {{"]
    for i in range(0, len(data), 12):
        chunk = data[i : i + 12]
        hexes = ", ".join(f"0x{b:02x}" for b in chunk)
        lines.append(f"    {hexes},")
    lines.append("};")
    lines.append(f"static const size_t builtin_pkg_{name}_hypr_len = sizeof(builtin_pkg_{name}_hypr);")
    return "\n".join(lines)


def generate_repository(out_root: str, c_header_path: str | None = None) -> None:
    programs_dir = os.path.join(out_root, "programs")
    os.makedirs(programs_dir, exist_ok=True)

    catalog_entries = []
    c_sections = [
        "/* Arquivo gerado automaticamente por tools/hypr_pack.py — nao editar manualmente. */",
        "#ifndef HYDROGEN_REPO_BUILTIN_PKGS_H",
        "#define HYDROGEN_REPO_BUILTIN_PKGS_H",
        "",
        '#include "types.h"',
        "",
    ]

    for spec in SPECS:
        pkg_dir = os.path.join(programs_dir, spec["name"])
        os.makedirs(pkg_dir, exist_ok=True)

        manifest = {
            "name": spec["name"],
            "version": spec["version"],
            "architecture": spec["architecture"],
            "entrypoint": spec["entrypoint"],
            "description": spec["description"],
            "author": spec["author"],
            "dependencies": spec["dependencies"],
            "min_hydrogen": spec["min_hydrogen"],
        }

        hypr_bytes, payload_sha256 = build_hypr_bytes(manifest, spec["payload"])
        hypr_filename = f"{spec['name']}.Hypr"
        hypr_path = os.path.join(pkg_dir, hypr_filename)
        with open(hypr_path, "wb") as f:
            f.write(hypr_bytes)

        package_sha256 = hashlib.sha256(hypr_bytes).hexdigest()

        manifest_with_hashes = dict(manifest)
        manifest_with_hashes["payload_sha256"] = payload_sha256
        manifest_with_hashes["package_sha256"] = package_sha256
        manifest_with_hashes["signature_status"] = "unprovisioned"
        manifest_with_hashes["size_bytes"] = len(hypr_bytes)

        with open(os.path.join(pkg_dir, "manifest.json"), "w", encoding="utf-8") as f:
            json.dump(manifest_with_hashes, f, indent=2, ensure_ascii=True)
            f.write("\n")

        c_sections.append(f"/* {spec['name']} v{spec['version']} ({len(hypr_bytes)} bytes) sha256={package_sha256} */")
        c_sections.append(format_c_array(spec["name"], hypr_bytes))
        c_sections.append("")

        catalog_entries.append(
            {
                "name": spec["name"],
                "title": spec["title"],
                "version": spec["version"],
                "architecture": spec["architecture"],
                "description": spec["description"],
                "author": spec["author"],
                "dependencies": [] if not spec["dependencies"] else [spec["dependencies"]],
                "min_hydrogen": spec["min_hydrogen"],
                "path": f"programs/{spec['name']}/{hypr_filename}",
                "manifest": f"programs/{spec['name']}/manifest.json",
                "payload_sha256": payload_sha256,
                "package_sha256": package_sha256,
                "size_bytes": len(hypr_bytes),
                "signature_status": "unprovisioned",
            }
        )

    c_sections.append("#endif /* HYDROGEN_REPO_BUILTIN_PKGS_H */")
    c_sections.append("")

    if c_header_path:
        os.makedirs(os.path.dirname(c_header_path), exist_ok=True)
        with open(c_header_path, "w", encoding="utf-8") as f:
            f.write("\n".join(c_sections))
        print(f"Generated embedded C header: {c_header_path}")

    repo_json = {
        "repository": "HydrogenOS-Progams-Repository",
        "organization": "Eternal Foundation",
        "url": REPO_URL,
        "format_version": HYPR_FORMAT_VERSION,
        "target_os": "HydrogenOS",
        "target_os_version": "0.1.0",
        "architecture": "x86_64",
        "packages": catalog_entries,
    }
    with open(os.path.join(out_root, "repository.json"), "w", encoding="utf-8") as f:
        json.dump(repo_json, f, indent=2, ensure_ascii=True)
        f.write("\n")

    readme = f"""# HydrogenOS Programs Repository

Repositório oficial de pacotes `.Hypr` para o **HydrogenOS** (projeto experimental da **Eternal Foundation** sobre o **ZeroKernel**).

- URL oficial: `{REPO_URL}`
- Gerenciador nativo: `event` (`sudo event update`, `sudo event upgrade`, `sudo event install '<programa>'`, `sudo event delete '<programa>'`, `sudo event search '<termo>'`, `event info '<programa>'`, `event installed`, `event help`)
- Formato de pacote: `.Hypr` v1 (`x86_64`, container binário com cabeçalho de 68 bytes, `manifest.json` e payload verificado por SHA-256)

## Estrutura

```text
HydrogenOS-Progams-Repository/
├── repository.json
├── README.md
└── programs/
    ├── sysinfo/
    │   ├── manifest.json
    │   └── sysinfo.Hypr
    ├── calculator/
    │   ├── manifest.json
    │   └── calculator.Hypr
    ├── clock/
    │   ├── manifest.json
    │   └── clock.Hypr
    └── vboxcheck/
        ├── manifest.json
        └── vboxcheck.Hypr
```

## Status de Segurança

Os pacotes atuais incluem hashes **SHA-256 reais** (do payload e do pacote completo) para verificação de integridade. A assinatura digital **Ed25519** está preparada na interface do kernel (`src/crypto/signature.c`), porém marcada como `unprovisioned` até o provisionamento da chave pública oficial da Eternal Foundation.
"""
    with open(os.path.join(out_root, "README.md"), "w", encoding="utf-8") as f:
        f.write(readme)

    print(f"Generated repository at: {out_root}")
    for entry in catalog_entries:
        print(f"  - {entry['name']} v{entry['version']} ({entry['size_bytes']} B) sha256={entry['package_sha256']}")


if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else os.path.join("repo_release", "HydrogenOS-Progams-Repository")
    header = sys.argv[2] if len(sys.argv) > 2 else os.path.join("src", "repo_builtin_pkgs.h")
    generate_repository(target, header)
