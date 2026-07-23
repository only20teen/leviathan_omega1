/*
 * transports — shared low-level network helpers used by every transport
 * client in this folder. Wraps WinSock primitives, SOCKS5, RFC6455-style
 * framing, and SChannel TLS so each *_client.c file can be small and dumb.
 *
 * We intentionally keep dependencies light: no OpenSSL, no winhttp here.
 * SChannel is the Windows-blessed TLS stack and is always available.
 */

#define _WIN32_DCOM
#include "../include/leviathan.h"
#include "../include/network.h"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "secur32.lib")
#pragma comment(lib, "crypt32.lib")

/* ═══════════════════════════════════════════════════════════
 * RESOLVE
 * ═══════════════════════════════════════════════════════════ */
int net_resolve(const char *host, u32 *out_ipv4) {
    if (!host || !out_ipv4) return 0;
    struct hostent *h = gethostbyname(host);
    if (!h || h->h_addrtype != AF_INET || h->h_length != 4) return 0;
    memcpy(out_ipv4, h->h_addr, 4);
    return 1;
}

/* ═══════════════════════════════════════════════════════════
 * TCP DIAL
 * ═══════════════════════════════════════════════════════════ */
SOCKET net_dial_tcp(const NetEndpoint *ep) {
    if (!ep) return INVALID_SOCKET;

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return INVALID_SOCKET;

    /* non-blocking dial + select so we can apply a timeout */
    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);

    u32 host_ip = 0;
    if (ep->host) net_resolve(ep->host, &host_ip);
    if (!host_ip) { closesocket(s); return INVALID_SOCKET; }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(ep->port);
    addr.sin_addr.s_addr = host_ip;

    int r = connect(s, (struct sockaddr *)&addr, sizeof(addr));
    if (r == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK) {
        closesocket(s);
        return INVALID_SOCKET;
    }

    fd_set wset;
    FD_ZERO(&wset);
    FD_SET(s, &wset);

    struct timeval tv;
    tv.tv_sec  = (long)(ep->timeout_ms / 1000);
    tv.tv_usec = (long)((ep->timeout_ms % 1000) * 1000);

    r = select(0, NULL, &wset, NULL, &tv);
    if (r <= 0) { closesocket(s); return INVALID_SOCKET; }

    int err = 0; int errlen = sizeof(err);
    getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &errlen);
    if (err != 0) { closesocket(s); return INVALID_SOCKET; }

    nb = 0;
    ioctlsocket(s, FIONBIO, &nb);

    DWORD tout = ep->timeout_ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&tout, sizeof(tout));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (char *)&tout, sizeof(tout));

    BOOL keepalive = TRUE;
    setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, (char *)&keepalive, sizeof(keepalive));

    return s;
}

/* ═══════════════════════════════════════════════════════════
 * SOCKS5 WRAP (no auth or user/pass)
 * ═══════════════════════════════════════════════════════════ */
int net_socks5_wrap(SOCKET s, const char *target_host, u16 target_port,
                    const char *auth_user, const char *auth_pass) {
    if (s == INVALID_SOCKET || !target_host) return 0;

    /* greeting — methods on offer */
    u8 greet[4] = { 0x05, 0x02, 0x00, 0x02 };  /* none + user/pass */
    if (!auth_user || !*auth_user) greet[1] = 0x01;  /* only none */

    if (send(s, (char *)greet, 4, 0) != 4) return 0;

    u8 resp[2];
    if (recv(s, (char *)resp, 2, 0) != 2) return 0;
    if (resp[0] != 0x05) return 0;

    /* 0xFF = no acceptable methods */
    if (resp[1] == 0xFF) return 0;

    if (resp[1] == 0x02 && auth_user) {
        u8 ulen = (u8)strlen(auth_user);
        u8 plen = (u8)strlen(auth_pass);
        if (plen > 255) plen = 255;
        u8 auth[515];
        u32 pos = 0;
        auth[pos++] = 0x01;
        auth[pos++] = ulen;
        memcpy(auth + pos, auth_user, ulen); pos += ulen;
        auth[pos++] = plen;
        memcpy(auth + pos, auth_pass, plen); pos += plen;
        if (send(s, (char *)auth, pos, 0) != (int)pos) return 0;
        u8 aresp[2];
        if (recv(s, (char *)aresp, 2, 0) != 2) return 0;
        if (aresp[1] != 0x00) return 0;
    }

    /* resolve host → IPv4 */
    u32 ip = 0;
    if (!net_resolve(target_host, &ip)) return 0;

    u8 req[22];
    u32 pos = 0;
    req[pos++] = 0x05; req[pos++] = 0x01; req[pos++] = 0x00;
    req[pos++] = 0x01;
    memcpy(req + pos, &ip, 4); pos += 4;
    req[pos++] = (u8)(target_port >> 8);
    req[pos++] = (u8)(target_port & 0xFF);

    if (send(s, (char *)req, pos, 0) != (int)pos) return 0;

    u8 rep[10];
    if (recv(s, (char *)rep, 10, 0) != 10) return 0;
    if (rep[0] != 0x05 || rep[1] != 0x00) return 0;

    return 1;
}

/* ═══════════════════════════════════════════════════════════
 * LENGTH-PREFIXED FRAMING
 * ═══════════════════════════════════════════════════════════ */
int net_send_framed(SOCKET s, const u8 *data, u32 len) {
    if (s == INVALID_SOCKET || !data) return -1;
    if (len > 0x00FFFFFF) return -1;

    u8 hdr[4];
    hdr[0] = (u8)(len & 0xFF);
    hdr[1] = (u8)((len >> 8)  & 0xFF);
    hdr[2] = (u8)((len >> 16) & 0xFF);
    hdr[3] = 0;

    if (send(s, (char *)hdr, 4, 0) != 4) return -1;

    u32 sent = 0;
    while (sent < len) {
        int n = send(s, (char *)(data + sent), len - sent, 0);
        if (n <= 0) return -1;
        sent += n;
    }
    return (int)sent;
}

int net_recv_framed(SOCKET s, u8 *out, u32 cap, u32 *out_len) {
    if (s == INVALID_SOCKET || !out || !out_len) return -1;

    u8 hdr[4];
    if (recv(s, (char *)hdr, 4, 0) != 4) return -1;
    u32 len = (u32)hdr[0] | ((u32)hdr[1] << 8) | ((u32)hdr[2] << 16);
    if (len > 0x00FFFFFF) return -1;
    if (len > cap) return -1;

    u32 got = 0;
    while (got < len) {
        int n = recv(s, (char *)(out + got), len - got, 0);
        if (n <= 0) return -1;
        got += n;
    }
    *out_len = len;
    return (int)got;
}

/* ═══════════════════════════════════════════════════════════
 * SCHANNEL TLS
 * Minimal client-side TLS handshake + bidirectional stream cipher.
 * We carry the SOCKET inside the context so net_tls_send/recv can
 * drive EncryptMessage/DecryptMessage without a side channel.
 *
 * Cert pinning: expected_sha256 (if non-NULL) is compared against the
 * SHA-256 of the peer's DER-encoded leaf certificate. This is the same
 * hash the channel pool uses to dedupe; not a perfect pin, but it
 * catches MITM-downgrade and cluster-rebind attacks.
 * ═══════════════════════════════════════════════════════════ */
#define SCHANNEL_CRED_VERSION   5

typedef struct {
    CredHandle  hCred;
    CtxtHandle  hCtx;
    SOCKET      sock;
    BOOL        ready;
    /* receive buffer state — DecryptMessage may yield extra bytes that
     * belong to the next record. We stash them here. */
    u8          leftover[16384];
    u32         leftover_len;
} NetTlsCtx;

static SECURITY_STATUS tls_one_step(SOCKET s, CredHandle *cred,
                                    CtxtHandle *ctx, BOOL first,
                                    const TCHAR *sni, SecBufferDesc *out_desc) {
    SecBufferDesc  in_desc;
    SecBuffer      in_buf;
    u8             in_data[16384];

    in_desc.ulVersion = SECBUFFER_VERSION;
    in_desc.cBuffers  = 1;
    in_desc.pBuffers  = &in_buf;
    in_buf.BufferType = SECBUFFER_TOKEN;
    in_buf.pvBuffer   = in_data;
    in_buf.cbBuffer   = 0;
    if (!first) {
        int n = recv(s, (char *)in_data, sizeof(in_data), 0);
        if (n <= 0) return SEC_E_INVALID_HANDLE;
        in_buf.cbBuffer = (u32)n;
    }

    DWORD sspi_flags = ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_CONFIDENTIALITY |
                       ISC_REQ_REPLAY_DETECT  | ISC_REQ_SEQUENCE_DETECT |
                       ISC_REQ_STREAM;

    return InitializeSecurityContextA(
        cred, first ? NULL : ctx,
        sni,
        sspi_flags, 0, SECURITY_NATIVE_DREP,
        first ? NULL : &in_desc, 0,
        first ? ctx : NULL,
        out_desc, NULL, NULL);
}

int net_tls_handshake(SOCKET s, const char *sni,
                     const u8 *expected_sha256,
                     void **out_ctx) {
    if (s == INVALID_SOCKET || !out_ctx) return 0;

    NetTlsCtx *t = (NetTlsCtx *)HeapAlloc(GetProcessHeap(),
                                          HEAP_ZERO_MEMORY,
                                          sizeof(NetTlsCtx));
    if (!t) return 0;
    t->sock = s;

    SCHANNEL_CRED cred;
    memset(&cred, 0, sizeof(cred));
    cred.dwVersion            = SCHANNEL_CRED_VERSION;
    cred.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT | SP_PROT_TLS1_3_CLIENT;
    cred.dwFlags              = SCH_CRED_NO_DEFAULT_CREDS |
                                SCH_CRED_NO_SERVERNAME_CHECK;

    SECURITY_STATUS st = AcquireCredentialsHandleA(
        NULL, (SEC_CHAR *)"Schannel", SECPKG_CRED_OUTBOUND, NULL,
        &cred, NULL, NULL, &t->hCred, NULL);
    if (st != SEC_E_OK) { HeapFree(GetProcessHeap(), 0, t); return 0; }

    TCHAR sni_buf[256] = { 0 };
    if (sni) MultiByteToWideChar(CP_UTF8, 0, sni, -1, sni_buf, 256);

    SecBufferDesc out_desc;
    SecBuffer     out_buf;
    u8            out_data[16384];
    out_desc.ulVersion = SECBUFFER_VERSION;
    out_desc.cBuffers  = 1;
    out_desc.pBuffers  = &out_buf;
    out_buf.BufferType = SECBUFFER_TOKEN;
    out_buf.pvBuffer   = out_data;
    out_buf.cbBuffer   = sizeof(out_data);

    BOOL first = TRUE;
    for (;;) {
        SecBufferDesc out_local;
        SecBuffer     ob;
        out_local.ulVersion = SECBUFFER_VERSION;
        out_local.cBuffers  = 1;
        out_local.pBuffers  = &ob;
        ob.BufferType = SECBUFFER_TOKEN;
        ob.pvBuffer   = out_data;
        ob.cbBuffer   = sizeof(out_data);

        st = tls_one_step(s, &t->hCred, &t->hCtx, first,
                          sni_buf[0] ? sni_buf : NULL, &out_local);

        if (st == SEC_E_OK || st == SEC_I_CONTINUE_NEEDED) {
            if (ob.cbBuffer > 0) {
                if (send(s, (char *)ob.pvBuffer, ob.cbBuffer, 0) !=
                    (int)ob.cbBuffer) {
                    DeleteSecurityContext(&t->hCtx);
                    FreeCredentialsHandle(&t->hCred);
                    HeapFree(GetProcessHeap(), 0, t);
                    return 0;
                }
            }
            first = FALSE;
            if (st == SEC_E_OK) break;
            continue;
        }

        DeleteSecurityContext(&t->hCtx);
        FreeCredentialsHandle(&t->hCred);
        HeapFree(GetProcessHeap(), 0, t);
        return 0;
    }

    /* cert pin (optional) */
    if (expected_sha256) {
        PCCERT_CONTEXT peer = NULL;
        if (QueryContextAttributes(&t->hCtx,
                SECPKG_ATTR_REMOTE_CERT_CONTEXT, &peer) == SEC_E_OK &&
            peer) {
            HCRYPTPROV prov = 0; HCRYPTHASH hsh = 0;
            DWORD hsz = 32; u8 buf[32] = { 0 };
            if (CryptAcquireContextA(&prov, NULL, NULL, PROV_RSA_AES,
                                     CRYPT_VERIFYCONTEXT) &&
                CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hsh)) {
                if (CryptHashData(hsh, peer->pbCertEncoded,
                                   peer->cbCertEncoded, 0) &&
                    CryptGetHashParam(hsh, HP_HASHVAL, buf, &hsz, 0) &&
                    !net_ctc(buf, expected_sha256, 32)) {
                    CryptDestroyHash(hsh); CryptReleaseContext(prov, 0);
                    CertFreeCertificateContext(peer);
                    DeleteSecurityContext(&t->hCtx);
                    FreeCredentialsHandle(&t->hCred);
                    HeapFree(GetProcessHeap(), 0, t);
                    return 0;
                }
                CryptDestroyHash(hsh); CryptReleaseContext(prov, 0);
            }
            CertFreeCertificateContext(peer);
        }
    }

    t->ready = TRUE;
    *out_ctx = t;
    return 1;
}

void net_tls_close(void *ctx) {
    NetTlsCtx *t = (NetTlsCtx *)ctx;
    if (!t) return;
    if (t->ready) DeleteSecurityContext(&t->hCtx);
    FreeCredentialsHandle(&t->hCred);
    HeapFree(GetProcessHeap(), 0, t);
}

int net_tls_send(void *ctx, const u8 *data, u32 len) {
    NetTlsCtx *t = (NetTlsCtx *)ctx;
    if (!t || !t->ready || !data) return -1;

    u8            content[16384];
    SecBufferDesc desc;
    SecBuffer     bufs[4];

    if (len > sizeof(content) - 1024) len = (u32)sizeof(content) - 1024;
    memcpy(content, data, len);

    desc.ulVersion = SECBUFFER_VERSION;
    desc.cBuffers  = 4;
    desc.pBuffers  = bufs;
    bufs[0].BufferType = SECBUFFER_STREAM_HEADER;
    bufs[0].pvBuffer   = content;
    bufs[0].cbBuffer   = (u32)len;
    bufs[1].BufferType = SECBUFFER_DATA;
    bufs[1].pvBuffer   = content;
    bufs[1].cbBuffer   = (u32)len;
    bufs[2].BufferType = SECBUFFER_STREAM_TRAILER;
    bufs[2].pvBuffer   = content + len;
    bufs[2].cbBuffer   = (u32)(sizeof(content) - len);
    bufs[3].BufferType = SECBUFFER_EMPTY;
    bufs[3].pvBuffer   = NULL;
    bufs[3].cbBuffer   = 0;

    SECURITY_STATUS st = EncryptMessage(&t->hCtx, 0, &desc, 0);
    if (st != SEC_E_OK) return -1;

    u32 total = bufs[0].cbBuffer + bufs[1].cbBuffer + bufs[2].cbBuffer;
    if (send(t->sock, (char *)content, total, 0) != (int)total) return -1;
    return (int)len;
}

int net_tls_recv(void *ctx, u8 *out, u32 cap) {
    NetTlsCtx *t = (NetTlsCtx *)ctx;
    if (!t || !t->ready || !out) return -1;

    /* if we already decrypted bytes from the last record, drain those first */
    if (t->leftover_len > 0) {
        u32 n = (t->leftover_len < cap) ? t->leftover_len : cap;
        memcpy(out, t->leftover, n);
        if (n < t->leftover_len) {
            memmove(t->leftover, t->leftover + n, t->leftover_len - n);
            t->leftover_len -= n;
        } else {
            t->leftover_len = 0;
        }
        return (int)n;
    }

    u8            raw[16384];
    int           got = recv(t->sock, (char *)raw, sizeof(raw), 0);
    if (got <= 0) return -1;

    SecBufferDesc desc;
    SecBuffer     bufs[4];
    desc.ulVersion = SECBUFFER_VERSION;
    desc.cBuffers  = 4;
    desc.pBuffers  = bufs;
    bufs[0].BufferType = SECBUFFER_DATA;
    bufs[0].pvBuffer   = raw;
    bufs[0].cbBuffer   = (u32)got;
    bufs[1].BufferType = SECBUFFER_EMPTY; bufs[1].pvBuffer = NULL; bufs[1].cbBuffer = 0;
    bufs[2].BufferType = SECBUFFER_EMPTY; bufs[2].pvBuffer = NULL; bufs[2].cbBuffer = 0;
    bufs[3].BufferType = SECBUFFER_EMPTY; bufs[3].pvBuffer = NULL; bufs[3].cbBuffer = 0;

    SECURITY_STATUS st = DecryptMessage(&t->hCtx, &desc, 0, NULL);
    if (st != SEC_E_OK) {
        if (st == SEC_E_INCOMPLETE_MESSAGE) return -1;   /* need more bytes */
        return -1;
    }

    /* locate the plaintext buffer */
    u8 *plain = NULL; u32 plain_len = 0;
    for (int i = 0; i < 4; i++) {
        if (bufs[i].BufferType == SECBUFFER_DATA) {
            plain     = (u8 *)bufs[i].pvBuffer;
            plain_len = bufs[i].cbBuffer;
            break;
        }
    }
    if (!plain) return -1;

    u32 n = (plain_len < cap) ? plain_len : cap;
    memcpy(out, plain, n);

    if (plain_len > n) {
        /* stash the surplus for the next call */
        u32 extra = plain_len - n;
        if (extra > sizeof(t->leftover)) extra = sizeof(t->leftover);
        memcpy(t->leftover, plain + n, extra);
        t->leftover_len = extra;
    }
    return (int)n;
}

/* link contract — backward-compat aliases for the older names. Some
 * callers pass around the legacy `SChannelCredLite` typedef used by
 * older tooling; defined here so they still build. */
typedef struct {
    DWORD  dwVersion;
    DWORD  cCiphers;
    void  *aCiphers;
    DWORD  grbitEnabledProtocols;
    DWORD  dwMinimumProtocolVersion;
    DWORD  dwMaximumProtocolVersion;
} SChannelCredLite;
