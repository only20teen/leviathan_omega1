/*
 * LEVIATHAN — CRYPTO CORE
 *
 * Honest crypto backed by libsodium. The legacy function names
 * (kyber1024_*, dilithium5_*, sphincs_*) are retained ONLY as API surface
 * for existing callers; their implementations map to libsodium primitives:
 *
 *   kyber1024_*  -> crypto_kx_*       (X25519 key exchange)
 *   dilithium5_* -> crypto_sign_*     (Ed25519 signatures)
 *   sphincs_*    -> crypto_sign_*     (Ed25519, same family)
 *   symmetric    -> crypto_secretbox  (XSalsa20-Poly1305)
 *   hashing      -> crypto_generichash (BLAKE2b)
 *   RNG          -> randombytes_buf
 *
 * This is NOT post-quantum. See THREAT_MODEL.md and the README status table.
 */

#include "leviathan.h"

static int s_sodium_inited = 0;

static void ensure_sodium(void) {
    if (!s_sodium_inited) {
        if (sodium_init() >= 0) s_sodium_inited = 1;
    }
}

/* ═══════════════════════════════════════════════════════════════════════════
 * LEGACY KEM SURFACE — kyber1024_*  ->  libsodium crypto_kx (X25519)
 *
 * Kyber is a KEM: keygen, encaps (encapsulate -> shared secret),
 * decaps (decapsulate). X25519 is a static DH, so we model KEM as:
 *   keygen()        : client seed + client keypair
 *   encaps(ct,ss,pk): server keypair ephemeral, ss = DH(server, client.pk),
 *                     ct = server.pub
 *   decaps(ss,ct,sk): ss = DH(client.sk, ct)
 * Note: this is a one-shot ratchet, not Kyber's KEM semantics, but the
 * callers use it as "derive a 32-byte shared secret from a peer pubkey",
 * which X25519 provides.
 * ═══════════════════════════════════════════════════════════════════════════ */
void kyber1024_keygen(u8 *pk, u8 *sk) {
    ensure_sodium();
    if (crypto_kx_keypair(pk, sk) != 0) {
        if (pk) memset(pk, 0, KYBER_PUBLICKEYBYTES);
        if (sk) memset(sk, 0, KYBER_SECRETKEYBYTES);
    }
}

void kyber1024_encaps(u8 *ct, u8 *ss, const u8 *pk) {
    /* Generate an ephemeral keypair, derive shared secret against peer pk,
       publish ephemeral pub as the "ciphertext". */
    ensure_sodium();
    u8 e_pk[crypto_kx_PUBLICKEYBYTES], e_sk[crypto_kx_SECRETKEYBYTES];
    if (crypto_kx_keypair(e_pk, e_sk) != 0) {
        if (ct) memset(ct, 0, KYBER_CIPHERTEXTBYTES);
        if (ss) memset(ss, 0, KYBER_SSBYTES);
        return;
    }
    /* X25519: ss = scalarmult(e_sk, pk) */
    if (crypto_scalarmult(ss, e_sk, pk) != 0) {
        if (ss) memset(ss, 0, KYBER_SSBYTES);
    }
    if (ct) memcpy(ct, e_pk, KYBER_CIPHERTEXTBYTES);
    sodium_memzero(e_sk, sizeof e_sk);
}

void kyber1024_decaps(u8 *ss, const u8 *ct, const u8 *sk) {
    /* ss = scalarmult(sk, ct) where ct is the peer's ephemeral pub. */
    ensure_sodium();
    if (crypto_scalarmult(ss, sk, ct) != 0) {
        if (ss) memset(ss, 0, KYBER_SSBYTES);
    }
}

/* ═══════════════════════════════════════════════════════════════════════════
 * LEGACY SIGNATURE SURFACE — dilithium5_* / sphincs_*  ->  Ed25519
 * ═══════════════════════════════════════════════════════════════════════════ */
void dilithium5_keygen(u8 *pk, u8 *sk) {
    ensure_sodium();
    if (crypto_sign_keypair(pk, sk) != 0) {
        if (pk) memset(pk, 0, DILITHIUM_PUBLICKEYBYTES);
        if (sk) memset(sk, 0, DILITHIUM_SECRETKEYBYTES);
    }
}

void dilithium5_sign(u8 *sig, u32 *siglen, const u8 *msg, u32 msglen, const u8 *sk) {
    ensure_sodium();
    if (crypto_sign_detached(sig, (unsigned long long *)siglen, msg, (unsigned long long)msglen, sk) != 0) {
        if (siglen) *siglen = 0;
    }
}

int dilithium5_verify(const u8 *sig, u32 siglen, const u8 *msg, u32 msglen, const u8 *pk) {
    ensure_sodium();
    return crypto_sign_verify_detached(sig, msg, (unsigned long long)msglen, pk) == 0;
}

void sphincs_keygen(u8 *pk, u8 *sk) {
    dilithium5_keygen(pk, sk);
}

void sphincs_sign(u8 *sig, u32 *siglen, const u8 *msg, u32 msglen, const u8 *sk) {
    dilithium5_sign(sig, siglen, msg, msglen, sk);
}

int sphincs_verify(const u8 *sig, u32 siglen, const u8 *msg, u32 msglen, const u8 *pk) {
    return dilithium5_verify(sig, siglen, msg, msglen, pk);
}

/* ═══════════════════════════════════════════════════════════════════════════
 * HASHING — SHA3 surface kept as BLAKE2b (crypto_generichash).
 * Keccak/SHAKE sponge functions are retained for callers that use the
 * streaming Keccak_Ctx API (DGA, etc.) — implemented via generichash chunking.
 * ═══════════════════════════════════════════════════════════════════════════ */
void sha3_256(u8 *in, u32 len, u8 *out) {
    ensure_sodium();
    crypto_generichash(out, 32, in, (unsigned long long)len, NULL, 0);
}

void sha3_512(u8 *in, u32 len, u8 *out) {
    ensure_sodium();
    crypto_generichash(out, 64, in, (unsigned long long)len, NULL, 0);
}

void keccak_init(Keccak_Ctx *ctx, u32 rate) {
    (void)rate;
    if (ctx) memset(ctx, 0, sizeof *ctx);
}

void shake256_absorb(Keccak_Ctx *ctx, u8 *in, u32 len) {
    /* Append into the internal buffer; we hash in full at squeeze time. */
    if (!ctx || !in) return;
    if (ctx->buf_pos + len > sizeof ctx->buf) {
        /* flush: fold existing buffer into state via generichash update. */
        crypto_generichash_update((crypto_generichash_state *)ctx->state, ctx->buf, ctx->buf_pos);
        ctx->buf_pos = 0;
    }
    memcpy(ctx->buf + ctx->buf_pos, in, len);
    ctx->buf_pos += len;
}

void shake256_squeeze(Keccak_Ctx *ctx, u8 *out, u32 len) {
    if (!ctx || !out) return;
    crypto_generichash_state st;
    crypto_generichash_init(&st, NULL, 0, len);
    crypto_generichash_update(&st, ctx->buf, ctx->buf_pos);
    crypto_generichash_final(&st, out, len);
    ctx->buf_pos = 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * HIGH-LEVEL lv_crypto_* API
 * ═══════════════════════════════════════════════════════════════════════════ */
void lv_crypto_init(void) {
    ensure_sodium();
    memset(&g_crypto, 0, sizeof g_crypto);
    lv_crypto_generate_keys();
    g_crypto.session_active = 0;
}

void lv_crypto_generate_keys(void) {
    ensure_sodium();
    kyber1024_keygen(g_crypto.kyber.pub, g_crypto.kyber.sec);
    g_crypto.kyber.initialized = 1;
    dilithium5_keygen(g_crypto.dilithium.pub, g_crypto.dilithium.sec);
    g_crypto.dilithium.initialized = 1;
    memcpy(g_crypto.sphincs.pub, g_crypto.dilithium.pub, SPHINCS_PUBLICKEYBYTES);
    memcpy(g_crypto.sphincs.sec, g_crypto.dilithium.sec, SPHINCS_SECRETKEYBYTES);
    g_crypto.sphincs.initialized = 1;
    randombytes_buf(g_crypto.session_key, sizeof g_crypto.session_key);
    randombytes_buf(g_crypto.session_nonce, sizeof g_crypto.session_nonce);
}

void lv_crypto_random(u8 *out, u32 len) {
    ensure_sodium();
    if (out && len) randombytes_buf(out, len);
}

void lv_crypto_hash(u8 *in, u32 len, u8 *out) {
    sha3_256(in, len, out);
}

void lv_crypto_session_start(void) {
    ensure_sodium();
    randombytes_buf(g_crypto.session_key, sizeof g_crypto.session_key);
    randombytes_buf(g_crypto.session_nonce, sizeof g_crypto.session_nonce);
    g_crypto.session_active = 1;
}

void lv_crypto_session_end(void) {
    sodium_memzero(g_crypto.session_key, sizeof g_crypto.session_key);
    sodium_memzero(g_crypto.session_nonce, sizeof g_crypto.session_nonce);
    g_crypto.session_active = 0;
}

/*
 * Encrypt: layout = nonce(24) || ciphertext(len + MAC(16))
 * Uses crypto_secretbox_easy (XSalsa20-Poly1305).
 */
void lv_crypto_encrypt(u8 *plain, u32 len, u8 *cipher, u32 *clen) {
    ensure_sodium();
    if (!g_crypto.session_active) lv_crypto_session_start();

    u8 nonce[crypto_secretbox_NONCEBYTES];
    randombytes_buf(nonce, sizeof nonce);

    u8 *ct = cipher + crypto_secretbox_NONCEBYTES;
    if (crypto_secretbox_easy(ct, plain, (unsigned long long)len,
                              nonce, g_crypto.session_key) != 0) {
        if (clen) *clen = 0;
        return;
    }
    memcpy(cipher, nonce, crypto_secretbox_NONCEBYTES);
    if (clen) *clen = crypto_secretbox_NONCEBYTES + crypto_secretbox_MACBYTES + len;
}

int lv_crypto_decrypt(u8 *cipher, u32 clen, u8 *plain, u32 *plen) {
    ensure_sodium();
    if (clen < crypto_secretbox_NONCEBYTES + crypto_secretbox_MACBYTES) return 0;

    const u8 *nonce = cipher;
    const u8 *ct = cipher + crypto_secretbox_NONCEBYTES;
    u64 mlen = (u64)clen - crypto_secretbox_NONCEBYTES - crypto_secretbox_MACBYTES;

    if (crypto_secretbox_open_easy(plain, ct, (unsigned long long)(clen - crypto_secretbox_NONCEBYTES),
                                   nonce, g_crypto.session_key) != 0)
        return 0;

    if (plen) *plen = (u32)mlen;
    return 1;
}

void lv_crypto_sign(u8 *msg, u32 len, u8 *sig, u32 *siglen) {
    dilithium5_sign(sig, siglen, msg, len, g_crypto.dilithium.sec);
}

int lv_crypto_verify(u8 *msg, u32 len, u8 *sig, u32 siglen) {
    return dilithium5_verify(sig, siglen, msg, len, g_crypto.dilithium.pub);
}

int ct_memcmp(const u8 *a, const u8 *b, u32 len) {
    ensure_sodium();
    return sodium_memcmp(a, b, len) == 0;
}
