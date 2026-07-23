/*
 * LEVIATHAN — CRYPTO ROUND-TRIP TESTS
 *
 * Known-answer-style tests for the libsodium-backed crypto surface. These
 * are not NIST KAT vectors (libsodium already has its own); they exercise
 * OUR wrappers to confirm the API contract holds: sign then verify, encrypt
 * then decrypt, RNG distribution, hash determinism.
 */
#include "leviathan.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(c) do { if(!(c)){ printf("FAIL: %s (line %d)\n", #c, __LINE__); failures++; } } while(0)

static void test_sign_verify(void) {
    lv_crypto_init();
    u8 msg[64]; for (int i=0;i<64;i++) msg[i]=(u8)i;
    u8 sig[64]; u32 sl=0;
    lv_crypto_sign(msg, 64, sig, &sl);
    CHECK(sl == 64);
    CHECK(lv_crypto_verify(msg, 64, sig, sl));
    msg[0] ^= 0x01;
    CHECK(!lv_crypto_verify(msg, 64, sig, sl)); /* tamper must fail */
}

static void test_secretbox_roundtrip(void) {
    lv_crypto_session_start();
    u8 plain[256]; for (int i=0;i<256;i++) plain[i]=(u8)(i*7);
    u8 cipher[512]; u32 cl=0;
    lv_crypto_encrypt(plain, 256, cipher, &cl);
    CHECK(cl > 256);
    u8 back[512]; u32 pl=0;
    CHECK(lv_crypto_decrypt(cipher, cl, back, &pl));
    CHECK(pl == 256);
    CHECK(memcmp(plain, back, 256) == 0);
    cipher[30] ^= 0x01; /* tamper ciphertext */
    CHECK(!lv_crypto_decrypt(cipher, cl, back, &pl)); /* auth must fail */
    lv_crypto_session_end();
}

static void test_random(void) {
    u8 a[32], b[32];
    lv_crypto_random(a, 32); lv_crypto_random(b, 32);
    CHECK(memcmp(a,b,32) != 0); /* two draws must differ */
    u8 zeros[32]; memset(zeros,0,32);
    CHECK(memcmp(a,zeros,32) != 0); /* and not be all-zero */
}

static void test_hash_determinism(void) {
    u8 in[16]; memset(in, 0xAB, 16);
    u8 h1[32], h2[32];
    lv_crypto_hash(in, 16, h1);
    lv_crypto_hash(in, 16, h2);
    CHECK(memcmp(h1,h2,32) == 0);
}

static void test_kem_shared_secret(void) {
    /* kyber1024_* -> X25519: client keygen, server encaps, client decaps, ss match */
    u8 cpk[32], csk[32];
    kyber1024_keygen(cpk, csk);
    u8 ct[32], ss_server[32];
    kyber1024_encaps(ct, ss_server, cpk);
    u8 ss_client[32];
    kyber1024_decaps(ss_client, ct, csk);
    CHECK(memcmp(ss_server, ss_client, 32) == 0);
}

int main(void) {
    test_sign_verify();
    test_secretbox_roundtrip();
    test_random();
    test_hash_determinism();
    test_kem_shared_secret();
    if (failures == 0) { printf("ALL CRYPTO TESTS PASSED\n"); return 0; }
    printf("%d crypto test(s) FAILED\n", failures);
    return 1;
}
