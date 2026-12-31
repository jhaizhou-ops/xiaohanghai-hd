// 伙伴升级。原程序是飘一张英文小签“詹姆，ＬｖＵＰ！”（海上、海战），城里是接连两页要点掉的话；都收了，改成一张带头像的小纸签（作者 2026-12-29 定甲版），由窗口最上头那一层画（coasts/sailing/source/risen.inc）。
// 原函数 e4d20 一回只加一次：先说升级，再按骰子给六样资质加数。加了多少，拿它前后的六个字节相减，不另算
#pragma once
#include <pthread.h>
static pthread_mutex_t rsLock=PTHREAD_MUTEX_INITIALIZER;static CoreRisen rsQueue[12];static int rsN,rsMore;
static void (*oldRaised)(uint8_t*,uint32_t*,unsigned,int);
static int onBoard(const uint8_t *p){                        // 在我船上任职的：三十一个岗位，或者五条船的舰长。和原函数 e4d20 查的是同一批人
    if(p[0xc]!=meHouse())return 0;for(int i=0;i<31;i++){const int id=CALL(int,0xf2640,void*,int)(POSTS,i)&255;if(id<0xf4&&person(id)==p)return 1;}
    const uint8_t *f=FLEET(meFleet());for(int k=0;k<5;k++){const int s=f[0x20+k*16];if(s!=NOSHIP&&CALL(void*,0x123410,void*)(SHIP(s))==p)return 1;}return 0;
}
static void raised(uint8_t *p,uint32_t *which,unsigned n,int show){
    uint8_t was[6];memcpy(was,p+0xf,6);oldRaised(p,which,n,show);if(!onBoard(p))return;      // 原程序全队一起长经验（望见名胜、挖到宝）、海战打中一炮时都不报，玩家就不知道谁升了（内测 某位玩家）；在我船上任职的一律报
    CoreRisen r={.bust=p[0x30],.level=CALL(int,0xe4bf0,void*)(p)};utf8(r.name,sizeof r.name,VT(const char*,p,8,void*)(p));int k=0;
    for(int i=0;i<6;i++)if(p[0xf+i]>was[i]){utf8(r.what[k],sizeof r.what[k],CALL(const char*,0xe3600,int)(i));r.gain[k++]=p[0xf+i]-was[i];}
    LOG("[升级] %s 升到 %d 级，涨了 %d 样%s%s%s",r.name,r.level,k,k?"：":"",k?r.what[0]:"",k>1?" 等":"");
    pthread_mutex_lock(&rsLock);int at=-1;for(int i=0;i<rsN;i++)if(!strcmp(rsQueue[i].name,r.name))at=i;      // 同一位连升几级，合成一张
    if(at>=0){CoreRisen *q=rsQueue+at;q->level=r.level;for(int i=0;i<k;i++){int j=0;while(j<6&&*q->what[j]&&strcmp(q->what[j],r.what[i]))j++;if(j<6)strcpy(q->what[j],r.what[i]),q->gain[j]+=r.gain[i];}}
    else if(rsN<12)rsQueue[rsN++]=r;else rsMore++;pthread_mutex_unlock(&rsLock);
}
static void raisedTag(void *a,const char *s,void *at,int64_t stay,int64_t layer){(void)a,(void)s,(void)at,(void)stay,(void)layer;}      // 4ff0：飘小签
static void raisedSay(int id,const char *who){(void)id,(void)who;}      // 8f6a0 第 169 句：某某，等级上升！！
static void raisedList(const char *s){(void)s;}             // 8f370：体力上升了 3！……
int core_risen(CoreRisen *to,int most){                      // 取走等着的，回几位；放不下的还留着
    pthread_mutex_lock(&rsLock);const int n=MIN(rsN,most);memcpy(to,rsQueue,n*sizeof *to);memmove(rsQueue,rsQueue+n,(rsN-n)*sizeof *to);rsN-=n;pthread_mutex_unlock(&rsLock);return n;
}
int core_risen_left(void){pthread_mutex_lock(&rsLock);const int n=rsN+rsMore;pthread_mutex_unlock(&rsLock);return n;}
int core_risen_drop(void){pthread_mutex_lock(&rsLock);const int n=rsN+rsMore;rsN=rsMore=0;pthread_mutex_unlock(&rsLock);return n;}      // 剩下的不一张张报了，回一共几位
int core_risen_street(void){return !atomic_load(&lbOpen)&&(mach_absolute_time()-atomic_load(&streetAt))/24e6<.25;}      // 街上正等着玩家点：没翻页、没人说话
// 走查用：头几个岗位上的人照平常那样得经验，够升就升（海上、城里各走原程序那条路）。海上由 RISEN_DRILL="几位 战斗经验 航海经验 [哪种班]" 叫，只叫一回；哪种班 2 是打完一仗的那一班
static void risenTry(int many,int64_t war,int64_t trade){
    static const uint8_t EXTRA[]={5,6,8,9,11,14,18};for(int i=0,k=0;i<31&&k<many-1&&k<7;i++)if((CALL(int,0xf2640,void*,int)(POSTS,i)&255)==noOne())person(EXTRA[k])[0xc]=meHouse(),CALL(void,0xf2670,void*,int,int)(POSTS,i,EXTRA[k++]);      // 人不够，凑几位
    int done=0;for(int i=0;i<31&&done<many;i++){const int id=CALL(int,0xf2640,void*,int)(POSTS,i)&255;uint8_t *p=person(id);if(id>=0xf4||!(VT(int,p,4,void*)(p)&255))continue;int dup=0;for(int j=0;j<i;j++)dup|=(CALL(int,0xf2640,void*,int)(POSTS,j)&255)==id;if(dup)continue;
        const int a=CALL(int,0xe4bf0,void*)(p);uint8_t was[6];memcpy(was,p+0xf,6);CALL(void,0xe56f0,void*,int64_t,int64_t,int)(p,war,trade,1);LOG("[验] 岗位 %d %s %d→%d 级，资质 +%d +%d +%d +%d +%d +%d",i,hpSay(VT(const char*,p,8,void*)(p)),a,CALL(int,0xe4bf0,void*)(p),p[15]-was[0],p[16]-was[1],p[17]-was[2],p[18]-was[3],p[19]-was[4],p[20]-was[5]);done++;}
    LOG("[验] 得了经验 %d 位，主角 %d 号",done,hero());{char t[200]="";for(int i=0;i<31;i++)snprintf(t+strlen(t),sizeof t-strlen(t)," %d",CALL(int,0xf2640,void*,int)(POSTS,i)&255);LOG("[验] 岗位上都是几号：%s",t);}
}
// 走查用：RISEN_NEAR=几位，海上头一班把头几位任职的人调到只差一点就升级，往后全靠真航行长经验；RISEN_AGAIN=文件，文件出现就再来一回
static void risenNear(void){
    static const char *how;static int once;if(!once)how=getenv("RISEN_NEAR"),once=1;if(!how)return;static int done;const char *again=getenv("RISEN_AGAIN");if(again&&!access(again,F_OK))unlink(again),done=0;if(done)return;done=1;int many=atoi(how);
    for(int i=0;i<31&&many;i++){const int id=CALL(int,0xf2640,void*,int)(POSTS,i)&255;if(id>=0xf4)continue;uint8_t *p=person(id);if(!onBoard(p))continue;const int a=CALL(int,0xe4bf0,void*)(p);int near_=0;
        for(int k=0;k<2;k++){int64_t *x=(int64_t*)(p+0x18+k*8),lo=*x,hi=lo+1;while(CALL(int,0xe4bf0,void*)(p)==a&&hi<lo+4000000)hi=lo+(hi-lo)*2,*x=hi;if(CALL(int,0xe4bf0,void*)(p)==a){*x=lo;continue;}int64_t l=lo;while(hi-l>1){const int64_t m=(l+hi)/2;*x=m;if(CALL(int,0xe4bf0,void*)(p)==a)l=m;else hi=m;}*x=l;near_++;}
        LOG("[验] 只差一点：%s 眼下 %d 级，备好 %d 样经验",hpSay(VT(const char*,p,8,void*)(p)),a,near_);many--;}
}
static void risenDrill(int what){risenNear();static int left=-1;if(left<0)left=getenv("RISEN_DRILL")!=NULL;if(!left)return;long n=0,a=0,b=0,on=-1;sscanf(getenv("RISEN_DRILL"),"%ld %ld %ld %ld",&n,&a,&b,&on);if(on>=0&&on!=what)return;left=0;risenTry((int)n,a,b);}
