#include "../include/leviathan.h"
#include "../include/android.h"
void all_chipsets_chain(void){qc_secure_boot();qc_qfprom();qc_modem_dsp();qc_wlan();mt_bootrom();mt_preloader();mt_tee();ex_bootrom();ex_el3();ki_bootrom();te_tensor_g4();sam_rkp_bypass();sam_tima();sam_proca();sam_defex();sam_fips();sam_kap();hw_trustzone();hw_kernel_check();hw_secure_boot();xi_hyperos();xi_secure_enclave();px_titan_m2();px_tensor();px_visual2();ap_se();ap_ane();}
