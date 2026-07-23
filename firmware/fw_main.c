#include "../include/leviathan.h"
void fw_run_all(void){fw_uefi_bootkit();fw_intel_me();fw_amd_psp();fw_spi_flash();fw_bmc();fw_router_cfe();}
