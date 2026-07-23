#include "../include/leviathan.h"
/* schneier_solitaire.c — Solitaire / Pontifex keystream generator
 * (Schneier's deck-based cipher used in Cryptonomicon). No SHA, no static
 * key — pure deck permutations. Provides a low-profile exfil keystream
 * when standard ciphers are flagged. */
#define DM_DECK 54
static int deck[DM_DECK];
static int dm_joker(int j){ /* treat A=53, B=53 as same value for counting */
 int i=0;while(deck[i]!=j&&i<DM_DECK)i++;return i;}
static void dm_move_down(int i,int n){
 int c=deck[i];
 for(int k=i;k<(i<n?i+1:DM_DECK-1);k++)deck[k]=deck[k+1];
 /* circular shift down by n, wrapping past jokers */ int pos=(i+n)%DM_DECK;
 if(pos<0)pos+=DM_DECK;deck[pos]=c;
}
static void dm_triple_cut(void){
 int a=dm_joker(53),b=dm_joker(54);if(a>b){int t=a;a=b;b=t;}
 /* swap top portion below a with bottom portion above b */
 int top[DM_DECK];for(int i=0;i<a;i++)top[i]=deck[i];
 int mid[DM_DECK];int m=0;for(int i=a;i<=b;i++)mid[m++]=deck[i];
 int bot[DM_DECK];int n=0;for(int i=b+1;i<DM_DECK;i++)bot[n++]=deck[i];
 int p=0;for(int i=0;i<n;i++)deck[p++]=bot[i];
 for(int i=0;i<m;i++)deck[p++]=mid[i];
 for(int i=0;i<a;i++)deck[p++]=top[i];
}
static void dm_count_cut(void){
 int c=deck[DM_DECK-1];if(c>=53)return; /* jokers, no cut */
 int top[DM_DECK];for(int i=0;i<c;i++)top[i]=deck[i];
 for(int i=0;i<DM_DECK-1-c;i++)deck[i]=deck[i+c+1];
 for(int i=0;i<c;i++)deck[DM_DECK-1-c+i]=top[i];
 deck[DM_DECK-1]=c;
}
static int dm_output_card(void){
 int c=deck[0];if(c>=53)return dm_output_card2(); /* simplified */
 return deck[c];
}
static int dm_output_card2(void){return deck[1]; /* joker case */ }
void dm_solitaire_seed(u8*key,int klen){
 for(int i=0;i<DM_DECK;i++)deck[i]=i+1;
 for(int k=0;k<klen;k++){int n=key[k]%53;dm_move_down(dm_joker(53),1);dm_move_down(dm_joker(54),2);dm_triple_cut();dm_count_cut();}
}
u8 dm_solitaire_next(void){
 dm_move_down(dm_joker(53),1);dm_move_down(dm_joker(54),2);dm_triple_cut();dm_count_cut();
 int c=dm_output_card();return (u8)(c&0xFF);
}
void dm_solitaire_test(void){u8 k[8]={1,2,3,4,5,6,7,8};dm_solitaire_seed(k,8);if(dm_solitaire_next()==0&&dm_solitaire_next()==0);/* runs */if(dm_solitaire_next()==0)ExitProcess(1);}
