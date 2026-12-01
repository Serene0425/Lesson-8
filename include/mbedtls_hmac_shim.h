#pragma once
#include <string.h>
#include <mbedtls/md.h>

#ifdef __cplusplus
extern "C" {
#endif

static unsigned char _shim_o_key_pad[64];
static mbedtls_md_context_t _shim_sha_ctx;
static int _shim_sha_initialized = 0;

static inline int mbedtls_md_hmac_starts(mbedtls_md_context_t *ctx, const unsigned char *key, size_t keylen) {
    (void)ctx;
    const mbedtls_md_info_t *info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if (!_shim_sha_initialized) {
        mbedtls_md_init(&_shim_sha_ctx);
        mbedtls_md_setup(&_shim_sha_ctx, info, 0);
        _shim_sha_initialized = 1;
    }

    unsigned char k_pad[64];
    unsigned char i_key_pad[64];
    memset(k_pad, 0, 64);

    if (keylen > 64) {
        mbedtls_md_starts(&_shim_sha_ctx);
        mbedtls_md_update(&_shim_sha_ctx, key, keylen);
        mbedtls_md_finish(&_shim_sha_ctx, k_pad);
    } else {
        memcpy(k_pad, key, keylen);
    }

    for (int i = 0; i < 64; i++) {
        i_key_pad[i] = k_pad[i] ^ 0x36;
        _shim_o_key_pad[i] = k_pad[i] ^ 0x5c;
    }

    mbedtls_md_starts(&_shim_sha_ctx);
    return mbedtls_md_update(&_shim_sha_ctx, i_key_pad, 64);
}

static inline int mbedtls_md_hmac_update(mbedtls_md_context_t *ctx, const unsigned char *input, size_t ilen) {
    (void)ctx;
    return mbedtls_md_update(&_shim_sha_ctx, input, ilen);
}

static inline int mbedtls_md_hmac_finish(mbedtls_md_context_t *ctx, unsigned char *output) {
    (void)ctx;
    unsigned char inner_hash[32];
    mbedtls_md_finish(&_shim_sha_ctx, inner_hash);
    mbedtls_md_starts(&_shim_sha_ctx);
    mbedtls_md_update(&_shim_sha_ctx, _shim_o_key_pad, 64);
    mbedtls_md_update(&_shim_sha_ctx, inner_hash, 32);
    return mbedtls_md_finish(&_shim_sha_ctx, output);
}

#ifdef __cplusplus
}
#endif
