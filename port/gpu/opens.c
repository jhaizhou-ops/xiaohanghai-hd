// 记下程序打开了哪些文件（Mac）：航行整幕要送哪些素材去 Windows，照这份单子来。mac.sh 编成动态库塞进去
#include <stdio.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
static void say(const char*p){static __thread int in;if(in||!p||!strncmp(p,"/System",7)||!strncmp(p,"/dev",4)||!strncmp(p,"/usr",4)||!strncmp(p,"/private/var",12)||!strncmp(p,"/Library",8))return;in=1;static FILE*f;if(!f&&getenv("OPENS"))f=fopen(getenv("OPENS"),"a");if(f)fprintf(f,"%s\n",p),fflush(f);in=0;}
int my_open(const char*p,int f,...){va_list a;va_start(a,f);int m=va_arg(a,int);va_end(a);say(p);return open(p,f,m);}
FILE*my_fopen(const char*p,const char*m){say(p);return fopen(p,m);}
__attribute__((used,section("__DATA,__interpose"))) static struct{const void*a,*b;}t[]={{my_open,open},{my_fopen,fopen}};
