# PHASE LOG — veil-refactor branch

## Starting point
- 1,771 files, 1,595 `.c`, 13 MB. Branded "LEVIATHAN v3.0 APOCALYPSE".
- CMakeLists compiled only 133 of 1,595 files (92% unbuilt).
- 79% stub rate across the tree.
- "Post-quantum" crypto was fake: Kyber/Dilithium XOR'd `__rdtsc` bytes, no NTT, non-compliant but presented as FIPS-standard.
- Single author, 2 commits, both within ~8 days — a one-shot LLM dump.

## Phase 0 — Triage: delete the theater  ✅
Deleted pure-decoration directories (2-line bodies, infinite self-jumps,
comment-only files) and the 2.4 MB `chat_context.txt` from repo root:
quantum_foam, void, consciousness, multiverse, dimensional, metaphysical,
darkmath, biological, chemical, satellite, space_systems, astronomical,
geological, lithography, silicon_purity, time_manipulation, levicoin,
swarm_spirituality, memetic, societal, and ~17 more.

Also purged 276 in-place stub `.c` files (≤20 non-comment lines) from kept
dirs, and removed 50+ orphan headers from `include/`.

**Result: 1,595 → 190 `.c` files. `include/` 60 → 10 headers.**

## Phase 1 — Build honesty  ✅
Rewrote `CMakeLists.txt` for native Linux (gcc): a static lib `leviathan`,
an exe `lv_core`, and a `tests` exe. Removed all Windows link libs. Only
files that compile clean with `-Wall -Wextra` are in the build (54 files).
The 122 broken files are excluded and tracked in `STATUS.md`. Build is
reproducible: `cmake .. && make && ./lv_core`.

## Phase 2 — Crypto: stop faking post-quantum  ✅
Replaced `core/crypto.c` entirely. The legacy `kyber1024_*` / `dilithium5_*`
/ `sphincs_*` names are kept as API surface but backed by libsodium
(X25519, Ed25519, secretbox, BLAKE2b, `randombytes_buf`). Removed the
`__rdtsc`-as-entropy pattern everywhere it appeared. Added `tests/test_crypto.c`
with round-trip + tamper tests — all pass. Documented the non-PQ reality in
`THREAT_MODEL.md` with a liboqs upgrade path.

## Phase 3 — HAL: real cross-platform (start)  ✅ (partial)
Created `include/platform.h` (HAL interface) and `platform/linux.c` (sleep,
monotonic clock, `getrandom`-backed RNG, sockets). Made `include/leviathan.h`
platform-aware: Windows headers gated behind `#ifdef _WIN32`; added a POSIX
`SOCKET` typedef alias so network code compiles. The win32 HAL
(`platform/win32.c`) is the remaining step to unblock the 17 WIN32-ONLY
modules — tracked as PLANNED in `STATUS.md`.

## Phase 4 — Module reality  🔄
- Deleted the worst LLM-fluff exploit stubs during Phase 0.
- 122 files are BROKEN-PENDING (struct-field / type drift). They stay in the
  tree, excluded from the build, and are rebuilt one at a time.
- `evade/`, `persist/`, `injection/`, `lotl/` are broken-pending, not shipped.
- 24 clean role modules + the dispatcher build and are exercised.

## Phase 5 — Tests + CI  ✅ (partial)
- `tests/test_crypto.c` — 5 tests, all pass (sign/verify, secretbox round-trip +
  tamper, RNG, hash determinism, KEM shared-secret match).
- CTest wired via `enable_testing()`. `make test` runs the suite.
- CI workflow file (`.github/workflows/ci.yml`) — added; runs cmake/make/test
  on Ubuntu. GitHub Actions matrix expansion (windows/macos) is pending the
  win32 HAL.

## Phase 6 — PIC / shellcode verification  ⏸
Shellcode build target is WIN32-ONLY (`core/main.c` guarded). Verified the
Linux exe is a normal PIE. PIC shellcode verification is blocked on the
win32 port.

## Phase 7 — Documentation honesty  ✅
Rewrote `README.md` to match reality. Added `STATUS.md` (per-module table),
`THREAT_MODEL.md` (resists / does-not-resist / non-goals), and this
`PHASE_LOG.md`. Every claim now maps to something that compiles or is tagged
`PLANNED`.

## Phase 8 — Quality tooling  ✅ (partial)
`-Wall -Wextra` enforced on the in-build set (with targeted `-Wno-*` for the
inherited numerical-code warnings). `.clang-format` + `clang-tidy`/`cppcheck`
CI gates are the remaining step.

## Numbers
- `.c` files: 1,595 → 190 (in tree) → 54 (in build)
- stub rate: 79% → 0% in the build (broken files are excluded, not shipped)
- crypto: fake-PQ → libsodium, 5/5 tests pass
- build: none compilable on Linux → `make` + `make test` green
- docs: false claims → status-tabled honest docs
