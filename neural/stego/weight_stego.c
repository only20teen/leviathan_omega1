#include "../include/leviathan.h"
/* weight_stego.c — LSB + sign-bit weight channel.
 * Embeds payload bits into LSB of selected weights; avoids affecting
 * prediction quality when weights are float32. */
void lv_weight_stego_embed(float*weights,int n,const u8*payload,int payload_bits){
 int bit_idx=0;
 for(int i=0;i<n&&bit_idx<payload_bits*8;i++){
  u32*bits=(u32*)&weights[i];
  *bits=(*bits&~1u)|((payload[bit_idx/8]>>(bit_idx%8))&1);
  bit_idx++;
 }
}
void lv_weight_stego_extract(const float*weights,int n,u8*payload,int payload_bytes){
 int bit_idx=0;
 for(int i=0;i<n&&bit_idx<payload_bytes*8;i++){
  u32 bits=*(const u32*)&weights[i];
  payload[bit_idx/8]|=((bits&1)<<(bit_idx%8));
  bit_idx++;
 }
}
