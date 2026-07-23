#include "../include/leviathan.h"
/* mmap_weights.c — memory-mapped weight file loader.
 * Avoids load time for large models by mmap-ing the weight file. */
void*lv_mmap_weights(const char*path,u64*file_size_out){
 HANDLE f=CreateFileA(path,0x80000000,1,0,3,0x8000000/* FILE_FLAG_NO_BUFFERING */,0);
 if(f==INVALID_HANDLE_VALUE)return 0;
 LARGE_INTEGER sz;GetFileSizeEx(f,&sz);if(file_size_out)*file_size_out=(u64)sz.QuadPart;
 HANDLE m=CreateFileMappingA(f,0,0x02/* PAGE_READONLY */,0,0,0);
 CloseHandle(f);if(!m)return 0;
 void*view=MapViewOfFile(m,0x04/* FILE_MAP_READ */,0,0,0);
 CloseHandle(m);return view;
}
void lv_munmap_weights(void*view){if(view)UnmapViewOfFile(view);}
