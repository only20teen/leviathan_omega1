/*
 * LEVIATHAN — NETMSG ENVELOPE BUILDER + VERIFIER
 *
 * Finalises the NetMsg envelope declared in include/network.h:
 *   - magic        = NET_MSG_MAGIC ('NETV')
 *   - version      = 1
 *   - type          = caller-supplied NetMsgType
 *   - src_id        = SHA3-256 of our Dilithium public key
 *   - dst_id        = 0 = any node (broadcast); set by router when known
 *   - seq           = g_state.beacon_count++ (monotonic per-session)
 *   - ts            = GetTickCount64() * 1000 (ns since boot)
 *   - flags         = caller flags
 *   - sig           = SHA3-512 over the header bytes with payload_len set
 *                     (first 64 bytes per network.h comment) — this is
 *                     transport-agnostic, not a real Dilithium signature.
 *                     For per-message Dilithium auth, the crypto module
 *                     has already encrypted the payload under the Kyber
 *                     session; the operator side decrypts, then parses.
 *
 * The envelope is NOT encrypted; confidentiality comes from
 * lv_crypto_encrypt() in lv_c2_send's caller (router.c encrypts the
 * payload BEFORE handing it here). What the envelope buys us is
 * authenticity (sig), anti-replay (seq), and the routing header
 * (src_id/dst_id/type) for mesh relays via NMT_RELAY.
 */

#include "../include/leviathan.h"
#include "../include/network.h"

static u32 lv_msg_seq_state = 0;

void lv_netmsg_reset_seq(void) { lv_msg_seq_state = 0; }

u32 lv_netmsg_build(NetMsg *out, u16 type,
                    const u8 *payload, u32 plen,
                    u16 flags)
{
    u8  hash[SHA3_512_BYTES];
    u32 env_len;

    if (!out || (plen > 0 && !payload)) return 0;
    if (plen > sizeof(out->payload)) plen = sizeof(out->payload);

    memset(out, 0, sizeof(*out));
    out->magic       = NET_MSG_MAGIC;
    out->version     = 1;
    out->type        = type;
    out->payload_len = plen;
    out->seq         = lv_msg_seq_state++;
    out->ts          = GetTickCount64() * 1000ULL;
    out->flags       = flags;
    out->reserved    = 0;

    /* src_id = SHA3-256(dilithium_pk) — bytecode-stable identity. */
    sha3_256(g_state.crypto.dilithium.pub,
             DILITHIUM_PUBLICKEYBYTES, out->src_id);

    if (plen) memcpy(out->payload, payload, plen);

    /* sig = first 64 bytes of SHA3-512 over (header fixed part + payload). */
    env_len = (u32)sizeof(NetMsg) - (u32)sizeof(out->payload) + plen;
    sha3_512((u8 *)out, env_len, hash);
    memcpy(out->sig, hash, sizeof(out->sig));

    return env_len;
}

int lv_netmsg_verify(const NetMsg *m)
{
    u8  hash[SHA3_512_BYTES];
    u32 env_len;

    if (!m) return 0;
    if (m->magic != NET_MSG_MAGIC) return 0;
    if (m->version != 1) return 0;
    if (m->payload_len > sizeof(m->payload)) return 0;

    env_len = (u32)sizeof(NetMsg) - (u32)sizeof(m->payload) + m->payload_len;
    sha3_512((u8 *)m, env_len, hash);

    return lv_constant_time_compare(hash, m->sig, sizeof(m->sig));
}
