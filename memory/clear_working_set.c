#include "../include/leviathan.h"
void mf_clear_working_set(void){HANDLE h=GetCurrentProcess();SetProcessWorkingSetSize(h,(SIZE_T)-1,(SIZE_T)-1);}
