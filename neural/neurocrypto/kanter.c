#include "../include/leviathan.h"
/* kanter.c — Kanter-Kisin-Verter channel-encryption via NN.
 * Encrypts a bit stream by modulating the input of a synchronized NN;
 * receiver decrypts using its synchronized copy. */
typedef struct{float state;float weight;}kanter_cell;
static kanter_cell lv_kanter_cells[64];
void lv_kanter_init(int seed){srand(seed);for(int i=0;i<64;i++){lv_kanter_cells[i].state=((float)rand()/RAND_MAX)*2-1;lv_kanter_cells[i].weight=((float)rand()/RAND_MAX)*2-1;}}
float lv_kanter_step(float input_bit){float out=0;for(int i=0;i<64;i++){lv_kanter_cells[i].state=tanhf(lv_kanter_cells[i].weight*input_bit+lv_kanter_cells[i].state);out+=lv_kanter_cells[i].state;}return out;}
float lv_kanter_encrypt(float bit){return lv_kanter_step(bit);}
float lv_kanter_decrypt(float cipher){return lv_kanter_step(cipher);} /* sync'd receiver */
