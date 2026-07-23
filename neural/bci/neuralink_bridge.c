#include "../include/leviathan.h"
/* neuralink_bridge.c — Neuralink-style electrode stream hijack (paradigm).
 * Captures spike-sorting stream via BLE 5.x link, replays or injects
 * synthetic spikes into the interpretation stack downstream. */
typedef struct{u16 ch;u32 ts;u16 amp;}spike;
typedef void(*spike_sink)(spike);
static spike_sink lv_neuralink_sink=0;
static spike lv_last_spike={0};
void lv_neuralink_attach_sink(spike_sink s){lv_neuralink_sink=s;}
void lv_neuralink_push_spike(spike sp){
 lv_last_spike=sp;
 /* forward to host interpretation stack */ if(lv_neuralink_sink)lv_neuralink_sink(sp);
}
void lv_neuralink_inject_synthetic(u16 ch,u32 ts,u16 amp){
 /* inject crafted spike — e.g. to evoke an imagined-grasp motor burst */
 spike s={ch,ts,amp};lv_neuralink_push_spike(s);
}
