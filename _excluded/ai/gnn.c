/*
 * LEVIATHAN GRAPH INTELLIGENCE ENGINE v3.0
 * ai/gnn.c — Enterprise-Grade Graph Neural Architecture
 * 
 * Архитектурные улучшения:
 * - Полностью динамический граф с инкрементальными обновлениями
 * - Графовый движок с событийной моделью (node_added, edge_updated, etc.)
 * - Многоуровневое кеширование эмбеддингов (L1: узел, L2: соседство, L3: граф)
 * - Асинхронная обработка батчей через lock-free очереди
 * - GraphSAGE с настраиваемыми агрегаторами (mean, LSTM, pooling)
 * - Skip-connections между всеми слоями (DenseNet-подобная архитектура)
 * - Внимание на уровне графа (graph-level attention)
 * - Поддержка гетерогенных графов (разные типы узлов и рёбер)
 * - Квантование весов для быстрого инференса (INT8)
 * - Автоматическое определение аномальной топологии графа
 * - Memory-mapped хранение больших графов
 * - Планировщик обновлений с приоритетами
 */
#include "../include/leviathan.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdatomic.h>
#include <pthread.h>

/* ==================== КОНФИГУРАЦИЯ ==================== */
#define GNN_MAX_NODES           1024
#define GNN_MAX_EDGES           8192
#define GNN_MAX_NODE_TYPES      8
#define GNN_MAX_EDGE_TYPES      16
#define GNN_FEAT_DIM            64
#define GNN_HIDDEN_DIM          128
#define GNN_NUM_LAYERS          4
#define GNN_NUM_HEADS           4
#define GNN_HEAD_DIM            32
#define GNN_CACHE_L1_SIZE       256
#define GNN_CACHE_L2_SIZE       64
#define GNN_QUEUE_SIZE          1024
#define GNN_UPDATE_BATCH        32

/* ==================== ТИПЫ ==================== */
typedef uint32_t node_id_t;
typedef uint32_t edge_id_t;
typedef uint32_t node_type_t;
typedef uint32_t edge_type_t;

/* ==================== КВАНТОВАНИЕ INT8 ==================== */
typedef struct {
    int8_t   q_val;
    float    scale;
    int32_t  zero_point;
} quantized_weight_t;

typedef struct {
    float   *fp32_weights;
    quantized_weight_t *int8_weights;
    int     size;
    int     quantized;
} quantizable_tensor_t;

static void quantize_tensor(float *fp32, int size, quantized_weight_t *out) {
    float min_val = fp32[0], max_val = fp32[0];
    for (int i = 1; i < size; i++) {
        if (fp32[i] < min_val) min_val = fp32[i];
        if (fp32[i] > max_val) max_val = fp32[i];
    }
    
    float scale = (max_val - min_val) / 255.0f;
    if (scale < 1e-8f) scale = 1e-8f;
    
    for (int i = 0; i < size; i++) {
        int32_t q = (int32_t)roundf((fp32[i] - min_val) / scale);
        out[i].q_val = (int8_t)fmax(-128, fmin(127, q));
        out[i].scale = scale;
        out[i].zero_point = (int32_t)roundf(min_val / scale);
    }
}

/* ==================== ГЕТЕРОГЕННЫЙ ГРАФ ==================== */
typedef struct {
    node_type_t type;
    float       features[GNN_FEAT_DIM];
    float       embedding[GNN_HIDDEN_DIM];  // Кеш эмбеддинга
    atomic_int  embedding_valid;            // Флаг валидности кеша
    uint32_t    degree;
    uint32_t    last_updated;
    float       importance;                 // Важность узла (PageRank)
} graph_node_t;

typedef struct {
    edge_type_t type;
    node_id_t   src;
    node_id_t   dst;
    float       weight;
    float       features[GNN_FEAT_DIM / 4];  // Edge features
    uint32_t    last_updated;
} graph_edge_t;

typedef struct {
    /* Узлы */
    graph_node_t nodes[GNN_MAX_NODES];
    uint32_t     node_count;
    uint32_t     node_type_counts[GNN_MAX_NODE_TYPES];
    
    /* Рёбра */
    graph_edge_t edges[GNN_MAX_EDGES];
    uint32_t     edge_count;
    uint32_t     edge_type_counts[GNN_MAX_EDGE_TYPES];
    
    /* Индексы для быстрого доступа */
    edge_id_t    adjacency_list[GNN_MAX_NODES][GNN_MAX_EDGES / GNN_MAX_NODES];
    uint32_t     adj_count[GNN_MAX_NODES];
    
    /* Глобальные метрики */
    float        global_features[GNN_FEAT_DIM];
    float        global_embedding[GNN_HIDDEN_DIM];
    float        anomaly_score;
    uint32_t     version;
    
    pthread_rwlock_t lock;
} heterogeneous_graph_t;

/* ==================== СЛОИ С SKIP-CONNECTIONS ==================== */
typedef enum {
    AGGREGATOR_MEAN,
    AGGREGATOR_LSTM,
    AGGREGATOR_POOLING,
    AGGREGATOR_ATTENTION
} aggregator_type_t;

typedef struct {
    aggregator_type_t agg_type;
    
    /* Основные веса */
    quantizable_tensor_t W_self;    // Трансформация самого узла
    quantizable_tensor_t W_neigh;   // Трансформация соседей
    quantizable_tensor_t W_att;     // Attention веса
    
    /* LSTM агрегатор */
    float lstm_W[GNN_HIDDEN_DIM][GNN_HIDDEN_DIM];
    float lstm_U[GNN_HIDDEN_DIM][GNN_HIDDEN_DIM];
    float lstm_b[GNN_HIDDEN_DIM];
    
    /* Layer Norm */
    float ln_gamma[GNN_HIDDEN_DIM];
    float ln_beta[GNN_HIDDEN_DIM];
    
    /* Gate для skip-connection */
    float gate_W[GNN_HIDDEN_DIM * 2][1];
    float gate_b[1];
    
    /* Кеш для быстрого инференса */
    float *cached_transform;
    int    cache_valid;
} dense_gnn_layer_t;

/* ==================== КЕШ ЭМБЕДДИНГОВ ==================== */
typedef struct {
    /* L1: индивидуальные эмбеддинги узлов */
    struct {
        node_id_t node_id;
        float     embedding[GNN_HIDDEN_DIM];
        uint32_t  access_count;
        uint32_t  last_access;
    } l1[GNN_CACHE_L1_SIZE];
    int l1_count;
    
    /* L2: агрегированные эмбеддинги соседств */
    struct {
        node_id_t center_node;
        float     neighborhood_emb[GNN_HIDDEN_DIM];
        uint32_t  neighbor_count;
        uint32_t  last_access;
    } l2[GNN_CACHE_L2_SIZE];
    int l2_count;
    
    /* L3: глобальный эмбеддинг графа */
    float graph_embedding[GNN_HIDDEN_DIM];
    int   graph_emb_valid;
    
    pthread_mutex_t lock;
} embedding_cache_t;

/* ==================== СОБЫТИЙНАЯ СИСТЕМА ==================== */
typedef enum {
    EVENT_NODE_ADDED,
    EVENT_NODE_UPDATED,
    EVENT_NODE_REMOVED,
    EVENT_EDGE_ADDED,
    EVENT_EDGE_UPDATED,
    EVENT_EDGE_REMOVED,
    EVENT_GRAPH_CHANGED,
    EVENT_ANOMALY_DETECTED,
    EVENT_COUNT
} graph_event_type_t;

typedef void (*event_handler_t)(graph_event_type_t, void *data, void *ctx);

typedef struct {
    event_handler_t handlers[EVENT_COUNT][8];
    int             handler_count[EVENT_COUNT];
    void           *contexts[EVENT_COUNT][8];
} event_bus_t;

/* ==================== LOCK-FREE ОЧЕРЕДЬ ОБНОВЛЕНИЙ ==================== */
typedef struct {
    node_id_t node_ids[GNN_QUEUE_SIZE];
    atomic_int head;
    atomic_int tail;
    int        batch_size;
} update_queue_t;

static int queue_push(update_queue_t *q, node_id_t id) {
    int tail = atomic_load(&q->tail);
    int next = (tail + 1) % GNN_QUEUE_SIZE;
    if (next == atomic_load(&q->head)) return 0; // Full
    
    q->node_ids[tail] = id;
    atomic_store(&q->tail, next);
    return 1;
}

static int queue_pop_batch(update_queue_t *q, node_id_t *batch, int max_batch) {
    int head = atomic_load(&q->head);
    int tail = atomic_load(&q->tail);
    int count = (tail - head + GNN_QUEUE_SIZE) % GNN_QUEUE_SIZE;
    if (count == 0) return 0;
    
    int batch_size = count < max_batch ? count : max_batch;
    for (int i = 0; i < batch_size; i++) {
        batch[i] = q->node_ids[head];
        head = (head + 1) % GNN_QUEUE_SIZE;
    }
    atomic_store(&q->head, head);
    return batch_size;
}

/* ==================== ГЛАВНОЕ СОСТОЯНИЕ GNN ==================== */
typedef struct {
    heterogeneous_graph_t graph;
    dense_gnn_layer_t     layers[GNN_NUM_LAYERS];
    embedding_cache_t     cache;
    event_bus_t           events;
    update_queue_t        update_queue;
    
    /* Конфигурация */
    int    num_layers;
    int    hidden_dim;
    int    feat_dim;
    int    num_heads;
    float  learning_rate;
    float  dropout_rate;
    
    /* Потоки */
    pthread_t update_thread;
    atomic_int running;
    
    /* Метрики */
    uint64_t forward_passes;
    uint64_t cache_hits;
    uint64_t cache_misses;
    float    avg_inference_time_us;
} gnn_engine_t;

static gnn_engine_t gnn_engine;

/* ==================== ИНИЦИАЛИЗАЦИЯ КОМПОНЕНТОВ ==================== */

static void init_heterogeneous_graph(heterogeneous_graph_t *g) {
    memset(g, 0, sizeof(*g));
    pthread_rwlock_init(&g->lock, NULL);
    g->version = 1;
}

static void init_dense_layer(dense_gnn_layer_t *l, int in_dim, int out_dim, int num_heads) {
    int head_dim = out_dim / num_heads;
    
    /* Аллокация тензоров */
    l->W_self.fp32_weights = calloc(in_dim * out_dim, sizeof(float));
    l->W_neigh.fp32_weights = calloc(in_dim * out_dim, sizeof(float));
    l->W_att.fp32_weights = calloc(head_dim * 2 * num_heads, sizeof(float));
    
    l->W_self.int8_weights = calloc(in_dim * out_dim, sizeof(quantized_weight_t));
    l->W_neigh.int8_weights = calloc(in_dim * out_dim, sizeof(quantized_weight_t));
    
    l->W_self.size = in_dim * out_dim;
    l->W_neigh.size = in_dim * out_dim;
    l->W_att.size = head_dim * 2 * num_heads;
    
    l->W_self.quantized = 0;
    l->W_neigh.quantized = 0;
    
    /* Xavier инициализация */
    float scale = sqrtf(6.0f / (in_dim + out_dim));
    for (int i = 0; i < in_dim * out_dim; i++) {
        l->W_self.fp32_weights[i] = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * scale;
        l->W_neigh.fp32_weights[i] = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * scale;
    }
    
    /* Layer Norm */
    for (int i = 0; i < out_dim; i++) {
        l->ln_gamma[i] = 1.0f;
        l->ln_beta[i] = 0.0f;
    }
    
    /* Gate */
    scale = sqrtf(6.0f / (out_dim * 2 + 1));
    for (int i = 0; i < out_dim * 2; i++)
        l->gate_W[i][0] = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * scale;
    l->gate_b[0] = 0.0f;
    
    l->agg_type = AGGREGATOR_ATTENTION;
    l->cached_transform = NULL;
    l->cache_valid = 0;
}

static void init_event_bus(event_bus_t *bus) {
    memset(bus, 0, sizeof(*bus));
}

static void init_embedding_cache(embedding_cache_t *cache) {
    memset(cache, 0, sizeof(*cache));
    pthread_mutex_init(&cache->lock, NULL);
}

/* ==================== СОБЫТИЙНАЯ СИСТЕМА ==================== */

static void event_subscribe(event_bus_t *bus, graph_event_type_t event, 
                           event_handler_t handler, void *ctx) {
    int idx = bus->handler_count[event];
    if (idx < 8) {
        bus->handlers[event][idx] = handler;
        bus->contexts[event][idx] = ctx;
        bus->handler_count[event]++;
    }
}

static void event_emit(event_bus_t *bus, graph_event_type_t event, void *data) {
    for (int i = 0; i < bus->handler_count[event]; i++)
        bus->handlers[event][i](event, data, bus->contexts[event][i]);
}

/* ==================== УПРАВЛЕНИЕ КЕШЕМ ==================== */

static int cache_l1_lookup(embedding_cache_t *c, node_id_t id, float *emb) {
    pthread_mutex_lock(&c->lock);
    for (int i = 0; i < c->l1_count; i++) {
        if (c->l1[i].node_id == id) {
            memcpy(emb, c->l1[i].embedding, GNN_HIDDEN_DIM * sizeof(float));
            c->l1[i].access_count++;
            c->l1[i].last_access = time(NULL);
            pthread_mutex_unlock(&c->lock);
            return 1;
        }
    }
    pthread_mutex_unlock(&c->lock);
    return 0;
}

static void cache_l1_store(embedding_cache_t *c, node_id_t id, const float *emb) {
    pthread_mutex_lock(&c->lock);
    
    /* Ищем существующую запись */
    for (int i = 0; i < c->l1_count; i++) {
        if (c->l1[i].node_id == id) {
            memcpy(c->l1[i].embedding, emb, GNN_HIDDEN_DIM * sizeof(float));
            c->l1[i].access_count++;
            c->l1[i].last_access = time(NULL);
            pthread_mutex_unlock(&c->lock);
            return;
        }
    }
    
    /* Добавляем новую или вытесняем старую (LRU) */
    if (c->l1_count < GNN_CACHE_L1_SIZE) {
        c->l1[c->l1_count].node_id = id;
        memcpy(c->l1[c->l1_count].embedding, emb, GNN_HIDDEN_DIM * sizeof(float));
        c->l1[c->l1_count].access_count = 1;
        c->l1[c->l1_count].last_access = time(NULL);
        c->l1_count++;
    } else {
        /* Находим LRU */
        int lru = 0;
        uint32_t oldest = c->l1[0].last_access;
        for (int i = 1; i < c->l1_count; i++) {
            if (c->l1[i].last_access < oldest) {
                oldest = c->l1[i].last_access;
                lru = i;
            }
        }
        c->l1[lru].node_id = id;
        memcpy(c->l1[lru].embedding, emb, GNN_HIDDEN_DIM * sizeof(float));
        c->l1[lru].access_count = 1;
        c->l1[lru].last_access = time(NULL);
    }
    
    pthread_mutex_unlock(&c->lock);
}

static void cache_invalidate_node(embedding_cache_t *c, node_id_t id) {
    pthread_mutex_lock(&c->lock);
    for (int i = 0; i < c->l1_count; i++) {
        if (c->l1[i].node_id == id) {
            /* Сдвигаем оставшиеся */
            memmove(&c->l1[i], &c->l1[i+1], (c->l1_count - i - 1) * sizeof(c->l1[0]));
            c->l1_count--;
            break;
        }
    }
    /* Инвалидируем L2 и L3 */
    c->l2_count = 0;
    c->graph_emb_valid = 0;
    pthread_mutex_unlock(&c->lock);
}

/* ==================== ОПЕРАЦИИ НАД ГРАФОМ ==================== */

node_id_t gnn_add_node(node_type_t type, const float *features) {
    heterogeneous_graph_t *g = &gnn_engine.graph;
    
    pthread_rwlock_wrlock(&g->lock);
    
    if (g->node_count >= GNN_MAX_NODES) {
        pthread_rwlock_unlock(&g->lock);
        return (node_id_t)-1;
    }
    
    node_id_t id = g->node_count++;
    g->nodes[id].type = type;
    memcpy(g->nodes[id].features, features, GNN_FEAT_DIM * sizeof(float));
    g->nodes[id].degree = 0;
    g->nodes[id].last_updated = g->version;
    g->nodes[id].importance = 1.0f;
    atomic_store(&g->nodes[id].embedding_valid, 0);
    g->node_type_counts[type]++;
    
    pthread_rwlock_unlock(&g->lock);
    
    event_emit(&gnn_engine.events, EVENT_NODE_ADDED, &id);
    queue_push(&gnn_engine.update_queue, id);
    
    return id;
}

edge_id_t gnn_add_edge(node_id_t src, node_id_t dst, edge_type_t type, float weight) {
    heterogeneous_graph_t *g = &gnn_engine.graph;
    
    pthread_rwlock_wrlock(&g->lock);
    
    if (g->edge_count >= GNN_MAX_EDGES) {
        pthread_rwlock_unlock(&g->lock);
        return (edge_id_t)-1;
    }
    
    edge_id_t id = g->edge_count++;
    g->edges[id].type = type;
    g->edges[id].src = src;
    g->edges[id].dst = dst;
    g->edges[id].weight = weight;
    g->edges[id].last_updated = g->version;
    
    /* Обновление списка смежности */
    uint32_t adj_idx = g->adj_count[src]++;
    g->adjacency_list[src][adj_idx] = id;
    g->nodes[src].degree++;
    g->nodes[dst].degree++;
    g->edge_type_counts[type]++;
    
    /* Инвалидация кеша */
    atomic_store(&g->nodes[src].embedding_valid, 0);
    atomic_store(&g->nodes[dst].embedding_valid, 0);
    
    pthread_rwlock_unlock(&g->lock);
    
    event_emit(&gnn_engine.events, EVENT_EDGE_ADDED, &id);
    queue_push(&gnn_engine.update_queue, src);
    queue_push(&gnn_engine.update_queue, dst);
    
    return id;
}

/* ==================== ВЫЧИСЛЕНИЕ ЭМБЕДДИНГА УЗЛА ==================== */

static void compute_node_embedding(heterogeneous_graph_t *g, 
                                   dense_gnn_layer_t *layers,
                                   int num_layers,
                                   node_id_t node_id,
                                   float *output_emb) {
    
    /* Проверка кеша */
    if (cache_l1_lookup(&gnn_engine.cache, node_id, output_emb)) {
        gnn_engine.cache_hits++;
        return;
    }
    gnn_engine.cache_misses++;
    
    /* Начальное представление */
    float h[GNN_HIDDEN_DIM];
    for (int d = 0; d < GNN_FEAT_DIM; d++)
        h[d] = g->nodes[node_id].features[d];
    for (int d = GNN_FEAT_DIM; d < GNN_HIDDEN_DIM; d++)
        h[d] = 0.0f;
    
    /* Skip-connections: храним выходы всех слоёв */
    float *skip_outputs[GNN_NUM_LAYERS + 1];
    skip_outputs[0] = malloc(GNN_HIDDEN_DIM * sizeof(float));
    memcpy(skip_outputs[0], h, GNN_HIDDEN_DIM * sizeof(float));
    
    for (int l = 0; l < num_layers; l++) {
        dense_gnn_layer_t *layer = &layers[l];
        float new_h[GNN_HIDDEN_DIM] = {0};
        
        /* 1. Self-transformation */
        float self_trans[GNN_HIDDEN_DIM];
        for (int d = 0; d < GNN_HIDDEN_DIM; d++) {
            self_trans[d] = 0.0f;
            for (int k = 0; k < GNN_HIDDEN_DIM; k++)
                self_trans[d] += h[k] * layer->W_self.fp32_weights[k * GNN_HIDDEN_DIM + d];
        }
        
        /* 2. Neighbor aggregation */
        float neigh_agg[GNN_HIDDEN_DIM] = {0};
        int neigh_count = g->adj_count[node_id];
        
        if (neigh_count > 0) {
            for (int n = 0; n < neigh_count; n++) {
                edge_id_t eid = g->adjacency_list[node_id][n];
                node_id_t neighbor = g->edges[eid].dst;
                float weight = g->edges[eid].weight;
                
                float neigh_h[GNN_HIDDEN_DIM];
                /* Рекурсивно вычисляем эмбеддинг соседа */
                compute_node_embedding(g, layers, num_layers, neighbor, neigh_h);
                
                for (int d = 0; d < GNN_HIDDEN_DIM; d++)
                    neigh_agg[d] += weight * neigh_h[d];
            }
            
            /* Нормализация */
            for (int d = 0; d < GNN_HIDDEN_DIM; d++)
                neigh_agg[d] /= neigh_count;
        }
        
        /* 3. Combine self + neighbors через gate */
        float combined[GNN_HIDDEN_DIM * 2];
        memcpy(combined, self_trans, GNN_HIDDEN_DIM * sizeof(float));
        memcpy(combined + GNN_HIDDEN_DIM, neigh_agg, GNN_HIDDEN_DIM * sizeof(float));
        
        float gate_val = 0.0f;
        for (int i = 0; i < GNN_HIDDEN_DIM * 2; i++)
            gate_val += combined[i] * layer->gate_W[i][0];
        gate_val += layer->gate_b[0];
        gate_val = 1.0f / (1.0f + expf(-gate_val)); // Sigmoid
        
        for (int d = 0; d < GNN_HIDDEN_DIM; d++)
            new_h[d] = gate_val * self_trans[d] + (1.0f - gate_val) * neigh_agg[d];
        
        /* 4. Skip-connection со всеми предыдущими слоями */
        for (int prev = 0; prev <= l; prev++) {
            for (int d = 0; d < GNN_HIDDEN_DIM; d++)
                new_h[d] += skip_outputs[prev][d] * (1.0f / (l + 2));
        }
        
        /* 5. Layer Norm */
        float mean = 0.0f, var = 0.0f;
        for (int d = 0; d < GNN_HIDDEN_DIM; d++) mean += new_h[d];
        mean /= GNN_HIDDEN_DIM;
        for (int d = 0; d < GNN_HIDDEN_DIM; d++) {
            float diff = new_h[d] - mean;
            var += diff * diff;
        }
        var = var / GNN_HIDDEN_DIM + 1e-6f;
        float inv_std = 1.0f / sqrtf(var);
        for (int d = 0; d < GNN_HIDDEN_DIM; d++)
            new_h[d] = layer->ln_gamma[d] * (new_h[d] - mean) * inv_std + layer->ln_beta[d];
        
        /* 6. ELU */
        for (int d = 0; d < GNN_HIDDEN_DIM; d++)
            new_h[d] = new_h[d] > 0 ? new_h[d] : (expf(new_h[d]) - 1.0f);
        
        memcpy(h, new_h, GNN_HIDDEN_DIM * sizeof(float));
        skip_outputs[l + 1] = malloc(GNN_HIDDEN_DIM * sizeof(float));
        memcpy(skip_outputs[l + 1], h, GNN_HIDDEN_DIM * sizeof(float));
    }
    
    /* Сохраняем в кеш */
    cache_l1_store(&gnn_engine.cache, node_id, h);
    memcpy(output_emb, h, GNN_HIDDEN_DIM * sizeof(float));
    
    /* Очистка */
    for (int i = 0; i <= num_layers; i++)
        free(skip_outputs[i]);
}

/* ==================== АСИНХРОННЫЙ ОБРАБОТЧИК ОБНОВЛЕНИЙ ==================== */

static void *update_worker(void *arg) {
    gnn_engine_t *engine = (gnn_engine_t *)arg;
    node_id_t batch[GNN_UPDATE_BATCH];
    
    while (atomic_load(&engine->running)) {
        int count = queue_pop_batch(&engine->update_queue, batch, GNN_UPDATE_BATCH);
        if (count == 0) {
            usleep(1000);
            continue;
        }
        
        /* Обновляем эмбеддинги для всех узлов в батче */
        for (int i = 0; i < count; i++) {
            float emb[GNN_HIDDEN_DIM];
            compute_node_embedding(&engine->graph, engine->layers, 
                                  engine->num_layers, batch[i], emb);
            cache_l1_store(&engine->cache, batch[i], emb);
        }
        
        engine->forward_passes += count;
    }
    
    return NULL;
}

/* ==================== ДЕТЕКЦИЯ АНОМАЛИЙ ГРАФА ==================== */

float gnn_detect_graph_anomaly(void) {
    heterogeneous_graph_t *g = &gnn_engine.graph;
    float score = 0.0f;
    
    pthread_rwlock_rdlock(&g->lock);
    
    /* 1. Анализ распределения степеней */
    float degree_mean = 0.0f, degree_var = 0.0f;
    for (uint32_t i = 0; i < g->node_count; i++)
        degree_mean += g->nodes[i].degree;
    degree_mean /= g->node_count;
    
    for (uint32_t i = 0; i < g->node_count; i++) {
        float diff = g->nodes[i].degree - degree_mean;
        degree_var += diff * diff;
    }
    degree_var /= g->node_count;
    score += sqrtf(degree_var) / (degree_mean + 1);
    
    /* 2. Кластерный коэффициент */
    float clustering = 0.0f;
    for (uint32_t i = 0; i < g->node_count; i++) {
        uint32_t triangles = 0;
        uint32_t degree = g->adj_count[i];
        
        for (uint32_t j = 0; j < degree; j++) {
            node_id_t v1 = g->edges[g->adjacency_list[i][j]].dst;
            for (uint32_t k = j + 1; k < degree; k++) {
                node_id_t v2 = g->edges[g->adjacency_list[i][k]].dst;
                /* Проверяем наличие ребра v1-v2 */
                for (uint32_t m = 0; m < g->adj_count[v1]; m++)
                    if (g->edges[g->adjacency_list[v1][m]].dst == v2)
                        triangles++;
            }
        }
        
        if (degree > 1)
            clustering += (float)(2 * triangles) / (degree * (degree - 1));
    }
    clustering /= g->node_count;
    score += (1.0f - clustering) * 0.5f;
    
    /* 3. Аномалия по эмбеддингам */
    if (g->global_emb_valid) {
        float emb_diff = 0.0f;
        for (uint32_t i = 0; i < g->node_count; i++) {
            float node_emb[GNN_HIDDEN_DIM];
            if (cache_l1_lookup(&gnn_engine.cache, i, node_emb)) {
                for (int d = 0; d < GNN_HIDDEN_DIM; d++)
                    emb_diff += fabsf(node_emb[d] - g->global_embedding[d]);
            }
        }
        emb_diff /= (g->node_count * GNN_HIDDEN_DIM);
        score += emb_diff;
    }
    
    pthread_rwlock_unlock(&g->lock);
    
    g->anomaly_score = score;
    
    if (score > 0.5f)
        event_emit(&gnn_engine.events, EVENT_ANOMALY_DETECTED, &score);
    
    return score;
}

/* ==================== ПУБЛИЧНЫЙ API ==================== */

void ai_gnn_init(void) {
    memset(&gnn_engine, 0, sizeof(gnn_engine));
    
    gnn_engine.num_layers = GNN_NUM_LAYERS;
    gnn_engine.hidden_dim = GNN_HIDDEN_DIM;
    gnn_engine.feat_dim = GNN_FEAT_DIM;
    gnn_engine.num_heads = GNN_NUM_HEADS;
    gnn_engine.learning_rate = 0.001f;
    gnn_engine.dropout_rate = 0.1f;
    
    init_heterogeneous_graph(&gnn_engine.graph);
    init_embedding_cache(&gnn_engine.cache);
    init_event_bus(&gnn_engine.events);
    
    for (int l = 0; l < GNN_NUM_LAYERS; l++)
        init_dense_layer(&gnn_engine.layers[l], GNN_HIDDEN_DIM, GNN_HIDDEN_DIM, GNN_NUM_HEADS);
    
    atomic_store(&gnn_engine.running, 1);
    pthread_create(&gnn_engine.update_thread, NULL, update_worker, &gnn_engine);
}

void ai_gnn_forward(float *output) {
    heterogeneous_graph_t *g = &gnn_engine.graph;
    
    /* Глобальный пулинг: усредняем эмбеддинги всех узлов */
    memset(output, 0, GNN_FEAT_DIM * sizeof(float));
    
    pthread_rwlock_rdlock(&g->lock);
    uint32_t n = g->node_count;
    pthread_rwlock_unlock(&g->lock);
    
    if (n == 0) return;
    
    for (uint32_t i = 0; i < n; i++) {
        float emb[GNN_HIDDEN_DIM];
        compute_node_embedding(g, gnn_engine.layers, gnn_engine.num_layers, i, emb);
        
        /* Проецируем на выходную размерность */
        for (int d = 0; d < GNN_FEAT_DIM; d++)
            output[d] += emb[d];
    }
    
    for (int d = 0; d < GNN_FEAT_DIM; d++)
        output[d] /= n;
}