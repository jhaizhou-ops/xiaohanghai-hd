// rom: 的读法在真 Windows 上的走查：hle_fs.c 原样包进来，标准输入一行一个名字，照原程序的接口开、读，字节原样写到标准输出。romdrill.py 拿去和原件对
#include "hle_fs.c"
#include <fcntl.h>
#include <io.h>
#include <windows.h>
__typeof__(g_flag) g_flag;void dm_log(const char *f,...){va_list a;va_start(a,f);vfprintf(stderr,f,a);va_end(a);fputc('\n',stderr);}uint64_t now_ns(void){return GetTickCount64()*1000000ull;}
int main(int n,char **v){
    _setmode(1,_O_BINARY);const size_t step=n>1?strtoull(v[1],0,0):1000003;uint8_t *b=malloc(step);char p[600];fs_mount_rom("rom",0,0);      // 一口读多少：故意不是 256 KB 的整数倍，段的接缝都要跨到
    while(fgets(p,sizeof p,stdin)){p[strcspn(p,"\r\n")]=0;uint64_t h=0;int64_t z=0;size_t got=1;if(fs_open(&h,p,1)||fs_size(&z,h)){fprintf(stderr,"[RED] 开不开 %s\n",p);return 2;}
        int64_t at=0;for(;at<z&&got;at+=(int64_t)got){if(fs_read(&got,h,at,b,step)||fwrite(b,1,got,stdout)!=got){fprintf(stderr,"[RED] 读不动 %s\n",p);return 3;}}
        if(at!=z){fprintf(stderr,"[RED] 短了 %s\n",p);return 4;}fs_close(h);}
    return 0;}
