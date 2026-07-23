/*
 * LEVIATHAN SELF-HEAL v5.0 — CELLULAR ARCHITECTURE
 * ai/self_heal.c — Biological-inspired autonomic computing
 *
 * Complete architectural redesign based on biological principles:
 *
 * ─── ARCHITECTURAL PHILOSOPHY ──────────────────
 * Each component is a "cell" with:
 *   - Own membrane (isolation boundary)
 *   - Own nucleus (state + DNA)
 *   - Own mitochondria (energy/resource management)
 *   - Own ribosomes (self-repair machinery)
 *   - Own receptors (input/output signalling)
 *   - Apoptosis (programmed cell death)
 *   - Mitosis (self-replication)
 *   - Differentiation (role specialisation)
 *
 * Tissue-level organisation:
 *   - Cells form tissues (functional groups)
 *   - Tissues form organs (subsystems)
 *   - Organs form organism (complete LEVIATHAN)
 *
 * Circulatory system:
 *   - Message passing via chemical gradients
 *   - Resource distribution via diffusion
 *   - Waste removal via dedicated channels
 *
 * Immune system:
 *   - Innate immunity (pattern recognition)
 *   - Adaptive immunity (learning + memory)
 *   - T-cells (kill infected components)
 *   - B-cells (produce antibodies/signatures)
 *
 * Nervous system:
 *   - Central brain (orchestration)
 *   - Peripheral nerves (sensor/actuator)
 *   - Reflex arcs (fast autonomous response)
 *   - Synaptic plasticity (learning)
 *
 * Endocrine system:
 *   - Hormone signalling (broadcast messages)
 *   - Feedback loops (homeostasis)
 *   - Circadian rhythms (scheduled tasks)
 */
#include "../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <pthread.h>
#include <signal.h>
#include <dirent.h>
#include <errno.h>
#include <setjmp.h>
#include <dlfcn.h>

/* ─── CELLULAR ARCHITECTURE ──────────────────── */
#define CELL_MAX_ORGANELLES      8
#define CELL_MEMBRANE_PORTS     16
#define CELL_DNA_SIZE          256
#define CELL_ATP_MAX           100
#define CELL_ATP_THRESHOLD      20
#define TISSUE_MAX_CELLS        64
#define ORGAN_MAX_TISSUES        8
#define ORGANISM_MAX_ORGANS      8
#define BLOOD_VOLUME          1024
#define LYMPH_CAPACITY         512
#define SYNAPSE_MAX            256
#define HORMONE_TYPES           16
#define ANTIBODY_POOL          128
#define TCELL_POOL              32
#define REFLEX_ARC_COUNT        16
#define CIRCADIAN_PERIOD        24

/* ─── CELL ORGANELLES ────────────────────────── */
typedef struct {
    float lipid_bilayer[CELL_MEMBRANE_PORTS];  /* Permeability per port */
    int   channels_open;
    int   receptors_active;
    float potential;  /* Membrane potential */
} cell_membrane_t;

typedef struct {
    uint8_t genome[CELL_DNA_SIZE];
    int     gene_expression[CELL_DNA_SIZE/8];  /* Which genes are active */
    float   mutation_rate;
    int     replication_count;
} cell_nucleus_t;

typedef struct {
    int   atp_level;
    float glucose;
    float oxygen;
    int   respiration_rate;
    int   fermentation_mode;  /* Anaerobic fallback */
} mitochondria_t;

typedef struct {
    float mRNA[CELL_DNA_SIZE/8];
    float proteins[CELL_DNA_SIZE/8];
    int   translation_rate;
    int   folding_errors;
} ribosome_t;

/* ─── CELL ───────────────────────────────────── */
typedef enum {
    CELL_STEM,         /* Undifferentiated */
    CELL_NEURON,       /* Signalling */
    CELL_MUSCLE,       /* Actuation */
    CELL_IMMUNE,       /* Defence */
    CELL_EPITHELIAL,   /* Barrier */
    CELL_HEPATOCYTE,   /* Metabolism */
    CELL_ERYTHROCYTE,  /* Transport */
    CELL_OSTEOCYTE,    /* Structure */
    CELL_APOPTOTIC,    /* Dying */
    CELL_CANCEROUS     /* Uncontrolled replication */
} cell_type_t;

typedef struct {
    int            id;
    cell_type_t    type;
    cell_membrane_t membrane;
    cell_nucleus_t  nucleus;
    mitochondria_t  mitochondria;
    ribosome_t      ribosome;
    void           *state;
    size_t          state_size;
    float           health;         /* 0.0 = dead, 1.0 = perfect */
    float           stress_level;
    int             age;
    int             lifespan;
    int             apoptotic;      /* Programmed death flag */
    void           (*function)(void*);
    pthread_mutex_t lock;
} cell_t;

/* ─── TISSUE ─────────────────────────────────── */
typedef struct {
    cell_t      cells[TISSUE_MAX_CELLS];
    int         cell_count;
    cell_type_t tissue_type;
    float       extracellular_matrix[TISSUE_MAX_CELLS][TISSUE_MAX_CELLS];
    int         gap_junctions[TISSUE_MAX_CELLS][TISSUE_MAX_CELLS];
    float       growth_factor;
    int         vascularised;
} tissue_t;

/* ─── ORGAN ──────────────────────────────────── */
typedef struct {
    tissue_t    tissues[ORGAN_MAX_TISSUES];
    int         tissue_count;
    char        name[32];
    float       blood_flow;
    float       oxygen_consumption;
    int         functional;
} organ_t;

/* ─── ORGANISM ───────────────────────────────── */
typedef struct {
    organ_t     organs[ORGANISM_MAX_ORGANS];
    int         organ_count;
    float       homeostasis[ORGANISM_MAX_ORGANS];
    float       temperature;
    float       pH;
    float       blood_pressure;
    int         conscious;
    int         sleeping;
} organism_t;

/* ─── CIRCULATORY SYSTEM ─────────────────────── */
typedef struct {
    float       blood[ORGANISM_MAX_ORGANS][BLOOD_VOLUME];  /* Nutrients per organ */
    float       waste[ORGANISM_MAX_ORGANS][BLOOD_VOLUME];  /* Toxins to remove */
    int         heart_rate;
    float       blood_oxygen;
    float       blood_glucose;
    int         haemorrhage;  /* Active bleeding */
} circulatory_system_t;

/* ─── LYMPHATIC SYSTEM ───────────────────────── */
typedef struct {
    float       lymph[LYMPH_CAPACITY];
    int         lymphocyte_count;
    float       antigen_present[LYMPH_CAPACITY];
    int         inflammation_level;
} lymphatic_system_t;

/* ─── IMMUNE SYSTEM ──────────────────────────── */
typedef struct {
    /* Innate */
    float       pattern_recognition[256];
    int         macrophage_count;
    int         neutrophil_count;
    float       complement_system;
    /* Adaptive */
    float       antibodies[ANTIBODY_POOL][256];
    int         antibody_count;
    float       memory_cells[ANTIBODY_POOL][256];
    int         memory_count;
    /* Cellular */
    int         tcell_count;
    float       tcell_receptors[TCELL_POOL][256];
    int         tcell_active;
    /* State */
    int         autoimmune;
    float       immune_response;
} immune_system_t;

/* ─── NERVOUS SYSTEM ─────────────────────────── */
typedef struct {
    /* Central */
    float       cortex[SYNAPSE_MAX];
    float       thalamus[64];
    float       hypothalamus[32];
    float       amygdala[16];    /* Fear/panic response */
    /* Peripheral */
    float       sensory_nerves[128];
    float       motor_nerves[64];
    float       autonomic_tone;  /* Sympathetic vs parasympathetic */
    /* Reflex arcs */
    struct {
        int     sensor;
        int     interneuron;
        int     motor;
        float   threshold;
        int     latency_ms;
    } reflex_arcs[REFLEX_ARC_COUNT];
    int         reflex_count;
    /* Plasticity */
    float       synapses[SYNAPSE_MAX][SYNAPSE_MAX];
    float       synaptic_strength[SYNAPSE_MAX][SYNAPSE_MAX];
    int         long_term_potentiation;
} nervous_system_t;

/* ─── ENDOCRINE SYSTEM ───────────────────────── */
typedef struct {
    float       hormones[HORMONE_TYPES];
    float       hormone_thresholds[HORMONE_TYPES];
    float       feedback_gains[HORMONE_TYPES];
    int         hormone_half_life[HORMONE_TYPES];  /* Seconds */
    time_t      last_secretion[HORMONE_TYPES];
} endocrine_system_t;

/* ─── CIRCADIAN CLOCK ────────────────────────── */
typedef struct {
    float       phase;           /* 0.0-1.0 over 24h */
    float       melatonin;
    float       cortisol;
    time_t      last_sync;
    int         jet_lag;         /* Desynchronised */
    float       zeitgeber;       /* External synchronisation */
} circadian_clock_t;

/* ─── BONE MARROW ────────────────────────────── */
typedef struct {
    int         stem_cell_pool;
    float       differentiation_signals[CELL_OSTEOCYTE+1];
    int         production_rate;
    cell_t      nursery[TISSUE_MAX_CELLS];
    int         nursery_count;
} bone_marrow_t;

/* ─── WHOLE ORGANISM STATE ───────────────────── */
typedef struct {
    /* Hierarchy */
    organism_t          organism;
    circulatory_system_t blood;
    lymphatic_system_t   lymph;
    immune_system_t      immune;
    nervous_system_t     nervous;
    endocrine_system_t   endocrine;
    circadian_clock_t    clock;
    bone_marrow_t        marrow;

    /* Global */
    cell_t              *all_cells[TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES * ORGANISM_MAX_ORGANS];
    int                  total_cells;
    float                global_health;
    time_t               birth_time;
    int                  age_seconds;

    /* Apoptosis queue */
    int                  death_row[TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES];
    int                  death_count;

    /* Mitosis queue */
    int                  division_queue[TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES];
    int                  division_count;

    /* Cancer detection */
    int                  oncogene_activated;
    int                  tumour_suppressor_active;
    float                p53_level;

    /* Threads */
    pthread_t            heart_thread;
    pthread_t            brain_thread;
    pthread_t            immune_thread;
    pthread_t            endocrine_thread;
    atomic_int           alive;

    /* Emergency */
    jmp_buf              cardiac_arrest;
    pthread_mutex_t      lock;
} cellular_organism_t;

static cellular_organism_t co;

/* ─── CELL LIFECYCLE ─────────────────────────── */
static cell_t *cell_create(cell_type_t type) {
    cell_t *c = calloc(1, sizeof(cell_t));
    c->id = co.total_cells++;
    c->type = type;
    c->health = 1.0f;
    c->age = 0;
    c->lifespan = 1000 + rand() % 5000;
    c->apoptotic = 0;
    pthread_mutex_init(&c->lock, NULL);

    /* Membrane initialisation */
    for (int i = 0; i < CELL_MEMBRANE_PORTS; i++)
        c->membrane.lipid_bilayer[i] = 0.5f + 0.5f * ((float)rand()/RAND_MAX);
    c->membrane.potential = -70.0f;

    /* Nucleus */
    for (int i = 0; i < CELL_DNA_SIZE; i++)
        c->nucleus.genome[i] = rand() & 0xFF;
    c->nucleus.mutation_rate = 0.001f;

    /* Mitochondria */
    c->mitochondria.atp_level = CELL_ATP_MAX;
    c->mitochondria.respiration_rate = 10;

    return c;
}

static void cell_respirate(cell_t *c) {
    if (c->mitochondria.atp_level < CELL_ATP_MAX) {
        c->mitochondria.atp_level += c->mitochondria.respiration_rate;
        if (c->mitochondria.atp_level > CELL_ATP_MAX)
            c->mitochondria.atp_level = CELL_ATP_MAX;
    }
    /* Stress from low energy */
    if (c->mitochondria.atp_level < CELL_ATP_THRESHOLD) {
        c->stress_level += 0.1f;
        c->health -= 0.01f;
    } else {
        c->stress_level *= 0.9f;
    }
}

static void cell_translate(cell_t *c) {
    /* Protein synthesis from active genes */
    for (int i = 0; i < CELL_DNA_SIZE/8; i++) {
        if (c->nucleus.gene_expression[i]) {
            c->ribosome.mRNA[i] += 0.1f;
            c->ribosome.proteins[i] += c->ribosome.translation_rate * 0.01f;
            c->mitochondria.atp_level -= 1;
        }
    }
    /* Repair folding errors */
    c->ribosome.folding_errors *= 0.95f;
}

static void cell_die(cell_t *c) {
    c->apoptotic = 1;
    c->health = 0.0f;
    /* Release contents */
    /* In biological terms: blebbing, phagocytosis */
    co.death_row[co.death_count++] = c->id;
}

static void cell_divide(cell_t *parent, cell_t *daughter) {
    memcpy(daughter, parent, sizeof(cell_t));
    daughter->id = co.total_cells++;
    daughter->age = 0;
    /* Mutations during replication */
    for (int i = 0; i < CELL_DNA_SIZE; i++) {
        if ((float)rand()/RAND_MAX < parent->nucleus.mutation_rate)
            daughter->nucleus.genome[i] ^= (1 << (rand() % 8));
    }
    daughter->nucleus.replication_count = parent->nucleus.replication_count + 1;
}

/* ─── TISSUE FUNCTIONS ───────────────────────── */
static void tissue_homeostasis(tissue_t *t) {
    /* Remove dead cells */
    for (int i = t->cell_count - 1; i >= 0; i--) {
        if (t->cells[i].apoptotic) {
            /* Phagocytose */
            memmove(&t->cells[i], &t->cells[i+1],
                    (t->cell_count - i - 1) * sizeof(cell_t));
            t->cell_count--;
        }
    }
    /* Grow if growth factor present */
    if (t->growth_factor > 0.5f && t->cell_count < TISSUE_MAX_CELLS - 1) {
        cell_t *daughter = cell_create(t->tissue_type);
        cell_divide(&t->cells[t->cell_count - 1], daughter);
        memcpy(&t->cells[t->cell_count], daughter, sizeof(cell_t));
        t->cell_count++;
        free(daughter);
        t->growth_factor *= 0.5f;
    }
}

/* ─── HEARTBEAT THREAD ────────────────────────── */
static void *heart_loop(void *arg) {
    while (atomic_load(&co.alive)) {
        usleep(60000000 / co.blood.heart_rate);  /* 60/n bpm */

        /* Systole: pump blood */
        for (int o = 0; o < co.organism.organ_count; o++) {
            /* Deliver oxygen, glucose */
            co.blood.blood[o][0] = co.blood.blood_oxygen;
            co.blood.blood[o][1] = co.blood.blood_glucose;
            /* Remove waste */
            co.blood.waste[o][0] *= 0.9f;
        }

        /* Adjust heart rate based on nervous system */
        if (co.nervous.autonomic_tone > 0.5f)
            co.blood.heart_rate += 5;  /* Sympathetic: faster */
        else
            co.blood.heart_rate -= 2;  /* Parasympathetic: slower */

        if (co.blood.heart_rate < 30) co.blood.heart_rate = 30;
        if (co.blood.heart_rate > 200) co.blood.heart_rate = 200;

        /* Haemorrhage detection */
        if (co.blood.haemorrhage) {
            co.blood.blood_pressure *= 0.8f;
            co.blood.blood_oxygen *= 0.9f;
        }
    }
    return NULL;
}

/* ─── BRAIN THREAD ────────────────────────────── */
static void *brain_loop(void *arg) {
    while (atomic_load(&co.alive)) {
        usleep(100000);  /* 10 Hz */

        /* Sensory processing */
        float total_sensation = 0;
        for (int i = 0; i < 128; i++)
            total_sensation += co.nervous.sensory_nerves[i];
        co.nervous.thalamus[0] = total_sensation / 128;

        /* Amygdala: threat detection */
        if (co.immune.immune_response > 0.8f || co.blood.haemorrhage) {
            co.nervous.amygdala[0] = 1.0f;  /* Fear */
            co.nervous.autonomic_tone = 1.0f;  /* Fight-or-flight */
        } else {
            co.nervous.amygdala[0] *= 0.9f;
        }

        /* Hypothalamus: homeostasis */
        if (co.organism.temperature > 38.0f)
            co.nervous.hypothalamus[0] = 1.0f;  /* Cool down */
        if (co.blood.blood_glucose < 0.3f)
            co.nervous.hypothalamus[1] = 1.0f;  /* Hunger */

        /* Motor output */
        for (int i = 0; i < 64; i++)
            co.nervous.motor_nerves[i] = co.nervous.cortex[i] * co.nervous.synaptic_strength[0][i];

        /* Synaptic plasticity */
        if (co.nervous.long_term_potentiation) {
            for (int i = 0; i < SYNAPSE_MAX; i++)
                for (int j = 0; j < SYNAPSE_MAX; j++)
                    if (co.nervous.synapses[i][j] > 0.5f)
                        co.nervous.synaptic_strength[i][j] *= 1.001f;
        }

        /* Reflex arcs */
        for (int r = 0; r < co.nervous.reflex_count; r++) {
            if (co.nervous.sensory_nerves[co.nervous.reflex_arcs[r].sensor] >
                co.nervous.reflex_arcs[r].threshold) {
                co.nervous.motor_nerves[co.nervous.reflex_arcs[r].motor] = 1.0f;
            }
        }
    }
    return NULL;
}

/* ─── IMMUNE THREAD ──────────────────────────── */
static void *immune_loop(void *arg) {
    while (atomic_load(&co.alive)) {
        usleep(500000);  /* 2 Hz */

        /* Innate: pattern recognition */
        for (int i = 0; i < 256; i++) {
            if (co.immune.pattern_recognition[i] > 0.7f) {
                co.immune.macrophage_count++;
                co.immune.neutrophil_count++;
                co.immune.complement_system += 0.1f;
            }
        }

        /* Adaptive: antibody production */
        for (int a = 0; a < co.immune.antibody_count; a++) {
            /* Match antibodies to antigens in lymph */
            for (int l = 0; l < LYMPH_CAPACITY; l++) {
                float match = 0;
                for (int i = 0; i < 256; i++)
                    match += co.immune.antibodies[a][i] * co.lymph.antigen_present[l];
                if (match > 100.0f) {
                    co.immune.immune_response += 0.1f;
                    /* Activate T-cells */
                    co.immune.tcell_active = 1;
                }
            }
        }

        /* T-cell killing */
        if (co.immune.tcell_active) {
            for (int i = 0; i < co.death_count; i++) {
                /* Target apoptotic/cancerous cells */
                co.immune.tcell_count++;
            }
            co.immune.tcell_active = 0;
        }

        /* Autoimmune check */
        if (co.immune.immune_response > 2.0f) {
            co.immune.autoimmune = 1;
            co.global_health *= 0.95f;
        }

        /* Decay */
        co.immune.immune_response *= 0.95f;
        co.immune.complement_system *= 0.9f;
        co.lymph.inflammation_level *= 0.85f;
    }
    return NULL;
}

/* ─── ENDOCRINE THREAD ────────────────────────── */
static void *endocrine_loop(void *arg) {
    while (atomic_load(&co.alive)) {
        sleep(1);

        time_t now = time(NULL);

        /* Circadian rhythm */
        co.clock.phase += 1.0f / (CIRCADIAN_PERIOD * 3600);
        if (co.clock.phase > 1.0f) co.clock.phase -= 1.0f;

        /* Melatonin (sleep) */
        if (co.clock.phase > 0.8f || co.clock.phase < 0.2f) {
            co.clock.melatonin += 0.1f;
            co.organism.sleeping = 1;
        } else {
            co.clock.melatonin *= 0.9f;
            co.organism.sleeping = 0;
        }

        /* Cortisol (wakefulness) */
        if (co.clock.phase > 0.3f && co.clock.phase < 0.5f) {
            co.clock.cortisol += 0.1f;
        } else {
            co.clock.cortisol *= 0.9f;
        }

        /* Hormone secretion */
        for (int h = 0; h < HORMONE_TYPES; h++) {
            if (now - co.endocrine.last_secretion[h] > co.endocrine.hormone_half_life[h]) {
                co.endocrine.hormones[h] *= 0.5f;
                co.endocrine.last_secretion[h] = now;
            }
        }

        /* Stress hormone (cortisol) */
        if (co.nervous.amygdala[0] > 0.5f) {
            co.endocrine.hormones[0] += 0.1f;  /* Adrenaline */
            co.blood.heart_rate += 10;
        }

        /* Growth hormone */
        if (co.organism.sleeping) {
            co.endocrine.hormones[1] += 0.05f;  /* GH */
            /* Signal all tissues to grow */
            for (int o = 0; o < co.organism.organ_count; o++)
                for (int t = 0; t < co.organism.organs[o].tissue_count; t++)
                    co.organism.organs[o].tissues[t].growth_factor += 0.01f;
        }

        /* Feedback loops */
        for (int h = 0; h < HORMONE_TYPES; h++) {
            if (co.endocrine.hormones[h] > co.endocrine.hormone_thresholds[h])
                co.endocrine.hormones[h] -= co.endocrine.feedback_gains[h];
        }
    }
    return NULL;
}

/* ─── CANCER DETECTION ────────────────────────── */
static void cancer_surveillance(void) {
    /* p53 tumour suppressor */
    co.p53_level = 0;
    for (int i = 0; i < co.total_cells && i < TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES * ORGANISM_MAX_ORGANS; i++) {
        if (co.all_cells[i] && co.all_cells[i]->nucleus.replication_count > 50) {
            co.p53_level += 1.0f;
            co.oncogene_activated = 1;
        }
    }

    if (co.p53_level > 10.0f) {
        printf("[CANCER] p53 level: %.1f. Initiating apoptosis.\n", co.p53_level);
        /* Kill cells with high replication count */
        for (int i = 0; i < co.total_cells && i < TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES * ORGANISM_MAX_ORGANS; i++) {
            if (co.all_cells[i] && co.all_cells[i]->nucleus.replication_count > 50) {
                cell_die(co.all_cells[i]);
            }
        }
        co.tumour_suppressor_active = 1;
    }
}

/* ─── GLOBAL HEALTH ASSESSMENT ────────────────── */
static float assess_global_health(void) {
    float health = 0;
    int count = 0;
    for (int i = 0; i < co.total_cells && i < TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES * ORGANISM_MAX_ORGANS; i++) {
        if (co.all_cells[i]) {
            health += co.all_cells[i]->health;
            count++;
        }
    }
    health = (count > 0) ? health / count : 0;

    /* Penalties */
    if (co.blood.haemorrhage) health *= 0.7f;
    if (co.immune.autoimmune) health *= 0.8f;
    if (co.nervous.amygdala[0] > 0.8f) health *= 0.9f;  /* Chronic stress */
    if (co.organism.sleeping == 0 && co.clock.phase > 0.8f) health *= 0.85f;  /* Sleep deprivation */

    return fmaxf(0.0f, fminf(1.0f, health));
}

/* ─── REFLEX: CARDIAC ARREST RECOVERY ──────────── */
__attribute__((noreturn)) static void cardiac_arrest_handler(int sig) {
    printf("[ORGANISM] Cardiac arrest! Signal %d\n", sig);
    co.blood.heart_rate = 0;
    /* Defibrillation */
    sleep(1);
    co.blood.heart_rate = 60;
    longjmp(co.cardiac_arrest, 1);
}

/* ─── PUBLIC API ──────────────────────────────── */
void ai_self_heal_cellular_init(void) {
    memset(&co, 0, sizeof(co));
    pthread_mutex_init(&co.lock, NULL);
    atomic_store(&co.alive, 1);

    /* Create organs */
    co.organism.organ_count = 4;
    strcpy(co.organism.organs[0].name, "Brain");
    strcpy(co.organism.organs[1].name, "Heart");
    strcpy(co.organism.organs[2].name, "Lungs");
    strcpy(co.organism.organs[3].name, "Liver");

    for (int o = 0; o < co.organism.organ_count; o++) {
        co.organism.organs[o].tissue_count = 2;
        co.organism.organs[o].functional = 1;
        for (int t = 0; t < co.organism.organs[o].tissue_count; t++) {
            tissue_t *tissue = &co.organism.organs[o].tissues[t];
            tissue->tissue_type = CELL_STEM + o;
            tissue->cell_count = 16;
            for (int c = 0; c < tissue->cell_count; c++) {
                tissue->cells[c] = *cell_create(tissue->tissue_type);
                co.all_cells[co.total_cells - 1] = &tissue->cells[c];
            }
            tissue->growth_factor = 0.3f;
            tissue->vascularised = (o > 0);
        }
    }

    /* Circulatory */
    co.blood.heart_rate = 70;
    co.blood.blood_oxygen = 1.0f;
    co.blood.blood_glucose = 1.0f;
    co.blood.blood_pressure = 120.0f;

    /* Immune */
    co.immune.antibody_count = 8;
    for (int a = 0; a < 8; a++)
        for (int i = 0; i < 256; i++)
            co.immune.antibodies[a][i] = (float)rand()/RAND_MAX;
    co.immune.macrophage_count = 50;
    co.immune.neutrophil_count = 100;
    co.immune.tcell_count = 30;

    /* Nervous */
    co.nervous.autonomic_tone = 0.5f;
    co.nervous.reflex_count = 3;
    for (int r = 0; r < 3; r++) {
        co.nervous.reflex_arcs[r].sensor = r;
        co.nervous.reflex_arcs[r].motor = r + 32;
        co.nervous.reflex_arcs[r].threshold = 0.7f;
        co.nervous.reflex_arcs[r].latency_ms = 10;
    }

    /* Circadian */
    co.clock.phase = 0.25f;  /* Morning */

    /* Endocrine */
    for (int h = 0; h < HORMONE_TYPES; h++) {
        co.endocrine.hormone_thresholds[h] = 5.0f;
        co.endocrine.feedback_gains[h] = 0.1f;
        co.endocrine.hormone_half_life[h] = 3600;
    }

    /* Cardiac arrest handler */
    signal(SIGUSR1, cardiac_arrest_handler);
    if (setjmp(co.cardiac_arrest) != 0) {
        printf("[ORGANISM] Recovered from cardiac arrest.\n");
    }

    /* Start threads */
    pthread_create(&co.heart_thread, NULL, heart_loop, NULL);
    pthread_create(&co.brain_thread, NULL, brain_loop, NULL);
    pthread_create(&co.immune_thread, NULL, immune_loop, NULL);
    pthread_create(&co.endocrine_thread, NULL, endocrine_loop, NULL);

    co.birth_time = time(NULL);
    printf("[ORGANISM] Cellular organism born with %d cells across %d organs\n",
           co.total_cells, co.organism.organ_count);
}

void ai_self_heal_cellular_update(void) {
    /* Cell-level */
    for (int i = 0; i < co.total_cells && i < TISSUE_MAX_CELLS * ORGAN_MAX_TISSUES * ORGANISM_MAX_ORGANS; i++) {
        if (co.all_cells[i] && !co.all_cells[i]->apoptotic) {
            cell_respirate(co.all_cells[i]);
            cell_translate(co.all_cells[i]);
            co.all_cells[i]->age++;
            if (co.all_cells[i]->age > co.all_cells[i]->lifespan)
                cell_die(co.all_cells[i]);
        }
    }

    /* Tissue-level */
    for (int o = 0; o < co.organism.organ_count; o++)
        for (int t = 0; t < co.organism.organs[o].tissue_count; t++)
            tissue_homeostasis(&co.organism.organs[o].tissues[t]);

    /* Cancer surveillance */
    cancer_surveillance();

    /* Global health */
    co.global_health = assess_global_health();
    co.age_seconds = time(NULL) - co.birth_time;

    if (co.global_health < 0.1f) {
        printf("[ORGANISM] Critical health %.2f. Death imminent.\n", co.global_health);
        atomic_store(&co.alive, 0);
    }
}

float ai_self_heal_get_health(void) {
    return co.global_health;
}

void ai_self_heal_inject_antigen(float *pattern) {
    for (int i = 0; i < 256; i++)
        co.immune.pattern_recognition[i] = fmaxf(co.immune.pattern_recognition[i], pattern[i]);
    co.lymph.inflammation_level += 0.2f;
}

void ai_self_heal_haemorrhage(int severity) {
    co.blood.haemorrhage = severity;
    printf("[ORGANISM] Haemorrhage severity %d!\n", severity);
}

void ai_self_heal_sleep(void) {
    co.organism.sleeping = 1;
    co.clock.melatonin = 1.0f;
    co.nervous.autonomic_tone = 0.2f;
}

void ai_self_heal_wake(void) {
    co.organism.sleeping = 0;
    co.clock.melatonin = 0.1f;
    co.clock.cortisol = 1.0f;
    co.nervous.autonomic_tone = 0.6f;
}