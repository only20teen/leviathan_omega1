#include "../include/leviathan.h"
void dv_zigbee(void){int f=open("/dev/ttyACM0",O_RDWR);if(f>=0){u8 cmd[]={0xFE,0,0x21,2,0x23};write(f,cmd,sizeof(cmd));close(f);}}
