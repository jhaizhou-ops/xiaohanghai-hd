// bake <原来的目录> <放哪>：照 ui/logbook/hooks.h 把跳转写进主程序代码的一份副本。别的文件用链接指回原处。
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/clonefile.h>
#include <sys/stat.h>
#include "../../ui/logbook/hookbase.h"
static uint8_t *text;static uint64_t textEnd,cells;static uint32_t room=HOOK_ROOM+16;static int cell=HOOK_CELL,sites;static struct{uint32_t at,n;}done[400];
static void die(const char *s,uint32_t at){fprintf(stderr,"[挂钩] %s %#x\n",s,at);exit(1);}
static uint32_t *word(uint32_t at){return (uint32_t*)(text+at);}
static void claim(uint32_t at,uint32_t n){                 // 两处不许压着
    if(at&3||at+n*4>textEnd)die("偏移不对",at);
    for(int i=0;i<sites;i++)if(at<done[i].at+done[i].n*4&&done[i].at<at+n*4)die("和别的挂钩重叠",at);
    done[sites].at=at;done[sites++].n=n;
}
static uint32_t take(uint32_t bytes){uint32_t at=room;room+=bytes;if(room>HOOK_ROOM_END-8)die("停用函数里放不下了",at);return at;}
static uint32_t go(uint32_t from,uint32_t to,int link){return (link?0x94000000u:0x14000000u)|((to-from)>>2&0x3ffffffu);}
static uint32_t *fetch(uint32_t *w,uint32_t at){           // x16 ＝ 指针页里的下一格
    uint64_t where=cells+8*cell++;int64_t page=(int64_t)(where>>12)-(at>>12);if((where&0xfff)/8>4095)die("指针页放不下",at);
    *w++=0x90000000u|(uint32_t)(page&3)<<29|(uint32_t)(page>>2&0x7ffff)<<5|16;*w++=0xf9400000u|(uint32_t)((where&0xfff)/8)<<10|16<<5|16;return w;
}
static void hook(uint32_t at){claim(at,4);uint32_t *w=fetch(word(at),at);w[0]=0xd61f0200;w[1]=0xd503201f;}
static int tied(uint32_t w){                               // 和所在位置有关、不能搬的指令
    return (w&0x1f000000)==0x10000000||(w&0x7c000000)==0x14000000||(w&0xff000000)==0x54000000||(w&0x7c000000)==0x34000000||(w&0x3b000000)==0x18000000;
}
static void keep(uint32_t at){
    uint32_t to=take(HOP),*w=word(to);for(int i=0;i<4;i++){w[i]=word(at)[i];if(tied(w[i]))die("开头四条里有搬不动的指令",at+4*i);}
    w[4]=go(to+16,at+16,0);hook(at);
}
static void sendTo(uint32_t at){claim(at,1);if(*word(at)>>26!=0x25)die("这里不是一条 bl",at);uint32_t to=take(STUB),*w=fetch(word(to),to);*w=0xd61f0200;*word(at)=go(at,to,1);}
static void gate(uint32_t at,uint32_t land){
    claim(at,1);uint32_t was=*word(at);if(was>>26!=0x25)die("这里不是一条 bl",at);
    int32_t far=(int32_t)(was<<6)>>4;uint32_t to=take(FORK),*w=fetch(word(to),to);
    w[0]=0xb4000070;                                       // cbz x16，跳过三条
    w[1]=0xaa1003e0;w[2]=go(to+16,land,0);w[3]=go(to+20,at+far,1);w[4]=go(to+24,at+4,0);*word(at)=go(at,to,0);
}
static uint32_t body(const uint32_t *w,uint32_t n){uint32_t to=take(4*n);memcpy(word(to),w,4*n);return to;}
int main(int c,char **v){
    if(c!=3)return 2;char p[2048],line[4096],q[2048];uint64_t key=0;int build=0;
    snprintf(p,sizeof p,"%s/main.fixups.tsv",v[1]);FILE *f=fopen(p,"r");if(!f){perror(p);return 1;}
    while(fgets(line,sizeof line,f)){char *s;if(strstr(line,HOOK_BUILD))build=1;if((s=strstr(line,"KEY_PAGE_OFF")))key=strtoull(s+strcspn(s,"\t "),0,0);if((s=strstr(line,"TEXT_END")))textEnd=strtoull(s+strcspn(s,"\t "),0,0);}
    fclose(f);if(!build||!key||!textEnd){fprintf(stderr,"[挂钩] 主程序版本不符，或者读不懂 %s（%d %#llx %#llx）\n",p,build,key,textEnd);return 1;}
    cells=key;mkdir(v[2],0755);
    char from[2048];if(!realpath(v[1],from)){perror(v[1]);return 1;}
    DIR *d=opendir(from);struct dirent *e;
    while((e=readdir(d)))if(e->d_name[0]!='.'&&strcmp(e->d_name,"main.patched.bin")){snprintf(p,sizeof p,"%s/%s",from,e->d_name);snprintf(q,sizeof q,"%s/%s",v[2],e->d_name);unlink(q);if(symlink(p,q)){perror(q);return 1;}}
    closedir(d);
    snprintf(p,sizeof p,"%s/main.patched.bin",from);snprintf(q,sizeof q,"%s/main.new",v[2]);unlink(q);if(clonefile(p,q,0)){perror(q);return 1;}
    f=fopen(q,"r+b");text=malloc(textEnd);if(!f||fread(text,1,textEnd,f)!=textEnd){perror(q);return 1;}
    #define HOOK(at,f) hook(at);
    #define KEEP(at,f,old) keep(at);
    #define SEND(at,to) sendTo(at);
    #define GATE(at,to,v) gate(at,to);
    #define WORD(at,w) claim(at,1);*word(at)=w;
    #define BODY(name,...) uint32_t name;{const uint32_t w[]={__VA_ARGS__};name=body(w,sizeof w/4);}
    #define CALLS(at,name) claim(at,1);*word(at)=go(at,name,1);
    #include "../../ui/logbook/hooks.h"
    uint64_t stamp=hook_stamp();memcpy(text+HOOK_ROOM_END-8,&stamp,8);
    rewind(f);if(fwrite(text,1,textEnd,f)!=textEnd||fclose(f)){perror(q);return 1;}
    snprintf(p,sizeof p,"%s/main.patched.bin",v[2]);if(rename(q,p)){perror(p);return 1;}
    printf("[挂钩] %d 处写进代码副本，指针 %d 格，停用函数还剩 %d 字节\n",sites,cell-HOOK_CELL,HOOK_ROOM_END-8-room);return 0;
}
