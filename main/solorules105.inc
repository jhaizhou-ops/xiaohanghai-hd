// 旗舰单挑：把海战里的人和船交给 melee/rules.h 算，再把结果放回海战。规则不在这里。
// 谁上、用哪串骰子在触发之前就定了；自动打、跳过都是照它走，玩家自己打的以打出来的为准（交接/看招.md）。
struct Party105 {
 std::vector<Duelist105> hands;int me=0;                  // 我方旗舰上的人，me 是主角
 Duelist105 lord;bool any=false;                          // 敌提督；两边的人都齐了
 struct Face{int bust=-1;std::string name;};std::map<int,Face> faces;      // 编号 → 像号和名字，顶条上用
 Duelist105* find(int id){for(auto &d:hands)if(d.id==id)return &d;return id==lord.id?&lord:nullptr;}
};
struct Solo105 {
 static inline int made=0;
 Party105 all;
 bool set=false,stage=false,called=false;       // 下一局单挑排好了；这条船有甲板可演；打起来了
 MeleeEnter enter{},play{};MeleeLeave leave{};int with=1;      // 排好的下一局单挑；正在打的这一场；上一场的结果；正和哪条敌船打
 unsigned dice=0x51d7a3b9;int serial=0;int tired[2]{};int fought=0,played=0;      // 这一局到眼下自己打过几场单挑；这一仗里打了几场
 std::vector<Duelist105> fallen;      // 打过的人现在怎样，带回给航程
} solo105;
void prepare105(){
 auto &s=solo105;s.set=false;if(!s.all.any)return;
 auto &e=s.enter;e={};e.mode=MELEE_DUEL;e.seed=roll105();e.lord=s.all.lord.person();e.me=s.all.me;
 for(auto &d:s.all.hands)if(e.nMine<RULES_HANDS)e.mine[e.nMine++]=d.person();
 const auto t=melee::tale(e);if(e.mine[t.duelist].hp<31||e.lord.hp<31)return;      // melee_call 不会再点到他们，不用排
 s.serial=++Solo105::made;s.set=true;      // 编号全程不重复：重开一场，旧局收尾删文件时碰不到新局
 if(log)fprintf(stderr,"SOLO105 %d ready seed=%u %d blade=%d hp=%d vs %d blade=%d hp=%d wins=%d\n",s.serial,e.seed,e.mine[t.duelist].id,s.all.hands[t.duelist].blade(),e.mine[t.duelist].hp,e.lord.id,s.all.lord.blade(),e.lord.hp,t.leave.wins[0]);
}
// 名单上有人伤了：预排好的那局照新的本事，骰子不动；该上场的换了人，才当成新的一局去读他的素材
void refit105(){
 auto &s=solo105;auto &e=s.enter;if(!s.all.any||!e.nMine)return;
 const auto was=melee::tale(e).duelist;e.nMine=0;for(auto &d:s.all.hands)if(e.nMine<RULES_HANDS)e.mine[e.nMine++]=d.person();
 const auto t=melee::tale(e);s.set=e.mine[t.duelist].hp>=31&&e.lord.hp>=31;if(t.duelist!=was)s.serial=++Solo105::made;
}
// 打着仗换了岗：名单照新的来，对面的提督、已经记下的伤不动。伤先报给了内核，回来的名单里带着；预排好的单挑照新的人改
void restaff105(const std::vector<Duelist105> &hands,int me){
 auto &s=solo105;if(hands.empty())return;s.all.hands=hands;s.all.me=me;s.enter.me=me;refit105();
 if(log)for(auto &d:hands)fprintf(stderr,"POST118 %.3f 舱 %d 摊 %d 人 %d 剑 %d 生命 %d\n",clock,d.berth,d.post,d.id,d.blade(),d.hp);
}
unsigned roll105(){auto &d=solo105.dice;const unsigned was=d;d=d*1664525u+1013904223u;return was;}
// 贴上有提督的敌船，掷一次：单挑、全员一对一，还是都不打。有没有甲板可演都一样掷
bool dare105(int k,int j){
 auto &s=solo105;if(k||shipless(j)||!s.all.any||s.called)return false;
 const int mode=melee_call(&s.enter,j==1,[](void *f,int n){return ((Fight*)f)->cast102(n);},this);
 static const bool one=getenv("NAVAL_SKIP")&&!strcmp(getenv("NAVAL_SKIP"),"solo"),all=getenv("SOLO_ALL");if(mode<0&&!((one&&s.set&&j==1)||all))return false;      // 出片、自检用：一贴上就单挑（见 sea_battle.mm），SOLO_ALL 是全员对决
 grip102[0]=grip102[j]=float(war);held102[0]=j;held102[j]=0;
 auto &e=s.play=s.enter;static const char *const old=getenv("SOLO_FOUGHT");e.fought=old?atoi(old):s.fought;e.mode=mode>=0?mode:all?j==1?MELEE_FLAGSHIP:MELEE_CONSORT:MELEE_DUEL;e.type[0]=deck105();e.type[1]=code[j];e.crew[0]=men[0];e.crew[1]=men[j];for(int i=0;i<2;i++)e.fatigue[i]=std::clamp(tired111[i]+s.tired[i],0,200);
 if(e.mode!=MELEE_DUEL){e.seed=roll105();MeleeLeave q;melee_judge(&e,&q);if(!q.fought)return true;}      // 凑不够四个人也算打过，这一次没有混战（1ca00）
 s.with=j;s.called=true;if(log)fprintf(stderr,"SOLO105 %.4f called mode=%d with=%d seed=%u fought=%d\n",clock,e.mode,j,e.seed,e.fought);return true;
}
// 结果放回海战：伤记在各人身上，两条船减员，输家添疲劳
void pay105(int j){
 auto &s=solo105;auto &q=s.leave;
 for(int i=0;i<q.nHurts;i++)if(auto *d=s.all.find(q.hurt[i].id)){
   d->hp=q.hurt[i].hp;d->health=q.hurt[i].health;auto it=std::find_if(s.fallen.begin(),s.fallen.end(),[&](Duelist105&o){return o.id==d->id;});if(it==s.fallen.end())s.fallen.push_back(*d);else *it=*d;
 }
 if(log)fprintf(stderr,"SOLO105 %.4f with=%d wins=%d:%d duel=%d hp=%d/%d health=%d/%d crew -%d -%d\n",clock,j,q.wins[0],q.wins[1],q.duel,q.hurt[0].hp,q.hurt[1].hp,q.hurt[0].health,q.hurt[1].health,q.crewLost[0],q.crewLost[1]);
 for(int i=0;i<2;i++){const int k=i?j:0;s.tired[i]+=q.tired[i];fell102(k,i?0:j,q.crewLost[i]);if(!men[k]&&!lost[k])quit102(k,4);}
}
void settle105(const MeleeLeave *q=nullptr){               // 打完了。没给结果（演不了）就照自动的算
 auto &s=solo105;if(!s.called)return;s.called=false;if(q)s.leave=*q;else melee_judge(&s.play,&s.leave);if(q&&q->duel&&q->hand)s.fought++,s.played++;
 if(s.play.mode!=MELEE_DUEL)say102(Brawl102,s.with);pay105(s.with);if(s.leave.duel)prepare105();
}
