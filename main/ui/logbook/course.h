// 每一格存档旁边的两本小账，和纹章、奇观那几本一样按格号放（course_几、mine_几），原版存档一个字节不动。
// course：船怎么停、朝哪边、发现过哪些港，原程序不记，由海面写好交来（core_course），读档时再还给海面。没有这一本的老档照账本里的船位摆。
// mine：自动存的那一份，是从玩家的哪一格玩下来的。回主菜单问“存到第几格”要用；那一格后来被别的航程盖过就不算数，看时刻认。
// life：账换过几回主人。读一份档、回一次标题就加一，跟着快照给海面（CoreBooks.life）：海面那片海只认造它时的那一个，对不上就停下来，不判、不记、不收账
static char *courseNow;static pthread_mutex_t courseGate=PTHREAD_MUTEX_INITIALIZER;static _Atomic unsigned lifeNow=1;
void core_course(unsigned life,const char *text){pthread_mutex_lock(&courseGate);if(life==atomic_load(&lifeNow)){free(courseNow);courseNow=text&&*text?strdup(text):NULL;}pthread_mutex_unlock(&courseGate);}
char *core_course_kept(void){pthread_mutex_lock(&courseGate);char *s=courseNow?strdup(courseNow):NULL;pthread_mutex_unlock(&courseGate);return s;}
// 海上望见的港，照原版（db470）也算发现：原程序那一位由它自己的函数去点。原来只有进过港才点，城里的势力图就不认得只望见过的小港
static int seaOwn;                                         // 这一班是玩家自己掌着舵：望见的港留给 portsMet 报，这里不先悄悄点掉
static void courseMet(void){
    if(seaOwn)return;
    char *s=core_course_kept(),*at=s?strstr(s,"\nfound "):NULL;if(at)at+=7;
    for(int i=0;at&&i<97&&(at[i]=='0'||at[i]=='1');i++)if(at[i]=='1'&&(VT(int,TOWN(i),4,void*)(TOWN(i))&255)&&!(CALL(int,0x143410,void*)(TOWN(i))&1)){CALL(void,0x143420,void*,int)(TOWN(i),1);LOG("[海图] 望见过 %d，记成发现",i);}
    free(s);
}
static void course_slot_saved(int slot){char *s=core_course_kept();side_save("course",slot,s?s:"",s?strlen(s):0);free(s);}
static void course_slot_none(void){pthread_mutex_lock(&courseGate);free(courseNow);courseNow=NULL;atomic_fetch_add(&lifeNow,1);pthread_mutex_unlock(&courseGate);}
static int course_slot_there(int slot){char b[4096];return side_load("course",slot,b,sizeof b)>0;}
static void course_slot_loaded(int slot){char b[4096];const long n=side_load("course",slot,b,sizeof b-1);course_slot_none();if(n>0){b[n]=0;core_course(atomic_load(&lifeNow),b);}}
typedef struct{int version,slot;int64_t when;}MineBook;static int mineSlot=-1;static int64_t mineWhen=-1;      // mineWhen：那一格是几时存的，-1 是刚存、刚读，还没去看
static int64_t slotWhen(int i){const uint8_t *stage=*AT(uint8_t**,0x549698);return i>=0&&i<50&&stage[0x9d+i]?*(const int64_t*)(stage+0xd8+i*0x100+0x78):-1;}
static int mineNow(void){if(mineSlot<0)return -1;const int64_t t=slotWhen(mineSlot);if(mineWhen<0)mineWhen=t;return t>=0&&t==mineWhen?mineSlot:-1;}
static int saveSoon;                                       // ledger.h：等空了自动存一份。玩家自己存过，自动存的那份也跟着存一回，它才认得出是从哪一格玩下来的
static void mine_slot_saved(int slot){if(slot<50){mineSlot=slot;mineWhen=-1;saveSoon=1;return;}const int k=mineNow();const MineBook b={1,k,mineWhen};side_save("mine",slot,&b,k>=0?sizeof b:0);}
static void mine_slot_none(void){mineSlot=-1;mineWhen=-1;}
static void mine_slot_loaded(int slot){mine_slot_none();if(slot<50){mineSlot=slot;return;}MineBook b;if(side_load("mine",slot,&b,sizeof b)==(long)sizeof b&&b.version==1&&b.slot>=0&&b.slot<50)mineSlot=b.slot,mineWhen=b.when;}
static int mineTo(void){int k=mineNow();for(int i=0;k<0&&i<50;i++)if(slotWhen(i)<0)k=i;return k;}      // 答“是”存到哪一格：这趟上回存的、读的那一格，没有就头一个空格，都满了是 -1
