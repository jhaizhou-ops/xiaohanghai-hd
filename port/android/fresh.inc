// “有新版”在安卓上（app/fresh_do.h）：取文件、开网页都在 Java 那头，用系统的（Sea.java 的 look、site）。carry.inc 引入
#include "app/fresh.h"
#include "app/fresh_do.h"
extern "C" void shell_look(const char *url,const char *agent);extern "C" void shell_site(const char *url);
static void(^freshThen)(const void*,size_t,const char*);      // 一趟游戏只取一次
void fresh_get(const char *url,void(^then)(const void*,size_t,const char*)){freshThen=then;shell_look(url,FRESH_AGENT);}
bool fresh_open(const char *url){shell_site(url);return true;}
