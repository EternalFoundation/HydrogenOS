#ifndef HYDROGEN_HYPR_H
#define HYDROGEN_HYPR_H

#include "types.h"
#include "crypto/sha256.h"

#define HYPR_MAGIC          0x52505948U /* "HYPR" em little-endian */
#define HYPR_FORMAT_VERSION 1U
#define HYPR_ARCH_X86_64    1U

/*
 * Cabecalho binario de um pacote .Hypr (68 bytes, little-endian).
 * Estrutura do arquivo .Hypr:
 *   [0..67]   hypr_header_t
 *   [manifest_off .. +manifest_len] manifest.json
 *   [payload_off  .. +payload_len]  program.bin / recursos
 */
typedef struct {
    uint32_t magic;            /* "HYPR" (0x52505948) */
    uint16_t format_version;   /* 1 */
    uint16_t arch;             /* 1 = x86_64 */
    uint32_t flags;            /* reservado */
    uint32_t manifest_off;     /* offset do manifest.json */
    uint32_t manifest_len;     /* tamanho do manifest.json */
    uint32_t payload_off;      /* offset do payload */
    uint32_t payload_len;      /* tamanho do payload */
    uint8_t  payload_sha256[SHA256_DIGEST_SIZE];
    uint32_t sig_len;          /* 0 se nao assinado */
    uint32_t reserved;
} __attribute__((packed)) hypr_header_t;

typedef struct {
    char name[32];
    char version[16];
    char architecture[16];
    char entrypoint[32];
    char description[80];
    char author[32];
    char dependencies[48];
    char min_hydrogen[16];
} hypr_manifest_t;

enum hypr_error {
    HYPR_OK           = 0,
    HYPR_ERR_SIZE     = 1,
    HYPR_ERR_MAGIC    = 2,
    HYPR_ERR_VERSION  = 3,
    HYPR_ERR_ARCH     = 4,
    HYPR_ERR_BOUNDS   = 5,
    HYPR_ERR_SHA256   = 6,
    HYPR_ERR_MANIFEST = 7,
    HYPR_ERR_PATH     = 8,
};

enum hypr_error hypr_validate_buffer(const uint8_t *buf, size_t len, hypr_manifest_t *out_manifest);
const char     *hypr_error_str(enum hypr_error err);
bool            hypr_is_safe_name(const char *name);
int             hypr_compare_versions(const char *a, const char *b);

#endif /* HYDROGEN_HYPR_H */
