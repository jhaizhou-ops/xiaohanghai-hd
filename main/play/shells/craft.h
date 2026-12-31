// 玩家给自己的船捏的样子，由 bridge.c 引入，跟在 door.h 后面。只换样子：船型、数值、价钱都还是船籍簿上那条，原版存档一个字节不动。
// 图纸（forge/plan.h 的那段文字）跟着船号记，另存一本小账 craft_几；船卖了、沉了、换了号，都从 enter 过，旧的当场清掉
#pragma once
#include "../../forge/own.h"
#include "../crest/crest.h"
static char *craftPlan[100];static uint8_t craftType[100];static unsigned craftSeq=1;static int craftAt[5]={-1,-1,-1,-1,-1};
static int craftOf(int id){return id>=0&&id<100&&craftPlan[id]&&SHIP(id)[0x51]==craftType[id];}      // 型号对不上：图纸是别的船留下的，不认
static void craftSet(int id,const char *plan){if(id<0||id>99)return;free(craftPlan[id]);craftPlan[id]=plan&&*plan?strdup(plan):NULL;craftType[id]=SHIP(id)[0x51];craftSeq++;}
static void craftEnter(int id,int from){if(id>=0&&id<100)craftSet(id,from>=0&&from<100&&from!=id&&craftOf(from)?craftPlan[from]:NULL);}      // 船籍簿上新写一条：照样再造的跟着样子走，别的清掉
static int craftSeat(int id){                                                              // 这条船在海上用哪一格船壳（shells.h 的 SHELL_OWN），0 是没捏过。船队一共五条，一条一格，换了次序也不挪
    if(!craftOf(id)||forge_lost())return 0;const uint8_t *g=FLEET(meFleet());int k=-1;for(int i=0;i<5;i++)if(craftAt[i]==id)k=i;
    for(int i=0;i<5&&k<0;i++){int busy=0;for(int j=0;j<5;j++)busy|=craftAt[i]>=0&&g[0x20+j*16]==craftAt[i]&&craftOf(craftAt[i]);if(!busy)k=i;}if(k<0)return 0;
    craftAt[k]=id;forge_put(SHELL_OWN+k,craftPlan[id]);return SHELL_OWN+k;
}
// 船厂里看的那条：不管在不在船队里，都摆在同一格上。seq 夹在问法里，图纸一换就重画
static void craftSlip(SlipAsk *q,int id){if(craftOf(id)&&!forge_lost())q->flags=(q->flags&0xffff)|shellBits(SHELL_LOOK),q->craft=(unsigned)id+1+craftSeq*256;}
void lb_craft_slip(SlipAsk *q,int id){if(craftOf(id)&&!forge_lost())craftSlip(q,id);else{q->flags=(q->flags&0xffff)|shellBits(shellNo(SHIP(id)));q->craft=0;}}      // 捏完、换回原样以后
void lb_craft_look(const SlipAsk *q){const int id=(int)(q->craft&255)-1;if(id>=0&&craftOf(id))forge_put(SHELL_LOOK,craftPlan[id]);}      // 画之前先把图纸摆上
char *lb_craft(int id){return craftOf(id)?strdup(craftPlan[id]):NULL;}
const char *lb_craft_start(int id){                            // 没捏过的船从哪张图纸起手。名字换成船厂里写的船型，“换一条”里、晒船图上都用它
    static char out[1<<14];CrestLook look;crest_look(&look);const char *p=id>=0&&id<100?forge_start(SHIP(id)[0x51],shellNo(SHIP(id)),look.seq!=0):NULL,*n=p?strstr(p,"name "):NULL,*e=n?strchr(n,'\n'):NULL;if(!e)return NULL;
    LBShip s;readShip(&s,id,0);char w[96];utf8(w,sizeof w,s.typeName);if(!*w)return p;const int k=snprintf(out,sizeof out,"%.*s%s%s",(int)(n+5-p),p,w,e);return k<(int)sizeof out?out:p;
}
void lb_craft_put(int id,const char *plan){craftSet(id,plan);logbook_dirty();LOG("[捏船] %d 号船%s，图纸 %zu 字",id,plan&&*plan?"换了样子":"换回原样",plan?strlen(plan):0);}
// 画着捏的船掉过线（own.h 的 forge_lost 是 2）：读进来的档里有图纸，告诉玩家一声。读完在海上的，海面上那条签说；在城里的，街上一站稳就摊纸说（ledger.h 的 streetBeat）
#ifdef __ANDROID__
#define CRAFT_HERE "这台手机"
#else
#define CRAFT_HERE "这台电脑"
#endif
static void craftSay(void){
    if(!craftTell||!logbook_atsea()||logbook_afloat()||ledgerBoot)return;craftTell=0;logbook_tell(CORE_UNSAVED,-3);LBSay q={.bust=-1};gbk(q.text,sizeof q.text,CRAFT_HERE "的显卡画不动捏的船，先照原来的样子画，图纸都还在。");LOG("[捏船] 告诉玩家：画不动，先照原来的画");logbook_say(&q,NULL,NULL,NULL);
}
static void craft_slot_none(void){for(int i=0;i<100;i++)free(craftPlan[i]),craftPlan[i]=NULL;for(int i=0;i<5;i++)craftAt[i]=-1;craftSeq++;}
static void craft_slot_saved(int slot){                     // 一条船一段：@船号 型号 字数，换行，图纸
    size_t n=0;for(int i=0;i<100;i++){if(craftPlan[i]&&(!craftOf(i)||!(VT(int,SHIP(i),2,void*)(SHIP(i))&255)))craftSet(i,NULL);if(craftPlan[i])n+=strlen(craftPlan[i])+48;}      // 船已经不在了的，图纸也不留
    if(!n){side_save("craft",slot,"",0);return;}char *b=malloc(n+16),*p=b+sprintf(b,"craft 1\n");
    for(int i=0;i<100;i++)if(craftOf(i)){p+=sprintf(p,"@%d %d %zu\n",i,craftType[i],strlen(craftPlan[i]));p+=sprintf(p,"%s",craftPlan[i]);}side_save("craft",slot,b,(size_t)(p-b));free(b);
}
static void craft_slot_loaded(int slot){
    craft_slot_none();enum{MOST=4<<20};char *b=malloc(MOST+1);const long n=side_load("craft",slot,b,MOST);if(n<8||memcmp(b,"craft 1\n",8)){if(n>0)fprintf(stderr,"[捏船] 第 %d 格的图纸坏了，都画原来的船\n",slot+1);free(b);return;}b[n]=0;
    for(char *p=b+8;p<b+n&&*p=='@';){int id=-1,type=0,used=0;size_t len=0;if(sscanf(p,"@%d %d %zu%n",&id,&type,&len,&used)<3||id<0||id>99||p[used]!='\n'||len>(size_t)(b+n-(p+used+1)))break;p+=used+1;const char was=p[len];p[len]=0;if(!strncmp(p,"ship ",5)){craftPlan[id]=strdup(p);craftType[id]=(uint8_t)type;}p[len]=was;p+=len;}
    free(b);int n_=0;for(int i=0;i<100;i++)n_+=craftPlan[i]!=NULL;if(n_&&forge_tell())craftTell=1,logbook_tell(CORE_UNSAVED,3);
}
// 验证台（HP_TEST 的 craft 一步，只对存档副本用）：1 v k 给船队第 v 条换成第 k 张样子；2 v 存进第 v 格、清空、读回来，逐条比；3 报一遍；4 v 写坏第 v 格再读；5 旧档：第 v 格没有这本；6 v 给第 v 条换成 CRAFT_FILE 那张图纸
static void craftTry(int what,int64_t v,int64_t w){
    const uint8_t *g=FLEET(meFleet());
    if(what==1){const int id=g[0x20+v*16];char t[200];snprintf(t,sizeof t,"ship 1\nname 试%lld\nlength %lld\n",(long long)w,(long long)(24+w));craftSet(id,t);LOG("[验] 第 %lld 条（%d 号）换成样子 %lld，海上用 %d 号壳",(long long)v,id,(long long)w,craftSeat(id));}
    else if(what==2){char *was[100];int had=0,bad=0;for(int i=0;i<100;i++)was[i]=craftOf(i)?strdup(craftPlan[i]):NULL,had+=was[i]!=NULL;craft_slot_saved((int)v);craft_slot_none();craft_slot_loaded((int)v);for(int i=0;i<100;i++){bad+=(was[i]!=NULL)!=craftOf(i)||(was[i]&&strcmp(was[i],craftPlan[i]));free(was[i]);}LOG("[验] %s存了 %d 张读回来，不一样的 %d",bad?"RED ":"",had,bad);}
    else if(what==3){char s[600]="";for(int i=0;i<100;i++)if(craftPlan[i]){const char *n=strstr(craftPlan[i],"name ");snprintf(s+strlen(s),sizeof s-strlen(s)," %d号%.*s%s壳%d",i,(int)strcspn(n+5,"\n"),n+5,craftOf(i)?"":"（不认）",craftSeat(i));}LOG("[验] 图纸：%s",*s?s:" 一张也没有");}
    else if(what==4){char junk[]="craft 1\n@3 14 99999\nship";side_save("craft",(int)v,junk,sizeof junk);craft_slot_loaded((int)v);int n=0;for(int i=0;i<100;i++)n+=craftPlan[i]!=NULL;LOG("[验] %s坏的那格读出来 %d 张",n?"RED ":"",n);}
    else if(what==6){const char *f=getenv("CRAFT_FILE");FILE *in=f?fopen(f,"rb"):NULL;char *b=calloc(1,1<<17);const size_t n=in?fread(b,1,(1<<17)-1,in):0;if(in)fclose(in);if(!n){LOG("[RED] 缺图纸：%s",f?f:"没给 CRAFT_FILE");fflush(NULL);_exit(3);}const int id=g[0x20+v*16];craftSet(id,b);LOG("[验] 第 %lld 条（%d 号）换成外头那张图纸，%zu 字，海上用 %d 号壳",(long long)v,id,n,craftSeat(id));free(b);}
    else if(what==5){side_save("craft",(int)v,"",0);craft_slot_loaded((int)v);int n=0;for(int i=0;i<100;i++)n+=craftPlan[i]!=NULL;LOG("[验] %s没有这本的那格读出来 %d 张",n?"RED ":"",n);}
}
