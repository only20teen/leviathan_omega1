#include "../include/leviathan.h"
void hv_msr_hook(u32 msr,u64 v){__writemsr(msr,v);__vmx_vmwrite(VM_EXIT_MSR_STORE_ADDR,v);}
