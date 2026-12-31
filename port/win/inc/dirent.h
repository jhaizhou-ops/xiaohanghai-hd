// 目录：自带的那份不报是文件还是文件夹，这里自己写（实现在 port/win/apple.c）
#pragma once
#include <sys/stat.h>
enum{DT_UNKNOWN=0,DT_DIR=4,DT_REG=8,DT_LNK=10};struct dirent{unsigned long long d_ino;int d_namlen;unsigned char d_type;char d_name[1024];};typedef struct Dir DIR;
#ifdef __cplusplus
extern "C" {
#endif
DIR *opendir(const char*);struct dirent *readdir(DIR*);int closedir(DIR*);void rewinddir(DIR*);int dirfd(DIR*);int fstatat(int,const char*,struct stat*,int);
#ifdef __cplusplus
}
#endif
#define AT_SYMLINK_NOFOLLOW 0
