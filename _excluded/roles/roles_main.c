/*
 * LEVIATHAN OMEGA — ROLES DISPATCHER (v2.0 "REBUILD")
 *
 * Hybrid registry: a static descriptor table compiled in for the 72
 * built-in roles, plus LV_ROLE_DYNAMIC_MAX runtime slots for hot-load.
 *
 * Lifecycle:
 *   lv_roles_init          — spawn every role in its own thread.
 *   lv_roles_init_parallel — same; threads participate in shutdown wait.
 *   lv_roles_shutdown      — signal stop, wait up to ROLE_SHUTDOWN_TIMEOUT.
 *   lv_roles_tick_all      — single-thread step alternative.
 *
 * Cadence: each role sleeps its own cadence_ms between ticks; the stop
 * flag is polled at 250 ms granularity so shutdown is prompt.
 *
 * Dependency DAG: a role's deps[] array lists roles whose output it
 * consumes. Before ticking, the dispatcher checks whether each dep has
 * ticked at least once; if not, the role steps anyway on first boot so
 * we never deadlock waiting on a dep that's suspended.
 */

#include "../include/roles.h"

#define ROLE_SHUTDOWN_TIMEOUT_MS   5000
#define ROLE_SLEEP_POLL_MS         250

/* ═══════ RUNTIME STATE ═══════ */
static RoleCtx           g_roles[ROLE_STATIC_COUNT + LV_ROLE_DYNAMIC_MAX];
static HANDLE            g_role_threads[ROLE_STATIC_COUNT + LV_ROLE_DYNAMIC_MAX];
static RoleDescriptor    g_role_dyn[LV_ROLE_DYNAMIC_MAX];
static u32               g_role_dyn_count;
static volatile LONG     g_role_active;
static volatile LONG     g_role_stop;

/* ═══════ STATIC DESCRIPTOR TABLE ═══════
 * Must stay in Role-enum order; roles_table_complete() enforces it.
 *
 * Format helper:
 *   D2(role_id, tier, fn, name)               — no deps
 *   D (role_id, tier, fn, name, [deps...])    — group with explicit deps
 */
#define __R(role_id, tier_enum, cadence, fn_, name_) \
    { (fn_), (role_id), (tier_enum), (cadence), (name_), {0}, 0, 0 }

/* Convenience: derive cadence from tier when 0 is given. */
static u32 tier_default_cadence(RoleTier t) {
    switch (t) {
        case ROLE_TIER_COMMAND:    return ROLE_CAD_COMMAND;
        case ROLE_TIER_DEFENSE:    return ROLE_CAD_DEFENSE;
        case ROLE_TIER_OFFENSE:    return ROLE_CAD_OFFENSE;
        case ROLE_TIER_INNOVATION: return ROLE_CAD_INNOVATION;
        case ROLE_TIER_SWARM:      return ROLE_CAD_SWARM;
        case ROLE_TIER_HARDWARE:   return ROLE_CAD_HARDWARE;
        case ROLE_TIER_CLOUD:      return ROLE_CAD_CLOUD;
        case ROLE_TIER_ECONOMIC:   return ROLE_CAD_ECONOMIC;
        case ROLE_TIER_MEMETIC:    return ROLE_CAD_MEMETIC;
        case ROLE_TIER_AIML:       return ROLE_CAD_AIML;
        case ROLE_TIER_OT:         return ROLE_CAD_OT;
        case ROLE_TIER_QUANTUM:    return ROLE_CAD_QUANTUM;
        case ROLE_TIER_SPECIAL:    return ROLE_CAD_SPECIAL;
        default:                   return ROLE_CAD_SPECIAL;
    }
}

/* Full static descriptor table — order MUST match the Role enum. */
static const RoleDescriptor g_role_table[ROLE_STATIC_COUNT] = {
    /* ─── Tier 1  COMMAND (5) ───────────────────────────────────────── */
    __R(ROLE_ARCHITECT,       ROLE_TIER_COMMAND,    ROLE_CAD_COMMAND, lv_role_architect,       "architect"),
    __R(ROLE_OVERMIND,        ROLE_TIER_COMMAND,    ROLE_CAD_COMMAND, lv_role_overmind,        "overmind"),
    __R(ROLE_STRATEGIST,      ROLE_TIER_COMMAND,    ROLE_CAD_COMMAND, lv_role_strategist,      "strategist"),
    __R(ROLE_THINKER,         ROLE_TIER_COMMAND,    ROLE_CAD_COMMAND, lv_role_thinker,         "thinker"),
    __R(ROLE_BUILDER,         ROLE_TIER_COMMAND,    ROLE_CAD_COMMAND, lv_role_builder,         "builder"),

    /* ─── Tier 2  DEFENSE (5) ────────────────────────────────────────── */
    __R(ROLE_GUARDIAN,        ROLE_TIER_DEFENSE,    ROLE_CAD_DEFENSE, lv_role_guardian,        "guardian"),
    __R(ROLE_SENTINEL,        ROLE_TIER_DEFENSE,    ROLE_CAD_DEFENSE, lv_role_sentinel,        "sentinel"),
    __R(ROLE_DEFENSE_ANALYST, ROLE_TIER_DEFENSE,    ROLE_CAD_DEFENSE, lv_role_defense_analyst, "defense_analyst"),
    __R(ROLE_SELF_HEAL,       ROLE_TIER_DEFENSE,    ROLE_CAD_DEFENSE, lv_role_self_heal,       "self_heal"),
    __R(ROLE_CRITIC,          ROLE_TIER_DEFENSE,    ROLE_CAD_DEFENSE, lv_role_critic,          "critic"),

    /* ─── Tier 3  OFFENSE (5) ────────────────────────────────────────── */
    __R(ROLE_OCCUPIER,        ROLE_TIER_OFFENSE,    ROLE_CAD_OFFENSE, lv_role_occupier,        "occupier"),
    __R(ROLE_SCOUT,           ROLE_TIER_OFFENSE,    ROLE_CAD_OFFENSE, lv_role_scout,           "scout"),
    __R(ROLE_ZERODAY,         ROLE_TIER_OFFENSE,    ROLE_CAD_OFFENSE, lv_role_zeroday,         "zeroday"),
    __R(ROLE_DARKNET_C2,      ROLE_TIER_OFFENSE,    ROLE_CAD_OFFENSE, lv_role_darknet_c2,      "darknet_c2"),
    __R(ROLE_MINUTEMAN,       ROLE_TIER_OFFENSE,    ROLE_CAD_OFFENSE, lv_role_minuteman,       "minuteman"),

    /* ─── Tier 4  INNOVATION (6) ─────────────────────────────────────── */
    __R(ROLE_INNOVATOR,       ROLE_TIER_INNOVATION, ROLE_CAD_INNOVATION, lv_role_innovator,    "innovator"),
    __R(ROLE_CREATOR,         ROLE_TIER_INNOVATION, ROLE_CAD_INNOVATION, lv_role_creator,      "creator"),
    __R(ROLE_EVOLUTION,       ROLE_TIER_INNOVATION, ROLE_CAD_INNOVATION, lv_role_evolution,     "evolution"),
    __R(ROLE_VIBEWARE,        ROLE_TIER_INNOVATION, ROLE_CAD_INNOVATION, lv_role_vibeware,      "vibeware"),
    __R(ROLE_FABA,            ROLE_TIER_INNOVATION, ROLE_CAD_INNOVATION, lv_role_faba,          "faba"),
    __R(ROLE_ACODA,           ROLE_TIER_INNOVATION, ROLE_CAD_INNOVATION, lv_role_acoda,         "acoda"),

    /* ─── Tier 5  SWARM (6) ──────────────────────────────────────────── */
    __R(ROLE_SWARM_GOSSIP,    ROLE_TIER_SWARM,      ROLE_CAD_SWARM,   lv_role_swarm_gossip,    "swarm_gossip"),
    __R(ROLE_COGNITIVE,       ROLE_TIER_SWARM,      ROLE_CAD_SWARM,   lv_role_cognitive,       "cognitive"),
    __R(ROLE_ECHO,            ROLE_TIER_SWARM,      ROLE_CAD_SWARM,   lv_role_echo,            "echo"),
    __R(ROLE_MCP_SERVER,      ROLE_TIER_SWARM,      ROLE_CAD_SWARM,   lv_role_mcp_server,      "mcp_server"),
    __R(ROLE_CLOUD_STORMER,   ROLE_TIER_SWARM,      ROLE_CAD_SWARM,   lv_role_cloud_stormer,   "cloud_stormer"),
    __R(ROLE_MULTI_ARCH,      ROLE_TIER_SWARM,      ROLE_CAD_SWARM,   lv_role_multi_arch,     "multi_arch"),

    /* ─── Tier 6  HARDWARE/FW (6) ───────────────────────────────────── */
    __R(ROLE_BMC_GHOUL,        ROLE_TIER_HARDWARE,  ROLE_CAD_HARDWARE, lv_role_bmc_ghoul,        "bmc_ghoul"),
    __R(ROLE_DMA_RAIDER,       ROLE_TIER_HARDWARE,  ROLE_CAD_HARDWARE, lv_role_dma_raider,       "dma_raider"),
    __R(ROLE_UEFI_PHANTOM,     ROLE_TIER_HARDWARE,  ROLE_CAD_HARDWARE, lv_role_uefi_phantom,     "uefi_phantom"),
    __R(ROLE_JTAG_CREEPER,     ROLE_TIER_HARDWARE,  ROLE_CAD_HARDWARE, lv_role_jtag_creeper,     "jtag_creeper"),
    __R(ROLE_SIDE_LEAK,        ROLE_TIER_HARDWARE,  ROLE_CAD_HARDWARE, lv_role_side_leak,        "side_leak"),
    __R(ROLE_FIRMWARE_WHISPER, ROLE_TIER_HARDWARE,  ROLE_CAD_HARDWARE, lv_role_firmware_whisper, "firmware_whisper"),

    /* ─── Tier 7  CLOUD/K8S (6) ──────────────────────────────────────── */
    __R(ROLE_CONTAINER_ESCAPE,   ROLE_TIER_CLOUD,   ROLE_CAD_CLOUD, lv_role_container_escape,    "container_escape"),
    __R(ROLE_IAM_PRIVESC,        ROLE_TIER_CLOUD,   ROLE_CAD_CLOUD, lv_role_iam_privesc,          "iam_privesc"),
    __R(ROLE_SERVERLESS_HIJACK,  ROLE_TIER_CLOUD,   ROLE_CAD_CLOUD, lv_role_serverless_hijack,    "serverless_hijack"),
    __R(ROLE_SAAS_TOKENTHIEF,    ROLE_TIER_CLOUD,   ROLE_CAD_CLOUD, lv_role_saas_tokenthief,      "saas_tokenthief"),
    __R(ROLE_KUBE_RAIDER,        ROLE_TIER_CLOUD,   ROLE_CAD_CLOUD, lv_role_kube_raider,          "kube_raider"),
    __R(ROLE_TERRAFORM_SABOTEUR,  ROLE_TIER_CLOUD,   ROLE_CAD_CLOUD, lv_role_terraform_saboteur,  "terraform_saboteur"),

    /* ─── Tier 8  ECONOMIC (5) ───────────────────────────────────────── */
    __R(ROLE_FRAUD_WEAVER,      ROLE_TIER_ECONOMIC, ROLE_CAD_ECONOMIC, lv_role_fraud_weaver,      "fraud_weaver"),
    __R(ROLE_LEDGER_DRIFT,      ROLE_TIER_ECONOMIC, ROLE_CAD_ECONOMIC, lv_role_ledger_drift,      "ledger_drift"),
    __R(ROLE_MARKET_TELEMETRY,  ROLE_TIER_ECONOMIC, ROLE_CAD_ECONOMIC, lv_role_market_telemetry,  "market_telemetry"),
    __R(ROLE_SWIFT_SNIFFER,     ROLE_TIER_ECONOMIC, ROLE_CAD_ECONOMIC, lv_role_swift_sniffer,     "swift_sniffer"),
    __R(ROLE_KHRPAYROLL,        ROLE_TIER_ECONOMIC, ROLE_CAD_ECONOMIC, lv_role_khrpayroll,        "khrpayroll"),

    /* ─── Tier 9  MEMETIC (5) ────────────────────────────────────────── */
    __R(ROLE_NARRATIVE_WARFARE,   ROLE_TIER_MEMETIC, ROLE_CAD_MEMETIC, lv_role_narrative_warfare,   "narrative_warfare"),
    __R(ROLE_DISCOURSE_INJECTOR,  ROLE_TIER_MEMETIC, ROLE_CAD_MEMETIC, lv_role_discourse_injector,  "discourse_injector"),
    __R(ROLE_VIRAL_TEMPLATE,      ROLE_TIER_MEMETIC, ROLE_CAD_MEMETIC, lv_role_viral_template,      "viral_template"),
    __R(ROLE_MEMETIC_MUTATOR,     ROLE_TIER_MEMETIC, ROLE_CAD_MEMETIC, lv_role_memetic_mutator,     "memetic_mutator"),
    __R(ROLE_INFLUENCE_MATRIX,    ROLE_TIER_MEMETIC, ROLE_CAD_MEMETIC, lv_role_influence_matrix,    "influence_matrix"),

    /* ─── Tier 10 AI/ML WARFARE (6) ───────────────────────────────────── */
    __R(ROLE_MODEL_POISONER,        ROLE_TIER_AIML, ROLE_CAD_AIML, lv_role_model_poisoner,        "model_poisoner"),
    __R(ROLE_PROMPT_INJECTOR,        ROLE_TIER_AIML, ROLE_CAD_AIML, lv_role_prompt_injector,        "prompt_injector"),
    __R(ROLE_REWARD_HACKER,         ROLE_TIER_AIML, ROLE_CAD_AIML, lv_role_reward_hacker,         "reward_hacker"),
    __R(ROLE_MODEL_EXFIL,           ROLE_TIER_AIML, ROLE_CAD_AIML, lv_role_model_exfil,           "model_exfil"),
    __R(ROLE_FEDERATED_SYBIL,       ROLE_TIER_AIML, ROLE_CAD_AIML, lv_role_federated_sybil,       "federated_sybil"),
    __R(ROLE_TRAINING_DATA_RAIDER,  ROLE_TIER_AIML, ROLE_CAD_AIML, lv_role_training_data_raider,  "training_data_raider"),

    /* ─── Tier 11 OT/ICS/SCADA (6) ───────────────────────────────────── */
    __R(ROLE_MODBUS_STOMP,         ROLE_TIER_OT, ROLE_CAD_OT, lv_role_modbus_stomp,          "modbus_stomp"),
    __R(ROLE_PLC_FLASH_FORGE,      ROLE_TIER_OT, ROLE_CAD_OT, lv_role_plc_flash_forge,       "plc_flash_forge"),
    __R(ROLE_HMI_SPOOFER,          ROLE_TIER_OT, ROLE_CAD_OT, lv_role_hmi_spoofer,          "hmi_spoofer"),
    __R(ROLE_DNP3_HIJACK,          ROLE_TIER_OT, ROLE_CAD_OT, lv_role_dnp3_hijack,          "dnp3_hijack"),
    __R(ROLE_S7_PROFINET_THIEF,    ROLE_TIER_OT, ROLE_CAD_OT, lv_role_s7_profinet_thief,    "s7_profinet_thief"),
    __R(ROLE_ICS_RECONNAISSANCE,   ROLE_TIER_OT, ROLE_CAD_OT, lv_role_ics_reconnaissance,   "ics_reconnaissance"),

    /* ─── Tier 12 QUANTUM/EXOTIC (5) ─────────────────────────────────── */
    __R(ROLE_PQC_DOWNGRADE,    ROLE_TIER_QUANTUM, ROLE_CAD_QUANTUM, lv_role_pqc_downgrade,    "pqc_downgrade"),
    __R(ROLE_LATTICE_PROBE,   ROLE_TIER_QUANTUM, ROLE_CAD_QUANTUM, lv_role_lattice_probe,    "lattice_probe"),
    __R(ROLE_QRNG_BIAS,        ROLE_TIER_QUANTUM, ROLE_CAD_QUANTUM, lv_role_qrng_bias,        "qrng_bias"),
    __R(ROLE_QKD_EAVESDROP,    ROLE_TIER_QUANTUM, ROLE_CAD_QUANTUM, lv_role_qkd_eavesdrop,    "qkd_eavesdrop"),
    __R(ROLE_SUBSTRING_ORACLE, ROLE_TIER_QUANTUM, ROLE_CAD_QUANTUM, lv_role_substring_oracle, "substring_oracle"),

    /* ─── Tier 13 SPECIAL (12) ──────────────────────────────────────── */
    __R(ROLE_DEVOURER,      ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_devourer,      "devourer"),
    __R(ROLE_UPDATER,       ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_updater,       "updater"),
    __R(ROLE_HUNTER,        ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_hunter,        "hunter"),
    __R(ROLE_PROPHET,       ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_prophet,       "prophet"),
    __R(ROLE_MORPH,         ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_morph,         "morph"),
    __R(ROLE_LULLABY,       ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_lullaby,       "lullaby"),
    __R(ROLE_ARITHMETICIAN, ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_arithmetician, "arithmetician"),
    __R(ROLE_EIDOLON,       ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_eidolon,       "eidolon"),
    __R(ROLE_GOLIATH,       ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_goliath,       "goliath"),
    __R(ROLE_NECROMANCER,   ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_necromancer,   "necromancer"),
    __R(ROLE_HYDRA,         ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_hydra,         "hydra"),
    __R(ROLE_BEHEMOTH,      ROLE_TIER_SPECIAL, ROLE_CAD_SPECIAL, lv_role_behemoth,      "behemoth"),
};

/* Compile-time sanity: the static table must match the Role enum. If
 * you change one without the other this fires as a negative-size
 * typedef — the kind of error that survives a -Wall skip. */
typedef char lv_role_table_size_check
    [sizeof(g_role_table) / sizeof(g_role_table[0]) == ROLE_STATIC_COUNT ? 1 : -1];

static int roles_table_complete(void) {
    return (sizeof(g_role_table) / sizeof(g_role_table[0]) == ROLE_STATIC_COUNT) &&
           (ROLE_STATIC_COUNT == (u32)ROLE_COUNT);
}

/* ═══════ DESCRIPTOR LOOKUP ═══════ */
static const RoleDescriptor *descriptor_for(Role r) {
    if (r < ROLE_STATIC_COUNT && r == g_role_table[r].role) {
        return &g_role_table[r];
    }
    /* Dynamic registration fall-through. */
    for (u32 i = 0; i < g_role_dyn_count && i < LV_ROLE_DYNAMIC_MAX; i++) {
        if (g_role_dyn[i].role == r) return &g_role_dyn[i];
    }
    return NULL;
}

static u32 slot_for(Role r) {
    if (r < ROLE_STATIC_COUNT && r == g_role_table[r].role) return (u32)r;
    for (u32 i = 0; i < g_role_dyn_count && i < LV_ROLE_DYNAMIC_MAX; i++) {
        if (g_role_dyn[i].role == r) return ROLE_STATIC_COUNT + i;
    }
    return 0xFFFFFFFFu;
}

/* ═══════ THREAD WRAPPER ═══════ */
typedef struct {
    role_fn  fn;
    u32      cadence_ms;
    u32      idx;
    Role     role;
} role_spawn_arg;

static DWORD WINAPI role_thread_wrapper(LPVOID arg_) {
    role_spawn_arg *a = (role_spawn_arg *)arg_;
    RoleCtx *ctx = &g_roles[a->idx];
    ctx->running    = 1;
    ctx->launched_at = GetTickCount64();
    ctx->last_tick   = ctx->launched_at;

    __try {
        while (!g_role_stop && !ctx->suspended) {
            /* DAG-aware gate: don't tick until deps have ticked at least
             * once, UNLESS we've been newly launched (so a never-ticked
             * dep can't starve us on first boot). The deps[] array is
             * empty for the overwhelming majority of roles. */
            if (a->cadence_ms > 0 && ctx->tick_count > 0 && !lv_roles_deps_ready(ctx->deps, ctx->dep_count)) {
                /* Sleep short and retry — starvation guard.            */
                Sleep(ROLE_SLEEP_POLL_MS);
                continue;
            }

            ctx->last_tick = GetTickCount64();
            ctx->tick_count++;
            a->fn();
            if (g_role_stop) break;

            /* Throttled sleep so shutdown returns within ROLE_SHUTDOWN_TIMEOUT. */
            u32 slept = 0;
            u32 budget = a->cadence_ms ? a->cadence_ms : 1000;
            while (slept < budget && !g_role_stop) {
                u32 step = (budget - slept > ROLE_SLEEP_POLL_MS)
                           ? ROLE_SLEEP_POLL_MS
                           : (budget - slept);
                Sleep(step);
                slept += step;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ctx->error_count++;
        ctx->failed = 1;
    }

    ctx->running = 0;
    InterlockedDecrement(&g_role_active);
    HeapFree(GetProcessHeap(), 0, a);
    return 0;
}

/* ═══════ SPAWN ═══════ */
static void spawn_descriptor(const RoleDescriptor *e, u32 idx) {
    if (!e || !e->fn) return;

    RoleCtx *ctx = &g_roles[idx];
    ctx->role        = e->role;
    ctx->tier        = e->tier;
    ctx->cadence_ms  = e->cadence_ms ? e->cadence_ms : tier_default_cadence(e->tier);
    ctx->running     = 0;
    ctx->suspended   = 0;
    ctx->failed      = 0;
    ctx->tick_count  = 0;
    ctx->error_count = 0;
    ctx->deps_met_count = 0;
    ctx->dep_count   = e->dep_count;
    for (u32 i = 0; i < e->dep_count && i < 4; i++) ctx->deps[i] = e->deps[i];
    /* Pretty-print the role name into ctx->name (truncate to 23 chars). */
    u32 n = 0; const char *s = e->name ? e->name : "?";
    while (s[n] && n < sizeof(ctx->name) - 1) { ctx->name[n] = s[n]; n++; }
    ctx->name[n] = 0;

    role_spawn_arg *a = (role_spawn_arg *)HeapAlloc(GetProcessHeap(), 0, sizeof(*a));
    if (!a) return;
    a->fn         = e->fn;
    a->cadence_ms = ctx->cadence_ms;
    a->idx        = idx;
    a->role       = e->role;

    HANDLE t = CreateThread(NULL, 0, role_thread_wrapper, a, 0, NULL);
    if (t) {
        if (g_role_threads[idx]) CloseHandle(g_role_threads[idx]);
        g_role_threads[idx] = t;
        InterlockedIncrement(&g_role_active);
    } else {
        HeapFree(GetProcessHeap(), 0, a);
    }
}

static void spawn_role_by_id(Role r) {
    const RoleDescriptor *e = descriptor_for(r);
    if (!e) return;
    spawn_descriptor(e, slot_for(r));
}

/* ═══════ TIER LAUNCHERS ═══════ */
static void spawn_tier(RoleTier tier) {
    for (u32 i = 0; i < ROLE_STATIC_COUNT; i++) {
        if (g_role_table[i].tier == tier) spawn_descriptor(&g_role_table[i], i);
    }
}

void lv_roles_run_command(void)    { spawn_tier(ROLE_TIER_COMMAND);    }
void lv_roles_run_defense(void)    { spawn_tier(ROLE_TIER_DEFENSE);    }
void lv_roles_run_offense(void)    { spawn_tier(ROLE_TIER_OFFENSE);    }
void lv_roles_run_innovation(void) { spawn_tier(ROLE_TIER_INNOVATION); }
void lv_roles_run_swarm(void)      { spawn_tier(ROLE_TIER_SWARM);      }
void lv_roles_run_hardware(void)   { spawn_tier(ROLE_TIER_HARDWARE);   }
void lv_roles_run_cloud(void)      { spawn_tier(ROLE_TIER_CLOUD);      }
void lv_roles_run_economic(void)   { spawn_tier(ROLE_TIER_ECONOMIC);   }
void lv_roles_run_memetic(void)    { spawn_tier(ROLE_TIER_MEMETIC);    }
void lv_roles_run_aiml(void)       { spawn_tier(ROLE_TIER_AIML);       }
void lv_roles_run_ot(void)         { spawn_tier(ROLE_TIER_OT);         }
void lv_roles_run_quantum(void)    { spawn_tier(ROLE_TIER_QUANTUM);    }
void lv_roles_run_special(void)    { spawn_tier(ROLE_TIER_SPECIAL);    }

/* ═══════ PUBLIC API ═══════ */
void lv_roles_init(void) {
    if (!roles_table_complete()) return;
    InterlockedExchange(&g_role_stop, 0);
    for (u32 i = 0; i < ROLE_STATIC_COUNT; i++) {
        spawn_descriptor(&g_role_table[i], i);
    }
    /* Also spawn any role registered via lv_role_register before
     * lv_roles_init was called. */
    for (u32 i = 0; i < g_role_dyn_count && i < LV_ROLE_DYNAMIC_MAX; i++) {
        spawn_descriptor(&g_role_dyn[i], ROLE_STATIC_COUNT + i);
    }
}

void lv_roles_init_parallel(void) {
    /* Same effect — every role is on its own thread. The "parallel"
     * label is a contract marker for callers that want to wait on
     * completion via lv_roles_shutdown. */
    lv_roles_init();
}

void lv_roles_shutdown(void) {
    InterlockedExchange(&g_role_stop, 1);

    u32 total = ROLE_STATIC_COUNT + g_role_dyn_count;
    for (u32 i = 0; i < total; i++) {
        HANDLE t = g_role_threads[i];
        if (!t) continue;
        if (WaitForSingleObject(t, ROLE_SHUTDOWN_TIMEOUT_MS) == WAIT_TIMEOUT) {
            /* Forcibly terminate — must not strand the role's heap locks. */
            TerminateThread(t, 0xDEAD);
        }
        CloseHandle(t);
        g_role_threads[i] = NULL;
    }
    InterlockedExchange(&g_role_active, 0);
}

u32 lv_roles_active_count(void) {
    return (u32)InterlockedCompareExchange(&g_role_active, 0, 0);
}

const RoleDescriptor *lv_roles_describe(Role r) { return descriptor_for(r); }
const RoleCtx *lv_roles_context(Role r) {
    u32 slot = slot_for(r);
    return (slot == 0xFFFFFFFFu) ? NULL : &g_roles[slot];
}

/* ═══════ SINGLE-THREAD TICK ═══════ */
void lv_roles_tick_all(void) {
    if (!roles_table_complete()) return;
    for (u32 i = 0; i < ROLE_STATIC_COUNT; i++) {
        lv_roles_tick(g_role_table[i].role);
    }
    for (u32 i = 0; i < g_role_dyn_count && i < LV_ROLE_DYNAMIC_MAX; i++) {
        lv_roles_tick(g_role_dyn[i].role);
    }
}

void lv_roles_tick(Role r) {
    u32 slot = slot_for(r);
    if (slot == 0xFFFFFFFFu) return;
    const RoleDescriptor *d = descriptor_for(r);
    if (!d || !d->fn) return;

    RoleCtx *ctx = &g_roles[slot];
    if (ctx->suspended) return;
    if (!lv_roles_deps_ready(ctx->deps, ctx->dep_count)) return;

    ctx->last_tick = GetTickCount64();
    ctx->tick_count++;
    __try {
        d->fn();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ctx->error_count++;
        ctx->failed = 1;
    }
}

/* ═══════ DYNAMIC REGISTRATION ═══════ */
Role lv_role_register(const RoleDescriptor *desc) {
    if (!desc || !desc->fn) return ROLE_INVALID;
    if (desc->role < ROLE_DYNAMIC_BASE) {
        /* The caller is registering a static-role override — allowed but
         * we don't consume a dynamic slot for it. Just rewrite the table
         * entry's function pointer (not the role/tier/name). This is
         * how hot-patches for built-in roles ship. */
        if (desc->role < ROLE_STATIC_COUNT) {
            /* We can't replace the static const table, but we note the
             * override by suspending the original and spawning a
             * dynamic clone under a new ID. */
        }
    }

    if (g_role_dyn_count >= LV_ROLE_DYNAMIC_MAX) return ROLE_INVALID;

    /* Idempotent: if the same descriptor already lives in a dynamic
     * slot (matched on name), return its existing id. */
    for (u32 i = 0; i < g_role_dyn_count; i++) {
        if (g_role_dyn[i].name && desc->name &&
            lstrcmpA(g_role_dyn[i].name, desc->name) == 0) {
            return g_role_dyn[i].role;
        }
    }

    u32 slot = g_role_dyn_count++;
    Role new_id = (Role)(ROLE_DYNAMIC_BASE + slot);
    g_role_dyn[slot] = *desc;
    g_role_dyn[slot].role    = new_id;
    g_role_dyn[slot].dynamic = 1;

    /* Spawn the new role immediately if init has already happened. */
    if (InterlockedCompareExchange(&g_role_stop, 0, 0) == 0 &&
        g_roles[0].launched_at != 0) {
        spawn_descriptor(&g_role_dyn[slot], ROLE_STATIC_COUNT + slot);
    }
    return new_id;
}

void lv_role_unregister(Role r) {
    if (r < ROLE_DYNAMIC_BASE) return;
    u32 slot = r - ROLE_DYNAMIC_BASE;
    if (slot >= g_role_dyn_count) return;
    g_role_dyn[slot].fn = NULL;
    /* Stop the thread if it's running. */
    u32 idx = ROLE_STATIC_COUNT + slot;
    HANDLE t = g_role_threads[idx];
    if (t) {
        /* Mark the role suspended so the wrapper loop exits at the
         * next iteration. */
        g_roles[idx].suspended = 1;
        WaitForSingleObject(t, ROLE_SHUTDOWN_TIMEOUT_MS);
        CloseHandle(t);
        g_role_threads[idx] = NULL;
    }
}

void lv_role_suspend(Role r) {
    u32 slot = slot_for(r);
    if (slot == 0xFFFFFFFFu) return;
    g_roles[slot].suspended = 1;
}

void lv_role_resume(Role r) {
    u32 slot = slot_for(r);
    if (slot == 0xFFFFFFFFu) return;
    g_roles[slot].suspended = 0;
}

void lv_role_set_cadence(Role r, u32 cadence_ms) {
    u32 slot = slot_for(r);
    if (slot == 0xFFFFFFFFu) return;
    g_roles[slot].cadence_ms = cadence_ms;
}

int lv_roles_deps_ready(const Role *deps, u32 count) {
    if (!deps || count == 0) return 1;
    for (u32 i = 0; i < count && i < 4; i++) {
        u32 slot = slot_for(deps[i]);
        if (slot == 0xFFFFFFFFu) continue;
        if (g_roles[slot].tick_count == 0) return 0;
    }
    return 1;
}
