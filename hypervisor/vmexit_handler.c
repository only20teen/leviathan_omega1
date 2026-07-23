#include "../include/leviathan.h"
void hv_vmexit_handler(void){u64 er=__vmx_vmread(VM_EXIT_REASON);switch(er){case EXIT_REASON_MSR_READ:break;case EXIT_REASON_MSR_WRITE:break;case EXIT_REASON_EPT_VIOLATION:break;}}
