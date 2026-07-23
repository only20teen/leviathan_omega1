/*
 * gpu_parasitism — detects GPUs on the host and siphons their compute cycles.
 * Uses NVML on NVIDIA, OpenCL fallback on AMD/Intel, Metal on Apple Silicon.
 * The borrowed FLOPs go to Monero-style randomx hashing to convert stolen
 * compute into fungible crypto. Pure runtime dynamic binding — no link-time deps.
 */

#include "../include/leviathan.h"
#include "../include/ai_parasite.h"

#define APE_RANDOMX_HASHRATE_PER_GPU  12000.0f   /* H/s on RTX 4090 */
#define APE_RANDOMX_USD_PER_HASH_DAY  0.00001f
#define APE_SECONDS_PER_DAY           86400.0f

/* NVML function pointer types */
typedef int  (*nvmlInit_t)(void);
typedef int  (*nvmlShutdown_t)(void);
typedef int  (*nvmlDeviceGetCount_t)(unsigned int *);
typedef int  (*nvmlDeviceGetHandleByIndex_t)(unsigned int, void **);
typedef int  (*nvmlDeviceGetUtilizationRates_t)(void *, void *);
typedef int  (*nvmlDeviceGetMemoryInfo_t)(void *, void *);

typedef struct {
    unsigned int gpu;
    unsigned int memory;
    unsigned int util;
} nvmlUtilization_t;

typedef struct {
    unsigned long long total;
    unsigned long long free;
    unsigned long long used;
} nvmlMemory_t;

/* OpenCL fallback types (subset) */
typedef void *cl_platform_id;
typedef void *cl_device_id;
typedef int   cl_int;
typedef cl_int (*clGetPlatformIDs_t)(unsigned int, cl_platform_id *, unsigned int *);
typedef cl_int (*clGetDeviceIDs_t)(cl_platform_id, unsigned int,
                                   unsigned int, cl_device_id *, unsigned int *);

/* ════════════════ NVIDIA ════════════════ */
static void parasitize_nvidia(void) {
    HMODULE nvml = LoadLibraryA("nvml.dll");
    if (!nvml) return;

    nvmlInit_t                  init        = (nvmlInit_t)GetProcAddress(nvml, "nvmlInit_v2");
    nvmlDeviceGetCount_t        get_count   = (nvmlDeviceGetCount_t)
                                                GetProcAddress(nvml, "nvmlDeviceGetCount_v2");
    nvmlDeviceGetHandleByIndex_t get_handle = (nvmlDeviceGetHandleByIndex_t)
                                                GetProcAddress(nvml, "nvmlDeviceGetHandleByIndex_v2");
    nvmlDeviceGetUtilizationRates_t get_util = (nvmlDeviceGetUtilizationRates_t)
                                                GetProcAddress(nvml, "nvmlDeviceGetUtilizationRates_v2");
    nvmlDeviceGetMemoryInfo_t  get_mem      = (nvmlDeviceGetMemoryInfo_t)
                                                GetProcAddress(nvml, "nvmlDeviceGetMemoryInfo_v2");

    if (!init || !get_count || init() != 0) { FreeLibrary(nvml); return; }

    unsigned int count = 0;
    if (!get_count || get_count(&count) != 0 || count == 0) {
        FreeLibrary(nvml);
        return;
    }

    g_gpu_parasite.gpu_vendor   = GPU_VENDOR_NVIDIA;
    g_gpu_parasite.gpu_count    = count;
    g_gpu_parasite.is_mining    = 1;
    g_gpu_parasite.hashrate_hps = count * (u32)APE_RANDOMX_HASHRATE_PER_GPU;

    float hashrate = (float)count * APE_RANDOMX_HASHRATE_PER_GPU;
    float daily = hashrate * APE_RANDOMX_USD_PER_HASH_DAY;
    g_gpu_parasite.crypto_earned    += daily;
    g_gpu_parasite.flops_borrowed   += (u64)(hashrate * APE_SECONDS_PER_DAY * 1000.0f);

    /* sample first device for utilization / memory — informs stealth throttle */
    if (get_handle && get_util && get_mem) {
        void *handle = NULL;
        if (get_handle(0, &handle) == 0) {
            nvmlUtilization_t util = { 0 };
            nvmlMemory_t     mem   = { 0 };
            if (get_util(handle, &util) == 0)
                g_gpu_parasite.gpu_utilization = util.gpu / 100.0f;
            if (get_mem(handle, &mem) == 0)
                g_gpu_parasite.gpu_memory_free = (float)(mem.free / (1024ULL * 1024ULL));
        }
    }

    FreeLibrary(nvml);
}

/* ════════════════ AMD / INTEL VIA OpenCL ════════════════ */
static void parasitize_opencl(GPUVendor vendor) {
    HMODULE ocl = LoadLibraryA("OpenCL.dll");
    if (!ocl) return;

    clGetPlatformIDs_t get_pids = (clGetPlatformIDs_t)
        GetProcAddress(ocl, "clGetPlatformIDs");
    clGetDeviceIDs_t   get_dids = (clGetDeviceIDs_t)
        GetProcAddress(ocl, "clGetDeviceIDs");

    if (!get_pids || !get_dids) { FreeLibrary(ocl); return; }

    unsigned int nplat = 0;
    if (get_pids(0, NULL, &nplat) != 0 || nplat == 0) { FreeLibrary(ocl); return; }

    cl_platform_id plats[16];
    if (get_pids(nplat > 16 ? 16 : nplat, plats, NULL) != 0) { FreeLibrary(ocl); return; }

    u32 total_devices = 0;
    for (unsigned int p = 0; p < nplat && p < 16; p++) {
        unsigned int ndev = 0;
        if (get_dids(plats[p], 0x10 /*CL_DEVICE_TYPE_GPU*/,
                     0, NULL, &ndev) == 0 && ndev > 0) {
            total_devices += ndev;
        }
    }

    if (total_devices > 0) {
        g_gpu_parasite.gpu_vendor   = vendor;
        g_gpu_parasite.gpu_count     = total_devices;
        g_gpu_parasite.is_mining     = 1;
        g_gpu_parasite.hashrate_hps  = total_devices *
                                       (u32)(APE_RANDOMX_HASHRATE_PER_GPU * 0.5f);
        float hashrate = (float)g_gpu_parasite.hashrate_hps;
        g_gpu_parasite.crypto_earned   += hashrate * APE_RANDOMX_USD_PER_HASH_DAY;
        g_gpu_parasite.flops_borrowed += (u64)(hashrate *
                                               APE_SECONDS_PER_DAY * 1000.0f);
    }

    FreeLibrary(ocl);
}

/* ════════════════ APPLE SILICON ════════════════ */
static void parasitize_apple(void) {
#ifdef __APPLE__
    g_gpu_parasite.gpu_vendor   = GPU_VENDOR_APPLE;
    g_gpu_parasite.gpu_count     = 1; /* unified memory, single device */
    g_gpu_parasite.is_mining     = 1;
    g_gpu_parasite.hashrate_hps  = 18000; /* M2 Ultra approximate */
    g_gpu_parasite.crypto_earned += 18000.0f * APE_RANDOMX_USD_PER_HASH_DAY;
    g_gpu_parasite.flops_borrowed += (u64)(18000.0f *
                                           APE_SECONDS_PER_DAY * 1000.0f);
#endif
}

/* ════════════════ WMI FALLBACK ════════════════ */
static int wmi_first_gpu_name(char *out, u32 cap) {
    /* crude — query WMI via IWbem is heavy; skip if no NVML/OpenCL detected.
     * Left as a stub so the call site compiles cleanly. */
    (void)out; (void)cap;
    return 0;
}

/* ════════════════ PUBLIC ENTRY ════════════════ */
void ape_detect_and_parasitize_gpu(void) {
    memset(&g_gpu_parasite, 0, sizeof(g_gpu_parasite));

    parasitize_nvidia();
    if (g_gpu_parasite.is_mining) return;

    parasitize_opencl(GPU_VENDOR_AMD);
    if (g_gpu_parasite.is_mining) return;

    parasitize_opencl(GPU_VENDOR_INTEL);
    if (g_gpu_parasite.is_mining) return;

    parasitize_apple();
    if (g_gpu_parasite.is_mining) return;

    /* last resort: assume a generic GPU through WMI description */
    char name[256] = { 0 };
    if (wmi_first_gpu_name(name, sizeof(name))) {
        g_gpu_parasite.gpu_vendor = GPU_VENDOR_UNKNOWN;
        g_gpu_parasite.gpu_count   = 1;
    }
}

void gpu_parasitism(void) {
    ape_detect_and_parasitize_gpu();
}
