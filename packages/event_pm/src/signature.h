#ifndef HYDROGEN_SIGNATURE_H
#define HYDROGEN_SIGNATURE_H

#include "../types.h"
#include "sha256.h"

/*
 * Status honesto de verificação de assinatura para pacotes .Hypr:
 * A verificação de integridade SHA-256 é real e obrigatória.
 * A assinatura assimétrica (Ed25519) exige provisionamento da chave pública
 * oficial da Eternal Foundation; quando ausente, reporta SIG_UNPROVISIONED.
 */
enum sig_status {
    SIG_OK            = 0,
    SIG_UNPROVISIONED = 1,
    SIG_INVALID       = 2,
};

enum sig_status signature_verify_digest(
    const uint8_t digest[SHA256_DIGEST_SIZE],
    const uint8_t *sig_bytes,
    size_t sig_len
);

const char *signature_status_str(enum sig_status st);

#endif /* HYDROGEN_SIGNATURE_H */
