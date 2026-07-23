#include "../include/leviathan.h"
/* checkpoint.c — weight serialization / hot reload.
 * Magic prefix | version | shape table | weights (raw floats). */
static const u32 LV_CK_MAGIC=0x4E4B3156; /* "NK1\0" */
int lv_checkpoint_save(const char*path,void**layers,int*shape,int n){
 FILE*f=fopen(path,"wb");if(!f)return -1;fwrite(&LV_CK_MAGIC,4,1,f);
 u32 v=1;fwrite(&v,4,1,f);fwrite(&n,4,1,f);
 for(int l=0;l<n;l++)fwrite(&shape[l],4,1,f);
 for(int l=0;l<n;l++){int sz=shape[l];fwrite(layers[l],sz*sizeof(float),1,f);}
 fclose(f);return 0;
}
int lv_checkpoint_load(const char*path,void**layers,int*shape,int max_n){
 FILE*f=fopen(path,"rb");if(!f)return -1;u32 m,v;int n;
 if(fread(&m,4,1,f)!=1||m!=LV_CK_MAGIC){fclose(f);return -1;}
 fread(&v,4,1,f);fread(&n,4,1,f);if(n>max_n){fclose(f);return -1;}
 for(int l=0;l<n;l++)fread(&shape[l],4,1,f);
 for(int l=0;l<n;l++){int sz=shape[l];fread(layers[l],sz*sizeof(float),1,f);}
 fclose(f);return n;
}
