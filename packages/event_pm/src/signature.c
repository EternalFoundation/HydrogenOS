#include "signature.h"

/* Placeholder explícito até que a Eternal Foundation gere e incorpore a chave pública Ed25519. */
static const bool g_pubkey_provisioned = false;

enum sig_status signature_verify_digest(
    const uint8_t digest[SHA256_DIGEST_SIZE],
    const uint8_t *sig_bytes,
    size_t sig_len
) {
    (void)digest;
    if (!sig_bytes || sig_len == 0) {
        return g_pubkey_provisioned ? SIG_INVALID : SIG_UNPROVISIONED;
    }
    if (!g_pubkey_provisioned) {
        return SIG_UNPROVISIONED;
    }
    return SIG_INVALID;
}

const char *signature_status_str(enum sig_status st) {
    switch (st) {
        case SIG_OK:            return "OK (assinatura verificada)";
        case SIG_UNPROVISIONED: return "PENDENTE (chave publica EternalFoundation nao provisionada)";
        default:                return "INVALIDA";
    }
}
