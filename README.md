# LEVIATHAN Ω

Cross-platform C framework — **honest build**. This is the refactored
branch (`veil-refactor`). The original tree claimed post-quantum crypto,
17 C2 transports, 72 swarm roles, and worm/SCADA/satellite capability;
most of that was LLM-generated stubs that did not compile. This branch
keeps what actually works, replaces the fake crypto with libsodium, and
makes the cross-platform claim real via a platform HAL.

> See `PHASE_LOG.md` for what was cut, fixed, and why.
> See `STATUS.md` for the per-module implementation status table.
> See `THREAT_MODEL.md` for what this resists and what it does not.

## Status (honest)

| | count | |
|---|---|---|
| `.c` files in tree | 190 | triaged down from 1,595 |
| `.c` files in the build | 54 | compile clean with `-Wall -Wextra` |
| broken / pending | 122 | tracked in `STATUS.md` as `BROKEN-PENDING` |
| crypto | libsodium | **not** post-quantum (see THREAT_MODEL) |
| platforms | Linux (native) | win32 port is scaffolded behind `_WIN32` |

The full 190-file set remains in the tree. The 122 broken files reference
struct fields or types that don't match their declarations (LLM drift); they
are rebuilt one at a time. Nothing ships unless it compiles and has a test.

## Build (native Linux)

```
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make
./lv_core        # runs crypto self-test + 3 main-loop ticks
make test        # runs the test suite
```

Requirements: `gcc`/`clang`, `cmake`, `libsodium-dev`.

## Crypto

Backed by **libsodium**:

| Surface | Primitive |
|---|---|
| KEM (`kyber1024_*` legacy API) | X25519 (`crypto_kx` / `crypto_scalarmult`) |
| Signatures (`dilithium5_*`, `sphincs_*`) | Ed25519 (`crypto_sign`) |
| Symmetric (`lv_crypto_encrypt/decrypt`) | XSalsa20-Poly1305 (`crypto_secretbox`) |
| Hash (`lv_crypto_hash`, `sha3_*`) | BLAKE2b (`crypto_generichash`) |
| RNG (`lv_crypto_random`) | `randombytes_buf` |

The `kyber1024_*` / `dilithium5_*` / `sphincs_*` names are kept **only** as
API surface for existing callers; they are **not** post-quantum. A real PQ
upgrade path is liboqs — see `THREAT_MODEL.md`.

## Architecture

```
include/
  leviathan.h   — master header (types, structs, declarations), platform-aware
  platform.h    — HAL interface
  crypto.h      — crypto size constants
core/
  crypto.c            — libsodium-backed crypto (lv_crypto_*, legacy KEM/sig)
  bootstrap_linux.c   — lv_init / lv_main_loop (Linux)
  globals_linux.c     — g_state, g_crypto definitions (Linux)
  main_linux.c        — exe entry, runs self-test + tick loop
  main.c              — Windows DllMain/WinMain/shellcode (guarded, _WIN32)
  stealth.c memory.c  — Windows internals (guarded, pending Linux port)
platform/
  linux.c       — HAL implementation: sleep, clock, RNG, sockets
network/        — DGA, transports, beacon (SOCKET typedef aliased to int on POSIX)
roles/          — swarm role dispatcher + per-role modules
ai/ ai_parasite/ — ML models + AI-parasite subsystems (clean subset)
tests/          — known-answer / round-trip tests
```

## What was cut (Phase 0)

Deleted as pure decoration (2-line bodies, infinite self-jumps, comment-only):
`quantum_foam/ void/ consciousness/ multiverse/ dimensional/ metaphysical/
darkmath/ biological/ chemical/ satellite/ space_systems/ astronomical/
geological/ lithography/ silicon_purity/ time_manipulation/ levicoin/
swarm_spirituality/ memetic/ societal/` and ~17 more. The 2.4 MB
`chat_context.txt` was removed from the repo root.

## What's next

See `STATUS.md` (the plan, per module). Priority order:
1. Rebuild the network transport set (clean-compile, link to HAL sockets).
2. Wire the role dispatcher to the clean role modules.
3. win32 HAL (`platform/win32.c`) to honor the `_WIN32` guards.
4. liboqs integration for genuine post-quantum (optional).
