// 伙伴入队的规则一侧，由 hunt.h 引入。七份剧本里的入队都落到原函数 4c1f0（人物，1 入队 0 离队，岗位），记账全归它；
// 它最后那句旁白“某某成为伙伴！”（16f）换成 enlist.h 那一屏。离队的账照旧，只在戏末补一句带走了什么，见 takenAway。
static int64_t (*oldEnlist)(unsigned,int,int);static int enlisting=-1;
static struct{const uint8_t *who;char say[300];}uttered[64];static unsigned nUttered;      // 最近谁说过什么：亮相时用 TA 刚说的原话
// “……。”“那？”“是！”不到四个字的，拿来亮相太碎，不算
static void enlistHeard(const uint8_t *who,const char *s){int n=0;for(const uint8_t *c=(const uint8_t*)s;*c;c+=*c>0x80&&c[1]?2:1)n+=*c>=0xb0;if(n<4)return;typeof(*uttered) *u=&uttered[nUttered++%64];u->who=who;cp(u->say,300,s);}
static int enlistBack(int id){                             // 离开过又回来的，原版只有这三位：跟那次离队的剧情做没做过对
    static const struct{uint8_t lead,who,left;}B[]={{1,27,66},{2,12,49},{6,3,71}};      // 主角、谁、第几件剧情里走的
    for(unsigned i=0;i<3;i++)if(B[i].lead==hero()&&B[i].who==id)return *CALL(uint32_t*,0x3cfa0,void*,int)(*AT(uint8_t**,0x5496f8)+8,B[i].left)>>30&1;return 0;
}
static int taleRush;static int enlistShow(int id){          // 看过的剧情按住跳过：人照样入队，这一屏不再摊出来
    if(taleRush==1)return 1;
    static LBEnlist q;memset(&q,0,sizeof q);readPerson(&q.p,id);q.back=enlistBack(id);const uint8_t *o=person(id);char nick[64];cp(nick,64,q.p.name);for(char *c=nick;*c;c+=(uint8_t)*c>0x80&&c[1]?2:1)if(!strncmp(c,"\xa1\xa4",2)){*c=0;break;}
    for(unsigned k=0,any=0;k<64&&k<nUttered;k++){const typeof(*uttered) *u=&uttered[(nUttered-1-k)%64];if(u->who!=o)continue;      // 最后一句；要是只在报名字，就往前取一句
        const int named=naming(u->say,nick);if(!any||!named)cp(q.say,sizeof q.say,u->say);any=1;if(!named)break;}
    LOG("[入队] %d 号%s，话 %d 字",id,q.back?"回来了":"",(int)strlen(q.say)/2);return logbook_enlist(&q);
}
// 剧情离队（塞拉、卡米尔、李华梅）：原版不还东西，也不说，装备就留在那人身上，宝物页上忽然少了几件（内测 某位玩家）。人走时先记下带走哪几件，等这段戏的话都说完、还没撤场，补一句旁白
static char leftSay[640];
static void takenAway(int id){
    const uint8_t *p=person(id);*leftSay=0;if(p[0xc]!=meHouse())return;      // 只问是不是自己人：领着地方舰队的也算，e67b0 不认他
    char u[640],t[96];int n=0;utf8(t,sizeof t,CALL(const char*,0xe3ed0,const void*)(p));char *dot=strstr(t,"·");if(dot)*dot=0;snprintf(u,sizeof u,"%s把",t);      // 自己人只叫名，不带姓
    for(int k=0;k<5;k++){const int i=p[0x2b+k];if(i==NOITEM)continue;utf8(t,sizeof t,itemName(i));snprintf(u+strlen(u),sizeof u-strlen(u),"「%s」",t);n++;}
    LOG("[离队] %d 号，身上 %d 件",id,n);if(!n)return;snprintf(leftSay,sizeof leftSay,"%s%s带走了。",u,n>1?"都":"");
}
static void curtain(void *scene){      // 原函数 3c3b0：一段戏演完，撤场
    if(*leftSay&&running()){LBSay q={.bust=-1,.dark=1};gbk(q.text,sizeof q.text,leftSay);LOG("[离队] 戏演完，说：%s",leftSay);*leftSay=0;logbook_say(&q,NULL,NULL,NULL);}CALL(void,0x3c3b0,void*)(scene);
}
static int64_t enlist(unsigned id,int on,int post){enlisting=on&255?(int)id:-1;if(!(on&255)&&id<0xeb)takenAway((int)id);const int64_t r=oldEnlist(id,on,post);enlisting=-1;return r;}      // 原函数 4c1f0
