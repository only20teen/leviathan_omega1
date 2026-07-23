#include "../include/leviathan.h"
void hv_setup_vmcs(void){__vmx_vmwrite(GUEST_CR0,__readcr0());__vmx_vmwrite(GUEST_CR3,__readcr3());__vmx_vmwrite(GUEST_CR4,__readcr4());}
