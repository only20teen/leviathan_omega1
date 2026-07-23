/*
 * LEVIATHAN — LINUX MAIN ENTRY
 *
 * Honest, minimal entry point for the native build. The full Windows
 * DllMain/WinMain/shellcode_entry remains in core/main.c (guarded for _WIN32).
 * On Linux we bring the framework up, run a few ticks of the main loop, and
 * exit — enough to prove the build and exercise the crypto/network/role
 * subsystems without any Windows-only behavior.
 */
#ifndef _WIN32

#include "leviathan.h"
#include "platform.h"

#include <stdio.h>

int main(int argc, char **argv) {
    (void)argc; (void)argv;

    lv_plat_init();
    printf("[leviathan] init...\n");
    lv_init();

    printf("[leviathan] crypto self-test...\n");
    u8 msg[32] = "leviathan alive";
    u8 sig[64];
    u32 siglen = 0;
    lv_crypto_init();
    lv_crypto_sign(msg, sizeof msg, sig, &siglen);
    int ok = lv_crypto_verify(msg, sizeof msg, sig, siglen);
    printf("[leviathan] ed25519 sign/verify: %s\n", ok ? "OK" : "FAIL");

    printf("[leviathan] session box round-trip...\n");
    lv_crypto_session_start();
    u8 plain[64] = "the quick brown fox jumps over the lazy dog";
    u8 cipher[256];
    u32 clen = 0;
    lv_crypto_encrypt(plain, sizeof plain, cipher, &clen);
    u8 back[256];
    u32 plen = 0;
    int dec = lv_crypto_decrypt(cipher, clen, back, &plen);
    printf("[leviathan] secretbox decrypt: %s (plen=%u)\n", dec ? "OK" : "FAIL", plen);

    printf("[leviathan] main loop (3 ticks)...\n");
    for (int i = 0; i < 3; i++) {
        lv_main_loop();
        lv_plat_sleep_ms(50);
    }

    printf("[leviathan] shutting down.\n");
    lv_crypto_session_end();
    return ok && dec ? 0 : 1;
}

#endif /* _WIN32 */
