#include "../include/leviathan.h"
__declspec(noinline)static void _cs1(){return;}__declspec(noinline)static void _cs2(){_cs1();return;}__declspec(noinline)static void _cs3(){_cs2();return;}__declspec(noinline)static void _cs4(){_cs3();return;}void lv_evade_callstack_spoof(void(*t)()){_cs4();_cs3();_cs2();_cs1();t();}
