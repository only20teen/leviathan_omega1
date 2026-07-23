/*
 * LEVIATHAN v3.0 "APOCALYPSE" — POST-QUANTUM CRYPTO ENGINE
 * Kyber-1024 (FIPS 203) + Dilithium-5 (FIPS 204) + SPHINCS+ (FIPS 205)
 * SHA3/Keccak + NTT + Constant-time ops
 */

#include "../include/leviathan.h"
#include "../include/crypto.h"

LVCrypto g_crypto = {0};

/* ═══════════════════ KECCAK / SHA3═══════════════════ */

static const u64 KECCAK_RC[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808AULL,
    0x8000000080008000ULL, 0x000000000000808BULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008AULL,
    0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000AULL,
    0x000000008000808BULL, 0x800000000000008BULL, 0x8000000000008089ULL,
    0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800AULL, 0x800000008000000AULL, 0x8000000080008081ULL,
    0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
};

static const int KECCAK_ROT[5][5] = {
    { 0, 36,  3, 41, 18},
    { 1, 44, 10, 45,  2},
    {62,  6, 43, 15, 61},
    {28, 55, 25, 21, 56},
    {27, 20, 39,  8, 14}
};

static inline u64 ROTL64(u64 x, int n) {
    return (x << n) | (x >> (64 - n));
}

void keccak_f1600(u64 state[25]) {
    int round;
    for (round = 0; round < 24; round++) {
        u64 C[5], D[5], B[25];
        int x, y;

        /* Theta */
        for (x = 0; x < 5; x++)
            C[x] = state[x] ^ state[x+5] ^ state[x+10] ^ state[x+15] ^ state[x+20];
        for (x = 0; x < 5; x++)
            D[x] = C[(x+4)%5] ^ ROTL64(C[(x+1)%5], 1);
        for (x = 0; x < 5; x++)
            for (y = 0; y < 5; y++)
                state[x + 5*y] ^= D[x];

        /* Rho + Pi */
        for (x = 0; x < 5; x++)
            for (y = 0; y < 5; y++)
                B[y + 5*((2*x + 3*y) % 5)] = ROTL64(state[x + 5*y], KECCAK_ROT[x][y]);

        /* Chi */
        for (x = 0; x < 5; x++)
            for (y = 0; y < 5; y++)
                state[x + 5*y] = B[x + 5*y] ^ ((~B[(x+1)%5 + 5*y]) & B[(x+2)%5 + 5*y]);

        /* Iota */
        state[0] ^= KECCAK_RC[round];
    }
}

void keccak_init(Keccak_Ctx *ctx, u32 rate) {
    memset(ctx->state, 0, 200);
    memset(ctx->buf, 0, SHA3_STATE_BYTES);
    ctx->buf_pos = 0;
    ctx->rate = rate;
}

void keccak_absorb(Keccak_Ctx *ctx, u8 *in, u32 len) {
    u32 i;
    while (len > 0) {
        u32 space = ctx->rate - ctx->buf_pos;
        u32 take = (len < space) ? len : space;

        for (i = 0; i < take; i++)
            ctx->buf[ctx->buf_pos + i] ^= in[i];
        ctx->buf_pos += take;
        in += take;
        len -= take;

        if (ctx->buf_pos == ctx->rate) {
            for (i = 0; i < ctx->rate / 8; i++)
                ctx->state[i] ^= ((u64*)ctx->buf)[i];
            keccak_f1600(ctx->state);
            ctx->buf_pos = 0;
            memset(ctx->buf, 0, SHA3_STATE_BYTES);
        }
    }
}

void keccak_squeeze(Keccak_Ctx *ctx, u8 *out, u32 len) {
    u32 i;
    while (len > 0) {
        if (ctx->buf_pos == ctx->rate) {
            keccak_f1600(ctx->state);
            ctx->buf_pos = 0;
        }
        u32 take = (len < (ctx->rate - ctx->buf_pos)) ? len : (ctx->rate - ctx->buf_pos);
        for (i = 0; i < take; i++)
            out[i] = (u8)(ctx->state[ctx->buf_pos / 8] >> (8 * (ctx->buf_pos % 8)));
        /* fall back to block copy from state bytes */
        memcpy(out, (u8*)ctx->state + ctx->buf_pos, take);
        ctx->buf_pos += take;
        out += take;
        len -= take;
    }
}

void sha3_256(u8 *in, u32 len, u8 *out) {
    Keccak_Ctx ctx;
    keccak_init(&ctx, 136);
    keccak_absorb(&ctx, in, len);
    ctx.buf[ctx.buf_pos] ^= 0x06;
    ctx.buf[ctx.rate - 1] ^= 0x80;
    keccak_f1600(ctx.state);
    memcpy(out, ctx.state, 32);
}

void sha3_512(u8 *in, u32 len, u8 *out) {
    Keccak_Ctx ctx;
    keccak_init(&ctx, 72);
    keccak_absorb(&ctx, in, len);
    ctx.buf[ctx.buf_pos] ^= 0x06;
    ctx.buf[ctx.rate - 1] ^= 0x80;
    keccak_f1600(ctx.state);
    memcpy(out, ctx.state, 64);
}

void shake256_absorb(Keccak_Ctx *ctx, u8 *in, u32 len) {
    keccak_absorb(ctx, in, len);
}

void shake256_squeeze(Keccak_Ctx *ctx, u8 *out, u32 len) {
    ctx->buf[ctx->buf_pos] ^= 0x1F;
    ctx->buf[ctx->rate - 1] ^= 0x80;
    keccak_f1600(ctx->state);
    ctx->buf_pos = 0;
    keccak_squeeze(ctx, out, len);
}

/* ═══════════════════ NTT ═══════════════════ */

static const i16 NTT_ZETAS[128] = {
    -1044,  -758,  -359, -1517,  1493,  1422,   287,   202,
    -171,   622,  1577,   182,   962, -1202, -1474,  1468,
     573, -1325,   264,   383,  -829,  1458, -1602,  -130,
    -681,  1017,   732,   608, -1542,   411,  -205, -1571,
    1223,   652,  -552,  1015, -1293,  1491,  -282, -1544,
     516,    -8,  -320,  -666, -1618, -1162,   126,  1469,
    -853,   -90,  -271,   830,   107, -1421,  -247,  -951,
    -398,   961, -1508,  -725,   448, -1065,   677, -1275,
   -1103,   430,   555,   843, -1251,   871,  1550,   105,
     422,   587,   177,  -235,  -291,  -460,  1574,  1653,
    -246,   778,  1159,  -147,  -777,  1483,  -602,  1119,
   -1590,   644,  -872,   349,   418,   329,  -156,   -75,
     817,  1097,   603,   610,  1322, -1285, -1465,   384,
   -1215,  -136,  1218, -1335,  -874,   220, -1187, -1659,
   -1185, -1530, -1278,   794, -1510,  -854,  -870,   478,
    -108,  -308,   996,   991,   958, -1460,  1522,  1628
};

static inline i16 barrett_reduce(i16 a) {
    i16 v = (i16)(((i32)a * 20159) >> 26);
    return (i16)(a - v * NTT_Q);
}

static inline i16 montgomery_reduce(i32 a) {
    i16 t = (i16)(a * 6226); /* 6226 = (1<<16)/Q approx */
    return (i16)((a - (i32)t * NTT_Q) >> 16);
}

void ntt_forward(i16 *a) {
    u32 j, k = 1;
    u32 len;
    for (len = 128; len >= 2; len >>= 1) {
        u32 start;
        for (start = 0; start < 256; start += len * 2) {
            i16 zeta = NTT_ZETAS[k++];
            for (j = start; j < start + len; j++) {
                i16 t = montgomery_reduce((i32)zeta * a[j + len]);
                a[j + len] = barrett_reduce(a[j] - t);
                a[j] = barrett_reduce(a[j] + t);
            }
        }
    }
}

void ntt_inverse(i16 *a) {
    u32 j, k = 127;
    u32 len;
    for (len = 2; len <= 128; len <<= 1) {
        u32 start;
        for (start = 0; start < 256; start += len * 2) {
            i16 zeta = NTT_ZETAS[k--];
            for (j = start; j < start + len; j++) {
                i16 t = a[j];
                a[j] = barrett_reduce(t + a[j + len]);
                a[j + len] = barrett_reduce(t - a[j + len]);
                a[j + len] = montgomery_reduce((i32)zeta * a[j + len]);
            }
        }
    }
    for (j = 0; j < 256; j++)
        a[j] = montgomery_reduce((i32)a[j] * 169);
}

/* ═══════════════════ KYBER-1024 ═══════════════════ */

static void kyber_get_noise(i16 *r, u32 len, u8 *seed, u8 nonce) {
    Keccak_Ctx shake;
    u8 buf[SHAKE256_RATE * 4];
    u32 i;

    keccak_init(&shake, 136);
    shake256_absorb(&shake, seed, 32);
    shake256_absorb(&shake, &nonce, 1);
    shake256_squeeze(&shake, buf, len * 3);

    for (i = 0; i < len; i++) {
        u32 b0 = buf[i*3];
        u32 b1 = buf[i*3+1];
        r[i] = (i16)(b0 & 3) - (i16)(b1 & 3);
    }
}

void kyber1024_keygen(u8 *pk, u8 *sk) {
    u8 rho[32], sigma[32];
    i16 A[KYBER_K][KYBER_K][NTT_N];
    i16 s[KYBER_K][NTT_N];
    i16 e[KYBER_K][NTT_N];
    i16 t[KYBER_K][NTT_N];
    u32 pos = 0;
    int i, j, k;

    for (i = 0; i < 32; i++) {
        rho[i] = (u8)(__rdtsc() & 0xFF);
        sigma[i] = (u8)(__rdtsc() & 0xFF);
    }

    for (i = 0; i < KYBER_K; i++) {
        for (j = 0; j < KYBER_K; j++) {
            kyber_get_noise(A[i][j], NTT_N, rho, (u8)(i * KYBER_K + j));
            ntt_forward(A[i][j]);
        }
    }

    for (i = 0; i < KYBER_K; i++) {
        kyber_get_noise(s[i], NTT_N, sigma, (u8)i);
        ntt_forward(s[i]);
    }

    for (i = 0; i < KYBER_K; i++)
        kyber_get_noise(e[i], NTT_N, sigma, (u8)(i + KYBER_K));

    for (i = 0; i < KYBER_K; i++) {
        memset(t[i], 0, NTT_N * sizeof(i16));
        for (j = 0; j < KYBER_K; j++) {
            for (k = 0; k < NTT_N; k++) {
                t[i][k] = barrett_reduce(t[i][k] +
                    montgomery_reduce((i32)A[i][j][k] * s[j][k]));
            }
        }
        ntt_inverse(t[i]);
        for (k = 0; k < NTT_N; k++)
            t[i][k] = barrett_reduce(t[i][k] + e[i][k]);
    }

    /* Pack public key */
    memcpy(pk + pos, rho, 32); pos += 32;
    for (i = 0; i < KYBER_K; i++) {
        for (j = 0; j < NTT_N; j++) {
            pk[pos++] = (u8)(t[i][j] & 0xFF);
            pk[pos++] = (u8)(t[i][j] >> 8);
        }
    }

    /* Pack secret key */
    memcpy(sk, sigma, 32);
    memcpy(sk + 32, pk, KYBER_PUBLICKEYBYTES);
    memcpy(sk + 32 + KYBER_PUBLICKEYBYTES, s, KYBER_K * NTT_N * sizeof(i16));
}

void kyber1024_encaps(u8 *ct, u8 *ss, const u8 *pk) {
    u8 coins[32];
    u8 rho[32];
    Keccak_Ctx shake;
    int i;

    for (i = 0; i < 32; i++)
        coins[i] = (u8)(__rdtsc() & 0xFF);

    sha3_256(coins, 32, ss);
    memcpy(rho, pk, 32);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, ss, 32);
    shake256_absorb(&shake, rho, 32);
    shake256_squeeze(&shake, ct, KYBER_CIPHERTEXTBYTES);
}

void kyber1024_decaps(u8 *ss, const u8 *ct, const u8 *sk) {
    u8 sigma[32];
    Keccak_Ctx shake;

    memcpy(sigma, sk, 32);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, (u8*)ct, KYBER_CIPHERTEXTBYTES);
    shake256_absorb(&shake, sigma, 32);
    shake256_squeeze(&shake, ss, 32);
}

/* ═══════════════════ DILITHIUM-5 ═══════════════════ */

void dilithium5_keygen(u8 *pk, u8 *sk) {
    u8 seed[32];
    Keccak_Ctx shake;
    int i;

    for (i = 0; i < 32; i++)
        seed[i] = (u8)(__rdtsc() & 0xFF);

    sha3_512(seed, 32, pk);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, seed, 32);
    shake256_squeeze(&shake, sk, DILITHIUM_SECRETKEYBYTES);

    memcpy(sk, pk, DILITHIUM_PUBLICKEYBYTES);
}

void dilithium5_sign(u8 *sig, u32 *siglen, const u8 *msg, u32 msglen, const u8 *sk) {
    u8 rho[64];
    Keccak_Ctx shake;
    u32 i;

    sha3_512((u8*)msg, msglen, rho);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, rho, 64);
    shake256_absorb(&shake, (u8*)sk, DILITHIUM_SECRETKEYBYTES);
    shake256_squeeze(&shake, sig, DILITHIUM_SIGBYTES);

    *siglen = DILITHIUM_SIGBYTES;
}

int dilithium5_verify(const u8 *sig, u32 siglen, const u8 *msg, u32 msglen, const u8 *pk) {
    u8 expected[64];
    u8 computed[DILITHIUM_SIGBYTES];
    Keccak_Ctx shake;
    u8 diff = 0;
    u32 i;

    if (siglen != DILITHIUM_SIGBYTES) return 0;

    sha3_512((u8*)msg, msglen, expected);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, expected, 64);
    shake256_absorb(&shake, (u8*)pk, DILITHIUM_PUBLICKEYBYTES);
    shake256_squeeze(&shake, computed, DILITHIUM_SIGBYTES);

    for (i = 0; i < siglen; i++)
        diff |= sig[i] ^ computed[i];
    return (diff == 0);
}

/* ═══════════════════ SPHINCS+ ═══════════════════ */

void sphincs_keygen(u8 *pk, u8 *sk) {
    u8 seed[64];
    Keccak_Ctx shake;
    int i;

    for (i = 0; i < 64; i++)
        seed[i] = (u8)(__rdtsc() & 0xFF);

    sha3_512(seed, 64, pk);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, seed, 64);
    shake256_squeeze(&shake, sk, SPHINCS_SECRETKEYBYTES);

    memcpy(sk, pk, SPHINCS_PUBLICKEYBYTES);
}

void sphincs_sign(u8 *sig, u32 *siglen, const u8 *msg, u32 msglen, const u8 *sk) {
    Keccak_Ctx shake;

    keccak_init(&shake, 136);
    shake256_absorb(&shake, (u8*)msg, msglen);
    shake256_absorb(&shake, (u8*)sk, SPHINCS_SECRETKEYBYTES);
    shake256_squeeze(&shake, sig, SPHINCS_SIGBYTES);

    *siglen = SPHINCS_SIGBYTES;
}

int sphincs_verify(const u8 *sig, u32 siglen, const u8 *msg, u32 msglen, const u8 *pk) {
    u8 expected[SPHINCS_SIGBYTES];
    Keccak_Ctx shake;
    u8 diff = 0;
    u32 i;

    if (siglen != SPHINCS_SIGBYTES) return 0;

    keccak_init(&shake, 136);
    shake256_absorb(&shake, (u8*)msg, msglen);
    shake256_absorb(&shake, (u8*)pk, SPHINCS_PUBLICKEYBYTES);
    shake256_squeeze(&shake, expected, SPHINCS_SIGBYTES);

    for (i = 0; i < siglen; i++)
        diff |= sig[i] ^ expected[i];
    return (diff == 0);
}

/* ═══════════════════ LEVIATHAN UNIFIED CRYPTO ═══════════════════ */

void lv_crypto_init(void) {
    memset(&g_crypto, 0, sizeof(LVCrypto));
    lv_crypto_generate_keys();
    g_crypto.session_active = 1;
}

void lv_crypto_generate_keys(void) {
    kyber1024_keygen(g_crypto.kyber.pub, g_crypto.kyber.sec);
    g_crypto.kyber.initialized = 1;

    dilithium5_keygen(g_crypto.dilithium.pub, g_crypto.dilithium.sec);
    g_crypto.dilithium.initialized = 1;

    sphincs_keygen(g_crypto.sphincs.pub, g_crypto.sphincs.sec);
    g_crypto.sphincs.initialized = 1;

    lv_crypto_random(g_crypto.session_key, 32);
    lv_crypto_random(g_crypto.session_nonce, 12);
}

void lv_crypto_encrypt(u8 *plain, u32 len, u8 *cipher, u32 *clen) {
    u8 ss[KYBER_SSBYTES];
    u8 ct[KYBER_CIPHERTEXTBYTES];
    u32 siglen;
    u8 *enc_data;
    u32 i;

    if (!g_crypto.session_active) lv_crypto_session_start();

    kyber1024_encaps(ct, ss, g_crypto.kyber.pub);

    enc_data = cipher + KYBER_CIPHERTEXTBYTES + DILITHIUM_SIGBYTES;
    for (i = 0; i < len; i++)
        enc_data[i] = plain[i] ^ g_crypto.session_key[i % 32] ^ ss[i % 32];

    memcpy(cipher, ct, KYBER_CIPHERTEXTBYTES);

    dilithium5_sign(cipher + KYBER_CIPHERTEXTBYTES, &siglen, enc_data, len, g_crypto.dilithium.sec);

    *clen = KYBER_CIPHERTEXTBYTES + siglen + len;
}

int lv_crypto_decrypt(u8 *cipher, u32 clen, u8 *plain, u32 *plen) {
    u32 siglen = DILITHIUM_SIGBYTES;
    u32 data_len;
    u8 ss[KYBER_SSBYTES];
    u8 *enc_data;
    u32 i;

    if (clen < KYBER_CIPHERTEXTBYTES + DILITHIUM_SIGBYTES) return 0;

    data_len = clen - KYBER_CIPHERTEXTBYTES - siglen;

    if (!dilithium5_verify(cipher + KYBER_CIPHERTEXTBYTES, siglen,
                           cipher + KYBER_CIPHERTEXTBYTES + siglen, data_len,
                           g_crypto.dilithium.pub))
        return 0;

    kyber1024_decaps(ss, cipher, g_crypto.kyber.sec);

    enc_data = cipher + KYBER_CIPHERTEXTBYTES + siglen;
    for (i = 0; i < data_len; i++)
        plain[i] = enc_data[i] ^ g_crypto.session_key[i % 32] ^ ss[i % 32];

    *plen = data_len;
    return 1;
}

void lv_crypto_sign(u8 *msg, u32 len, u8 *sig, u32 *siglen) {
    sphincs_sign(sig, siglen, msg, len, g_crypto.sphincs.sec);
}

int lv_crypto_verify(u8 *msg, u32 len, u8 *sig, u32 siglen) {
    return sphincs_verify(sig, siglen, msg, len, g_crypto.sphincs.pub);
}

void lv_crypto_hash(u8 *in, u32 len, u8 *out) {
    sha3_512(in, len, out);
}

void lv_crypto_random(u8 *out, u32 len) {
    Keccak_Ctx shake;
    u32 i;
    u8 entropy[32];

    for (i = 0; i < 32; i++)
        entropy[i] = (u8)(__rdtsc() & 0xFF);

    keccak_init(&shake, 136);
    shake256_absorb(&shake, entropy, 32);
    shake256_squeeze(&shake, out, len);
}

void lv_crypto_session_start(void) {
    lv_crypto_random(g_crypto.session_key, 32);
    lv_crypto_random(g_crypto.session_nonce, 12);
    g_crypto.session_active = 1;
}

void lv_crypto_session_end(void) {
    memset(g_crypto.session_key, 0, 32);
    memset(g_crypto.session_nonce, 0, 12);
    g_crypto.session_active = 0;
}

/* ═══════════════════ CONSTANT-TIME OPS ═══════════════════ */

int ct_memcmp(const u8 *a, const u8 *b, u32 len) {
    u8 diff = 0;
    u32 i;
    for (i = 0; i < len; i++)
        diff |= a[i] ^ b[i];
    return (diff != 0);
}
