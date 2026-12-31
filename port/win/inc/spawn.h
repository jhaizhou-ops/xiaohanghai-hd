// 另起程序：只有崩溃报告调 atos 时用，回“起不来”
#pragma once
#include <errno.h>
#include <sys/types.h>
typedef int posix_spawn_file_actions_t,posix_spawnattr_t;
static inline int posix_spawn_file_actions_init(int *a){return 0;}static inline int posix_spawn_file_actions_destroy(int *a){return 0;}static inline int posix_spawn_file_actions_adddup2(int *a,int b,int c){return 0;}static inline int posix_spawn_file_actions_addopen(int *a,int b,const char *p,int f,int m){return 0;}
static inline int posix_spawn(pid_t *pid,const char *p,const int *a,const int *t,char *const *v,char *const *e){return ENOENT;}static inline int posix_spawnp(pid_t *pid,const char *p,const int *a,const int *t,char *const *v,char *const *e){return ENOENT;}
