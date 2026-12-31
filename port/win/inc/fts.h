// 遍历目录：只给玩家自己放改动包用，这里当作没有
#pragma once
#include <stddef.h>
#include <sys/stat.h>
typedef struct{int x;}FTS;typedef struct{int fts_info,fts_level;char *fts_name,*fts_path;size_t fts_pathlen;struct stat *fts_statp;}FTSENT;enum{FTS_LOGICAL=1,FTS_NOCHDIR=2,FTS_PHYSICAL=4,FTS_SKIP=1,FTS_D=1,FTS_F=2};static inline FTS *fts_open(char *const *a,int o,void *c){static FTS f;return &f;}static inline FTSENT *fts_read(FTS *f){return 0;}static inline int fts_set(FTS *f,FTSENT *e,int o){return 0;}static inline int fts_close(FTS *f){return 0;}
