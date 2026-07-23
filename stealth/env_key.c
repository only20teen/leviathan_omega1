#include "../include/leviathan.h"
int lv_env_key_check(void){char h[256]={0};gethostname(h,256);u8 k[32];sha3_256((u8*)h,(u32)strlen(h),k);return(k[0]==0x4C&&k[1]==0x56)?1:0;}
