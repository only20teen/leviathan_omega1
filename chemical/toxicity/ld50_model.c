#include "../include/leviathan.h"
/* ld50_model.c — toxicity LD50 / LC50 modeling. */
typedef struct{const char*agent;double ld50_mg_kg;double lc50_ppm;int route;}tox_entry;
static const tox_entry lv_tox_table[]={
 {"HCN",0.8,300,0},{"Sarin",0.07,35,0},{"VX",0.008,10,0},{"Cl2",0,10000,0},{0,0,0,0}
};
const tox_entry* lv_tox_lookup(const char*agent){for(int i=0;lv_tox_table[i].agent;i++)if(!strcmp(lv_tox_table[i].agent,agent))return &lv_tox_table[i];return 0;}
double lv_tox_lethal_dose(const tox_entry*t,double body_weight_kg){return t->ld50_mg_kg*body_weight_kg;}
double lv_tox_probit(double dose_mg_kg,double ld50_mg_kg){return 5+5*log10(dose_mg_kg/ld50_mg_kg);}
