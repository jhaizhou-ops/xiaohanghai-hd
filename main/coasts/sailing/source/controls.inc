// All inputs here are key equivalents. Do not start a text composition
// session in a non-editable Metal view or change the system input source.
#if !TARGET_OS_IPHONE
-(NSTextInputContext*)inputContext{return nil;}
#endif
static BOOL asking;                                         // 海图摊开了，内核还没答上来
static std::atomic<int> plotTurn;                           // 后台排路排到第几回，只认最后一回
-(void)refreshRoute {
    if(!sea||waking120)return;                             // 人在城里；海面还没重新画出来，画出来了会补这一遍
    HudCost::it().beat();HudStep cost("刷新一遍");
    if(!hud){
        hud=[[PilotHUD alloc] initWithFrame:self.bounds];
        hud.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
        hud.wantsLayer=YES;[self addSubview:hud];
    }
    // 头一次开船先摊开图解，说手能做什么。标题上、停在港里都还没到时候，不能在那儿就算看过了
    if(!titled&&!townTask&&!sea->nav.berthed&&!hud->told&&!getenv("WORLD_TEST")&&!getenv("TOWN_TEST")&&!getenv("TOWN_FIRST")&&![NSUserDefaults.standardUserDefaults boolForKey:@"seaPlateSeen"]){hud->plate=YES;hud.needsDisplay=YES;[NSUserDefaults.standardUserDefaults setBool:YES forKey:@"seaPlateSeen"];}
    if(!sea)return;                                        // 上一张还排着队，人已经进城，海收掉了
    [self watchForSails];[self standWatch];if(sea)[self cameIn];if(!sea)return;      // 当班靠岸、点着城开到跟前，都会当场进城，进城就把海收了（town.inc 的 layUp）
    // Opened straight into a town: tie up here and walk in.
    static bool ashore=getenv("TOWN_FIRST")!=nullptr,first=true;
    if(first){first=false;[self bootTown];}
    if(ashore&&sea->nav.canDock()){ashore=false;[self enter];[self visitTown];if(!sea)return;}
    {
        std::lock_guard<std::recursive_mutex> lock(sceneGate);
        {HudStep cost("抄航行状态");[self doorSign];hud->leaps=[self leaps];[hud read:*sea];}[self lookOut];[self callOut];[self raidSign];[self probeSign];[self slowSign];[self omenSay];hud->held=frozen&&!hud->chart&&!hud->menu&&!hud->told;hud->calm=frozen;
        if(sea->handVeil&&!hand.kind&&fabs(sea->handRing-sea->handSeen)<.002)sea->handVeil=false;
        if(frozen&&!hud->chart&&!hud->menu&&(!hud->told||(hud->toldAt&&![hud telling]))&&!halted&&!hand.kind&&!sea->handVeil&&!sea->handSpin&&passage::FollowCamera::settled())halted=YES;   // 天色换好了，画面重新停住
    }
    if(!hud->plate||!hud->guide.x){std::lock_guard<std::recursive_mutex> lock(sceneGate);hud->guide=guideNow(*sea,self.sheet.width,self.sheet.height);}
    hud.needsDisplay=YES;
    // The HUD already shows the current port and helm. Keep the window
    // chrome stable across docking, course changes and interior returns.
    NSString *summary=@"按 H 看图解";
    if(sea->surge.preset)summary=[NSString stringWithFormat:@"15 号战列舰    ·    B 切换船浪  %d%%     C 锁镜    V 航行倍速    ⇧W 天气",sea->surge.preset];
    if(!engaged.load()&&![summary isEqualToString:self.window.subtitle])self.window.subtitle=summary;
}
-(void)toggleMap {
    [self refreshRoute];
    if(!hud->chart){const double t=CACurrentMediaTime();[self askRoutes];const double u=CACurrentMediaTime();[hud openChart];if(sea->nav.pinned&&seaHere(sea->nav,sea->nav.pin)==hud->area)[self pointAt:sea->nav.pin wet:sea->nav.sea.distance(sea->nav.pin)>0];frozen=YES;halted=YES;if(getenv("CHART_LOG"))fprintf(stderr,"CHARTOPEN 问 %.1f 摊开 %.1f ms\n",1000*(u-t),1000*(CACurrentMediaTime()-u));}
    else {[hud fold:NO];hud->chart=hud->quay=NO;halted=frozen=NO;last=0;plotTurn++;[self refreshRoute];}      // 收起来了：后台正算着的作废
}
// 玩家自己把海图收起来。从码头点“自动移动”摊开的，是不想走了：回城里去，不留在港外自己掉头（内测 某位玩家）。要亲自掌舵，码头上另有“出海”
-(void)foldMap {
    const BOOL back=hud->chart&&hud->quay;[self toggleMap];if(!back)return;auto &n=sea->nav;if(n.berthed||n.last>=RULES_PORTS||engaged.load())return;
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);n.outward=false;n.door=n.last;n.nearby=-1;}fprintf(stderr,"QUAY back to %d\n",n.last);[self comeIn];      // 船停在港门口一步没走，照“入港”那样摆回泊位
}
// 海图摊开时问一次内核：从上一座城出发，哪些城能自动去
// 内核正醒着办事，问不进去：海图摊着就隔一会儿再问，问到为止。这时候画面是停着的，得自己来
-(void)askAgain {
    static BOOL due;if(due)return;due=YES;__weak OceanView *view=self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,100*NSEC_PER_MSEC),dispatch_get_main_queue(),^{due=NO;OceanView *me=view;if(asking&&me&&me->hud&&me->hud->chart)[me askRoutes];});
}
// 船已经走远了：附近几座港也各问一遍，从哪座接上近就从哪座走（pilot.hpp 的 route）。手机上要算一阵子，放后台，海图先摊开，算好了再显
-(void)askNearby {
    const int mine=++plotTurn;static const double slow=getenv("CHART_SLOW")?atof(getenv("CHART_SLOW")):0;      // 走查用：后台故意慢几秒
    auto q=std::make_shared<passage::Pilot>(sea->nav);__weak OceanView *view=self;static const bool log=getenv("CHART_LOG");
    dispatch_async(sv_plotter(),^{
        if(slow>0&&plotTurn==mine)[NSThread sleepForTimeInterval:slow];if(plotTurn!=mine)return;const double began=CACurrentMediaTime();auto w=q->survey();const double met=CACurrentMediaTime();auto r=std::make_unique<CoreRoutes>();bool ok=true;
        for(auto &e:w->in){e.lane.assign(97,{});if(!(ok=ok&&plotTurn==mine&&core_awake()<=0&&core_routes(e.port,r.get())))break;for(int i=0;i<97;i++)if(r->code[i]==ROUTE_OPEN)e.lane[i].assign(r->leg[i],r->leg[i]+r->n[i]);}
        const double told=CACurrentMediaTime();if(ok){std::vector<std::vector<int>> way(97);for(int i=0;i<97;i++)way[i]=q->route(i,w);w->way=std::move(way);}passage::Ocean::tidy();
        if(log){fprintf(stderr,"CHARTNEAR %.1f ms（漫 %.1f 问 %.1f 挑 %.1f）",1000*(CACurrentMediaTime()-began),1000*(met-began),1000*(told-met),1000*(CACurrentMediaTime()-told));for(auto &e:w->in)fprintf(stderr," %d:%.0f",e.port,w->hop[e.port]/passage::cell);fprintf(stderr," 运河 %d%s\n",passage::Ocean::dug,ok?"":" 没问成");}
        dispatch_async(dispatch_get_main_queue(),^{OceanView *me=view;if(!me||plotTurn!=mine||!me->sea||!me->hud||!me->hud->chart)return;if(!ok){asking=YES;[me askAgain];return;}
            {std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=me->sea->nav;if(n.last==w->last&&n.gateFrom==w->last&&passage::rel(n.pos,w->at).len()<.5*passage::cell)n.chartered=w;}[me refreshRoute];});
        if(!ok||q->hearth<0||(q->berthed&&q->last==q->hearth)||plotTurn!=mine)return;      // 别的港先答上来，再排回大本营的那条：最长的要大半秒
        const double set=CACurrentMediaTime();auto h=std::make_shared<passage::Pilot::Nearby>(*w);h->homeward=q->sea.plan(q->pos,q->sea.ports[q->hearth].road);h->homed=true;passage::Ocean::tidy();if(log)fprintf(stderr,"CHARTHOME %d %.1f ms，%zu 点\n",q->hearth,1000*(CACurrentMediaTime()-set),h->homeward.size());
        dispatch_async(dispatch_get_main_queue(),^{OceanView *me=view;if(!me||plotTurn!=mine||!me->sea||!me->hud||!me->hud->chart)return;{std::lock_guard<std::recursive_mutex> lock(sceneGate);if(auto &n=me->sea->nav;n.chartered==w)n.chartered=h;}[me refreshRoute];});
    });
}
-(void)askRoutes {
    static unsigned whose;if(sea&&sea->ledger103){const double t=CACurrentMediaTime();if(townAsleep&&core_awake()<=0&&sv_seas(core_seas)){whose=sea->life103;seaTell++;if(getenv("CHART_LOG"))fprintf(stderr,"CHARTREAD %.1f ms\n",1000*(CACurrentMediaTime()-t));}else if(whose!=sea->life103){whose=sea->life103;sv_seas(nullptr);seaTell++;}}      // 换过档又没问成：上一位的份额不许留着
    if(!sea||!sea->ledger103||!townAsleep||getenv("DEST")||getenv("ROUTE_RIGHTS"))return;static CoreRoutes r;const int from=sea->nav.last;sea->nav.books=true;asking=YES;static const double deaf=getenv("CHART_DEAF")?CACurrentMediaTime()+atof(getenv("CHART_DEAF")):0;      // 走查用：开头几秒装作内核醒着
    if(CACurrentMediaTime()<deaf||core_awake()>0||!core_routes(from,&r)){[self refreshRoute];[self askAgain];return;}asking=NO;
    std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;n.lane.assign(97,{});n.gateFrom=from;n.ruled=true;n.crewGate=r.crew;
    for(int i=0;i<97;i++){n.gate[i]=r.code[i];n.lane[i].assign(r.leg[i],r.leg[i]+r.n[i]);int at=from;for(int k:n.lane[i]){if(at<86&&k<86&&n.sea.itinerary(at,k).size()!=1)fprintf(stderr,"ROUTE %d→%d 中间这一段 %d→%d 海面没有核过\n",from,i,at,k);at=k;}}
    if(from<97)n.gate[from]=sea->ours120[from]?r.crew:ROUTE_NONE,n.lane[from]={from};      // 出了港又想回去：和别处一个规矩，自家有份额才行。补给站（97 往后，大本营也建在那儿）不在这几张表里，写了就写到外头，一开海图就崩（内测 某位玩家）
    n.chartered=nullptr;if(n.strayed()||n.hearth>=0)[self askNearby];      // 有大本营的，回去的路每回都要排
    if(hud){for(int k=0;k<4;k++)strlcpy(hud->routeSay[k],r.say[k],sizeof hud->routeSay[k]);}[self refreshRoute];
}
// 离港都从这儿补水粮、记账，自己开和海图上自动起航是同一回事。返回条子上那半句，不用补就是空的
-(string)provision {
    auto &n=sea->nav;const int paid=core_unmoor(n.last);[self takeBooks];
    return paid<0?"":"水粮补到 "+to_string(min(n.water(),n.food()))+" 天，付 "+to_string(paid)+" 金币";
}
// 去看一处名胜、奇观：路在后台排，船先动起来
-(void)bookSpot:(int)k {
    if(k>=0&&k<MARKN&&sea->nav.charted[k])[self rove:passage::Pilot::viewAt(k) mark:k];
}
-(void)rove:(passage::V)to mark:(int)k {                    // k 是 -1：海图上点的一处海面
    using namespace passage;auto &n=sea->nav;
    const bool leaving=n.berthed;const string stock=leaving?[self provision]:"";const V from=n.pos;auto lie=make_shared<vector<Hull>>();for(auto &o:sea->giveWay.moored)if(!o.id&&rel(o.hull.at,from).len()<1600)lie->push_back(o.hull);
    if(leaving)n.castOff();else n.manual();n.pinned=false;n.goal=n.via=-1;n.legs.clear();n.path.clear();n.plannedLegs=0;n.landmark=k;n.departureMiles=n.miles;n.reckon=rel(to,from).len();if(stock.size())n.notice="已出港 · "+stock;else if(n.crewGate)n.notice="方位标设好了 · 自己掌舵";
    if(hud&&hud->chart)[self toggleMap];halted=frozen=NO;last=0;
    if(leaving){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->keep103();}[self refreshRoute];if(n.crewGate){fprintf(stderr,"SPOT %d bearing\n",k);return;}      // 缺舰长、测量员：只立方位标，自己开
    const unsigned deeds=n.deeds;auto water=n.atlas;__weak OceanView *view=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{auto way=make_shared<vector<V>>(Seek{*water,*lie}.route(from,to));dispatch_async(dispatch_get_main_queue(),^{
        OceanView *me=view;if(!me||!me->sea||me->townTask||me->engaged.load())return;std::lock_guard<std::recursive_mutex> lock(me->sceneGate);auto &n=me->sea->nav;if(n.landmark!=k||n.berthed||n.bound||(k<0&&n.deeds!=deeds))return;
        double all=0;V a=from;for(auto &q:*way)all+=rel(q,a).len(),a=q;n.reckon=all;const string said=n.notice;
        if(way->empty()||!n.seek(Seek{n.sea,*lie},*way)){n.landmark=-1;n.notice="那边过不去";fprintf(stderr,"SPOT %d no way\n",k);return;}n.notice=said;fprintf(stderr,"SPOT %d sails %.1f\n",k,all/cell);});});
}
// 倍速：一个开关，三档转圈。哪种走法都认它，记在设置里
-(void)shiftGear {
    if(!sea||!hud)return;auto &n=sea->nav;if(n.gear&&n.easy()&&!hud->held)n.calm=0;else n.gear=(n.gear+1)%passage::Pilot::Gears;if(!worldTest)option_setGear(n.gear);      // 刚自己慢下来的：按一下接着赶，不换档
    [hud say:[NSString stringWithFormat:n.sped(n.gear)>n.gait(n.gear,n.pace)?@"%d 倍速　有大鹫像，自动航行快一倍":@"%d 倍速　近岸、遇船会自动放慢",sea->times120()] at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];[self refreshRoute];
}
-(void)book:(int)id {[self book:id hand:NO];}
// 海图上随手点的那处当方位标
-(void)pinHere {
    auto &n=sea->nav;const bool leaving=n.berthed;const string stock=leaving?[self provision]:"";if(leaving)n.castOff();else n.manual();
    n.landmark=n.goal=n.via=-1;n.legs.clear();n.path.clear();n.pinned=true;n.pin=hud->seaAt;n.notice=stock.empty()?"方位标设好了 · 自己掌舵":"已出港 · "+stock;fprintf(stderr,"PIN %.2f %.2f\n",n.pin.x/passage::cell,n.pin.y/passage::cell);
    if(hud->chart)[self toggleMap];if(leaving){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->keep103();}[self refreshRoute];
}
-(void)book:(int)id hand:(BOOL)hand {                       // hand：能自动去的港，也只立方位标，自己开过去（内测 某位玩家）
    std::lock_guard<std::recursive_mutex> lock(sceneGate);      // 点击、键盘进来时已经拿着；走查直接叫的没拿，排航线那几十毫秒里画面那条线还在走旧的
    if(id>=CHART_SITES){[self bookSpot:id-CHART_SITES];return;}
    auto &n=sea->nav;if(!hand&&n.verdict(id)==4)return;     // 航线还没算出来，按早了：等一下再按
    const bool leaving=n.berthed;const string stock=leaving?[self provision]:"";
    if(hand||n.verdict(id)){
        if(n.berthed)n.castOff();else n.manual();n.landmark=-1;n.pinned=false;n.goal=id;n.via=-1;n.legs.clear();n.path.clear();if(getenv("CHART_LOG"))fprintf(stderr,"MARK %d\n",id);
        n.notice=stock.empty()?"方位标设好了 · 自己掌舵":"已出港 · "+stock;if(hud && hud->chart)[self toggleMap];
    }else if([&]{if(hud&&hud->chart&&id!=n.last&&(leaving||(sea->line97.out&&sea->line97.s<30&&!n.riding())))sea->faceOut97(id);if(!n.berthed)n.faced=false;const double t=CACurrentMediaTime();const bool can=n.select(id);if(getenv("CHART_LOG")){fprintf(stderr,"CHARTPICK %.1f ms\nCHARTWAY %d 经",1000*(CACurrentMediaTime()-t),id);for(int k:n.legs)fprintf(stderr," %d",k);fprintf(stderr,"，%.0f 格\n",n.rail?n.rail->length()/passage::cell:-1);}return can;}()){       // 海图盖着海面：照这条航线重摆，出去就不用掉头
        if(stock.size())n.notice="已出港 · "+stock;
        if(hud && hud->chart)[self toggleMap];
        halted=frozen=NO;last=0;
    }
    if(leaving&&!n.berthed){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->keep103();}
    [self refreshRoute];
}
-(void)castOff {
    auto &n=sea->nav;n.castOff();n.notice="已出港 · 点海面开过去，点海图选航路";[self refreshRoute];
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->keep103();}
}
-(void)enter {
    auto& n=sea->nav;
    if(n.berthed){
        const string stock=[self provision];[self castOff];if(stock.size())n.notice="已出港 · "+stock;
    }
    else if(n.outward&&n.canDock()&&n.nearby==n.last)n.notice="刚出港，掉头回来才能再进";
    else if(n.canDock()&&[self callVillage]);               // 村庄由原程序接待：再问一次要不要停靠
    else if(n.canDock()){
        n.dock();hud->townMessage=nil;
        fprintf(stderr,"DOCK %s %.3f %.3f\n",n.sea.ports[n.last].id.c_str(),n.pos.x,n.pos.y);
    }else if([self lower])return;
    else if(n.door>=0)[self comeIn];      // 回车、手柄确定键不派人探索：以前离岸两格以内一按就上岸，纸条上还没写着。探索只认 K（手柄 →）、点纸条、停着船点岸上
    else n.notice="请驶近锚地后再入港";
    [self refreshRoute];
}
#include "goto.inc"
#include "haul.inc"
#include "pad.inc"
#include "../../../play/lantern/sea.inc"
#include "gesture.inc"

-(void)testWorld{
    #define MUST(X) if(!(X)){fprintf(stderr,"HAND FAILED %d %s\n",f,#X);abort();}
    int f=smokeStep++;
    auto key=[&](unsigned short code,NSString *chars){
        NSEvent* event=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];
        [self keyDown:event];if(code==123||code==124)[self turnUp:0];      // 按完就松：不松手船就一直被人按着舵，续航也续不上
    };
    auto touch=[&](NSEventType t,double x,double y){
        double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);NSEvent *e=[NSEvent mouseEventWithType:t location:[self convertPoint:NSMakePoint(x*fit,self.bounds.size.height-y*fit) toView:nil] modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];
        if(t==NSEventTypeLeftMouseDown)[self mouseDown:e];else if(t==NSEventTypeLeftMouseUp)[self mouseUp:e];else [self mouseDragged:e];
    };
    auto pull=[&](int from,double x,double y,double dx,double dy,int span=20){int k=f-from;if(k<0||k>span)return;if(!k){touch(NSEventTypeLeftMouseDown,x,y);if(y<100&&hand.kind==1)hand.kind=15;}else if(k<span)touch(NSEventTypeLeftMouseDragged,x+dx*k/(span-1),y+dy*k/(span-1));else touch(NSEventTypeLeftMouseUp,x+dx,y+dy);};
    static double was;NSSize z=self.sheet;double ox=z.width-1920,oy=z.height-1080;
    auto roll=[&](double dy){[self scrollWheel:stage_wheel(dy)];};
    if(getenv("TEST_STEER")){sea->nav.helm();sea->nav.sail=1;sea->nav.order=sea->nav.course+1.2*sin(f*.004);return;}      // 量仪表用：一直推着舵
    if(const char *way=getenv("TEST_COURSE")){              // 亲自掌舵照几个点开，最后进泊位：“x,y x,y …”，从泊位量起。看靠岸、顶船用
        static vector<passage::V> to;static const int port=sea->nav.sea.nearSite(sea->nav.pos,3000);auto &n=sea->nav;const auto road=n.sea.ports[port].road;
        if(!f){stringstream s(way);double x,y;char c;while(s>>x>>c>>y)to.push_back(road+passage::V{x,y});to.push_back(road);n.helm();n.sail=1;}
        while(to.size()>1&&passage::rel(to[0],n.pos).len()<12)to.erase(to.begin());
        if(n.canDock()&&to.size()==1){n.sail=0;return;}n.order=n.course+passage::delta(passage::rel(to[0],n.pos).angle(),n.course);return;
    }
    if(getenv("TEST_HELM")&&!getenv("TEST_ENCOUNTER"))return;      // 进海里就停手，留给人自己开：手机模拟器上试手感用
    if(getenv("TEST_HAND")){                                // 只演手势，给人看、给人拍
        if(f==20)sea->nav.steer(-.5);pull(60,360,50,1150,6,200);pull(300,1300,50,-720,-4,170);pull(540,1350,680+oy,-420,0,60);if(f>=640&&f<680)roll(-9);if(f>=720&&f<790)roll(9);pull(820,z.width/2,600+oy,0,190,50);
        if(f==60||f==300||f==540||f==640||f==820||f==900)fprintf(stderr,"HAND %d %.4f\n",f,CACurrentMediaTime());if(f==920)[NSApp terminate:nil];return;
    }
    // 出片、自检用的手：SEA_HAND=几秒按下,x,y,推到x,y,几秒松开;…  x、y 是画面宽高的几成，走的就是手指那条路；x 写成负的是滚轮，y 是每回滚多少。手指在哪儿画一个淡圈。END=几秒收工
    if(const char *plan=getenv("SEA_HAND")){
        static double from=0;static int step=0,at=0;if(!sea||!hud||!hud->snapshot)return;const double now=CACurrentMediaTime();if(!from){from=now;fprintf(stderr,"HAND starts\n");}const double t=now-from;
        if(getenv("END")&&t>atof(getenv("END"))){[NSApp terminate:nil];return;}
        const char *q=plan;for(int i=0;i<step&&q;i++){q=strchr(q,';');if(q)q++;}if(!q||!*q)return;double a,x,y,X,Y,b;if(sscanf(q,"%lf,%lf,%lf,%lf,%lf,%lf",&a,&x,&y,&X,&Y,&b)!=6)return;
        if(x<0){if(t>=a&&t<b){roll(y);}else if(t>=b)step++;return;}
        const double k=passage::clamp((t-a)/max(.01,b-a),0.,1.),u=(x+(X-x)*k)*z.width,v=(y+(Y-y)*k)*z.height,fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);
        stage_dot(hud.layer,CGPointMake(u*fit,self.bounds.size.height-v*fit),t>=a&&t<b+.12);
        if(!at&&t>=a){at=1;touch(NSEventTypeLeftMouseDown,u,v);}else if(at==1&&t<b)touch(NSEventTypeLeftMouseDragged,u,v);else if(at==1){at=2;touch(NSEventTypeLeftMouseUp,X*z.width,Y*z.height);fprintf(stderr,"HAND %d %.2f reach %.3f view %.3f bound %d\n",step,t,passage::FollowCamera::reach,sea->nav.view,sea->nav.bound);}else if(at==2&&t>=b+.12){at=0;step++;}
        return;
    }
    if(getenv("TEST_ENCOUNTER")){
        // Call for a fleet, give chase, fight it out by itself for a while,
        // break off, and find the voyage where the ships now lie.
        if(f==60){if(getenv("TEST_HELM")&&sea->wanted97.empty())sea->company97(2);key(38,@"j");MUST(!sea->hunt97&&!sea->summon97&&!sea->wanted97.empty())sea->summon97=1;}   // 没有敌船时 J 无事发生；测试自己叫一队来
        if(f>60){
            static double chase=0;if(sea->strangers97&&!sea->hunt97&&!sea->spared97&&!sea->engaged97&&!testEnd&&!duty.out&&CACurrentMediaTime()-chase>2)chase=CACurrentMediaTime(),key(38,@"j");      // 点一下要先问宣战：隔两秒再点，不然刚答完又问一遍，和玩家走的不是一条路
            if(getenv("TEST_ASHORE")&&f>200&&battleReady&&sea->strangers97&&!testEnd&&!sea->engaged97)sea->engaged97=true;      // 不等走远，就在 AT97 摆的贴岸处接战
            static int fought=1;if(testEnd&&CACurrentMediaTime()>testEnd&&getenv("BATTLES")&&fought<atoi(getenv("BATTLES"))){fought++;testEnd=0;sea->spared97=sea->hunt97=false;sea->summon97=1;fprintf(stderr,"HUD battle %d\n",fought);}      // BATTLES=次数：脱离后再叫一队，连打几仗
            if(!testEnd&&f%300==0&&!sea->strangers97&&!sea->engaged97)sea->summon97=1;      // 这一带摆不开就往前走走再叫，跟真遇敌一样
            if(testEnd&&CACurrentMediaTime()>testEnd){
                fprintf(stderr,"HUD PASS battle and back\n");[NSApp terminate:nil];}
        }
        return;
    }
    if(f==1){key(36,@"\r");if(!sea->nav.berthed)abort();key(36,@"\r");if(sea->nav.berthed)abort();}
    if(f==10){key(46,@"m");if(!hud->chart||!halted)abort();halted=NO;}
    if(f==35||f==103||f==45){
        // Only the test driver requests a snapshot. Capture the actual HUD
        // draw and hand its immutable pixels to the PNG worker.
        hud->capturePath=f==35?@"qa/chart.png":f==45?@"qa/globe.png":@"qa/hud.png";
        hud.needsDisplay=YES;
    }
    if(f==63){float was=sea->windGain;key(27,@"-");key(24,@"=");if(sea->windGain!=was)abort();}   // 风大风小由天
    if(f==70){key(8,@"c");if(!sea->nav.cameraRig.roam)abort();}
    if(f==110){key(8,@"c");if(sea->nav.cameraRig.roam)abort();}
    if(f==38){key(5,@"g");if(hud->area!=7)abort();}
    if(f==50){
        key(125,@"\uf701");if(hud->links[hud->selected]>=SEA_HEAD)abort();const int to=12;[hud choose:std::find(hud->links.begin(),hud->links.end(),to)-hud->links.begin()];key(36,@"\r");
        if(hud->chart||sea->nav.goal!=to||!sea->nav.automatic)abort();
    }
    if(f==120||f==134){                                     // 鼠标点「航线图」，再点「返回」
        const SVHit *h;int n=sv_hits(f==134?1:0,&h),at=-1;for(int i=0;i<n;i++)if(h[i].code==46)at=i;if(at<0)abort();
        double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);NSPoint u=NSMakePoint(CGRectGetMidX(h[at].r)*fit,self.bounds.size.height-CGRectGetMidY(h[at].r)*fit);
        [self mouseDown:[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:[self convertPoint:u toView:nil] modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1]];
        if(hud->chart!=(f==120))abort();if(hud->chart)halted=NO;
    }
    // By hand: pull the sky left for weather and right for the hour (held first: the wait is
    // taken as done, and the first bit of the pull only takes hold), look
    // round, point at the sea; dragging on the ship or the compass only moves the camera.
    if(f==200)was=weather;pull(200,900,50,-300,4);if(f==290)MUST(weather!=int(was)&&!sea->handVeil&&sea->nav.automatic)
    if(f==300)was=sea->displayHour;pull(300,900,50,320,0);if(f==390)MUST(fabs(remainder(sea->displayHour-was-4.47,24))<.1)
    if(f==400)was=sea->nav.view;pull(400,1300,700+oy,-200,0);if(f==425)MUST(fabs(remainder(sea->nav.view-was-200*1.43/z.width,2*M_PI))<.06&&sea->nav.automatic)
    static passage::V aimed;if(f==430){const NSPoint at=NSMakePoint(1500+ox,640);const auto w=[self chartAt:at];const CGPoint q=[self spot:w];touch(NSEventTypeLeftMouseDown,at.x,at.y);touch(NSEventTypeLeftMouseUp,at.x,at.y);MUST(hypot(q.x-at.x,q.y-at.y)<2)aimed=w;}
    if(f==439){const double off=passage::rel(sea->nav.mark,aimed).len();fprintf(stderr,"HUD goto off %.1f\n",off);MUST(sea->nav.bound&&off<12)}      // 路是后台排的，等几拍再看   // 点哪儿去哪儿：手指底下那处换算得回来，船去的就是那处；水浅会往深处让几米，所以量海面上的距离
    static double sailWas,orderWas;if(f==440){sea->nav.manual();passage::FollowCamera::reach=0;sailWas=sea->nav.sail;orderWas=sea->nav.order;}pull(440,z.width/2,620+oy,0,-150);if(f==465)MUST(fabs(passage::FollowCamera::reach-150/560.)<.02&&sea->nav.sail==sailWas&&sea->nav.order==orderWas)      // 船上竖着拖：推远，帆不动
    [hud mine];if(f==470)was=sea->nav.view;pull(470,sv_dial(NULL).x+90,sv_dial(NULL).y,-180,20);if(f==495){MUST(fabs(remainder(sea->nav.view-was-180*1.43/z.width,2*M_PI))<.06&&sea->nav.order==orderWas)touch(NSEventTypeLeftMouseDown,sv_dial(NULL).x,sv_dial(NULL).y);touch(NSEventTypeLeftMouseUp,sv_dial(NULL).x,sv_dial(NULL).y);MUST(sea->nav.order==orderWas&&!sea->nav.bound)passage::FollowCamera::reach=0;fprintf(stderr,"HUD drag ok\n");}      // 罗盘上拖只转头；点一下什么也不做
    if(f==497||f==498){                                     // 指到沙漏，凹槽填朱；移开就退
        double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);const SVHit *h;int n=sv_hits(0,&h);CGRect r=CGRectZero;for(int i=0;i<n;i++)if(h[i].code==49&&h[i].key[0])r=h[i].r;NSPoint u=f==497?NSMakePoint(CGRectGetMidX(r),CGRectGetMidY(r)):NSMakePoint(960,300);
        [self mouseMoved:[NSEvent mouseEventWithType:NSEventTypeMouseMoved location:[self convertPoint:NSMakePoint(u.x*fit,self.bounds.size.height-u.y*fit) toView:nil] modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:0 pressure:0]];MUST(hud->hot==(f==497?50:0))
    }
    if(f==500){key(4,@"h");MUST(hud->plate)}if(f==530){touch(NSEventTypeLeftMouseDown,960,400);MUST(!hud->plate)}
    if(f==535){key(49,@" ");MUST(frozen)halted=NO;was=sea->displayHour;hand=Hand97{};}pull(536,900,50,128,0);if(f==575){MUST(frozen&&fabs(remainder(sea->displayHour-was-1.58,24))<.1)key(49,@" ");MUST(!frozen)}
    auto tool=[&](int page,int code){const SVHit *h;int n=sv_hits(page,&h);CGRect r=CGRectZero;for(int i=0;i<n;i++)if(h[i].code==code&&h[i].key[0])r=h[i].r;MUST(r.size.width>0)touch(NSEventTypeLeftMouseDown,CGRectGetMidX(r),CGRectGetMidY(r));touch(NSEventTypeLeftMouseUp,CGRectGetMidX(r),CGRectGetMidY(r));};
    if(f==195){const int old=sea->nav.gear;MUST(sea->nav.automatic)tool(0,9);const int next=sea->nav.gear;MUST(next!=old)for(int i=1;i<passage::Pilot::Gears;i++)tool(0,9);MUST(sea->nav.gear==old)fprintf(stderr,"HUD speed %d to %d and back\n",old,next);}
    if(f==576){tool(0,8);MUST(sea->nav.cameraRig.roam)tool(0,8);MUST(!sea->nav.cameraRig.roam)tool(0,49);MUST(frozen)tool(0,49);MUST(!frozen)}
    if(f==577){tool(0,3);MUST(hud->bare)was=sea->nav.order;}if(f==580){touch(NSEventTypeLeftMouseDown,1500+ox,500);touch(NSEventTypeLeftMouseUp,1500+ox,500);MUST(!hud->bare&&sea->nav.order==was)}   // 赏景时点一下只叫回面板，不改航向
    if(f==581){tool(0,53);MUST(hud->menu&&frozen)halted=NO;}
    if(f==590){bool on=sea->dayLength>0;tool(4,20);MUST((sea->dayLength>0)!=on&&hud->menu)tool(4,20);key(53,@"\033");MUST(!hud->menu&&!frozen)key(45,@"n");}
    if(f==395){                                             // 竖着拖只推拉远近，往上推远、往下拉近，最近夹在 0；横着拖只转头；都不算点海面。先竖后横，横的不算
        auto &r=passage::FollowCamera::reach;auto drag=[&](double dx,double dy,double ex=0){touch(NSEventTypeLeftMouseDown,1500+ox,700);for(int i=1;i<7;i++)touch(NSEventTypeLeftMouseDragged,1500+ox+dx*i/6,700+dy*i/6);if(ex)touch(NSEventTypeLeftMouseDragged,1500+ox+dx+ex,700+dy);touch(NSEventTypeLeftMouseUp,1500+ox+dx+ex,700+dy);};
        r=0;const bool bound=sea->nav.bound;const double order=sea->nav.order,view=sea->nav.view;drag(0,-280);MUST(fabs(r-.5)<.01)drag(0,-140,300);MUST(fabs(r-.75)<.01&&sea->nav.view==view)drag(0,-900);MUST(r==1)
        drag(300,40);MUST(r==1&&sea->nav.view!=view)drag(0,900);MUST(r==0)drag(0,300);MUST(r==0)roll(-40);MUST(r>.02)hand=Hand97{};roll(400);MUST(r==0)hand=Hand97{};MUST(sea->nav.bound==bound&&sea->nav.order==order)fprintf(stderr,"HUD reach ok\n");
    }
    if(f==140){key(124,@"\uf703");if(sea->nav.automatic)abort();}
    if(f==180){key(45,@"n");if(!sea->nav.automatic)abort();}
    // 自己调帆：航海士带路时开关拨得动、帆不归玩家；接过来从最好的角度开始；罗盘上绕四十五度，帆就转四十五度，镜头不动；E 拨回去；再交给航海士、再接回来，又从最好的角度开始
    {auto &s=sea->trim120;static double eye;if(f==600){key(17,@"t");}if(f==604){MUST(s.hand&&!s.live&&s.share==1)sea->nav.manual();}if(f==610){MUST(s.live&&fabs(s.off())<1.5)eye=sea->nav.view;const CGPoint o=sv_dial(NULL);const double r=90;
        touch(NSEventTypeLeftMouseDown,o.x+r,o.y);for(int i=1;i<=9;i++)touch(NSEventTypeLeftMouseDragged,o.x+r*cos(i*M_PI/36),o.y-r*sin(i*M_PI/36));touch(NSEventTypeLeftMouseUp,o.x+r*.7071,o.y-r*.7071);fprintf(stderr,"HUD trim off %.1f\n",s.off());MUST(fabs(s.off()-32)<1.5&&sea->nav.view==eye&&!sea->nav.bound)}
    if(f==616){MUST(s.share<1||s.low+s.high>=120)for(int i=0;i<8;i++)key(14,@"e");MUST(fabs(s.off())<2)}if(f==622){MUST(s.share>.99)for(int i=0;i<5;i++)key(12,@"q");key(45,@"n");}if(f==630){MUST(sea->nav.automatic&&!s.live&&s.share==1)sea->nav.manual();}
    if(f==636){MUST(s.live&&fabs(s.off())<1.5)key(17,@"t");}if(f==640){MUST(!s.hand&&!s.live)fprintf(stderr,"HUD trim ok\n");key(45,@"n");}}
    if(f>=650){if(hud->capturePath||hud->pendingWrites){if(f>900)abort();return;}fprintf(stderr,"HUD PASS %d %.3f\n",sea->nav.automatic,sea->nav.minimum);[NSApp terminate:nil];}
}
