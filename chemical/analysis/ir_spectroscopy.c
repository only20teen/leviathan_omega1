#include "../include/leviathan.h"
/* ir_spectroscopy.c — IR absorption fingerprint model.
 * Returns expected wavenumber for common functional groups. */
typedef struct{const char*group;double wn_cm;double intensity;}ir_peak;
static const ir_peak lv_ir_table[]={
 {"O-H",3400,0.9},{"N-H",3300,0.7},{"C-H",2900,0.8},{"C≡N",2250,0.6},
 {"C=O",1700,0.9},{"C=C",1650,0.5},{"C-O",1100,0.7},{"C-Cl",700,0.6},{0,0,0}
};
const ir_peak* lv_ir_lookup(const char*group){
 for(int i=0;lv_ir_table[i].group;i++)if(!strcmp(lv_ir_table[i].group,group))return &lv_ir_table[i];
 return 0;
}
int lv_ir_match(double wn_cm,double*observed_wn,int n_peaks,double tolerance){
 for(int i=0;i<n_peaks;i++)if(fabs(observed_wn[i]-wn_cm)<tolerance)return 1;return 0;
}
