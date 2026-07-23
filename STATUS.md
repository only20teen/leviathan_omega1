# STATUS — per-module implementation table

The rule: **no file ships unless it compiles, runs, and has a test or a
`[PLANNED]` tag.** Legend:

- `OK` — compiles clean (`-Wall -Wextra`), in the build, has or is exercised by a test.
- `STUB` — compiles, in the build, but behavior is minimal/no-op (documented).
- `EXCLUDED` — in `_excluded/` (original paths preserved), NOT in the build; references missing struct fields/types or is WIN32-only/decorative.
- `DELETED` — removed in Phase 0 (pure decoration).

## Tree (folder-reduced)

```
leviathan_omega1/
├── include/      # leviathan.h, platform.h, crypto.h, c2_puremath.h, roles.h, ...
├── core/         # crypto, bootstrap_linux, globals_linux, main_linux, platform_linux, crypto_abyss
├── ai/           # ai_main, autoencoder, lstm, transformer, gan_traffic, training/, world_models/, federated_poisoning
├── roles/        # 24 role modules
├── network/      # c2_* (8 channels), stego_main, prop_main
├── exploits/     # srop
├── tests/        # test_crypto
└── _excluded/    # ~140 BROKEN-PENDING / WIN32-ONLY / decorative files (quarantined, not compiled)
```

## Core / platform

| module | status | note |
|---|---|---|
| core/crypto.c | OK | libsodium-backed; tested in tests/test_crypto.c |
| core/bootstrap_linux.c | OK | lv_init / lv_main_loop |
| core/globals_linux.c | OK | g_state, g_crypto defs |
| core/main_linux.c | OK | exe entry, self-test |
| core/platform_linux.c | OK | HAL: sleep/clock/RNG/socket (was platform/linux.c) |
| core/crypto_abyss.c | OK | pre-OS UEFI stub; PHYS_TO_VIRT/__writemsr stubbed on hosted Linux (was crypto/crypto_main.c) |
| _excluded/core/main.c | EXCLUDED | WIN32-ONLY — DllMain/WinMain/shellcode |
| _excluded/core/stealth.c | EXCLUDED | WIN32-ONLY — ETW/AMSI/PE spoof |
| _excluded/core/memory.c | EXCLUDED | WIN32-ONLY — PEB/VAD/DLL hide |
| _excluded/core/anti_detect.c | EXCLUDED | WIN32-ONLY — anti-analysis |
| platform/win32.c | PLANNED | win32 HAL (unblocks the WIN32-ONLY set) |

## Crypto

| module | status | note |
|---|---|---|
| Kyber (legacy API) | OK | X25519 wrapper, KEM test passes |
| Dilithium/SPHINCS (legacy API) | OK | Ed25519 wrapper, sign/verify test passes |
| lv_crypto secretbox | OK | XSalsa20-Poly1305, round-trip + tamper tests pass |
| Post-quantum (liboqs) | PLANNED | optional, see THREAT_MODEL |

## Network / C2 / transports

| module | status | note |
|---|---|---|
| network/c2_* (8 channels) | OK | in build (was c2_channels/) |
| network/stego_main.c | OK | in build (was stego/) |
| network/prop_main.c | OK | in build (was propagation/) |
| _excluded/network/net_main.c | EXCLUDED | BROKEN-PENDING — SOCKET typedef, broken structs |
| _excluded/network/dga.c | EXCLUDED | BROKEN-PENDING — Keccak streaming + struct refs |
| _excluded/network/transports/* | EXCLUDED | BROKEN-PENDING — 17 transport stubs |

## AI / AI-parasite / roles

| module | status | note |
|---|---|---|
| ai/ai_main.c | OK | in build |
| ai/autoencoder.c ai/lstm.c ai/transformer.c ai/gan_traffic.c | OK | in build (lstm: forward decl + type-pun + context-OOB fixed in PR #6) |
| ai/training/* (2) | OK | in build |
| ai/world_models/* (5) | OK | in build (latent_dynamics: g_ld.z over-read fixed in PR #8) |
| ai/federated_poisoning.c | OK | in build (was ai_parasite/) |
| _excluded/ai/* (~25) | EXCLUDED | BROKEN-PENDING — struct-field drift |
| _excluded/ai_parasite/* (rest) | EXCLUDED | BROKEN-PENDING — api_key_harvesting, gpu_parasitism, etc. |
| roles/* (24) | OK | in build (win32 time/heap calls routed through HAL in PR #4) |
| _excluded/roles/* (rest) | EXCLUDED | BROKEN-PENDING — role stubs referencing missing types |

## Exploits / persistence / evasion / fileless

| module | status | note |
|---|---|---|
| exploits/srop.c | OK | in build (getauxval/rsp-clobber fixed in PR #9; was exploits/memory_corruption/srop.c) |
| _excluded/exploits/memory_corruption/* (rest) | EXCLUDED | WIN32-ONLY — heap_spray, jop, rop_chain, uaf |
| _excluded/exploits/windows_kernel/* | EXCLUDED | WIN32-ONLY — hal/ntqsi/null_page/token |
| _excluded/exploits/{linux,android,ios}/* | EXCLUDED | BROKEN-PENDING — LLM fluff, to be replaced with real version-gated PoCs or removed |
| _excluded/persist/* | EXCLUDED | BROKEN-PENDING |
| _excluded/evade/* | EXCLUDED | BROKEN-PENDING — comment-as-function stubs |
| _excluded/fileless/* | EXCLUDED | WIN32-ONLY — registry/com/regsvr/wmi |
| _excluded/injection/* _excluded/lotl/* | EXCLUDED | BROKEN-PENDING |

## Deleted (Phase 0) — pure decoration, removed from tree

quantum_foam, void, consciousness, multiverse, dimensional, metaphysical,
darkmath, biological, chemical, satellite, space_systems, astronomical,
geological, lithography, silicon_purity, time_manipulation, levicoin,
swarm_spirituality, memetic, societal, and ~17 more exotic dirs. Plus the
2.4 MB `chat_context.txt` from repo root.

## Counts

- OK / in-build: 54 (across 6 dirs: core, ai, roles, network, exploits, tests)
- EXCLUDED (quarantined under `_excluded/`): ~140
- DELETED: ~1,400 files (Phase 0)

## Folder reduction (this phase)

24 top-level dirs → 6 build dirs + `include/` + `tests/` + `_excluded/`.
Single-file stub dirs (bootstrap, builder, c2_channels, cross_platform,
crypto, evade, fileless, injection, lotl, persist, platform, propagation,
stego, anti_forensics, ai_parasite) collapsed into core/ / network/ / ai/
or quarantined under `_excluded/`.
