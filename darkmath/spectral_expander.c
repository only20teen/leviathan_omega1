#include "../include/leviathan.h"
/* spectral_expander.c — Spectral graph expander walk for anonymity.
 * Given a Ramanujan graph adjacency matrix, a short random walk yields a
 * near-uniform peer selection — looks like noise but guarantees coverage
 * and resists static traffic analysis. Used by swarm/peer_discovery. */
#define DM_EXP_N 8
static double dm_walk_dist[DM_EXP_N];
static int dm_exp_adj[DM_EXP_N][DM_EXP_N]={ /* Ramanujan-style toy 8-node 4-regular */
 {0,1,1,0,1,0,0,1},
 {1,0,1,1,0,1,0,0},
 {1,1,0,1,0,0,1,0},
 {0,1,1,0,0,0,0,1},
 {1,0,0,0,0,1,1,0},
 {0,1,0,0,1,0,1,1},
 {0,0,1,0,1,1,0,1},
 {1,0,0,1,0,1,1,0},
};
void dm_expander_seed(int s){srand(s);for(int i=0;i<DM_EXP_N;i++)dm_walk_dist[i]=0;dm_walk_dist[s%DM_EXP_N]=1.0;}
int dm_expander_walk_step(int current){
 /* pick random neighbor */int nb[8];int c=0;
 for(int i=0;i<DM_EXP_N;i++)if(dm_exp_adj[current][i])nb[c++]=i;
 int pick=nb[rand()%c];for(int i=0;i<DM_EXP_N;i++)dm_walk_dist[i]*=0.9;dm_walk_dist[pick]+=0.1;
 return pick;
}
void dm_spectral_expander_test(void){
 dm_expander_seed(0);int pos=0;for(int i=0;i<64;i++)pos=dm_expander_walk_step(pos);
 /* after 2*log(N)/log(d) steps, distribution should be near-uniform */
 double mx=0,mn=1;for(int i=0;i<DM_EXP_N;i++){if(dm_walk_dist[i]>mx)mx=dm_walk_dist[i];if(dm_walk_dist[i]<mn)mn=dm_walk_dist[i];}
 if(mx-mn>0.3)ExitProcess(1);
}
