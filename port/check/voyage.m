// 无画面地开一局。原生、译文两边同一份源码，都走应用真用的接口（main/app/link.h）。用法：voyage <剧本> <存档目录> <写到哪>。工作目录要在 main/coasts/sailing
#import <Foundation/Foundation.h>
#include "bridge.h"
#include <unistd.h>
// 捏船台、捏的船在这儿都没有：全答空。真有的那份在时让位
#define NONE(f) __attribute__((weak)) long f(){return 0;}
NONE(bench_asks)NONE(bench_swaps)NONE(bench_back)NONE(bench_can)NONE(bench_close)NONE(bench_cloth)NONE(bench_codes)NONE(bench_draw)NONE(bench_dye)NONE(bench_easel)NONE(bench_edge)NONE(bench_extras)NONE(bench_hit)NONE(bench_icon)NONE(bench_items)NONE(bench_load)NONE(bench_on)NONE(bench_open)NONE(bench_page)NONE(bench_page_name)NONE(bench_pick)NONE(bench_plan)NONE(bench_portrait)NONE(bench_ramp)NONE(bench_ready)NONE(bench_said)NONE(bench_scan)NONE(bench_seq)NONE(bench_shield)NONE(bench_specs)NONE(bench_touch)NONE(bench_turn)NONE(bench_wheel)NONE(bench_word)NONE(forge_lost)NONE(forge_shut)NONE(forge_tell)NONE(forge_again)NONE(forge_warm)NONE(forge_put)NONE(forge_start)NONE(bench_home)NONE(share_codes)NONE(share_read)
static double now(void){return clock_gettime_nsec_np(CLOCK_MONOTONIC)*1e-9;}static double t0;
#define SAY(...) do{fprintf(stderr,"[剧本 %.2f] ",now()-t0);fprintf(stderr,__VA_ARGS__);fputc('\n',stderr);}while(0)
static CoreNews hear(int want,double secs){                // 等一条消息；主队列照转（内核有事会排到主线程）
    static const char *N[]={[CORE_LEAVING]="码头出港",[CORE_ASLEEP]="睡下",[CORE_REPLY]="值完一班",[CORE_SHOWN]="画面好了",[CORE_QUIT]="内核退了",[CORE_LOADING]="读别的档",[CORE_QUAY]="码头页",[CORE_TITLE]="到标题"};
    for(const double end=now()+secs;now()<end;){@autoreleasepool{[NSRunLoop.mainRunLoop runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:.01]];}
        for(CoreNews n;(n=core_news()).kind;){SAY("消息 %d %s %d",n.kind,n.kind<=CORE_TITLE&&N[n.kind]?N[n.kind]:"",n.port);if((n.kind==want&&want>0)||n.kind==CORE_QUIT)return n;}}
    return (CoreNews){0};
}
int main(int n,char **v){
    if(n<4){fprintf(stderr,"voyage <剧本> <存档目录> <写到哪>\n");return 2;}t0=now();
    if(!strcmp(v[1],"month")){setenv("SCRIPT_OUT",v[3],1);setenv("DM_FIXED_TIME","1766534400",1);setenv("TZ","UTC",1);core_boot(v[2],true);hear(-1,90);SAY("剧本没做完");return 1;}      // 第三关：见 world.c
    core_boot(v[2],true);if(hear(CORE_TITLE,60).kind!=CORE_TITLE){SAY("没到标题");return 1;}
    SAY("到标题");core_curtain();CoreTitle t={0};for(int i=0;i<200;i++){hear(-1,.05);core_title(&t);if(t.up)break;}
    for(int i=0;i<t.n;i++)SAY("选单 %d %s %s",i,t.item[i].name,t.item[i].on?"":"（灰）");
    if(!t.up){SAY("选单没出来");return 1;}
    if(!strcmp(v[1],"title"))_exit(0);
    int pick=0;while(pick<t.n&&!t.item[pick].on)pick++;core_pick(pick);SAY("点了第 %d 项",pick);CoreNews k=hear(CORE_SHOWN,20);SAY("下一页 %s",k.kind==CORE_SHOWN?"翻开了":"没来");_exit(k.kind!=CORE_SHOWN);
}
