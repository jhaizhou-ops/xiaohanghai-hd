// 无画面地起内核：顶掉 towns/host/front.m（窗口、按键）。环境变量照那边一字不差，声音先关着。main 就是 port/check/voyage.m 的 month 那一条：剧本见 port/check/world.c
#include <pthread.h>
#include <sys/stat.h>
#include <mach/mach_time.h>
#include "bridge.h"
#include "front.h"
#include "../../../../app/screen.h"
int dm_main(int,char**);
int front_window_covered(void){return 1;}int front_screen_max_fps(void){return 60;}int front_screen_capable_fps(void){return 60;}int front_screen_variable_refresh(void){return 0;}int front_display_pixels(int *w,int *h){return 0;}
void front_run(void(*guest)(void)){guest();}
static Screen scr;const Screen *shell_screen(void){return &scr;}
static char own[600],host_[1200];
static void *run(void *none){char *a[]={"kernel",host_,NULL};dm_main(2,a);fprintf(stderr,"[内核] 自己结束了\n");logbook_tell(CORE_QUIT,-1);return NULL;}
// 用法：voyage.exe <数据目录> <存档目录> <写到哪>。数据目录里有 baked/、romfs.pack、font/
int main(int n,char **v){
    if(n<4){fprintf(stderr,"voyage <数据目录> <存档目录> <写到哪>\n");return 2;}setvbuf(stderr,NULL,_IONBF,0);
    const char *d=v[1];char t[800];snprintf(own,sizeof own,"%s/../own",v[3]);mkdir(own,0755);snprintf(t,sizeof t,"%s/temp",own);mkdir(t,0755);scr=screen_make(1920,1080,1920,1080,0,0,0,0,0);
    #define E(k,...) snprintf(t,sizeof t,__VA_ARGS__);setenv(k,t,1)
    setenv("SCRIPT_OUT",v[3],1);setenv("DM_FIXED_TIME","1766534400",1);setenv("TZ","UTC",1);
    E("DM_ROOT","%s",own);E("DM_TEMP","%s/temp",own);E("DM_SAVE","%s",v[2]);E("DM_SAVE_BACKUPS","0");E("DM_ROMFS","%s/romfs.pack",d);E("DM_LANG","zh-Hans");E("DM_OPMODE","0");E("DM_AUDIO","0");E("DM_AUDIO_MUTE","1");snprintf(host_,sizeof host_,"%s/baked",d);
    logbook_title_first();pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,64u<<20);pthread_t p;pthread_create(&p,&a,run,NULL);
    for(const double end=clock_gettime_nsec_np(CLOCK_MONOTONIC)*1e-9+atof(getenv("SECS")?getenv("SECS"):"120");clock_gettime_nsec_np(CLOCK_MONOTONIC)*1e-9<end;usleep(20000))for(CoreNews k;(k=core_news()).kind;){fprintf(stderr,"[剧本] 消息 %d %d\n",k.kind,k.port);if(k.kind==CORE_QUIT)return 1;}
    void w_threads(void);w_threads();fprintf(stderr,"[剧本] 没做完\n");return 1;
}
