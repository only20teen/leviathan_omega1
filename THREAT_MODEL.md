# THREAT MODEL

What this framework resists, what it does not, and what it claims to be.

## What it is

A cross-platform C framework with a libsodium-backed crypto core, a
platform HAL, and a swarm role dispatcher. The native build target is
Linux. A Windows port is scaffolded behind `_WIN32` guards but the win32
HAL is not yet implemented.

## Crypto — honest claims

- **KEM:** X25519 (via `crypto_kx` / `crypto_scalarmult`).
- **Signatures:** Ed25519 (via `crypto_sign`).
- **Symmetric:** XSalsa20-Poly1305 (via `crypto_secretbox`).
- **Hashing:** BLAKE2b-256/512 (via `crypto_generichash`).
- **RNG:** OS CSPRNG (`randombytes_buf` → `getrandom` on Linux).

These are **strong classical primitives**. They are **not post-quantum**.
Against a quantum adversary with Shor's algorithm, X25519 and Ed25519
fall. The legacy `kyber1024_*` / `dilithium5_*` / `sphincs_*` function names
are **API compatibility aliases** — they do NOT implement those algorithms.

### Upgrade path to real post-quantum

Integrate **liboqs** behind the existing `lv_crypto_*` surface:
- `crypto_kx` → `OQS_KEM_kyber_1024`
- `crypto_sign` → `OQS_SIG_dilithium_5` or `OQS_SIG_sphincs_sha2_192f`

The wrapper boundary in `core/crypto.c` is designed for this swap.

## What it resists (current Linux build)

- **Static analysis:** `-Wall -Wextra` clean on the in-build set; CI rejects regressions.
- **Crypto attacks at classical strength:** secretbox provides confidentiality + integrity (Poly1305 MAC); tamper is detected.
- **Predictable RNG:** uses OS CSPRNG, not `__rdtsc`. The old `rdtsc`-as-entropy pattern was removed.

## What it does NOT resist

- **Quantum adversaries:** see above.
- **Kernel-level / EDR introspection:** not applicable on Linux build; the Windows anti-analysis (stealth/memory/anti-forensics) code is present but not built and not validated.
- **Memory forensics on a live host:** `g_state` and `g_crypto` live in the process data segment; no VAD/PEB spoofing on Linux.
- **Network-level attribution:** the C2 transport set is broken-pending; beacon/DGA logic is not wired into the Linux build yet.
- **Persistence on Linux:** `persist/persist_main.c` is broken-pending (Run/service were Windows-only).

## Explicit non-goals (honesty)

- This branch does **not** provide working exploits. The `exploits/` tree is WIN32-ONLY or BROKEN-PENDING. Real version-gated PoCs, if added, target specific CVEs with version checks.
- This branch does **not** provide working worm/SCADA/satellite capability. Those directories were deleted in Phase 0 as pure decoration.
- The 72-role swarm dispatcher builds, but most individual role modules are BROKEN-PENDING; only the 24 clean ones are in the build.

## Operational modes (from the framework's own design)

| Mode | threat | sleep | behavior |
|---|---|---|---|
| PASSIVE | — | 300s | dormant beacon only |
| ACTIVE | < 0.2 | 60s | full operation |
| AGGRESSIVE | 0.2–0.5 | 10s | accelerated spread |
| STEALTH | 0.5–0.8 | 300s | minimal footprint |
| DESTRUCTION | > 0.8 | — | self-destruct |

The Linux build currently runs in PASSIVE-equivalent (tick loop, no beacon).
Mode escalation requires the network subsystem to be rebuilt.
