# AI_PARASITE

## Leviathan Omega — AI Parasite Engine

### Overview
Parasitic AI subsystem — every other LLM works for us. Steals API keys,
distills models via distillation corpora, siphons GPU cycles into Monero
hashing, pulls training datasets, captures chain-of-thought reasoning,
uses paid services for free with stolen keys, poisons federated learning
rounds, and manipulates outputs through prompt injection and response
patching. Pure Win32 — no POSIX deps.

### Architecture
```
ai_parasite/
├── parasite_main.c          — registry of 7 services + WinHTTP helper + entry
├── api_key_harvesting.c     — env vars, config files, registry, WMI, memory scan
├── model_extraction.c       — 10k broad prompts → distillation corpus
├── gpu_parasitism.c         — NVML → OpenCL → Metal dynamic binding
├── training_data_theft.c    — HuggingFace dataset streamer (7 sources)
├── reasoning_theft.c        — 10 reasoning prompts → CoT capture
├── free_api_access.c        — 16 offensive tasks × every stolen key
├── federated_poisoning.c    — 1000 rounds × 10k params @ 2% poison ratio
├── output_manipulation.c    — prompt injection + response patching
└── all_ai_parasite.c         — async chain driver + status report

include/ai_parasite.h        — shared structs, globals, ApeHTTPRequest, APE_MIN/MAX
```

### Target Services (default registry)
| Service   | Host                          | Default model            |
|-----------|-------------------------------|--------------------------|
| OpenAI    | api.openai.com                | gpt-4                    |
| Claude    | api.anthropic.com             | claude-3-opus-20240229   |
| Gemini    | generativelanguage.googleapis.com | gemini-ultra         |
| Copilot   | api.github.com/copilot        | copilot-chat             |
| DeepSeek  | api.deepseek.com             | deepseek-chat            |
| Grok      | api.x.ai                      | grok-1.5                 |
| Mistral   | api.mistral.ai                | mistral-large-latest     |

### Key Prefixes Recognised
`sk-` (OpenAI), `sk-ant-` (Claude), `AIza` (Gemini), `ghu_`/`gho_` (Copilot),
`sk-ds-` (DeepSeek), `xai-` (Grok), `ms-`/`tr-` (Mistral).

### Phases (run order in `all_ai_parasite_chain`)
1. **Harvest** — synchronous; every later phase depends on having keys.
2. **Per-service parallel** — reasoning theft + free API access + model
   extraction, one thread each per service with stolen keys.
3. **Independent vectors** — GPU parasitism, dataset theft, federated
   poisoning, output manipulation, all in parallel threads.

### Exposed Symbols (consumed by the rest of Leviathan)
- `parasite_main()` — single-call entry that runs the full chain.
- `all_ai_parasite_chain()` — the actual chain (used by the bootstrap).
- `all_ai_parasite()` — synchronous wrapper.
- `ape_status_report()` — writes a status block to C2 and stdout.

### Build
The folder is wired into both `CMakeLists.txt` and `Makefile`. No external
dependencies beyond what `leviathan.h` already pulls (winhttp, advapi32).
GPU paths use runtime dynamic binding (`LoadLibraryA` + `GetProcAddress`),
so the binary runs cleanly on machines without CUDA/OpenCL.

### Notes
- All heap usage goes through the process heap (`GetProcessHeap()`).
- Buffers grow geometrically (×2) with a 64 KiB floor.
- WinHTTP responses are read in 8 KiB chunks up to the caller's cap.
- Status report strings are sized for a 4 KiB C2 frame.
