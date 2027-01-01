#ifndef HYDROGEN_SHA256_H
#define HYDROGEN_SHA256_H

#include "../types.h"

#define SHA256_DIGEST_SIZE 32U

typedef struct {
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t  data[64];
    size_t   datalen;
} sha256_ctx_t;

void sha256_init(sha256_ctx_t *ctx);
void sha256_update(sha256_ctx_t *ctx, const uint8_t *data, size_t len);
void sha256_final(sha256_ctx_t *ctx, uint8_t hash[SHA256_DIGEST_SIZE]);
void sha256_compute(const uint8_t *data, size_t len, uint8_t hash[SHA256_DIGEST_SIZE]);
void sha256_to_hex(const uint8_t hash[SHA256_DIGEST_SIZE], char out[65]);

#endif /* HYDROGEN_SHA256_H */
