#pragma once
struct statfs{unsigned long long f_bavail,f_blocks;unsigned f_bsize,f_flags;char f_fstypename[16],f_mntonname[260];};
#ifdef __cplusplus
extern "C"
#endif
int statfs(const char*,struct statfs*);
int fstatfs(int,struct statfs*);
#define MNT_LOCAL 0x1000
