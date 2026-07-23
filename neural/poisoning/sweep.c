#include "../include/leviathan.h"
/* sweep.c — power-sweep poisoning.
 * Tries escalating gamma values over FL rounds; stops when accuracy drop
 * is detected by defender (then retreats to last successful value). */
float lv_sweep_next_gamma(float current,float step,int defender_caught){
 if(defender_caught)return current-step*0.5f; /* retreat */
 return current+step; /* escalate */
}
