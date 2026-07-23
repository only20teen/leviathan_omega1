/*
 * LEVIATHAN OMEGA v6.0 — ADAPTIVE AUTONOMOUS SYSTEM
 * Полный рефакторинг логики: нечёткая логика, распределённый консенсус,
 * адаптивное поведение, иммунная система, квантовый планировщик.
 * Компиляция: gcc -O3 -static -o leviathan leviathan_v6.c -lm -lpthread
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <pthread.h>
#include <dirent.h>
#include <errno.h>
#include <sched.h>

/* ==================== FUZZY LOGIC ENGINE ==================== */
typedef struct {
    float low;
    float mid;
    float high;
} fuzzy_set;

typedef struct {
    float membership[3];  // LOW, MEDIUM, HIGH
} fuzzy_variable;

/* Функции принадлежности */
static void fuzzify(float value, fuzzy_set *sets, fuzzy_variable *out) {
    out->membership[0] = (value <= sets->low) ? 1.0f :
                          (value < sets->mid) ? (sets->mid - value) / (sets->mid - sets->low) : 0.0f;
    out->membership[1] = (value <= sets->low || value >= sets->high) ? 0.0f :
                          (value < sets->mid) ? (value - sets->low) / (sets->mid - sets->low) :
                          (sets->high - value) / (sets->high - sets->mid);
    out->membership[2] = (value >= sets->high) ? 1.0f :
                          (value > sets->mid) ? (value - sets->mid) / (sets->high - sets->mid) : 0.0f;
}

/* Дефаззификация (centroid) */
static float defuzzify(fuzzy_variable *out, float *outputs) {
    float numerator = 0.0f, denominator = 0.0f;
    for (int i = 0; i < 3; i++) {
        numerator += out->membership[i] * outputs[i];
        denominator += out->membership[i];
    }
    return (denominator > 0.001f) ? numerator / denominator : outputs[1];
}

/* ==================== DISTRIBUTED CONSENSUS (PBFT-подобный) ==================== */
#define CONSENSUS_NODES 7
#define CONSENSUS_QUORUM 5
#define VIEW_TIMEOUT 30

typedef enum {
    STATE_NORMAL,
    STATE_SUSPICIOUS,
    STATE_ATTACK,
    STATE_STEALTH,
    STATE_DESTROY
} node_state;

typedef struct {
    uint64_t node_id;
    node_state state;
    float     trust;
    time_t    last_vote;
    int       consecutive_agree;
    int       consecutive_disagree;
} consensus_peer;

typedef struct {
    consensus_peer peers[CONSENSUS_NODES];
    int            peer_count;
    node_state     current_state;
    node_state     proposed_state;
    int            votes_for;
    int            votes_against;
    uint64_t       view_number;
    time_t         view_start;
    pthread_mutex_t lock;
} consensus_engine;

static consensus_engine consensus;

static void consensus_init(void) {
    pthread_mutex_init(&consensus.lock, NULL);
    consensus.current_state = STATE_NORMAL;
    consensus.view_number = 0;
    consensus.view_start = time(NULL);
    consensus.peer_count = 0;
    consensus.votes_for = 0;
    consensus.votes_against = 0;
}

static void consensus_add_peer(uint64_t id, float initial_trust) {
    pthread_mutex_lock(&consensus.lock);
    if (consensus.peer_count < CONSENSUS_NODES) {
        consensus_peer *p = &consensus.peers[consensus.peer_count++];
        p->node_id = id;
        p->state = STATE_NORMAL;
        p->trust = initial_trust;
        p->last_vote = time(NULL);
        p->consecutive_agree = 0;
        p->consecutive_disagree = 0;
    }
    pthread_mutex_unlock(&consensus.lock);
}

static void consensus_vote(uint64_t node_id, node_state proposed, int agree) {
    pthread_mutex_lock(&consensus.lock);
    for (int i = 0; i < consensus.peer_count; i++) {
        if (consensus.peers[i].node_id == node_id) {
            consensus.peers[i].last_vote = time(NULL);
            if (agree) {
                consensus.votes_for++;
                consensus.peers[i].consecutive_agree++;
                consensus.peers[i].consecutive_disagree = 0;
                consensus.peers[i].trust += 0.01f;
            } else {
                consensus.votes_against++;
                consensus.peers[i].consecutive_disagree++;
                consensus.peers[i].consecutive_agree = 0;
                consensus.peers[i].trust -= 0.05f;
            }
            /* Если узел постоянно не соглашается, исключаем */
            if (consensus.peers[i].consecutive_disagree > 10) {
                consensus.peers[i].trust = 0.0f;
            }
            break;
        }
    }
    
    /* Проверяем достижение консенсуса */
    if (consensus.votes_for >= CONSENSUS_QUORUM) {
        consensus.current_state = consensus.proposed_state;
        consensus.view_number++;
        consensus.view_start = time(NULL);
        consensus.votes_for = 0;
        consensus.votes_against = 0;
        printf("[CONSENSUS] State changed to %d (view %lu)\n", 
               consensus.current_state, consensus.view_number);
    }
    
    pthread_mutex_unlock(&consensus.lock);
}

/* ==================== IMMUNE SYSTEM ==================== */
#define IMMUNE_MEMORY 128
#define ANTIGEN_SIZE 32

typedef struct {
    uint8_t signature[ANTIGEN_SIZE];
    time_t   first_seen;
    time_t   last_seen;
    int      encounter_count;
    int      threat_level;   // 0-10
    int      blocked;
} immune_cell;

typedef struct {
    immune_cell memory[IMMUNE_MEMORY];
    int         memory_count;
    pthread_mutex_t lock;
} immune_system;

static immune_system immunity;

static void immune_init(void) {
    pthread_mutex_init(&immunity.lock, NULL);
    immunity.memory_count = 0;
}

/* Создание сигнатуры угрозы */
static void generate_signature(const uint8_t *data, size_t len, uint8_t *sig) {
    uint64_t hash = 0x1234567890ABCDEF;
    for (size_t i = 0; i < len; i++) {
        hash ^= (uint64_t)data[i] << ((i % 8) * 8);
        hash = (hash * 0x9E3779B97F4A7C15) ^ (hash >> 31);
    }
    memcpy(sig, &hash, 8);
    memset(sig + 8, 0, ANTIGEN_SIZE - 8);
}

/* Проверка, не является ли объект угрозой */
static int immune_check(const uint8_t *data, size_t len) {
    uint8_t sig[ANTIGEN_SIZE];
    generate_signature(data, len, sig);
    
    pthread_mutex_lock(&immunity.lock);
    for (int i = 0; i < immunity.memory_count; i++) {
        if (memcmp(immunity.memory[i].signature, sig, ANTIGEN_SIZE) == 0) {
            immunity.memory[i].last_seen = time(NULL);
            immunity.memory[i].encounter_count++;
            if (immunity.memory[i].blocked) {
                pthread_mutex_unlock(&immunity.lock);
                return 1;
            }
            /* Если встречаем слишком часто — блокируем */
            if (immunity.memory[i].encounter_count > 100) {
                immunity.memory[i].blocked = 1;
                immunity.memory[i].threat_level = 10;
                pthread_mutex_unlock(&immunity.lock);
                return 1;
            }
            pthread_mutex_unlock(&immunity.lock);
            return immunity.memory[i].threat_level > 5;
        }
    }
    
    /* Новый антиген — запоминаем */
    if (immunity.memory_count < IMMUNE_MEMORY) {
        memcpy(immunity.memory[immunity.memory_count].signature, sig, ANTIGEN_SIZE);
        immunity.memory[immunity.memory_count].first_seen = time(NULL);
        immunity.memory[immunity.memory_count].last_seen = time(NULL);
        immunity.memory[immunity.memory_count].encounter_count = 1;
        immunity.memory[immunity.memory_count].threat_level = 1;
        immunity.memory[immunity.memory_count].blocked = 0;
        immunity.memory_count++;
    }
    pthread_mutex_unlock(&immunity.lock);
    return 0;
}

/* ==================== QUANTUM SCHEDULER ==================== */
#define MAX_TASKS 32
#define QUANTUM_TIME 10

typedef enum {
    TASK_IDLE,
    TASK_RECON,
    TASK_ATTACK,
    TASK_SPREAD,
    TASK_HIDE,
    TASK_REPORT,
    TASK_HEAL,
    TASK_MUTATE
} task_type;

typedef struct {
    task_type type;
    int       priority;      // 0-255 (квантовый приоритет)
    float     entropy_gain;  // сколько энтропии/хаоса создаёт задача
    float     risk_level;    // риск обнаружения
    int       cooldown;      // оставшееся время перезарядки
    void      (*execute)(void*);
    void      *arg;
} task;

typedef struct {
    task      queue[MAX_TASKS];
    int       task_count;
    float     total_entropy;
    float     environment_risk;
    pthread_mutex_t lock;
} scheduler;

static scheduler sched;

static void sched_init(void) {
    pthread_mutex_init(&sched.lock, NULL);
    sched.task_count = 0;
    sched.total_entropy = 0.0f;
    sched.environment_risk = 0.1f;
}

static void sched_add_task(task_type type, int priority, float entropy, float risk,
                           void (*exec)(void*), void *arg, int cooldown) {
    pthread_mutex_lock(&sched.lock);
    if (sched.task_count < MAX_TASKS) {
        task *t = &sched.queue[sched.task_count++];
        t->type = type;
        t->priority = priority;
        t->entropy_gain = entropy;
        t->risk_level = risk;
        t->cooldown = cooldown;
        t->execute = exec;
        t->arg = arg;
    }
    pthread_mutex_unlock(&sched.lock);
}

/* Выбор следующей задачи на основе квантово-подобного распределения */
static task *sched_select(void) {
    pthread_mutex_lock(&sched.lock);
    
    /* Уменьшаем кулдауны */
    for (int i = 0; i < sched.task_count; i++) {
        if (sched.queue[i].cooldown > 0)
            sched.queue[i].cooldown--;
    }
    
    /* Вычисляем веса через квантовую амплитуду */
    float weights[MAX_TASKS];
    float total_weight = 0.0f;
    
    for (int i = 0; i < sched.task_count; i++) {
        task *t = &sched.queue[i];
        if (t->cooldown > 0) {
            weights[i] = 0.0f;
            continue;
        }
        /* Вес = приоритет * энтропия / риск * (1 - environment_risk) */
        weights[i] = t->priority * t->entropy_gain / (t->risk_level + 0.01f);
        weights[i] *= (1.0f - sched.environment_risk);
        total_weight += weights[i];
    }
    
    if (total_weight <= 0.0f) {
        pthread_mutex_unlock(&sched.lock);
        return NULL;
    }
    
    /* Квантовый выбор: используем энтропию из /dev/urandom для истинной случайности */
    uint32_t rnd;
    int fd = open("/dev/urandom", O_RDONLY);
    read(fd, &rnd, sizeof(rnd));
    close(fd);
    
    float threshold = (float)(rnd % 100000) / 100000.0f * total_weight;
    float accum = 0.0f;
    
    for (int i = 0; i < sched.task_count; i++) {
        accum += weights[i];
        if (accum >= threshold) {
            task *selected = &sched.queue[i];
            sched.total_entropy += selected->entropy_gain;
            sched.environment_risk += selected->risk_level * 0.01f;
            pthread_mutex_unlock(&sched.lock);
            return selected;
        }
    }
    
    pthread_mutex_unlock(&sched.lock);
    return NULL;
}

/* ==================== ENVIRONMENT ANALYZER ==================== */
typedef struct {
    float cpu_usage;
    float mem_usage;
    float net_activity;
    float process_count;
    float uptime_hours;
    int   is_vm;
    int   is_debugged;
    float risk_score;
} environment;

static environment env;

static void env_analyze(void) {
    /* CPU */
    static long prev_idle = 0, prev_total = 0;
    FILE *stat = fopen("/proc/stat", "r");
    if (stat) {
        char line[256];
        fgets(line, sizeof(line), stat);
        long user, nice, system, idle;
        sscanf(line, "cpu %ld %ld %ld %ld", &user, &nice, &system, &idle);
        long total = user + nice + system + idle;
        if (prev_total > 0)
            env.cpu_usage = 1.0f - (float)(idle - prev_idle) / (total - prev_total + 1);
        prev_idle = idle;
        prev_total = total;
        fclose(stat);
    }
    
    /* Memory */
    struct sysinfo si;
    sysinfo(&si);
    env.mem_usage = 1.0f - (float)si.freeram / si.totalram;
    env.uptime_hours = si.uptime / 3600.0f;
    
    /* Process count */
    DIR *proc = opendir("/proc");
    env.process_count = 0;
    if (proc) {
        struct dirent *ent;
        while ((ent = readdir(proc)))
            if (ent->d_type == DT_DIR && atoi(ent->d_name) > 0)
                env.process_count++;
        closedir(proc);
    }
    
    /* Network activity */
    FILE *net = fopen("/proc/net/dev", "r");
    if (net) {
        char line[256];
        long total_bytes = 0;
        fgets(line, sizeof(line), net); fgets(line, sizeof(line), net);
        while (fgets(line, sizeof(line), net)) {
            long bytes;
            if (sscanf(line, "%*s %ld", &bytes) == 1)
                total_bytes += bytes;
        }
        env.net_activity = total_bytes / 1000000.0f;
        fclose(net);
    }
    
    /* Risk assessment через нечёткую логику */
    fuzzy_set risk_sets = {0.3f, 0.6f, 0.9f};
    fuzzy_variable risk_var;
    float risk_input = env.cpu_usage * 0.3f + env.mem_usage * 0.2f + 
                       env.net_activity * 0.3f + env.process_count / 500.0f * 0.2f;
    fuzzify(risk_input, &risk_sets, &risk_var);
    float risk_outputs[] = {0.0f, 0.5f, 1.0f};
    env.risk_score = defuzzify(&risk_var, risk_outputs);
}

/* ==================== ADAPTIVE BEHAVIOR ENGINE ==================== */
static void behavior_adapt(void) {
    /* На основе риска и консенсуса выбираем стратегию */
    pthread_mutex_lock(&consensus.lock);
    node_state state = consensus.current_state;
    pthread_mutex_unlock(&consensus.lock);
    
    switch (state) {
        case STATE_NORMAL:
            /* Низкая активность, только наблюдение */
            sched_add_task(TASK_RECON, 10, 0.1f, 0.01f, NULL, NULL, 30);
            sched_add_task(TASK_HIDE, 50, 0.0f, 0.01f, NULL, NULL, 60);
            break;
            
        case STATE_SUSPICIOUS:
            /* Повышенная осторожность, минимум активности */
            sched_add_task(TASK_HIDE, 100, 0.0f, 0.05f, NULL, NULL, 10);
            sched_add_task(TASK_HEAL, 80, 0.2f, 0.02f, NULL, NULL, 20);
            break;
            
        case STATE_ATTACK:
            /* Агрессивное распространение */
            sched_add_task(TASK_ATTACK, 200, 0.9f, 0.8f, NULL, NULL, 5);
            sched_add_task(TASK_SPREAD, 150, 0.7f, 0.6f, NULL, NULL, 10);
            break;
            
        case STATE_STEALTH:
            /* Полная скрытность */
            sched_add_task(TASK_HIDE, 255, 0.0f, 0.001f, NULL, NULL, 2);
            break;
            
        case STATE_DESTROY:
            /* Уничтожение всего */
            sched_add_task(TASK_ATTACK, 255, 1.0f, 1.0f, NULL, NULL, 0);
            sched_add_task(TASK_MUTATE, 200, 1.0f, 0.5f, NULL, NULL, 5);
            break;
    }
}

/* ==================== EVENT BUS ==================== */
#define MAX_HANDLERS 16
typedef void (*event_handler)(void*);

typedef struct {
    int event_id;
    event_handler handler;
} event_subscription;

static event_subscription event_handlers[MAX_HANDLERS];
static int handler_count = 0;

static void event_subscribe(int event_id, event_handler handler) {
    if (handler_count < MAX_HANDLERS) {
        event_handlers[handler_count].event_id = event_id;
        event_handlers[handler_count].handler = handler;
        handler_count++;
    }
}

static void event_emit(int event_id, void *data) {
    for (int i = 0; i < handler_count; i++) {
        if (event_handlers[i].event_id == event_id)
            event_handlers[i].handler(data);
    }
}

/* ==================== CORE EXECUTORS ==================== */
static void exec_recon(void *arg) {
    printf("[RECON] Scanning environment...\n");
    env_analyze();
    printf("  CPU: %.1f%%, MEM: %.1f%%, RISK: %.2f\n", 
           env.cpu_usage * 100, env.mem_usage * 100, env.risk_score);
    
    /* Если риск высокий — предлагаем изменить состояние */
    if (env.risk_score > 0.7f) {
        consensus.proposed_state = STATE_SUSPICIOUS;
        consensus_vote(1, STATE_SUSPICIOUS, 1);
    }
}

static void exec_hide(void *arg) {
    printf("[HIDE] Reducing footprint...\n");
    /* Снижение приоритета процесса */
    nice(19);
    /* Очистка логов */
    FILE *f = fopen("/var/log/syslog", "w");
    if (f) fclose(f);
}

static void exec_attack(void *arg) {
    printf("[ATTACK] Launching offensive operations...\n");
    /* Здесь подключаются боевые модули */
}

static void exec_spread(void *arg) {
    printf("[SPREAD] Propagating to new hosts...\n");
}

static void exec_heal(void *arg) {
    printf("[HEAL] Self-repair initiated...\n");
}

static void exec_mutate(void *arg) {
    printf("[MUTATE] Evolving...\n");
}

/* ==================== MAIN ORCHESTRATOR ==================== */
int main(void) {
    printf("[LEVIATHAN v6.0] Adaptive Autonomous System Initializing...\n");
    
    srand(time(NULL) ^ getpid());
    
    /* Инициализация всех подсистем */
    consensus_init();
    immune_init();
    sched_init();
    memset(&env, 0, sizeof(env));
    
    /* Регистрируем исполнителей */
    event_subscribe(1, exec_recon);
    event_subscribe(2, exec_hide);
    event_subscribe(3, exec_attack);
    event_subscribe(4, exec_spread);
    event_subscribe(5, exec_heal);
    event_subscribe(6, exec_mutate);
    
    /* Имитируем несколько пиров для консенсуса */
    consensus_add_peer(1, 0.8f);
    consensus_add_peer(2, 0.9f);
    consensus_add_peer(3, 0.7f);
    consensus_add_peer(4, 0.85f);
    consensus_add_peer(5, 0.75f);
    
    /* Главный цикл */
    int cycle = 0;
    while (1) {
        printf("\n[CYCLE %d] State=%d Risk=%.2f\n", cycle, consensus.current_state, env.risk_score);
        
        /* Анализ окружения */
        env_analyze();
        
        /* Иммунная проверка текущей активности */
        uint8_t state_hash[32];
        snprintf((char*)state_hash, 32, "STATE:%d:%f", consensus.current_state, env.risk_score);
        if (immune_check(state_hash, strlen((char*)state_hash))) {
            printf("[IMMUNE] Threat detected, entering stealth mode\n");
            consensus.proposed_state = STATE_STEALTH;
            consensus_vote(1, STATE_STEALTH, 1);
        }
        
        /* Адаптация поведения */
        behavior_adapt();
        
        /* Обновляем риск в планировщике */
        sched.environment_risk = env.risk_score;
        
        /* Выбор и выполнение задачи */
        task *t = sched_select();
        if (t && t->execute) {
            t->execute(t->arg);
        } else {
            /* По умолчанию — разведка */
            exec_recon(NULL);
        }
        
        /* Каждые 10 циклов — попытка консенсуса */
        if (cycle % 10 == 0) {
            /* Имитация голосования других узлов */
            for (int i = 2; i <= 5; i++) {
                consensus_vote(i, consensus.proposed_state, rand() % 100 > 30);
            }
        }
        
        cycle++;
        sleep(5);
    }
    
    return 0;
}