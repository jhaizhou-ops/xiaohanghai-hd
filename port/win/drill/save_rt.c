#include <windows.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>
#include <locale.h>
extern int _fmode;__attribute__((constructor(101))) static void up(void){_fmode=_O_BINARY;_setmode(1,_O_BINARY);setlocale(LC_ALL,".UTF8");}
void *mmap(void*a,...){abort();}int mprotect(void*a,...){abort();}int munmap(void*a,...){abort();}
