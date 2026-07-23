# LEVIATHAN v3.0 "APOCALYPSE"

Post-quantum, multi-protocol, pure C framework. Builds as DLL, EXE, or shellcode.

## Architecture

```
leviathan_omega/
├── include/
│   ├── leviathan.h       — master header (types, enums, structs, declarations)
│   ├── crypto.h          — post-quantum crypto parameters
│   ├── types.h           — base type aliases
│   └── config.h          — config compatibility stub
├── core/
│   ├── main.c            — entry point (DLL/EXE/shellcode) + anti-debug/vm/sandbox
│   ├── crypto.c          — Keccak/SHA3/SHAKE + Kyber-1024 + Dilithium-5 + SPHINCS+ + NTT
│   ├── stealth.c         — ETW/AMSI bypass, EDR kill, DLL unhook, PE/stack spoof
│   └── memory.c          — PEB spoof, DLL hide, VAD spoof, working set clear
├── bootstrap/
│   └── bootstrap_omega.c — 12-phase initializer
├── anti_forensics/
│   └── af_main.c         — 23 anti-forensics methods (USN, prefetch, events, ...)
├── network/
│   └── net_main.c        — DGA, multi-protocol C2, beacon
├── persist/
│   └── persist_main.c    — 14 persistence vectors (Win/Linux/macOS/K8s/UEFI)
├── evade/
│   └── evade_main.c      — syscall obfuscation, metamorphic, hypervisor evade
├── devourer/
│   └── dev_main.c        — 52-vector IoT scanner
├── propagation/
│   └── prop_main.c       — 11 propagation vectors
├── stego/
│   └── stego_main.c      — 6 steganography channels
├── ai/
│   └── ai_main.c         — TinyLLM stub + RL + anomaly + transformer + GAN
├── ai_parasite/
│   ├── parasite_main.c        — registry + WinHTTP helper + entry point
│   ├── api_key_harvesting.c   — env/files/registry/memory key scan
│   ├── model_extraction.c     — distillation corpus capture (10k queries)
│   ├── gpu_parasitism.c       — NVML/OpenCL/Metal parasitism (Monero hash)
│   ├── training_data_theft.c  — HuggingFace dataset streamer
│   ├── reasoning_theft.c      — chain-of-thought capture
│   ├── free_api_access.c      — round-robin stolen key workload
│   ├── federated_poisoning.c  — backdoored gradient injection
│   ├── output_manipulation.c  — prompt injection + response patching
│   └── all_ai_parasite.c       — async chain + status report
├── roles/
│   └── roles_main.c      — 13 swarm role threads
├── builder/
│   └── build_main.c      — flash creator + seed assembler + polyglot
├── cross_platform/
│   └── xp_main.c         — ARM64/ARMv7/MIPS32/RISC-V/x86/WASM payloads
├── fileless/
│   └── fl_main.c         — registry/COM/regsvr32/rundll32/WMI execution
├── lotl/
│   └── lotl_main.c       — BITS/WinHTTP/WMI/service/task (living off the land)
├── injection/
│   └── inj_main.c        — process hollowing + doppelganging
├── Makefile             — mingw cross-compile (DLL + EXE)
├── CMakeLists.txt       — cmake build (DLL + EXE)
└── README.md
```

## Post-Quantum Crypto

All cryptography is NIST FIPS standardized:

| Algorithm | Standard | Use |
|-----------|----------|-----|
| Kyber-1024 | FIPS 203 | Key encapsulation (KEM) |
| Dilithium-5 | FIPS 204 | Digital signatures |
| SPHINCS+ | FIPS 205 | Hash-based signatures |
| SHA3-512 | FIPS 202 | Hashing |
| SHAKE-256 | FIPS 202 | Extendable output (XOF) |

NTT (Number Theoretic Transform) is implemented for Kyber polynomial operations.

## Network Protocols

Multi-protocol C2 with automatic fallback. No Tor.

Nym, LokiNet, Veilid, GNUnet, I2P, Freenet, Briar, Cwtch, WireGuard,
Signal, WebSocket, gRPC, QUIC, IPFS, Matrix, Telegram, Dead Drop.

## Build

### MinGW (Linux cross-compile to Windows)

```
make all
```

Produces:
- `dist/lv_core.dll` — Windows DLL
- `dist/lv_core.exe` — Windows EXE

### CMake

```
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=toolchain-mingw.cmake
cmake --build .
```

### Native MSVC

Open CMakeLists.txt in Visual Studio or:

```
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

## Entry Points

| Build | Symbol | Notes |
|-------|--------|-------|
| DLL | `DllMain` | DLL_PROCESS_ATTACH → 12-phase bootstrap |
| EXE | `WinMain` | synchronous bootstrap |
| Shellcode | `shellcode_entry` | position-independent, `SHELLCODE_BUILD` define |

## Operational Modes

| Mode | Threat Level | Sleep | Behavior |
|------|-------------|-------|----------|
| PASSIVE | — | 300s | dormant beacon only |
| ACTIVE | < 0.2 | 60s | full operation |
| AGGRESSIVE | 0.2 - 0.5 | 10s | accelerated spread |
| STEALTH | 0.5 - 0.8 | 300s | minimal footprint |
| DESTRUCTION | > 0.8 | — | self-destruct |

## C2 Commands

| Byte | Action |
|------|--------|
| 0x01 | Devourer scan |
| 0x02 | Propagation run |
| 0x03 | Beacon |
| 0x04 | Self destruct |
| 0x05 | Metamorphic rekey |
| 0x06 | Kill EDR |
| 0xFF | Destruction mode |
