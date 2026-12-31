// ---------- 海上值班：原版的剧情、遇敌、探索 ----------
// 内核睡着，船每走半小时把它叫醒一次，由原程序走日子、掷骰、说话（main/ui/logbook/watch.h）。这边递一班，收一张回条；
// 它画出来的对话和插图是透明底子，叠在这片海上（core_sheet），露面时按键和点击归它。说话的时候船慢慢停住，海还在动。
struct Watch104{
    bool out=false,fresh=true,up=false,ashore=false,leapt=false,fray=false,roster=false;   // roster：递的是换编制那一张；leapt：刚瞬间移动过来； out：条子递出去还没回；fresh：刚离港，先把日子对上；ashore：靠着港，已经报过
    bool call=false,sure=false;int page=0,near=-1,probe=0,swear=-1,beat=0,state=0x1b,sky=-1,shown=-1;       // page 要翻开哪一页（8 日志 10 甲板 11 分配水手 12 功能 13 眼下的事 14 势力 15 望远镜 16 要追露着的那支，先问 19 回主菜单 20 退出游戏 21 看看这支要不要教一句宣战 24 还没办完的事 25 常有人问）；点岸边要探索；要先动手打的那一队；near 停着的补给站；sure 是玩家点着它开过去的，不用再问停不停；海上正有什么事、原来的天气；上次露过面的船队
    passage::V sent{};double when=0;                              // 交条子时船在哪、几点：回条里的远近都从那里量
    int raid=-1;bool raided=false;                                 // 要进攻的那座港；正等的这张回条是进攻那一班的
    int port=-1;                                                  // 打完了还没报的一座港口：result 0 归我 1 我旗舰沉没 2 脱离，lost 炮台还剩多少
    int foe=-1,result=0,lost=0;                                   // 打完了还没报的一仗
    string deeds;                                                 // 这一仗谁打中几轮、击沉几条：原程序照这个给经验
    NSTimer *clock=nil;void(^then)(void)=nil;
};
static Watch104 duty;
-(BOOL)logReady {return townAsleep&&!duty.fresh&&sea&&sea->ledger103&&!sea->nav.berthed&&!engaged.load();}
-(void)openPage:(int)k {if([self logReady]&&!hud->told&&!hud->chart){[self menu:NO];if(frozen){halted=frozen=NO;last=0;}hud->plate=NO;duty.page=k;}}       // 摊开日志：由城里那头画，和它在海上说话走同一条路
// 眼下能进攻哪座港：炮台立着，进了它的射程，城里没有自家份额，跟前没有别的敌队；没有是 -1。拦盟友、问“可以吗”、守城的喊话都由内核说（raid）
-(int)raidable {
    if(![self logReady])return -1;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(sea->hostile104()||sea->foe104.sworn)return -1;
    int at=-1;double least=sea->sight104();for(int i=0;i<97;i++)if(auto &b=sea->batteries104[i];b.stands&&!sea->ours120[i])if(const double d=passage::rel(b.at,sea->nav.pos).len();d<least)least=d,at=i;
    return at;
}
-(void)raid:(int)port {if([self logReady]&&!hud->told&&!hud->chart&&port>=0&&port==[self raidable]){[self menu:NO];if(frozen){halted=frozen=NO;last=0;}hud->plate=NO;duty.raid=port;}}
-(void)standWatch {                                         // 起一只表：一秒 60 下收消息，每 6 下看一次该不该值班
    if(duty.clock||worldTest)return;__weak OceanView *view=self;
    duty.clock=[NSTimer timerWithTimeInterval:1/60. repeats:YES block:^(NSTimer *t){OceanView *me=view;if(!me){[t invalidate];return;}[me moorShow];[me risenShow];[me unsavedShow];[me dueShow];if(me->waking120||Away::one().off())return;[me townNews];[me showSheet];[me chartStick];if(++duty.beat%6==0){if(static const bool trail=getenv("NPC_LOG");trail)[me fledTell];const BOOL mine=!me->turning&&![me stale];if(mine){[me homeNews];[me wonderNews];}if(static const char *raid=getenv("TEST_RAID");raid&&duty.raid<0&&[me raidable]==atoi(raid))[me raid:atoi(raid)],raid=nullptr;if(mine)[me duty];[me skyTurn];[me score];[me murmur];if(me->hud&&me->hud->calm!=me->frozen){me->hud->calm=me->frozen;me->hud.needsDisplay=YES;}if(me->hud&&me->sea){const BOOL spy=me->sea->foe104.id>=0&&me->sea->strangers97;if(spy!=me->hud->spy){me->hud->spy=spy;me->hud.needsDisplay=YES;}}if(me->hud&&me->hud->diary!=[me logReady]){me->hud->diary=[me logReady];me->hud.needsDisplay=YES;}}}];
    [NSRunLoop.mainRunLoop addTimer:duty.clock forMode:NSRunLoopCommonModes];
}
// 走查用：打散的残船还有几条、头一条在屏上哪儿（百分之几）、小海图上打几个叉、纸条说不说它
-(void)fledTell {
    if(!hud||!sea||engaged.load()||hud->told)return;static int beat=0;if(++beat%4)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);const int n=sea->fled104();static bool met=false;if(!(met|=n>0))return;
    const CGPoint at=n?[self spot:sea->chart97(sea->escorts[sea->mine97()].at)]:CGPointZero;const NSSize z=self.sheet;const SVMini m=[hud miniNow];const SVSea s=[hud seaNow];
    fprintf(stderr,"FLED104 %d 屏 %.1f,%.1f 叉 %d 签 %s\n",n,at.x/z.width*100,at.y/z.height*100,m.foes,s.fled?s.foe:"");
}
-(void)freshWatch {                                        // 睡下、进城、重来：上一班的事都作罢，下一班先对日子
    duty.out=duty.leapt=duty.fray=duty.roster=false;duty.fresh=true;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(sea)sea->omen104=Sea::Omen104{},sea->near104.clear();
}
-(void)showSheet {
    const bool up=coreAir.up&&(townAsleep||townTask);if(up==duty.up)return;       // 正在进城也算：最后几格日子里可能还有话
    if(static int wait=0;!up){sheetFull=false;if(coreAir.rest&&++wait<=12)return;wait=0;coreAir.rest=0;}      // 整页要收：海停着的话，等它画出一张再揭
    duty.up=up;if(sea)sea->hush104=up;hand=Hand97{};NSView *sheet=core_sheet();
    if(engaged.load())battle97Lay(up?sheet:nil);      // 战场盖在这一层上头：甲板露面时把它垫到底下
    if(up){sheet.alphaValue=0;sheet.hidden=NO;[self.window makeFirstResponder:sheet];}else if(!engaged.load())[self.window makeFirstResponder:self];
    [NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=up?.16:.22;sheet.animator.alphaValue=up?1:0;if(hud)hud.animator.alphaValue=up?0:1;} completionHandler:^{if(duty.up)self->sheetFull=true;else if(!up)sheet.hidden=YES;}];
}
// 海上的音乐由内核放（main/ui/logbook/score.h），这边只说此刻在做什么；日记页「音效」的音量反过来管这边的炮声和纸声。
-(void)score {
    if(!hud)return;const float loud=getenv("SILENT")?0:coreAir.loud/1000.f;       // 自动检查时不出声：海战每帧照这个数调音量，战报的号角也看它
    const int fight=engaged.load()?battle97Hear(loud):0;hud->loud=loud;if(!sea)return;
    const uint32_t before[]={coreAir.scene,coreAir.port,coreAir.mute};
    coreAir.scene=engaged.load()?fight&2?SEA_HUSH:SEA_FIGHT:!hud->told?SEA_SAIL:[hud crowned]?SEA_WON:SEA_HUSH;coreAir.mute=engaged.load()?fight&1:hud->told&&hud->hush;
    if(!sea->nav.berthed||!coreAir.port)coreAir.port=sea->nav.last<97?sea->nav.last+1:coreAir.port?coreAir.port:98;      // 头一程还靠着港，也算从这座港来
    if(before[0]!=coreAir.scene||before[1]!=coreAir.port||before[2]!=coreAir.mute)core_stir();
    // 船在海上，内核该睡着；醒久了整机白费电，处理器账上又看不出来。记一行，长跑脚本数它（soak.py 的 awake）
    static double tell=5;const double up=townAsleep&&!townTask?core_awake():0;if(up<5)tell=5;else if(up>=tell){tell*=2;fprintf(stderr,"[醒着] 内核在海上醒了 %.0f 秒，%s\n",up,coreAir.up?"有话等人点":"没在说话");}
}
// ---------- 条子 ----------
-(void)duty {
    if(!sea||!hud)return;
    if(townTask||!townAsleep||duty.out)return;
    if(static const double late=getenv("SIGHT_STALL")?atof(getenv("SIGHT_STALL")):0;late>0&&grand.shut>0&&CACurrentMediaTime()-grand.shut<late)return;      // 走查：看完一张画，隔这么多秒才轮到报账，和中间打一仗、说一串话一样
    if(engaged.load()||hud->told||hud->chart||hud->quay||hud->menu||(frozen&&deed.order!=HD_TABLE)||duty.up)return;      // quay：海图就要摊开，“刚出港”那一班等选了去处再交，收起来就当没走。在自己屋里海是停着的，点桌子那张单子照递
    LBWatch w{};
    {
        std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;auto &f=sea->foe104;
        if(sea->hold103.empty()||sea->engaged97)return;
        if(f.missed){if(f.shaken)[hud say:@"他们追不上，不追了" at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];if(f.sworn){duty.foe=f.id;duty.result=2;duty.lost=0;}f={};[self onward];}                       // 这一带水面太窄，摆不开：算是各走各的
        if(f.ask){f.ask=false;duty.swear=f.id;}
        if(sea->omen104.ask){sea->omen104.ask=false;duty.swear=62;}    // 追上了白鲸
        if(f.id>=0&&f.sworn&&duty.foe<0)return;               // 说好要打，等着开场
        // 补给站停不停：开到锚地两格以内，这边叫它出来问，一进一出只问一回
        int near=-1;for(int i=RULES_PORTS;i<CHART_SITES;i++)if(passage::rel(n.sea.ports[i].road,n.pos).len()<=2*passage::cell)near=i;
        if(near!=duty.near){duty.near=near;if(near>=0&&!(n.bound&&n.harbour==near)&&!(sea->home.mine&&near==sea->home.site))duty.call=true;}      // 点着它开过去的，到了自会停靠，那时再问
        // 头一回望见别家商会的船队：船上的人说一句，仗可以自己挑（作者 2026-12-27）。内核里认是哪家、该不该说；一支船队只叫它看一回
        static int eyed_=-1;static const bool quiet=getenv("TOWN_TEST")||getenv("WORLD_TEST");if(!quiet&&!duty.page&&f.id>=0&&f.id!=eyed_&&f.kind&&!f.sworn&&!f.cleared&&sea->strangers97&&!sea->hunt97&&!sea->spared97&&!n.berthed&&sea->open97>0&&!hud->chart&&!hud->menu&&!hud->plate&&!hud->told&&sea->range97*sea->p.stow.z<1000&&!option_get(OPTION_FOE_TOLD))eyed_=f.id,duty.page=21;
        int what=deed.order&&(!duty.fresh||n.berthed)?17:duty.fresh?3:duty.foe>=0?2:duty.port>=0?7:duty.swear>=0?4:duty.probe?1:duty.call&&!hud->deed?5:duty.page?duty.page:duty.raid>=0?18:sea->under104()&&!(sea->strangers97&&sea->range97<300)?6:0;
        int ticks=max(0,int(n.time/90.*48+1e-6)-sea->date103);if(!what&&!ticks)return;
        if(what==3&&n.berthed&&!ticks&&(duty.page==19||duty.page==20))what=duty.page;      // 读的档就靠着泊位：港里日子不走，头一班永远对不上，不许把回主菜单、退出游戏也挡在后头
        if(n.berthed&&what!=2&&what!=7&&what!=17&&what!=19&&what!=20){what=duty.ashore?9:3;if(!ticks)return;duty.ashore=true;}else if(!n.berthed)duty.ashore=false;      // 刚靠上：海上还没报的那几格先按在海上过，往后算在港里歇着
        const int x=((int(lround(n.pos.x/passage::cell*16))%40000)+40000)%40000,y=clamp(int(lround(n.pos.y/passage::cell*16)),0,19999);
        duty.sent=n.pos;duty.when=n.time;w.ticks=ticks;w.x=x;w.y=y;w.what=what;w.arg=what==9?n.last<RULES_PORTS?n.last:sea->home.on&&n.last==sea->home.site?LAND_HOME:-1:what==2?duty.foe:what==4?duty.swear:what==6?sea->siege104of.port:what==7?duty.port:what||n.sea.shore(n.pos)<48*troveUnit?1:0;w.arg2=what==15||what==16||what==21?sea->foe104.id:what==18?duty.raid:duty.result;w.arg3=duty.lost;
        if(what==5&&near>=0){w.arg=duty.sure?2:1;duty.sure=false;w.arg2=near;}
        w.near=max(0,near);double least=1e18;for(int i=RULES_SITES;i<CHART_SITES;i++)if(const auto &s=n.sea.ports[i];passage::rel(s.road,n.pos).len()<least){least=passage::rel(s.road,n.pos).len();w.site=i;w.sx=int(lround(s.town.x/passage::cell*16));w.sy=int(lround(s.town.y/passage::cell*16));strlcpy(w.place,s.name.c_str(),sizeof w.place);}
        w.seen=grand.seen;grand.seen=0;w.leapt=duty.leapt;duty.leapt=false;w.own=!n.automatic&&!n.berthed;w.glide=n.automatic&&!n.berthed;w.sails=n.moored?2:n.sail<.8?1:0;      // 帆令照实递给原程序：0 全帆 1 半帆 2 停泊。停泊的规矩归它：不问村庄、暴风雨里伤得轻、水手不长本事；日子和口粮照走，别家船照样会来
        if(what==17){w.arg=deed.order;w.arg2=deed.arg;strlcpy(w.place,deed.name.c_str(),sizeof w.place);deed.order=0;deed.since=CACurrentMediaTime();}
        strlcpy(w.more,duty.deeds.c_str(),sizeof w.more);duty.deeds.clear();if(what==2)duty.foe=-1;if(what==7)duty.port=-1;if(what==1)duty.probe=0;if(what==5)duty.call=false;if(what==18)duty.raid=-1;if(what==8||(what>9&&what<17)||what>18&&what<22||what==24||what==25)duty.page=0;
        if(what||getenv("STREAM_LOG"))fprintf(stderr,"WATCH %d %d %d %d %d %d %d\n",w.ticks,w.x,w.y,w.what,w.arg,w.arg2,w.arg3);
    }
    duty.out=true;duty.raided=w.what==18;core_watch(&w);
}
// 侧栏那张签：正闹着什么。暴风雨、暴风雪天天扣船的耐久（原版 5fb48），写上眼下最惨的那条船还剩多少，掉了就跟着变
static string omenBase;
-(void)omenSay {
    if(!hud||!sea)return;string s=omenBase;const int state=sea->omen104.state;
    if(s.size()&&(state==2||state==3)&&sea->hold103.size()){
        int hp=1,max=0;for(int k=0;k<int(sea->hold103.size());k++){const int m=sea->hold103[k].max,h=m-sea->worn103(k);if(m>0&&(!max||h*max<hp*m))hp=h,max=m;}
        if(max)s+="　耐久 "+to_string(hp)+"/"+to_string(max);if(sea->nav.moored)s+="　停着伤得轻";
    }
    if(s!=hud->omen){strlcpy(hud->omen,s.c_str(),sizeof hud->omen);hud.needsDisplay=YES;}
}
static int faceOf118(const RulesPerson &p){return p.bust>=0xd3&&p.id!=LAMP_LORD?0xaa:p.bust;}
// 回条里的一个人抄成战场上用的
static void soulOf118(const RulesPerson &p,int hero,std::vector<Soul105> &to){if(p.id<0||p.id>=People105||p.health<0||p.health>5)return;Soul105 u{};auto &d=u.d;d.id=p.id;d.hp=p.hp;d.top=p.hpMax;d.health=p.health;d.quick=p.quick;d.levels=p.levels;d.post=p.post;d.berth=p.berth;d.nerve=p.nerve;std::copy(p.dazed,p.dazed+6,d.mazed);std::copy(p.sword,p.sword+6,d.sword);std::copy(p.lead,p.lead+6,d.command);u.bust=faceOf118(p);u.me=p.id==hero;strlcpy(u.name,p.name,sizeof u.name);to.push_back(u);}
// 打着仗开甲板（原版随时能进，仗停着等）：先把这一仗受的伤报给内核，开它现成的甲板页；关上以后回条里的名单、本事重抄给正在打的那一局
-(void)deckInBattle {
    if(!sea||!hud||!engaged.load()||duty.out||duty.up||!townAsleep||townTask||turning||[self stale])return;Sea *war=battle97Sea();if(!war||!war->held111||war->fight->result)return;
    LBWatch w{};{std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;w.x=((int(lround(n.pos.x/passage::cell*16))%40000)+40000)%40000;w.y=clamp(int(lround(n.pos.y/passage::cell*16)),0,19999);}
    w.what=22;string hurt;for(auto &d:war->fight->solo105.fallen)hurt+="hurt "+to_string(d.id)+" "+to_string(d.hp)+" "+to_string(d.health)+" "+to_string(int(d.dazed))+"\n";strlcpy(w.more,hurt.c_str(),sizeof w.more);
    duty.out=duty.fray=true;core_watch(&w);
}
// 仗一摆开，存过两套编制的换上“战斗”那套（bridge 那边判，没存过一个字不动）。值班还没回话就过一会儿再递
-(void)rosterForWar {
    if(!sea||!hud||!sea->ledger103||!engaged.load()||!townAsleep||townTask||turning||[self stale])return;if(duty.out||duty.up){__weak OceanView *me=self;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,300*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[me rosterForWar];});return;}
    LBWatch w{};{std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;w.x=((int(lround(n.pos.x/passage::cell*16))%40000)+40000)%40000;w.y=clamp(int(lround(n.pos.y/passage::cell*16)),0,19999);}
    w.what=23;duty.out=duty.fray=duty.roster=true;core_watch(&w);
}
-(void)deckDone:(const CoreReport&)r {
    std::vector<Soul105> ours;for(int i=0;i<r.nSouls;i++)soulOf118(r.soul[i],r.hero,ours);CoreBooks b;core_books(&b);
    std::vector<Duel::Master111> masters;for(int k=0;k<b.nShips;k++){auto &s=b.ship[k];Duel::Master111 m{s.gunnery,s.fight,s.luck,s.steer,s.lead,s.captain};strlcpy(m.name,s.name,sizeof m.name);masters.push_back(m);}
    if(ours.size()){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->ours105=ours;}
    if(Sea *war=battle97Sea();war&&ours.size())war->restaff118(ours,masters,b.lookout);
}
-(void)report {
    static CoreReport r;if(!core_report(&r)||!duty.out||turning||[self stale])return;duty.out=false;if(duty.fray){const bool roster=duty.roster;duty.fray=duty.roster=false;if(!roster||r.roster)[self deckDone:r];if(r.roster==1)battle97Say(@"船员换成“战斗”的编制了");return;}[self takeBooks];if(r.roster==2)sea->nav.notice="仗打完了，船员回到开战前的岗位";      // 不是在等的那一班：已经作罢的
    if(getenv("STREAM_LOG"))fprintf(stderr,"BACK event=%x beast=%x dock=%d fort=%d souls=%d sails=%d\n",r.event,r.beast,r.dock,r.fort.port,r.nSouls,r.nSails);
    int siege=r.fort.open;const int beast=r.beast,dock=r.dock,state=r.event;bool meet=false;std::vector<Sea::Foe104> seen;std::vector<Soul105> ours;Sea::Foe104 ally;std::vector<std::pair<int,passage::V>> spots;const passage::V whale=passage::V{r.whaleX,r.whaleY}*troveUnit;
    omenBase=r.omen;[self omenSay];
    Sea::Siege104 fort;fort.port=r.fort.port;fort.arms=r.fort.arms;fort.nerve=r.fort.nerve;for(int i=0;i<r.nPerils;i++)spots.push_back({r.peril[i].kind,passage::V{r.peril[i].dx,r.peril[i].dy}*troveUnit});
    auto face=faceOf118;auto soul=[&](const RulesPerson &p,std::vector<Soul105> &to){soulOf118(p,r.hero,to);};
    for(int i=0;i<r.nSouls;i++)soul(r.soul[i],ours);
    for(int i=0;i<r.nSails;i++){auto &s=r.sail[i];auto &q=s.fleet;auto &p=q.lord;Sea::Foe104 f;f.id=q.id;f.off=passage::V{q.dx,q.dy}*troveUnit;f.at=duty.sent+f.off;f.when=duty.when;f.sworn=s.as==SAIL_FOE;f.come=s.as==SAIL_ALLY;f.tie=s.tie;
        const bool led=p.id>=0;const int lord[6]={q.port,led?p.aim[p.health]:100,led?p.sword[p.health]:100,led?p.quick:50,q.way,q.prey};std::copy(lord,lord+6,f.lord);f.crest=q.crest;f.bust=led?face(p):-1;f.name=p.name;f.tired=q.fatigue;f.kind=s.kind;f.call=s.hail;f.tale=s.tale;f.now=s.now;f.legs=s.pace>0?1.6*s.pace:7;if(led)soul(p,f.soul);
        for(int k=0;k<q.nShips;k++){auto &h=q.ship[k];if(h.type<0||h.type>33)continue;Sea::Kit111 t;auto &g=t.fit;t.hp=h.hp;t.crew=h.crew;t.name=h.name;g.stout=h.hpMax;g.need=h.need;g.cap=h.cap;g.gun=h.gun;g.banks=h.banks;g.flags=h.flags;g.figure=h.figure;std::copy(h.mast,h.mast+3,g.mast);f.hulls.push_back(unsigned(h.type));f.kits.push_back(t);}
        seen.push_back(f);}
    const auto around=seen;
    for(size_t i=0;i<seen.size();)if(seen[i].come){if(ally.id<0&&seen[i].hulls.size())ally=seen[i];seen.erase(seen.begin()+i);}else i++;   // 赶来助战的那一队
    {
        std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;auto &f=sea->foe104;
        if(ours.size())sea->ours105=ours;duty.fresh=false;sea->heard104(around,any_of(around.begin(),around.end(),[](auto &q){return q.sworn;}));
        if(static const bool trail=getenv("NPC_LOG");trail)for(int k=-1;k<int(sea->also104.size())&&sea->strangers97;k++){const int j=k<0?sea->mine97():sea->first104(k);const CGPoint at=[self spot:sea->chart97(sea->escorts[j].at)];const NSSize z=self.sheet;fprintf(stderr,"SEEN104 %d 主 %d 屏 %.0f,%.0f 离 %.0f 船 %d\n",k<0?f.id:sea->also104[k].f.id,k<0,at.x/z.width*100,at.y/z.height*100,simd_length(sea->escorts[j].at-sea->track),k<0?sea->foes104():sea->also104[k].n);}      // 走查照这个去点
        if(static const bool trail=getenv("NPC_LOG");trail)for(auto &q:sea->marks104())fprintf(stderr,"NEAR104 %.2f %d 关系 %d 图上 %.1f,%.1f 真 %.0f,%.0f\n",n.time,q.id,q.tie,passage::rel(q.at,n.pos).x/passage::cell,passage::rel(q.at,n.pos).y/passage::cell,[&]{for(auto &f:sea->near104)if(f.id==q.id)return f.off;return passage::V{};}().x/troveUnit,[&]{for(auto &f:sea->near104)if(f.id==q.id)return f.off;return passage::V{};}().y/troveUnit);
        {auto &f=sea->siege104of;fort.armed=f.armed||fort.port!=f.port;if(fort.port>96)fort.port=-1;f=fort;}
        if(n.berthed)seen.clear();                          // 靠着港，不管外头谁路过
        // 海上起的事换天色，过去了换回来
        sea->omenNews(state,duty.sent,spots,r.whale?&whale:nullptr);
        const int sky=state==2||state==3||state==0x10?4:state==4||state==5?2:state==6?5:-1;
        if(sea->stormHeld&&sky>=0&&weather!=sky){sea->frontDemo=sea->handVeil=false;weather=sky;}      // 龙卷风从乌云里垂下来：划成晴天也会再阴回来
        if(state!=duty.state){duty.state=state;if(sky>=0){if(duty.sky<0)duty.sky=weather;}else if(duty.sky<0)goto same;sea->frontDemo=sea->handVeil=false;weather=sky>=0?sky:duty.sky;if(sky<0)duty.sky=-1;}
        same:;
        const bool asked=duty.swear>=0&&duty.swear!=62;duty.swear=-1;
        for(auto &q:seen)if(q.sworn&&q.hulls.size()){
            meet=true;fprintf(stderr,"MEET %d %s crest=%d ships=%d\n",q.id,q.name.c_str(),q.crest,int(q.hulls.size()));
            if(const int k=sea->found104(q.id);k>=0){auto back=q;sea->front104(k,true);f.soul=back.soul;f.call=back.call;f.tale=back.tale;f.now=back.now;f.legs=back.legs;}      // 撞上的是另外那支：换它上来
            if(sea->strangers97&&f.id==q.id&&!sea->spared97)f.sworn=true,f.lost=false,f.wait=0,f.spent=f.gap=0,f.day=0,f.legs=q.legs,sea->ally104=ally;             // 已经在眼前的那一队
            else{const bool here=sea->strangers97&&ally.id>=0&&f.id==ally.id;if(here)sea->keep104();if(sea->strangers97)sea->strike97();f=q;f.come=true;sea->ally104=ally;}   // 正在眼前的友军留在原处
            const bool ride=n.riding()||getenv("ASK104");n.halt();n.calm=n.Hand;duty.shown=q.id;      // 赶着路的，马上收住
            if(ride&&f.kind==0&&!f.now&&!f.tale&&q.id<LAMP_FOE)sea->parley104=8,sea->asked104=n.deeds;      // 自动航行着碰上的：海先停住，问打不打。ASK104：走查用，当成正自动航行着
        }
        if(r.leave&&r.leaveTo==f.id&&!meet&&!f.sworn){if(r.leave==1){f.cleared=true;if(!sea->hunt97)n.notice=sea->call97();}}      // 问过了，可以打：这才开始追
        if(asked&&!meet){sea->hunt97=false;sea->spared97=true;duty.shown=f.id;}
        // 附近的船队原程序记着最多三支，都露面：主队先挑敌对的，再挑近的，别的排在后头（party104.inc）。露着的照它报的位置走，它说看不见了才散
        auto near=[](const Sea::Foe104 &q){return max(abs(q.off.x),abs(q.off.y))+(q.kind?1e6:0);};
        bool still=false,kept=false;const Sea::Foe104 *next=nullptr;for(auto &q:seen){still|=q.id==duty.shown;if(q.id==f.id&&!q.sworn)sea->news104(q),kept=true;else if(q.hulls.size()&&q.id!=duty.shown&&(!next||near(q)<near(*next)))next=&q;}
        if(f.id>=0&&!f.sworn&&!kept)f.lost=true;if(!still)duty.shown=-1;
        if(!meet)sea->others104(seen,duty.shown);
        if(!meet&&!beast&&dock<0&&next){
            if(!sea->strangers97&&!f.come){f=*next;f.come=true;}
        }
        if(beast){if(sea->strangers97)sea->strike97();n.halt();sea->prowler=beast;sea->adrift=true;sea->carvedHere=troveFigure;sea->engaged97=true;troveFight=-beast;hud->hailOn=hud->boatOn=NO;fprintf(stderr,"BEAST %x of the open sea\n",beast);}
        if(siege&&sea->siege104of.port>=0){n.halt();sea->siege104of.on=true;sea->siege104of.raid=duty.raided;if(meet)f.accept=true,sea->yield130();else{if(sea->strangers97)sea->strike97();sea->engaged97=true;}hud->hailOn=hud->boatOn=NO;fprintf(stderr,"SIEGE port=%d arms=%d nerve=%d guard=%d\n",fort.port,fort.arms,fort.nerve,meet?f.id:-1);siege=!meet;}else siege=0;      // 有船队出来守的，等它摆到港口外面再开打（board104）
        if(dock>=0){auto known=n.discovered;const double t=n.time;n.reset(dock);n.time=t;for(size_t i=0;i<known.size();i++)n.discovered[i]=n.discovered[i]||known[i];n.lastGap=n.sea.distance(n.pos);sea->shot=3;time=0;frame=0;}
    }
    if(beast||siege){duty.then=nil;[self engage];return;}
    if(dock>=0){duty.then=nil;[self enter];[self visitTown];return;}
    if(auto next=duty.then){duty.then=nil;if(!meet)next();}
}
-(BOOL)onDuty:(void(^)(void))then {if(!duty.out)return NO;duty.then=then;return YES;}   // 条子还没回：等这一班交完再办
// ---------- 打完一仗 ----------
-(void)owe:(const Parting97&)end {                          // 在座位重排之前记下：对手是谁、怎么收的场、哪几条没了
    auto &f=sea->foe104;const int mine=sea->mine97(),all=end.beast||(end.fort&&!end.guard)?1+mine:2+mine+max(0,sea->foes104()-1);char row[96];
    if(!sea->wiped103)for(int k=0;k<(end.beast||(end.fort&&!end.guard)?2+mine:all);k++){
        auto &d=end.ship[k].deeds;const bool ours=!k||(k>1&&k<2+mine);const int seat=k?k-1:0;if(!d[0]&&!d[2]&&!d[3])continue;
        if(ours&&seat<int(sea->hold103.size()))snprintf(row,sizeof row,"deed me %d %d %d %d %d\n",sea->hold103[seat].id,d[0],d[1],d[2],d[3]);
        else if(!ours&&f.id>=0&&!end.beast&&(!end.fort||end.guard))snprintf(row,sizeof row,"deed %d %d %d %d %d\n",f.id,k==1?0:k-1-mine,d[0],d[1],d[2]);else continue;duty.deeds+=row;}
    if(!sea->wiped103&&sea->ally104.id>=0&&sea->after104.size()){      // 友军：谁打中几轮记在他们提督名下，沉了的除名
        int gone=0,i=0;for(auto &a:sea->after104){auto &d=a.ship.deeds;if(d[0]||d[2]){snprintf(row,sizeof row,"deed %d %d %d %d %d\n",sea->ally104.id,i,d[0],d[1],d[2]);duty.deeds+=row;}if(a.ship.lost)gone|=1<<i;i++;}
        snprintf(row,sizeof row,"ally %d %d %d",sea->ally104.id,gone,int(end.result==2));duty.deeds+=row;for(auto &a:sea->after104){snprintf(row,sizeof row," %d,%d",max(1,a.ship.left),max(1,a.ship.scars.men));duty.deeds+=row;}duty.deeds+="\n";
    }
    if(end.beast)return;int lost=0;for(int k=1,i=0;k<all;k++)if(k==1||k>=2+mine){if(end.ship[k].lost)lost|=1<<i;i++;}
    const int how=end.result==1?(end.ship[1].lost?0:3):end.result==2?1:2;
    if(end.fort){                                          // 港口和出来守的船队一起报：炮台没降、守港的旗舰先没了，也是赢，只是份额不动
        duty.port=end.fort-1;duty.result=end.result==1?(end.struck?0:3):end.result==2?1:2;duty.lost=end.arms;
        if(end.guard&&f.id>=0&&!sea->wiped103)snprintf(row,sizeof row,"guard %d %d %x\n",f.id,how,lost),duty.deeds+=row;return;}
    if(f.id<0)return;duty.lost=lost;duty.foe=f.id;duty.result=how;
}
-(void)settled {                                            // 全军覆没退回上次出海：内核也从那一份存档重来
    if(!sea->wiped103)return;duty.deeds.clear();duty.foe=duty.port=duty.swear=duty.raid=-1;duty.probe=0;duty.page=0;duty.then=nil;duty.sky=-1;duty.state=0x1b;sea->life103=0;if(townAsleep){townAsleep=NO;core_reload();}      // 船已经退回上次出海那儿（restore103），账一读回来就认
}
// ---------- 探索 ----------
-(BOOL)callVillage {if(sea->nav.nearby<97||(sea->home.mine&&sea->nav.nearby==sea->home.site)||!sea->ledger103||!townAsleep)return NO;duty.call=duty.sure=true;return YES;}
// 跑得很慢时在纸条上提一句，点了就换。不自己换。记在偏好里，只说一回，露面二十秒就收；眼前有事（港口、别家船、能探索）先让着，不算说过
-(void)slowSign {
    if(!hud||!display_here())return;static int said=-1;if(said<0)said=!getenv("SLOW_SAY")&&[NSUserDefaults.standardUserDefaults boolForKey:@"slowTold"];
    if(hud->slow){if(display_fine()!=LOOK_FAST||CACurrentMediaTime()-hud->slowAt>20){hud->slow=NO;hud.needsDisplay=YES;}return;}
    if(said||!sea||!FrameBudget::crawling()||display_fine()!=LOOK_FAST||hud->chart||hud->menu||hud->probe)return;auto &n=sea->nav;if(!sea->ledger103||!townAsleep||n.berthed||n.door>=0||n.foes||duty.up)return;      // 标题底下那片海也是海，账没读进来就不说
    
    said=1;hud->slow=YES;hud->slowAt=CACurrentMediaTime();hud.needsDisplay=YES;[NSUserDefaults.standardUserDefaults setBool:YES forKey:@"slowTold"];fprintf(stderr,"[画质] 跑得很慢，提一句老电脑\n");
}
// 纸条上要不要给「探索」：远近照原版判“船边是不是陆地”那道（beac0：船那一格和上下左右四格），约一格；找宝物的半径是它两倍，拿来用的话开阔海面上也挂着。喊着岸上有古迹时让给小艇那句；快进赶路时一路贴着岸，不闪。离开时放宽一点再收，免得船晃一下就没了
-(void)probeSign {
    BOOL can=NO;if(sea&&hud){std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;
        can=!duty.up&&!n.berthed&&townAsleep&&!engaged.load()&&n.haste<n.cruise()*1.2&&troveNow<0&&troveReach>0&&!sea->foe104.sworn&&!sea->hunt97&&n.sea.shore(n.pos)<=min(troveReach,passage::cell*(hud->probe?1.2:1));}
    if(hud&&can!=hud->probe){hud->probe=can;hud.needsDisplay=YES;}
}
-(BOOL)search {
    auto &n=sea->nav;if(duty.up||n.berthed||!townAsleep||troveReach<=0||sea->foe104.sworn||sea->hunt97||n.sea.shore(n.pos)>troveReach)return NO;
    n.manual();n.sail=0;duty.probe=1;return YES;
}
