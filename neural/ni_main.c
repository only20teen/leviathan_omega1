#include "../include/leviathan.h"
void ni_bci(void){/* dispatched into bci/ subfolder */}
void ni_neuralink(void){/* dispatched into bci/neuralink_bridge.c */}
void ni_emg(void){/* dispatched into signal/ for EMG processing */}
void ni_run_all(void){ni_bci();ni_neuralink();ni_emg();}
