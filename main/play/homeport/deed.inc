// 大本营：驶近能买的岸就把那片岸备好；靠上去、摊开整页、起名买下、动工、领税。钱和城都在内核（deed.h），这边递单子（LBWatch what 17），等账回来再演。
// 盖一级：镜头推到工地上看它盖一天一夜，日历不动；按住快进。演完名号写在天上，镜头回船
static int plotOf(int port){for(int k=0;k<6;k++)if(HPORT[k]==port)return k;return -1;}
-(int)plotHere{                                             // 船在哪处能买的岸跟前：锚地两格以内。-1 不在
    auto &n=sea->nav;for(int k=0;k<6;k++)if(passage::rel(n.sea.ports[HPORT[k]].road,n.pos).len()<=2*passage::cell)return k;return -1;
}
-(BOOL)atHome{return sea&&sea->home.on&&sea->home.mine&&sea->nav.berthed&&sea->nav.last==sea->home.site;}
-(void)homeNews{                                            // 每十分之一秒：城跟着账走
    if(!sea||titled||townTask||getenv("HOMEPORT"))return;CoreBooks b;core_books(&b);if(!b.seq)return;auto &n=sea->nav;auto &h=sea->home;
    int want=b.home>0?b.home-1:-1;const bool mine=want>=0;if(!mine&&!home_open())return;
    if(!mine)for(int k=0;k<6;k++)if(passage::rel(n.sea.ports[HPORT[k]].road,n.pos).len()<14*passage::cell)want=k;
    if(want>=0&&(!h.on||h.site!=HPORT[want]||(h.mine&&!mine))){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->raiseHome(want,mine&&!deed.wait?b.homeLevel:0,mine);}
    if(deed.wait&&(mine?b.homeLevel:0)>h.level){[self breakGround:b.homeLevel];return;}             // 钱扣了，城长了一级：动工
    if(deed.wait&&deed.order==0&&!duty.out&&CACurrentMediaTime()-deed.since>1.5){deed.wait=false;if(hud->deed)[self fillDeed];}      // 不成（钱不够、内核正忙）：整页照旧
    if(hud->deed&&!deed.wait&&(hud->page.owed!=b.homeOwed||hud->page.gold!=b.gold||(hud->page.young&&CACurrentMediaTime()-deed.born>=1)))[self fillDeed];      // 领了税、钱变了：整页跟着改
    if(mine&&!h.building&&!deed.wait&&(h.level!=b.homeLevel||!h.mine)){std::lock_guard<std::recursive_mutex> lock(sceneGate);h.mine=true;h.level=b.homeLevel;h.now=HDONE[h.level];h.felled=-99;sea->settleHome();}
    static bool talked=false;if(duty.up)talked=true;else if(talked){talked=false;const int k=mine||n.berthed?-1:[self plotHere];if(k>=0&&!deed.shown[k]&&duty.near==HPORT[k]){deed.shown[k]=true;[self openDeed];}}      // 头一回到：水手问完停不停，整页自己摊开
    static bool there=false;const bool here=[self atHome];if(here&&!there&&!h.building&&!n.cameraRig.fixed){n.cameraRig.target=n.view+passage::delta(n.sea.ports[h.site].phi,n.view);n.cameraRig.velocity=0;}there=here;      // 靠上自己的港：视线转向城，牌子都在眼前
    if(deed.door&&!deed.order&&!duty.out&&!duty.up)[self goHome];                      // 戏演完了：推门
    [self tellWork];[self siteNoise];
    if(deed.pen){const int s=lb_pen_said();if(s)[self penDown:nil];}
}
// 纸、火漆、钱、钟和战报同一套录音；工地两条是音库里真木头的录音，按工匠的手排成 12 秒一圈（交接/试玩/大本营/工地声.py）：头三成打桩，后头立架上梁。夜里轻一半
enum{HS_SHEET,HS_FOLD,HS_SEAL,HS_COIN,HS_BELL,HS_PILE,HS_WORK,HS_HORN,HS_DONE,HS_ALL};
-(AVAudioPlayer*)homeSound:(int)k{
    static NSString *const from[HS_ALL]={@"assets/report/sheet",@"assets/report/fold",@"assets/report/seal",@"assets/report/coin",@"../../play/homeport/sound/bell",@"../../play/homeport/sound/pile",@"../../play/homeport/sound/work",@"assets/report/horn",@"assets/report/done"};static AVAudioPlayer *a[HS_ALL];
    if(!a[k]){NSError *e=nil;a[k]=[[AVAudioPlayer alloc]initWithContentsOfURL:[NSURL fileURLWithPath:[from[k] stringByAppendingString:k<HS_BELL||k>=HS_HORN?@".wav":@".m4a"]] error:&e];if(!a[k])NSLog(@"大本营缺声音 %@ %@",from[k],e);if(k==HS_PILE||k==HS_WORK)a[k].numberOfLoops=-1;}
    return a[k];
}
static bool homeHush(){static const bool on=getenv("SILENT")!=nullptr;return on;}                 // 自动测试不出声
-(void)homeRing:(int)k{if(!hud->loud||homeHush())return;AVAudioPlayer *p=[self homeSound:k];p.volume=hud->loud;p.currentTime=0;[p play];}
-(void)siteNoise{                                           // 每十分之一秒：工地响不响、哪一条
    static int was=0;const int want=!hud->building||halted||!hud->loud||homeHush()?0:hud->work.at<60?1:2;const float loud=hud->loud*(hud->work.night?.28f:.55f);
    for(int k=1;k<3;k++){if(want!=k&&was!=k)continue;AVAudioPlayer *p=[self homeSound:HS_PILE+k-1];if(want==k){if(was!=k){p.volume=0;[p play];}[p setVolume:loud fadeDuration:.5];}else [p setVolume:0 fadeDuration:.9];}
    was=want;
}
-(void)fillDeed{
    CoreBooks b;core_books(&b);const int k=b.home>0?b.home-1:[self plotHere];if(k<0)return;auto &q=hud->page;const bool pen=q.naming;memset(&q,0,sizeof q);
    q.site=k;q.level=b.home>0?b.homeLevel:0;q.owed=b.homeOwed;q.gold=b.gold;q.naming=pen;q.young=CACurrentMediaTime()-deed.born<1;put97(q.place,@(sea->nav.sea.ports[HPORT[k]].name.c_str()));
    if(b.home>0)strlcpy(q.name,b.homeName,sizeof q.name);else{if(deed.name.empty())deed.name=q.place;strlcpy(q.name,deed.name.c_str(),sizeof q.name);}
    hud.needsDisplay=YES;
}
-(void)openDeed{
    if(!sea||hud->deed||hud->building||hud->room||duty.up||townTask||engaged.load())return;CoreBooks b;core_books(&b);if(!b.seq||(b.home>0?![self atHome]:[self plotHere]<0))return;
    auto &n=sea->nav;if(!n.berthed&&!n.bound&&!n.automatic){n.manual();n.sail=0;n.order=n.course;}hud->deed=YES;      // 正往锚地去的让它接着开，看完页船也到了
    if(const int k=b.home>0?b.home-1:[self plotHere];k>=0&&!n.cameraRig.fixed){n.cameraRig.target=n.view+passage::delta(n.sea.ports[HPORT[k]].phi,n.view);n.cameraRig.velocity=0;}      // 视线转向岸：纸在左边，那片地在右边看得见
    hud->plate=hud->menu=NO;hud->hot=0;deed.born=CACurrentMediaTime();[self homeRing:HS_SHEET];[self fillDeed];fprintf(stderr,"DEED open %d level %d gold %lld\n",hud->page.site,hud->page.level,hud->page.gold);
}
-(void)shutDeed{[self homeRing:HS_FOLD];if(deed.pen)[self penDown:nil];hud->deed=NO;hud->hot=0;hud.needsDisplay=YES;[self refreshRoute];}
-(void)deedTap:(NSPoint)u hits:(const SVHit*)hits count:(int)n{
    int pick=0;for(int i=0;i<n;i++)if(CGRectContainsPoint(hits[i].r,u)){pick=hits[i].pick;break;}
    if(pick==2&&CACurrentMediaTime()-deed.born<1)return;             // 刚摊开一秒里不收“买下”“动工”，钮也淡着（young）：几百万的事，点开这页的那根手指接着又点了一下
    if(deed.wait)return;if(pick!=3&&pick!=2&&deed.pen)[self penDown:nil];
    if(pick==1)[self shutDeed];
    else if(pick==3)[self penUp];
    else if(pick==4){[self homeRing:HS_COIN];deed.order=HD_TAX;deed.wait=false;deed.since=CACurrentMediaTime();}
    else if(pick==2){const bool own=hud->page.level>0;const int to=own?hud->page.level+1:hud->page.site;auto go=^{deed.order=own?HD_RAISE:HD_BUY;deed.arg=to;deed.wait=true;deed.since=CACurrentMediaTime();};if(deed.pen)[self penDown:go];else go();}
}
// ---------- 起名：系统输入框盖在那一栏上 ----------
// pen.m 自己会跳回主线程，所以都从旁边的线上叫它
-(void)penUp{
    if(deed.pen||hud->page.level)return;deed.pen=true;[hud mine];double size=0;const CGRect r=sv_deedName(&size);__block const void *font;dispatch_sync(sv_desk(),^{font=sv_deedFont();});
    LBPen p={.x=float(r.origin.x),.y=float(r.origin.y),.w=float(r.size.width),.size=float(size),.wide=float(self.sheet.width),.max=HR_NAME,.font=font};NSString *was=@(deed.name.c_str());hud->page.naming=1;hud.needsDisplay=YES;__weak OceanView *me=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{lb_pen_desk((__bridge void*)me);lb_pen_open(&p,was,@"",0x9a2a1e,sv_cityName);});
}
-(void)penDown:(void(^)(void))then{
    if(!deed.pen)return;__weak OceanView *view=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{NSString *s=lb_pen_text(1);lb_pen_close();lb_pen_desk(NULL);dispatch_async(dispatch_get_main_queue(),^{OceanView *me=view;if(!me||!deed.pen)return;deed.pen=false;if(s.length)deed.name=s.UTF8String;me->hud->page.naming=0;[me fillDeed];if(then)then();});});
}
// ---------- 盖 ----------
static constexpr const char *STEPS[HR_LAST+1][7]={{},{"靠岸","立旗杆","升旗"},{"拆旧屋","打桩","铺桥板","立架上梁","铺瓦","点灯封墙","收拾院子"},{"运石料","砌石岸","立架上梁","铺瓦","点灯封墙","收拾铺面"},{"清地，搭船台","铺龙骨，立屋架","立肋骨，铺瓦","封墙","点灯，钉船壳","收拾街面"},{"清地，砌台基","高处立架","一层层封墙铺瓦","点灯，安屋脊","拆脚手架"}};
static constexpr float STEPAT[HR_LAST+1][7]={{},{0,2.8f,4.8f},{.2f,1.3f,5.f,6.6f,8.6f,10.6f,13.6f},{.4f,1.8f,5.f,8.4f,11.f,14.2f},{.4f,3.6f,6.4f,9.6f,11.4f,14.2f},{.4f,5.8f,9.f,14.f,17.2f}};
-(void)breakGround:(int)level{
    auto &n=sea->nav;deed.wait=false;deed.shown[hud->page.site]=true;hud->deed=NO;[self homeRing:HS_SEAL];
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &h=sea->home;h.mine=true;
        if(!n.berthed||n.last!=h.site){auto known=n.discovered;const double t=n.time;if(!n.canDock()||n.nearby!=h.site){n.reset(h.site);n.time=t;for(size_t i=0;i<known.size();i++)n.discovered[i]=n.discovered[i]||known[i];n.lastGap=n.sea.distance(n.pos);}n.nearby=h.site;n.dock();}      // 站在岸边买下的，船这就靠上
        n.cameraRig.fixed=false;n.cameraRig.target=n.view+passage::delta(n.sea.ports[h.site].phi,n.view);n.cameraRig.velocity=0;sea->buildHome(level);}
    CoreBooks b;core_books(&b);hud->building=YES;hud->ranked=NO;put97(hud->rank.name,level==1?@(b.homeName):@(HRANK[level].name));
    put97(hud->rank.note,level==1?[NSString stringWithFormat:@"旗立好了　每月税 %@",[self wan:HRANK[1].tax]]:[NSString stringWithFormat:@"%@　每月税 %@ → %@",@(b.homeName),[self wan:HRANK[level-1].tax],[self wan:HRANK[level].tax]]);
    halted=frozen=NO;last=0;fprintf(stderr,"DEED build %d at %s\n",level,b.homeName);[self tellWork];
}
-(NSString*)wan:(int)v{return v%10000?v<10000?[NSString stringWithFormat:@"%d",v]:[NSString stringWithFormat:@"%.1f 万",v/10000.]:[NSString stringWithFormat:@"%d 万",v/10000];}
-(void)tellWork{                                            // 底下那一条、天上那一行跟着工程走
    auto &h=sea->home;if((!hud->building&&!hud->ranked)||grand.until)return;const int g=clamp(h.level,1,int(HR_LAST));const float from=HFROM[g],t=float(h.now)-from;SVWork w{};int k=0;while(k<6&&STEPS[g][k+1]&&STEPAT[g][k+1]<=t)k++;
    strlcpy(w.doing,STEPS[g][k],sizeof w.doing);w.at=int(200*clamp(t/(HDONE[g]-from),0.f,1.f));w.night=h.hour>18.6f&&h.hour<29.6f;w.fast=h.rate>1.5;
    const BOOL done=h.now>=h.until,build=h.building&&!done,named=h.building&&done;if(memcmp(&w,&hud->work,sizeof w)||build!=hud->building||named!=hud->ranked){if(named&&!hud->ranked)[self homeRing:HS_BELL];hud->work=w;hud->building=build;hud->ranked=named;hud.needsDisplay=YES;}
}
-(void)hurry:(BOOL)on{if(sea&&sea->home.building&&sea->home.rate>0)sea->home.rate=on?3.4:1;}
// 最后一桌的走查（DEED_TABLE）：在屋里海停着，testDeed 不走，靠这只钟。该谁接手就真的点在谁那一层上：牌桌先点当中（开场那段话一句句快进），再点左上角（离桌，再点一下是真走）；DEED_TABLE=3 一上来就点左上角，话没听完就走，进了屋点桌子再开一桌，再回来就出门
-(void)testTable{
    __weak OceanView *view=self;const int how=atoi(getenv("DEED_TABLE"));__block int rooms=0,wait=0,taps=0,talk=how==1?30:how==2?3:0;__block bool was=false;
    [NSTimer scheduledTimerWithTimeInterval:.45 repeats:YES block:^(NSTimer *t){
        OceanView *me=view;if(!me||++taps>400){fprintf(stderr,"DEED FAILED table: 等太久\n");abort();}
        auto click=[&](NSView *v,double x,double y){for(NSEventType k:{NSEventTypeLeftMouseDown,NSEventTypeLeftMouseUp}){NSEvent *e=[NSEvent mouseEventWithType:k location:[v convertPoint:NSMakePoint(x*v.bounds.size.width,(1-y)*v.bounds.size.height) toView:nil] modifierFlags:0 timestamp:0 windowNumber:me.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];if(k==NSEventTypeLeftMouseDown){[v mouseDown:e];}else dispatch_after(dispatch_time(DISPATCH_TIME_NOW,90*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[v mouseUp:e];});}};
        if(duty.up){if(!was){was=true;fprintf(stderr,"TABLE up\n");}wait=0;if(talk-->0)click(core_sheet(),.5,.5);else click(core_sheet(),.085,.065);return;}
        if(!me->hud->room||duty.out||deed.order){wait=0;return;}if(was){was=false;fprintf(stderr,"TABLE down\n");}if(++wait<4)return;wait=0;
        CoreBooks b;core_books(&b);fprintf(stderr,"TABLE room %d have %x table %d call %d halted %d\n",++rooms,b.homeHave,me->hud->parlour.table,b.homeCall,int(halted));
        if(rooms==1){talk=3;click(me,.5,.72);return;}[t invalidate];click(me,.06,.07);
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{fprintf(stderr,"DEED PASS table room %d halted %d\n",int(me->hud->room),int(halted));[NSApp terminate:nil];});
    }];
}
// 对账：qa/买下.py 起程序（TOWN_TEST=7），这里从荒岸走到名城：点“看看这片岸”、改城名、买下、每级点“动工”，每步核钱、级数、牌子；钱不够的那一级先试一回。盖城按快进走
-(void)testDeed:(int)i{
    #define MUST7(X) if(!(X)){fprintf(stderr,"DEED FAILED step %d level %d: %s\n",step,sea->home.level,#X);abort();}
    static int step=0,since=0,to=1;static long long gold=0;static bool opened=false;auto &h=sea->home;auto &n=sea->nav;if(!since)since=i;if(i>since+(getenv("DEED_SAIL")?9000:2400))MUST7(!"等太久");
    auto next=[&]{step++;since=i;};auto rest=[&](int k){return i>=since+k;};CoreBooks b;core_books(&b);if(!b.seq||(duty.fresh&&!n.berthed)||duty.out||duty.up||!townAsleep)return;      // 重开时船本来就靠着，日子不走就一直算刚醒
    auto sign=[&](int kind){for(int k=0;k<hud->doors;k++)if(doorKind[k]==kind)return true;return false;};auto press=[&](int pick){const SVHit *q;const int m=sv_hits(7,&q);for(int k=0;k<m;k++)if(q[k].pick==pick){[self deedTap:NSMakePoint(CGRectGetMidX(q[k].r),CGRectGetMidY(q[k].r)) hits:q count:m];return true;}return false;};
    auto signs=[&]{std::string s;for(int k=0;k<hud->doors;k++)s+=std::to_string(doorKind[k])+" ";return s;};
    static const char *pace=getenv("DEED_PACE");static const float quick=pace?atof(pace):8;static const int wait=getenv("DEED_WAIT")?atoi(getenv("DEED_WAIT")):0;      // 录片时慢下来：头两级按原速，后头的按 DEED_PACE；每翻一次页停 DEED_WAIT 格
    if(h.building&&h.rate>0)h.rate=pace&&h.level<3?1:quick;if(wait&&(step==1||step==3||step==6||step==20||step==21)&&!rest(wait))return;
    static const double sail=getenv("DEED_SAIL")?atof(getenv("DEED_SAIL")):0;      // 录整片：先退到外海这么多格，点那片岸开过来；最后再进一趟交易所、起锚出港
    if(static bool out=false;sail&&!out){out=true;const auto &s=n.sea.ports[HPORT[[self plotHere]]];const int port=int(&s-&n.sea.ports[0]);n.pos=s.road-passage::unit(s.phi-M_PI/2)*(sail*passage::cell);n.course=n.order=n.view=s.phi-M_PI/2;n.cameraRig.reset(n.view);n.lastGap=n.sea.distance(n.pos);duty.near=-1;duty.call=false;if(hud->deed)[self shutDeed];deed.shown[plotOf(port)]=false;[self goTo:NSMakePoint(960,300) city:port];[self refreshRoute];fprintf(stderr,"DEED sails in\n");since=i;return;}
    if(getenv("DEED_AGAIN")){if(!rest(120))return;if(b.home>0&&h.on&&h.mine&&!n.berthed&&n.canDock()){[self enter];MUST7(n.berthed&&n.last==h.site)fprintf(stderr,"DEED moored at home\n");}      // 从海上回来：和点港口、按回车同一条路
        const bool up=b.home>0&&h.on&&h.mine&&h.level==b.homeLevel&&fabs(h.now-HDONE[h.level])<.01&&[self atHome];if(!up&&i<since+900)return;MUST7(up)static bool told=false;if(!told||i%60==0){told=true;fprintf(stderr,"DEED look view %.2f to %.2f phi %.2f site %d signs %s\n",n.view,n.cameraRig.target,n.sea.ports[h.site].phi,h.site,signs().c_str());}const bool hung=sign(4)==(h.level>1)&&sign(16)==(h.level>2);if(!hung&&i<since+900)return;MUST7(hung)if(getenv("DEED_WED")){static bool went=false;if(!went){went=true;const char *how=getenv("DEED_TABLE");const bool call=!how||*how!='2';[self visit:16];MUST7(b.homeCall==call&&deed.door==call&&hud->room!=call)fprintf(stderr,"DEED at the door\n");if(how)[self testTable];since=i;}return;}      // 有一幕等着：先不进屋
        static int owed=0;static long long had=0;if(!owed&&b.homeOwed){if(!hud->deed){[self visit:128];MUST7(hud->deed)since=i-90;return;}owed=b.homeOwed;had=b.gold;MUST7(press(4))since=i-60;return;}      // 税箱里有钱：点“领取”，等账回来
        if(owed&&hud->deed){if((b.homeOwed||hud->page.owed)&&i<since+600)return;MUST7(!b.homeOwed&&b.gold==had+owed&&hud->page.owed==0&&hud->page.gold==b.gold)fprintf(stderr,"DEED taxed %d gold %lld\n",owed,(long long)b.gold);MUST7(press(1))}if(h.level<HR_LAST&&b.gold>=HRANK[h.level+1].cost){if(!hud->deed){[self visit:128];MUST7(hud->deed)since=i-60;return;}if(CACurrentMediaTime()-deed.born<1.1)return;to=h.level+1;gold=b.gold;MUST7(press(2))unsetenv("DEED_AGAIN");step=7;since=i;return;}fprintf(stderr,"DEED again %s\nDEED PASS level %d gold %lld name %s\n",signs().c_str(),b.homeLevel,(long long)b.gold,b.homeName);[NSApp terminate:nil];step=99;return;}      // 关掉重开：家还在、级数对、牌子在
    switch(step){
    case 0:if(!rest(90)||duty.near<0||duty.call||(sail&&!hud->deed&&!opened))return;if(hud->deed)opened=true;if(hud->deed){static int seen=0;if(!seen){seen=i;fprintf(stderr,"DEED unfolds by itself\n");}if(i<seen+40)return;MUST7(press(1))since=i;return;}MUST7(h.on&&h.site==HPORT[[self plotHere]]&&!h.mine&&!b.home)MUST7(!n.berthed)MUST7(sign(64)&&hud->doors==1)gold=b.gold;fprintf(stderr,"DEED shore signs %s gold %lld\n",signs().c_str(),gold);[self visit:64];MUST7(hud->deed)next();return;
    case 1:if(!rest(40))return;MUST7(hud->page.level==0)MUST7(press(3))next();return;
    case 2:{if(!rest(40))return;MUST7(deed.pen)
#if !TARGET_OS_IPHONE
        NSTextView *e=(NSTextView*)self.window.firstResponder;MUST7([e isKindOfClass:NSTextView.class])[e selectAll:nil];[e insertText:@(getenv("DEED_NAME")?:"望海城abc%很长") replacementRange:e.selectedRange];
#endif
        next();return;}
    case 3:if(!rest(30))return;MUST7(press(2))next();return;                                                  // 名字没收笔就点买下：先收笔再买
    case 4:if(!h.building)return;MUST7(b.homeLevel==1)MUST7(b.gold==gold-HRANK[1].cost)MUST7(n.berthed&&n.last==h.site)MUST7(h.mine&&!hud->deed)fprintf(stderr,"DEED bought %s gold %lld\n",b.homeName,(long long)b.gold);gold=b.gold;next();return;
    case 5:if(h.building||h.film>0||!rest(30))return;MUST7(fabs(h.now-HDONE[h.level])<.01)MUST7(!hud->building&&!hud->ranked)MUST7(b.homeLevel==h.level)fprintf(stderr,"DEED stands %d signs %s\n",h.level,signs().c_str());
        MUST7(sign(4)==(h.level>1))MUST7(sign(1)==(h.level>2))MUST7(sign(8)==(h.level>2))MUST7(sign(16)==(h.level>2))MUST7(sign(2)==(h.level>3))MUST7(sign(128)==(h.level<HR_LAST))
        static const int stop=getenv("DEED_STOP")?atoi(getenv("DEED_STOP")):0;if(h.level==stop){step=30;since=i;return;}if(h.level==HR_LAST){step=20;since=i;return;}to=h.level+1;[self visit:128];MUST7(hud->deed)next();return;
    case 6:if(!rest(30))return;if(b.gold<HRANK[to].cost){MUST7(!press(2))MUST7(press(1))MUST7(!hud->deed)fprintf(stderr,"DEED short at %d, gold %lld\n",to,(long long)b.gold);step=30;since=i;return;}
        {static double tried=0;if(tried!=deed.born&&CACurrentMediaTime()-deed.born<.9){tried=deed.born;MUST7(press(2))MUST7(!deed.wait&&!deed.order)fprintf(stderr,"DEED too quick, not sold\n");return;}}if(CACurrentMediaTime()-deed.born<1.1)return;MUST7(press(2))next();return;      // 刚摊开就点一下：不许动工；满一秒再点才算
    case 7:if(!h.building)return;MUST7(b.homeLevel==to&&h.level==to)MUST7(b.gold==gold-HRANK[to].cost)gold=b.gold;fprintf(stderr,"DEED raised %d gold %lld\n",to,gold);step=5;since=i;return;
    case 20:if(!rest(20))return;[self visit:128];MUST7(hud->deed)next();return;                                                       // 名城：页面还翻得开，没有动工
    case 21:{if(!rest(30))return;MUST7(!press(2))MUST7(press(1))[self visit:16];MUST7(hud->room&&halted)step=22;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(wait?5:1)*NSEC_PER_SEC),dispatch_get_main_queue(),^{[self leaveRoom];});since=i;return;}      // 在屋里海停着，这一段不走，靠钟出来
    case 22:if(!rest(sail?60:20))return;MUST7(!hud->room&&!halted)fprintf(stderr,"DEED home have %x\n",b.homeHave);if(sail){[self visit:1];MUST7(townTask)step=23;}else step=30;since=i;return;
    case 23:if(townTask||!rest(120))return;MUST7(n.berthed&&n.last==h.site)[self enter];MUST7(!n.berthed)fprintf(stderr,"DEED casts off\n");next();return;
    case 24:if(!rest(420))return;step=30;since=i;return;
    case 30:if(!rest(60))return;fprintf(stderr,"DEED PASS level %d gold %lld name %s\n",b.homeLevel,(long long)b.gold,b.homeName);[NSApp terminate:nil];step=99;return;
    }
}
