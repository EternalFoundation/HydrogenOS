#include "hypr.h"
#include "string.h"

static bool extract_json_string(const char *json, size_t json_len, const char *key, char *out, size_t out_max) {
    if (!json || !key || !out || out_max == 0) return false;
    out[0] = '\0';
    size_t klen = kstrlen(key);
    if (json_len < klen + 4) return false;

    for (size_t i = 0; i + klen + 2 < json_len; i++) {
        if (json[i] == '"' && kstrncmp(json + i + 1, key, klen) == 0 && json[i + 1 + klen] == '"') {
            size_t p = i + 2 + klen;
            while (p < json_len && (json[p] == ' ' || json[p] == '\t' || json[p] == ':')) p++;
            if (p >= json_len || json[p] != '"') return false;
            p++;
            size_t o = 0;
            while (p < json_len && json[p] != '"' && o < out_max - 1) {
                out[o++] = json[p++];
            }
            out[o] = '\0';
            return true;
        }
    }
    return false;
}

bool hypr_is_safe_name(const char *name) {
    if (!name || name[0] == '\0') return false;
    if (name[0] == '/' || name[0] == '\\') return false;
    for (size_t i = 0; name[i]; i++) {
        if (name[i] == '/' || name[i] == '\\') return false;
        if (name[i] == '.' && name[i + 1] == '.') return false;
    }
    return true;
}

static uint32_t parse_ver_part(const char **p) {
    uint32_t v = 0;
    while (**p >= '0' && **p <= '9') {
        v = v * 10U + (uint32_t)(**p - '0');
        (*p)++;
    }
    if (**p == '.') (*p)++;
    return v;
}

int hypr_compare_versions(const char *a, const char *b) {
    const char *pa = a ? a : "0.0.0";
    const char *pb = b ? b : "0.0.0";
    for (int i = 0; i < 3; i++) {
        uint32_t va = parse_ver_part(&pa);
        uint32_t vb = parse_ver_part(&pb);
        if (va < vb) return -1;
        if (va > vb) return 1;
    }
    return 0;
}

enum hypr_error hypr_validate_buffer(const uint8_t *buf, size_t len, hypr_manifest_t *out_manifest) {
    if (!buf || len < sizeof(hypr_header_t)) return HYPR_ERR_SIZE;

    const hypr_header_t *hdr = (const hypr_header_t *)buf;
    if (hdr->magic != HYPR_MAGIC)                  return HYPR_ERR_MAGIC;
    if (hdr->format_version != HYPR_FORMAT_VERSION) return HYPR_ERR_VERSION;
    if (hdr->arch != HYPR_ARCH_X86_64)             return HYPR_ERR_ARCH;

    if ((size_t)hdr->manifest_off + (size_t)hdr->manifest_len > len) return HYPR_ERR_BOUNDS;
    if ((size_t)hdr->payload_off  + (size_t)hdr->payload_len  > len) return HYPR_ERR_BOUNDS;

    /* Verificacao real SHA-256 sobre o payload do pacote .Hypr */
    uint8_t digest[SHA256_DIGEST_SIZE];
    sha256_compute(buf + hdr->payload_off, hdr->payload_len, digest);
    for (size_t i = 0; i < SHA256_DIGEST_SIZE; i++) {
        if (digest[i] != hdr->payload_sha256[i]) {
            return HYPR_ERR_SHA256;
        }
    }

    if (out_manifest) {
        kmemset(out_manifest, 0, sizeof(*out_manifest));
        const char *j = (const char *)(buf + hdr->manifest_off);
        size_t jlen = hdr->manifest_len;

        if (!extract_json_string(j, jlen, "name", out_manifest->name, sizeof(out_manifest->name)) ||
            !extract_json_string(j, jlen, "version", out_manifest->version, sizeof(out_manifest->version)) ||
            !extract_json_string(j, jlen, "architecture", out_manifest->architecture, sizeof(out_manifest->architecture))) {
            return HYPR_ERR_MANIFEST;
        }
        extract_json_string(j, jlen, "entrypoint", out_manifest->entrypoint, sizeof(out_manifest->entrypoint));
        extract_json_string(j, jlen, "description", out_manifest->description, sizeof(out_manifest->description));
        extract_json_string(j, jlen, "author", out_manifest->author, sizeof(out_manifest->author));
        extract_json_string(j, jlen, "dependencies", out_manifest->dependencies, sizeof(out_manifest->dependencies));
        if (!extract_json_string(j, jlen, "min_hydrogen", out_manifest->min_hydrogen, sizeof(out_manifest->min_hydrogen))) {
            extract_json_string(j, jlen, "minimum_hydrogen_version", out_manifest->min_hydrogen, sizeof(out_manifest->min_hydrogen));
        }

        if (!hypr_is_safe_name(out_manifest->name)) return HYPR_ERR_PATH;
        if (kstrcmp(out_manifest->architecture, "x86_64") != 0) return HYPR_ERR_ARCH;
        if (out_manifest->dependencies[0] && !hypr_is_safe_name(out_manifest->dependencies)) return HYPR_ERR_PATH;
    }
    return HYPR_OK;
}

const char *hypr_error_str(enum hypr_error err) {
    switch (err) {
        case HYPR_OK:           return "OK";
        case HYPR_ERR_SIZE:     return "pacote menor que o cabecalho HYPR";
        case HYPR_ERR_MAGIC:    return "assinatura magica HYPR invalida";
        case HYPR_ERR_VERSION:  return "versao do formato .Hypr nao suportada";
        case HYPR_ERR_ARCH:     return "arquitetura incompativel (exige x86_64)";
        case HYPR_ERR_BOUNDS:   return "offsets fora dos limites do pacote";
        case HYPR_ERR_SHA256:   return "falha de integridade SHA-256";
        case HYPR_ERR_MANIFEST: return "manifest.json invalido ou incompleto";
        case HYPR_ERR_PATH:     return "nome de pacote inseguro (path traversal bloqueado)";
        default:                return "erro desconhecido";
    }
}
