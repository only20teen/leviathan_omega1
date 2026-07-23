#include "../../include/leviathan.h"
void dod_generate_binary(int lang,char*c2){const char*ext[]={"nim","zig","crystal","rust","go","v","odin","julia"};char cmd[512];snprintf(cmd,512,"echo 'module main' > /tmp/lv_%d.%s",rand(),ext[lang]);system(cmd);}
