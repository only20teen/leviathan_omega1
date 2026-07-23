# STATUS — per-module implementation table

The rule: **no file ships unless it compiles, runs, and has a test or a
`[PLANNED]` tag.** Legend:

- `OK` — compiles clean (`-Wall -Wextra`), in the build, has or is exercised by a test.
- `STUB` — compiles, in the build, but behavior is minimal/no-op (documented).
- `BROKEN-PENDING` — in the tree but NOT in the build; references missing struct fields/types.
- `WIN32-ONLY` — Windows-only; guarded by `#ifdef _WIN32`, excluded from Linux build, awaiting win32 HAL.
- `DELETED` — removed in Phase 0 (pure decoration).

## Core / platform

| module | status | note |
|---|---|---|
| core/crypto.c | OK | libsodium-backed; tested in tests/test_crypto.c |
| core/bootstrap_linux.c | OK | lv_init / lv_main_loop |
| core/globals_linux.c | OK | g_state, g_crypto defs |
| core/main_linux.c | OK | exe entry, self-test |
| core/main.c | WIN32-ONLY | DllMain/WinMain/shellcode |
| core/stealth.c | WIN32-ONLY | ETW/AMSI/PE spoof |
| core/memory.c | WIN32-ONLY | PEB/VAD/DLL hide |
| core/anti_detect.c | WIN32-ONLY | anti-analysis |
| platform/linux.c | OK | HAL: sleep/clock/RNG/socket |
| platform/win32.c | PLANNED | win32 HAL (unblocks the WIN32-ONLY set) |

## Crypto

| module | status | note |
|---|---|---|
| crypto/crypto_main.c | OK | in build |
| Kyber (legacy API) | OK | X25519 wrapper, KEM test passes |
| Dilithium/SPHINCS (legacy API) | OK | Ed25519 wrapper, sign/verify test passes |
| lv_crypto secretbox | OK | XSalsa20-Poly1305, round-trip + tamper tests pass |
| Post-quantum (liboqs) | PLANNED | optional, see THREAT_MODEL |

## Network / C2 / transports

| module | status | note |
|---|---|---|
| network/net_main.c | BROKEN-PENDING | uses SOCKET typedef (now aliased); deeper refs to broken structs |
| network/dga.c | BROKEN-PENDING | Keccak streaming + struct refs |
| network/transports/* | BROKEN-PENDING | 17 transport stubs |
| c2_channels/* (8 clean) | OK | in build |
| stego/stego_main.c | OK | in build |
| propagation/prop_main.c | OK | in build |

## AI / AI-parasite / roles

| module | status | note |
|---|---|---|
| ai/ai_main.c | OK | in build |
| ai/autoencoder lstm transformer gan_traffic | OK | in build |
| ai/world_models/* (5 clean) | OK | in build |
| ai/* (rest) | BROKEN-PENDING | ~25 files, struct-field drift |
| ai_parasite/federated_poisoning.c | OK | in build |
| ai_parasite/* (rest) | BROKEN-PENDING | api_key_harvesting, gpu_parasitism, etc. |
| roles/* (24 clean) | OK | in build |
| roles/* (rest) | BROKEN-PENDING | role stubs referencing missing types |

## Exploits / persistence / evasion / fileless

| module | status | note |
|---|---|---|
| exploits/memory_corruption/srop.c | OK | in build |
| exploits/memory_corruption/* (rest) | WIN32-ONLY | heap_spray, jop, rop_chain, uaf |
| exploits/windows_kernel/* | WIN32-ONLY | hal/ntqsi/null_page/token |
| exploits/linux/* exploits/android/* exploits/ios/* | BROKEN-PENDING | LLM fluff, to be replaced with real version-gated PoCs or removed |
| persist/persist_main.c | BROKEN-PENDING | Run/service real, rest stubs |
| evade/evade_main.c | BROKEN-PENDING | comment-as-function stubs |
| fileless/* | WIN32-ONLY | registry/com/regsvr/wmi |
| injection/inj_main.c | BROKEN-PENDING | |
| lotl/lotl_main.c | BROKEN-PENDING | |

## Deleted (Phase 0) — pure decoration, removed from tree

quantum_foam, void, consciousness, multiverse, dimensional, metaphysical,
darkmath, biological, chemical, satellite, space_systems, astronomical,
geological, lithography, silicon_purity, time_manipulation, levicoin,
swarm_spirituality, memetic, societal, narrative_warfare (moved), and
~17 more exotic dirs. Plus the 2.4 MB `chat_context.txt` from repo root.

## Counts

- OK / in-build: 54
- BROKEN-PENDING: 122
- WIN32-ONLY: 17 (excluded from Linux build, guarded)
- DELETED: ~1,400 files (Phase 0)
