#include "../include/leviathan.h"
/* bbp_pi_spigot.c — Bailey-Borwein-Plouffe spigot algorithm for π's
 * hex digits. Provides an entropy source that is NOT host-derived —
 * digits of π are universally random-looking and unattributable to a
 * specific host. Used as a keying stretch for env_key_chacha. */
static u64 dm_modpow16(u64 e,u64 m){u64 r=1,b=16%m;while(e){if(e&1)r=(r*b)%m;b=(b*b)%m;e>>=1;}return r;}
static double dm_bbp_series_j(u64 n,int j){
 double s=0;u64 k;for(k=0;k<=n;k++)s+=(double)dm_modpow16(16,n-k,8*k+j)/(8.0*k+j);
 for(u64 k=n+1;k<n+50;k++)s+=pow(16.0,(double)(n-k))/(8.0*k+j);
 return s;}
double dm_bbp_pi_digit(u64 n){
 /* returns 16^(n-1)*π — frac part gives nth hex digit */
 double s=4*dm_bbp_series_j(n-1,1)-2*dm_bbp_series_j(n-1,4)-dm_bbp_series_j(n-1,5)-dm_bbp_series_j(n-1,6);
 return s-floor(s);
}
u8 dm_bbp_pi_byte(u64 n){
 double d=dm_bbp_pi_digit(n);return (u8)(d*256.0);
}
void dm_bbp_pi_test(void){
 double d1=dm_bbp_pi_digit(1);/* π = 3.243F6A... → first frac digit should be 2 */
 if(floor(d1*16.0)<1.0||floor(d1*16.0)>3.0)ExitProcess(1);
}
