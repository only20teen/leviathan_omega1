/*
 * LEVIATHAN OMEGA — ROLES HEADER (v2.0 "REBUILD")
 *
 * Hybrid static + dynamic role registry. 72 roles across 13 tiers.
 *
 *   Tier 1  — COMMAND         strategic coordination
 *   Tier 2  — DEFENSE         self-protection / anti-reversing
 *   Tier 3  — OFFENSE         active subversion
 *   Tier 4  — INNOVATION      R&D + generative brainstorm
 *   Tier 5  — SWARM           peer mesh
 *   Tier 6  — HARDWARE/FW     BMC, DMA, UEFI, JTAG, side-channel
 *   Tier 7  — CLOUD/K8S       container escape, IAM, SaaS
 *   Tier 8  — ECONOMIC        fraud ledgers, market telemetry
 *   Tier 9  — MEMETIC         narrative warfare, discourse injection
 *   Tier 10 — AI/ML WARFARE   model poisoning, prompt injection, exfil
 *   Tier 11 — OT/ICS/SCADA    Modbus, PLC, HMI
 *   Tier 12 — QUANTUM/EXOTIC  PQC downgrade, lattice probes
 *   Tier 13 — SPECIAL        one-of-a-kind roles
 *
 * Each role is its own persistent thread with tier-derived cadence.
 * Static descriptors in g_role_table[] (compiled in) plus a dynamic
 * slot to allow hot-loaded roles via lv_role_register().
 *
 * 0% ChaCha20. 0% TOR. Pure C. Windows-clean (no POSIX syms).
 */

#ifndef ROLES_H
#define ROLES_H

#include "leviathan.h"

/* ═══════════════════════════════════════════════════════════════
 * TIER CADENCE
 * Tier schedules in milliseconds. Reactive tiers run more often;
 * intellect-heavy tiers wait longer so they don't waste cycles.
 * ═══════════════════════════════════════════════════════════════ */
#define ROLE_CAD_COMMAND        (5  * 60 * 1000)   /* 5 min   */
#define ROLE_CAD_DEFENSE        (1  * 60 * 1000)   /* 1 min   */
#define ROLE_CAD_OFFENSE        (30 * 1000)        /* 30 s    */
#define ROLE_CAD_INNOVATION     (30 * 60 * 1000)   /* 30 min  */
#define ROLE_CAD_SWARM          (10 * 60 * 1000)   /* 10 min  */
#define ROLE_CAD_HARDWARE       (2  * 60 * 1000)   /* 2 min   */
#define ROLE_CAD_CLOUD          (3  * 60 * 1000)   /* 3 min   */
#define ROLE_CAD_ECONOMIC       (5  * 60 * 1000)   /* 5 min   */
#define ROLE_CAD_MEMETIC        (15 * 60 * 1000)   /* 15 min  */
#define ROLE_CAD_AIML           (4  * 60 * 1000)   /* 4 min   */
#define ROLE_CAD_OT             (6  * 60 * 1000)   /* 6 min   */
#define ROLE_CAD_QUANTUM        (10 * 60 * 1000)   /* 10 min  */
#define ROLE_CAD_SPECIAL        (15 * 60 * 1000)   /* 15 min  */

/* ═══════════════════════════════════════════════════════════════
 * ROLE TIER ENUM
 * ═══════════════════════════════════════════════════════════════ */
typedef enum {
    ROLE_TIER_COMMAND     = 1,
    ROLE_TIER_DEFENSE     = 2,
    ROLE_TIER_OFFENSE     = 3,
    ROLE_TIER_INNOVATION  = 4,
    ROLE_TIER_SWARM       = 5,
    ROLE_TIER_HARDWARE    = 6,
    ROLE_TIER_CLOUD       = 7,
    ROLE_TIER_ECONOMIC    = 8,
    ROLE_TIER_MEMETIC     = 9,
    ROLE_TIER_AIML        = 10,
    ROLE_TIER_OT          = 11,
    ROLE_TIER_QUANTUM     = 12,
    ROLE_TIER_SPECIAL     = 13
} RoleTier;

/* ═══════════════════════════════════════════════════════════════
 * ROLE IDENTIFIERS
 * Defined in leviathan.h (GlobalState references it). The order here
 * MUST be kept in sync with the static descriptor table in
 * roles_main.c. New roles append to the leviathan.h enum.
 * ═══════════════════════════════════════════════════════════════ */
#define ROLE_STATIC_COUNT   (ROLE_BEHEMOTH + 1)

/* ═══════════════════════════════════════════════════════════════
 * ROLE CONTEXT (per-thread runtime state)
 * ═══════════════════════════════════════════════════════════════ */
typedef struct {
    Role    role;
    RoleTier tier;
    u32     cadence_ms;
    u64     launched_at;
    u64     last_tick;
    u32     tick_count;
    u32     error_count;
    u32     deps_met_count;     /* how many dependency ticks fired       */
    u8      running;
    u8      suspended;
    u8      failed;
    u8      _pad;
    char    name[24];            /* human-friendly label                   */
    Role    deps[4];            /* roles whose output this one reads      */
    u32     dep_count;
} RoleCtx;

/* ═══════════════════════════════════════════════════════════════
 * ROLE DESCRIPTOR — both static table entries and dynamic
 * registrations share this shape.
 * ═══════════════════════════════════════════════════════════════ */
typedef void (*role_fn)(void);

typedef struct {
    role_fn      fn;             /* role entry point                          */
    Role         role;            /* enum identifier                          */
    RoleTier     tier;            /* controlling cadence                       */
    u32          cadence_ms;     /* override tier cadence; 0 = use tier default */
    const char  *name;            /* short label                               */
    Role         deps[4];        /* upstream prerequisites (DAG edges)         */
    u32          dep_count;
    u8           dynamic;        /* 1 == registered at runtime                */
} RoleDescriptor;

/* ═══════════════════════════════════════════════════════════════
 * TIER 1 — COMMAND  (strategic coordination)
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_architect(void);        /* topology / load planning */
void    lv_role_overmind(void);         /* strategic policy & priority */
void    lv_role_strategist(void);       /* game-theoretic pursuer model */
void    lv_role_thinker(void);          /* strategic dilemma synthesis */
void    lv_role_builder(void);          /* assembles fresh payload variants */

/* ═══════════════════════════════════════════════════════════════
 * TIER 2 — DEFENSE  (self-protection)
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_guardian(void);         /* peer trust + anomaly triage */
void    lv_role_sentinel(void);         /* network surveillance digest */
void    lv_role_defense_analyst(void);  /* blue-team telemetry harvesting */
void    lv_role_self_heal(void);        /* fabric repair + module revive */
void    lv_role_critic(void);           /* audits other roles for failure */

/* ═══════════════════════════════════════════════════════════════
 * TIER 3 — OFFENSE  (active subversion)
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_occupier(void);         /* persistence + credential lift */
void    lv_role_scout(void);            /* local-network reconnaissance */
void    lv_role_zeroday(void);          /* PoC wrangler + payload forge */
void    lv_role_darknet_c2(void);       /* multi-protocol C2 heartbeat */
void    lv_role_minuteman(void);        /* immediate kinetic response */

/* ═══════════════════════════════════════════════════════════════
 * TIER 4 — INNOVATION  (research & development)
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_innovator(void);        /* technique hybridization */
void    lv_role_creator(void);          /* generative PoC brainstorm */
void    lv_role_evolution(void);        /* success-weighted mutation pruning */
void    lv_role_vibeware(void);         /* autonomous buzzword → tactic map */
void    lv_role_faba(void);             /* fabric-of-belief adversary sim */
void    lv_role_acoda(void);            /* end-of-cycle archival + freeze */

/* ═══════════════════════════════════════════════════════════════
 * TIER 5 — SWARM  (peer mesh)
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_swarm_gossip(void);     /* gossiped state dissemination */
void    lv_role_cognitive(void);        /* self-model maintenance */
void    lv_role_echo(void);             /* rolling heartbeat confirmation */
void    lv_role_mcp_server(void);       /* model-context-protocol gateway */
void    lv_role_cloud_stormer(void);    /* multi-cloud burst provisioning */
void    lv_role_multi_arch(void);       /* cross-arch payload arbiter */

/* ═══════════════════════════════════════════════════════════════
 * TIER 6 — HARDWARE/FIRMWARE
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_bmc_ghoul(void);        /* BMC/IPMI SPI persistence                 */
void    lv_role_dma_raider(void);       /* PCIe DMA memory peeling                  */
void    lv_role_uefi_phantom(void);      /* UEFI DXE persistence                     */
void    lv_role_jtag_creeper(void);      /* JTAG boundary-scan abuse                */
void    lv_role_side_leak(void);         /* power/EM/acoustic side-channel capture  */
void    lv_role_firmware_whisper(void);  /* SPI flash microcode tampering            */

/* ═══════════════════════════════════════════════════════════════
 * TIER 7 — CLOUD/K8S
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_container_escape(void);   /* container breakouts                    */
void    lv_role_iam_privesc(void);        /* IAM privilege escalation              */
void    lv_role_serverless_hijack(void);  /* lambda/cloud-run hijack               */
void    lv_role_saas_tokenthief(void);    /* SaaS bearer-token hoover              */
void    lv_role_kube_raider(void);        /* k8s secret / RBAC harvest             */
void    lv_role_terraform_saboteur(void); /* IaC statefile poisoning               */

/* ═══════════════════════════════════════════════════════════════
 * TIER 8 — ECONOMIC/FINANCIAL
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_fraud_weaver(void);       /* fraud-pattern weaving                 */
void    lv_role_ledger_drift(void);       /* ledger drift injection                */
void    lv_role_market_telemetry(void);   /* market manipulation telemetry         */
void    lv_role_swift_sniffer(void);      /* SWIFT/ISO-20022 message capture       */
void    lv_role_khrpayroll(void);         /* payroll/HR-system lateral harvest     */

/* ═══════════════════════════════════════════════════════════════
 * TIER 9 — MEMETIC/NARRATIVE
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_narrative_warfare(void);   /* narrative-strategy operations          */
void    lv_role_discourse_injector(void);  /* discourse-injection pipeline           */
void    lv_role_viral_template(void);      /* viral-payload templating                */
void    lv_role_memetic_mutator(void);     /* meme-mutation engine                    */
void    lv_role_influence_matrix(void);    /* influence-graph maintenance            */

/* ═══════════════════════════════════════════════════════════════
 * TIER 10 — AI/ML WARFARE
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_model_poisoner(void);       /* adversarial model poisoning          */
void    lv_role_prompt_injector(void);      /* LLM prompt-injection corps            */
void    lv_role_reward_hacker(void);        /* RL reward-hacking                    */
void    lv_role_model_exfil(void);          /* model-parameter exfiltration          */
void    lv_role_federated_sybil(void);      /* federated-learning sybil attack       */
void    lv_role_training_data_raider(void); /* training-data theft                   */

/* ═══════════════════════════════════════════════════════════════
 * TIER 11 — OT/ICS/SCADA
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_modbus_stomp(void);         /* Modbus session stomp                  */
void    lv_role_plc_flash_forge(void);      /* PLC firmware in-place rewrite         */
void    lv_role_hmi_spoofer(void);         /* HMI presentation-layer spoofing       */
void    lv_role_dnp3_hijack(void);          /* DNP3 session hijack                   */
void    lv_role_s7_profinet_thief(void);    /* S7/PROFINET secret theft              */
void    lv_role_ics_reconnaissance(void);   /* passive OT asset inventory             */

/* ═══════════════════════════════════════════════════════════════
 * TIER 12 — QUANTUM/EXOTIC
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_pqc_downgrade(void);        /* PQC handshake downgrade forcing       */
void    lv_role_lattice_probe(void);        /* lattice-substrate side-channel probe  */
void    lv_role_qrng_bias(void);            /* QRNG bias-characterization            */
void    lv_role_qkd_eavesdrop(void);        /* QKD intercept-resend simulation       */
void    lv_role_substring_oracle(void);     /* hash substring-recovery oracle        */

/* ═══════════════════════════════════════════════════════════════
 * TIER 13 — SPECIAL (one-of-a-kind roles)
 * ═══════════════════════════════════════════════════════════════ */
void    lv_role_devourer(void);         /* autonomous infection wheel */
void    lv_role_updater(void);          /* staged payload version roll */
void    lv_role_hunter(void);           /* tracks rotating-signature hunters */
void    lv_role_prophet(void);          /* predicts opponent switch timing */
void    lv_role_morph(void);            /* live metamorphic self-rewriter */
void    lv_role_lullaby(void);          /* psychological subversion orchestrator */
void    lv_role_arithmetician(void);    /* on-host numerical anomaly engine */
void    lv_role_eidolon(void);          /* deniable honeypot identity */
void    lv_role_goliath(void);          /* hardened-host teardown profile */
void    lv_role_necromancer(void);      /* dead-peer revival                   */
void    lv_role_hydra(void);            /* multi-head persistence mutation     */
void    lv_role_behemoth(void);         /* heavy-defense rollback             */

/* ═══════════════════════════════════════════════════════════════
 * DISPATCH — PUBLIC API
 * ═══════════════════════════════════════════════════════════════ */

/* Fire-and-forget launch of all statically-defined roles, each in its
 * own thread. Returns immediately; roles run until lv_roles_shutdown. */
void    lv_roles_init(void);

/* Same as lv_roles_init but maintains thread-handle pool so
 * lv_roles_shutdown can wait on completion. Marker contract. */
void    lv_roles_init_parallel(void);

/* Per-tier selectable subsets (handy when booting in stages). */
void    lv_roles_run_command(void);
void    lv_roles_run_defense(void);
void    lv_roles_run_offense(void);
void    lv_roles_run_innovation(void);
void    lv_roles_run_swarm(void);
void    lv_roles_run_hardware(void);
void    lv_roles_run_cloud(void);
void    lv_roles_run_economic(void);
void    lv_roles_run_memetic(void);
void    lv_roles_run_aiml(void);
void    lv_roles_run_ot(void);
void    lv_roles_run_quantum(void);
void    lv_roles_run_special(void);

/* Wait for every spawned thread to acknowledge shutdown.
 * Polls g_role_stop up to `timeout_ms`. After return, threads are
 * guaranteed either exited or forcefully reaped. */
void    lv_roles_shutdown(void);

/* Query / inspect. */
u32     lv_roles_active_count(void);
const RoleDescriptor *lv_roles_describe(Role r);     /* static or dynamic */
const RoleCtx *lv_roles_context(Role r);

/* Single-thread tick driver — steps every role exactly once. Caller
 * controls cadence. Useful inside the main loop instead of spawning
 * 72 threads. */
void    lv_roles_tick_all(void);

/* Step a single role by enum. */
void    lv_roles_tick(Role r);

/* ═══════════════════════════════════════════════════════════════
 * DYNAMIC REGISTRATION
 * Hot-load additional roles at runtime. The first free slot past the
 * static table is filled. Returns ROLE_INVALID on overflow.
 * Idempotent: re-registering an existing name is a no-op.
 * ═══════════════════════════════════════════════════════════════ */
#define LV_ROLE_DYNAMIC_MAX   32

Role    lv_role_register(const RoleDescriptor *desc);
void    lv_role_unregister(Role r);

/* Pause / resume a role without removing it from the table. */
void    lv_role_suspend(Role r);
void    lv_role_resume(Role r);

/* Adjust a role's cadence at runtime (takes effect on next tick). */
void    lv_role_set_cadence(Role r, u32 cadence_ms);

/* Dependency helper: returns 1 if every role in `deps` has ticked at
 * least once. Used internally by the dispatcher; exported because the
 * dynamic-registration subsystems reuse it. */
int     lv_roles_deps_ready(const Role *deps, u32 count);

#endif /* ROLES_H */
