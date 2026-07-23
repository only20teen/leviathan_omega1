#include "../include/leviathan.h"
void hv_ept_hook(void*t,void*hk){u64 tp=(u64)t>>12;u64 hp=(u64)hk>>12;u64*ept=(u64*)g_hv.ept_pml4_pa;ept[tp]=hp<<12|7;__vmx_invept(INVEPT_SINGLE_CONTEXT,0);}
