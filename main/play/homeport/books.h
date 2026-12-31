// 大本营自己的账。原版存档一个字节都不多写：每存一次原版档，这里跟着记一条，用那份档的内容当钥匙；读档时照钥匙找回来。
// 先记账、后写档，所以磁盘上只要有那份档，就有它的账。同一条写进两个文件，每条自带校验，坏一条只丢一条。
// 找不到对得上的：用同一位主角、在这份档之前记下的最近一条（真实时间在前，游戏日子也不晚）；连这也没有，就当还没买大本营。有账本以前的老档因此不会白得一座城。
// 哪一步都不拦人：原版档照读，账写不进去也照存。
#pragma once
#include <sys/stat.h>
enum{HB_KEEP=400,HB_DISK=0x1a400,HB_HEAD=0x100,HB_MARK=0x4b425048};
typedef struct{uint32_t mark,size;uint64_t key,who;uint32_t date;int32_t has,city;uint32_t spare;uint64_t when;uint8_t dyn[HP_DYN-HP_HEAD],fix[HP_FIX],more[168];uint64_t sum;}HPLine;   // more 留给几级、盖到哪、起的名
static uint8_t hpMore[168];                                // 盖城那边自己的进度，跟着一起存取
static int hpLive;                                         // 读档、开新局那两个钩子接上以后才记账；没接上，这一套等于不存在
static int hpFrom;                                         // 这一局的账从哪来：0 没有 1 对得上 2 对不上，用了最近一份
static uint64_t hbHash(const void *q,size_t n){const uint8_t *p=q;uint64_t h=0xcbf29ce484222325ull;while(n--)h=(h^*p++)*0x100000001b3ull;return h;}
static uint64_t hbKey(void){return hbHash(*AT(uint8_t**,0x549ab8)+HB_HEAD,HB_DISK-HB_HEAD);}   // 原程序读档、存档共用的那块缓存。头 256 字节里有存档次数和时间，不算
static uint64_t hbWho(void){char s[200];uint8_t *p=person(hero());snprintf(s,sizeof s,"%d %s %s",hero(),VT(const char*,p,8,void*)(p),VT(const char*,p,10,void*)(p));return hbHash(s,strlen(s));}
static const char *hbPath(int k,const char *tail){static char s[1200];const char *d=getenv("DM_SAVE");if(!d)return NULL;snprintf(s,sizeof s,"%s.homeport",d);mkdir(s,0755);snprintf(s,sizeof s,"%s.homeport/book%c%s",d,'A'+k,tail);return s;}   // 放在存档夹旁边，不进存档夹
static int hbGood(const HPLine *q){return hpNaive()==4||(q->mark==HB_MARK&&q->size==sizeof *q&&q->sum==hbHash(q,offsetof(HPLine,sum))&&(!q->has||(q->city>=0&&q->city<97)));}
static int hbRead(int k,HPLine *to,int max){               // 只要好的；多了留新的
    const char *f=hbPath(k,"");FILE *in=f?fopen(f,"rb"):NULL;int n=0;if(!in)return 0;HPLine q;while(fread(&q,sizeof q,1,in)==1)if(hbGood(&q)){if(n==max){memmove(to,to+1,sizeof *to*(max-1));n--;}to[n++]=q;}fclose(in);return n;
}
static int hbHeld(uint64_t *to){                           // 存档夹里眼下还有哪些档：它们的账不能扔
    static uint8_t b[HB_DISK];const char *d=getenv("DM_SAVE");int n=0;for(int i=0;d&&i<100;i++){char f[1200];snprintf(f,sizeof f,i<50?"%s/sc_slot%02d":"%s/tc_slot%02d",d,i%50);FILE *in=fopen(f,"rb");if(!in)continue;if(fread(b,1,HB_DISK,in)==HB_DISK)to[n++]=hbHash(b+HB_HEAD,HB_DISK-HB_HEAD);fclose(in);}return n;
}
static void hbTidy(int k,const HPLine *q){                 // 太长了，或者上次断在半条上：只留好的，写好了再换名。留最近的一半，加上每份还在的档
    static HPLine all[HB_KEEP*2];static uint64_t held[100];const int n=hbRead(k,all,HB_KEEP*2),m=hpNaive()==5?0:hbHeld(held);char tmp[1200];snprintf(tmp,sizeof tmp,"%s",hbPath(k,".new"));FILE *o=fopen(tmp,"wb");int ok=o!=NULL;
    for(int i=0;ok&&i<n;i++){int keep=i>=n-HB_KEEP;for(int h=0;h<m&&!keep;h++)keep=held[h]==all[i].key;if(keep)ok=fwrite(all+i,sizeof *all,1,o)==1;}
    ok=ok&&fwrite(q,sizeof *q,1,o)==1&&!fflush(o)&&!fsync(fileno(o));if(o)fclose(o);if(!ok||rename(tmp,hbPath(k,"")))LOG("[大本营账] 第 %d 本换不了：%s",k+1,strerror(errno));
}
static void hbAdd(const HPLine *q){
    for(int k=0;k<2;k++){
        const char *f=hbPath(k,"");struct stat s;if(!f)return;const off_t long_=stat(f,&s)?0:s.st_size;if(long_%sizeof *q||long_>=(off_t)(sizeof *q*HB_KEEP*2)){hbTidy(k,q);continue;}
        FILE *o=fopen(f,"ab");if(!o||fwrite(q,sizeof *q,1,o)!=1||fflush(o)||fsync(fileno(o)))LOG("[大本营账] 第 %d 本写不进去：%s",k+1,strerror(errno));if(o)fclose(o);
    }
}
static void hpBook(void){                                  // 原版档的字节刚备好、还没写盘。没买的时候也记一条，读回旧档才知道那时还没有
    if(!hpLive)return;HPLine q={.mark=HB_MARK,.size=sizeof q,.key=hbKey(),.who=hbWho(),.date=*(uint32_t*)W(0x10),.has=hp.has,.city=hp.city};struct timespec t;clock_gettime(CLOCK_REALTIME,&t);q.when=t.tv_sec*1000000000ull+t.tv_nsec;   // 哪条更新，靠它
    memcpy(q.dyn,hp.dyn+HP_HEAD,sizeof q.dyn);memcpy(q.fix,hp.fix,sizeof q.fix);memcpy(q.more,hpMore,sizeof q.more);q.sum=hbHash(&q,offsetof(HPLine,sum));hbAdd(&q);
}
static void hwBorn(void);                                  // roads.h
static void hpLoaded(void){                                // 原版档刚读完
    static HPLine all[2][HB_KEEP*2];int n[2];const HPLine *same=NULL,*near=NULL;const uint64_t key=hbKey(),who=hbWho();const uint32_t date=*(uint32_t*)W(0x10);const uint64_t made=(*(uint64_t*)(*AT(uint8_t**,0x549ab8)+0x78)+2)*1000000000ull;   // 档头里的存档时间，只到秒
    for(int k=0;k<2;k++){n[k]=hbRead(k,all[k],HB_KEEP*2);for(int i=0;i<n[k];i++){const HPLine *q=&all[k][i];if(q->key==key&&(!same||q->when>=same->when))same=q;if(q->who==who&&q->date<=date&&q->when<=made&&(!near||q->when>=near->when))near=q;}}
    const HPLine *q=same?same:near;hpLive=1;memset(&hp,0,sizeof hp);memset(hpMore,0,sizeof hpMore);hpHids=0;hpFrom=!q||!q->has?0:same?1:2;
    if(hpFrom){hp.has=1;hp.city=q->city;memcpy(hp.dyn+HP_HEAD,q->dyn,sizeof q->dyn);memcpy(hp.fix,q->fix,sizeof q->fix);memcpy(hpMore,q->more,sizeof q->more);}
    LOG("[大本营账] 甲 %d 条、乙 %d 条好的；%s",n[0],n[1],!q?"没有这位主角的账":!q->has?"那时还没有大本营":same?"对得上":"对不上，用最近一份");if(q&&!same)LOG("[大本营账] 档是第 %u 天，账是第 %u 天",date/48,q->date/48);
    hwBorn();
}
