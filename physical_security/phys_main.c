#include "../include/leviathan.h"
void phys_run_all(void){phys_smart_lock();phys_rfid_door();phys_alarm_jam();phys_cctv_loop();phys_elevator();}
