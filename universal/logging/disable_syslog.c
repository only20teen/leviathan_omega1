#include "../../include/leviathan.h"
void log_disable_syslog(void){#ifdef __linux__system("service rsyslog stop 2>/dev/null;systemctl stop rsyslog 2>/dev/null;killall syslogd 2>/dev/null");#endif}
