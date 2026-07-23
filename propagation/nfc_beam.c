#include "../include/leviathan.h"
void lv_prop_nfc(void){HMODULE w=LoadLibraryA("winscard.dll");if(w){typedef LONG(WINAPI*SCardEstablishContext_t)(DWORD,LPCVOID,LPCVOID,LPSCARDCONTEXT);SCardEstablishContext_t f=(SCardEstablishContext_t)GetProcAddress(w,"SCardEstablishContext");if(f){SCARDCONTEXT ctx;f(SCARD_SCOPE_SYSTEM,0,0,&ctx);}FreeLibrary(w);}}
