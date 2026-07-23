#include "../include/leviathan.h"
/* voltage_glitch.c — voltage glitching for fault injection.
 * Drop Vcc briefly to cause CPU skip (e.g. skip a conditional branch). */
typedef struct{double vcc;double drop_v;double duration_ns;}glitch;
double lv_glitch_energy(const glitch*g){ /* energy not delivered during drop */
 double P_nominal=0.5; /* nominal CPU power W */ double dt=g->duration_ns*1e-9;
 return P_nominal*dt*(g->drop_v/g->vcc);
}
int lv_glitch_will_skip(const glitch*g,double setup_margin_ns,double hold_margin_ns){
 /* skip probability proportional to drop ratio & timing margin overlap */ double ratio=g->drop_v/g->vcc;
 if(ratio<0.3)return 0;if(g->duration_ns<setup_margin_ns)return 0;if(g->duration_ns<hold_margin_ns)return 0;
 return 1;
}
