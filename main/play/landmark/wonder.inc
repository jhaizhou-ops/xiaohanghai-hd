// 海上看奇观和名胜：驶近正在盖的，写一行盖到几成；头一回看见落成的，镜头转过去，升旗，敲钟，然后摊开一张全幅画；头一回望见名胜，也是镜头转过去、摊开画。账在内核（wonder.h），画在 mark.inc、plate.h
struct Grand {int seen=0,saw=0;bool near[WONDERS]{};double until=0;int look=-1;int due=-1;double at=0,faced=0;double shut=0;bool came=false;};      // seen 刚演过落成的、刚望见过的，一位一处，随下一班报给内核；saw 这一趟演过的，一直记着：报上去要等下一班，中间打一仗、说一串月报，账里半天没有，原来只挡三十秒，同一处就又弹出来（内测 某位玩家）。账换了主人一起清（forget）；near 这一趟已经说过；until 那行字留到几时；look 这会儿镜头盯着哪处；due 该摊开哪张画（编号见 vista.h），到 at 那一刻；faced 镜头几时对准的；came 照海图点着来的，船停着，整个转过去看它；别的只带过去一点（pilot.hpp 的 look）；shut 上一张几时关的，两张之间隔开五秒
static Grand grand;
-(void)grandDone{if(!grand.until)return;grand.until=0;grand.look=-1;hud->ranked=NO;hud->rank.low=0;hud.needsDisplay=YES;if(grand.due>=0)grand.at=0;}
-(void)openVista:(int)what{                                 // 海停在这一刻；关掉才记账，所以没看完就退出，下回再来还会有
    CoreBooks b;core_books(&b);int up=0;for(int w=0;w<GRANDS;w++)up+=b.wonder[w].state>=WS_BUILT;hud->sight=vistaOf(what,b.sights,up);grand.due=what;grand.at=CACurrentMediaTime();hud->vista=YES;halted=frozen=YES;hud->hailOn=hud->boatOn=NO;[self homeRing:HS_HORN];hud.needsDisplay=YES;fprintf(stderr,"VISTA %d %s｜%s｜%s\n",what,hud->sight.name,hud->sight.gain[0],hud->sight.gain[1]);
    if(townTest){__weak OceanView *me=self;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(getenv("VISTA_HOLD")?atoi(getenv("VISTA_HOLD")):4)*NSEC_PER_SEC),dispatch_get_main_queue(),^{[me shutVista];});}
}
-(void)shutVista{
    if(!hud->vista||CACurrentMediaTime()-grand.at<1.4)return;grand.seen|=1<<grand.due;grand.saw|=1<<grand.due;grand.due=-1;grand.shut=CACurrentMediaTime();[self homeRing:HS_FOLD];
    hud->vista=NO;halted=frozen=NO;last=0;CATransition *t=[CATransition animation];t.type=kCATransitionFade;t.duration=.45;[hud.layer addAnimation:t forKey:@"door"];hud.needsDisplay=YES;[self refreshRoute];fprintf(stderr,"VISTA shut\n");
}
// 对账：qa/海上.py 起程序（TOWN_TEST=9），账先在内核里摆好。靠着看一眼，起锚，在港外停着等那一屏
// SPOT_TO=第几处（海图摊开时海是停的，所以挂在钟上，不挂在每帧上）：摊开海图、真的点在那个记号上、按“自动起航”，走到一半推一把舵，再按续航，直到停下
-(void)testSpot:(int)k{
    static int step=0,tries=0;static double at=0;const double now=CACurrentMediaTime();auto &n=sea->nav;if(!at)at=now;auto next=[&]{step++;at=now;};if(now-at>(step==3?200:40)){fprintf(stderr,"SPOT FAILED step %d\n",step);step=99;at=1e18;}
    auto tap=[&](int pick,int code){const SVHit *h;const int m=sv_hits([self page],&h);for(int i=0;i<m;i++)if((pick>=0&&h[i].pick==pick)||(code&&h[i].code==code&&h[i].key[0])){const double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);const NSPoint w=[self convertPoint:NSMakePoint(CGRectGetMidX(h[i].r)*fit,self.bounds.size.height-CGRectGetMidY(h[i].r)*fit) toView:nil];
        for(NSEventType t:{NSEventTypeLeftMouseDown,NSEventTypeLeftMouseUp}){NSEvent *e=[NSEvent mouseEventWithType:t location:w modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];if(t==NSEventTypeLeftMouseDown)[self mouseDown:e];else [self mouseUp:e];}return true;}return false;};
    if(static const char *from=getenv("SPOT_AT");from&&!step&&now-at>3&&!duty.out){float x=0,y=0;sscanf(from,"%f,%f",&x,&y);from=nullptr;std::lock_guard<std::recursive_mutex> lock(sceneGate);n.manual();n.berthed=false;n.sail=.5;n.pos=passage::Pilot::markAt(k)+passage::V{x,y};n.lastGap=n.sea.distance(n.pos);at=now;return;}      // 离哪座港都太远的，直接摆到它外头几米处再点
    if(!step&&now-at>3&&!duty.out&&!hud->ranked){[self toggleMap];next();}
    else if(step==1&&now-at>1&&(tap(CHART_SITES+k,0)||tries++>40)){fprintf(stderr,"SPOT picked %d of %zu, crew %d\n",hud->links.size()?hud->links[hud->selected]-CHART_SITES:-1,hud->links.size(),n.crewGate);next();}
    else if(step==2&&hud->points.size()>1&&now-at>(getenv("SPOT_SLOW")?3.5:1)){fprintf(stderr,"SPOT drawn %zu points\n",hud->points.size());next();tap(-1,36);}
    else if(step==3&&n.bound&&n.landmark==k&&n.rail&&n.run>n.rail->length()*.4){if(getenv("SPOT_SLOW")){step=5;at=now;return;}[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\uF702" charactersIgnoringModifiers:@"\uF702" isARepeat:NO keyCode:123]];[self keyUp:[NSEvent keyEventWithType:NSEventTypeKeyUp location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\uF702" charactersIgnoringModifiers:@"\uF702" isARepeat:NO keyCode:123]];fprintf(stderr,"SPOT steered, bound %d keeps %d\n",int(n.bound),n.landmark);next();}
    else if(step==4&&now-at>2.5&&!n.bound){const SVSea s=[hud seaNow];fprintf(stderr,"SPOT resume %d\n",s.resume);[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"n" charactersIgnoringModifiers:@"n" isARepeat:NO keyCode:45]];next();}
    else if(step==5){if(!n.bound&&n.landmark<0)next();else at=now;}
    else if(step==6&&now-at>8){fprintf(stderr,"SPOT done speed %.2f\n",n.speed);fprintf(stderr,"WONDER end\n");next();step=99;at=1e18;}
}
-(void)testWonder{
    static int step=0;static double at=0;const double now=CACurrentMediaTime();if(!sea||townTask||!townAsleep||hud->told||hud->vista||grand.due>=0||duty.up){at=now;return;}if(const char *go=getenv("SPOT_TO")){static bool on=false;if(!on){on=true;const int k=atoi(go);__weak OceanView *me=self;[NSTimer scheduledTimerWithTimeInterval:.1 repeats:YES block:^(NSTimer *t){[me testSpot:k];}];}return;}auto &n=sea->nav;if(!at)at=now;
    auto say=[&](const char *what){string s;for(int w=0;w<WONDERS;w++)if(const int k=sea->wonderMark(w);k>=0){char t[60];snprintf(t,sizeof t," %d:%.3f/%.3f",w,sea->sights[k].shown,sea->sights[k].done);s+=t;}fprintf(stderr,"WONDER %s berthed %d%s\n",what,int(n.berthed),s.c_str());};
    if(static const char *pass=getenv("SIGHT_DEST");pass&&step==1&&now-at>3){step=2;at=now;[self askRoutes];const bool ok=n.select(atoi(pass));n.gear=getenv("GEAR")?atoi(getenv("GEAR")):1;fprintf(stderr,"PASS %d，快进 %d\n",int(ok),n.gear);return;}      // 一路自动快进，看路过的名胜漏不漏
    if(getenv("SIGHT_DEST")&&step>=2){if(n.automatic)at=now;else if(step==2&&now-at>12){step=3;say("end");}return;}
    if(!step&&now-at>4){step=1;at=now;say("moored");if(n.berthed)[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36]];}
    else if(step==1&&now-at>3){step=2;at=now;n.manual();n.sail=.5;say("off");
        if(const char *to=getenv("SIGHT_AT")){int s=0;float x=0,y=0;sscanf(to,"%d,%f,%f",&s,&x,&y);const auto &a=MARKS[sea->sightMark(s)];std::lock_guard<std::recursive_mutex> lock(sceneGate);n.pos={a.x*passage::cell+x,a.y*passage::cell+y};n.lastGap=n.sea.distance(n.pos);}
        else if(getenv("SIGHT_WAIT")){const auto &p=n.sea.ports[n.last];std::lock_guard<std::recursive_mutex> lock(sceneGate);n.pos=p.road-passage::unit(p.phi-M_PI/2)*120;n.course=n.order=p.phi+M_PI;n.lastGap=n.sea.distance(n.pos);}}      // 港外望不见的几处直接挪到跟前；别的退到港外一百二十米，省得走查的船自己撞岸
    else if(static const double wait=getenv("SIGHT_WAIT")?atof(getenv("SIGHT_WAIT")):14;step==2&&now-at>wait){step=3;say("end");}
}
-(BOOL)sighting:(int)s of:(const CoreBooks&)b{              // 这处名胜还没看过、眼下望得见，或者五秒后望得见（pilot.hpp 的 sights）
    if((b.sights|grand.saw>>VISTA_SIGHT)>>s&1)return NO;const int k=sea->sightMark(s);auto &m=sea->sights[k];if(!m.mesh||m.shown<=0||(s==SIGHT_GRAND&&m.shown<1)||(s==SIGHT_GRAND-1&&m.shown>=1))return NO;
    return sea->nav.sights({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},m.mesh->wide*MARKS[k].big,650);
}
-(void)wonderNews{                                          // 每十分之一秒
    if(sea)sea->twain104=false;
    if(!sea||!hud||townTask){memset(grand.near,0,sizeof grand.near);grand.due=-1;grand.look=-1;if(sea)sea->gazeTo=0;if(hud&&grand.until)[self grandDone];return;}
    sea->nav.cameraRig.gazing=grand.look>=0;sea->nav.gazing=grand.look>=0||grand.due>=VISTA_SIGHT;              // 望见了落到 1 倍。1 倍一秒走一百来米，所以早五秒就算望见，画摊开时山还在跟前（走查 qa/路过.cpp：6,503 处一处不漏）
    if(grand.due>=VISTA_SIGHT&&!hud->vista){CoreBooks b;core_books(&b);sea->twain104=sea->nav.shortOf(5);if(b.seq)for(int s=0;s<SIGHTS;s++)if(s!=grand.due-VISTA_SIGHT&&[self sighting:s of:b])sea->twain104=true;}      // 这张还没摊开，旁边又望见一处，或者眼看要进港了（一上街画就没了）：再慢些，等得及
    if(grand.look>=0){                                       // 船在走，方位一直在变：一路盯着。平时镜头跟在船后，借“往别处看一眼”的口子（compass.hpp 的 peek）；许不许看、偏多少归 pilot.hpp 的 look 管，中途不许了（玩家转了镜头、调快了倍速）就不看了
        auto &n=sea->nav;const auto d=passage::rel({MARKS[grand.look].x*passage::cell,MARKS[grand.look].y*passage::cell},n.pos);double off=passage::delta(atan2(d.x,-d.y),n.view);const bool wide=fabs(off)<1;if(grand.came)n.cameraRig.target=n.view+off,n.cameraRig.peek=max(n.cameraRig.peek,.5);else if(n.look(n.pos+d,false,.5))off=n.cameraRig.owed;else{[self grandDone];return;}
        sea->gazeTo=grand.came||wide?sea->gazeFor(grand.look):0;if(static int beat=0;townTest&&!(beat++%10))fprintf(stderr,"LOOK %d 偏 %.2f 抬 %.3f/%.3f 倍 %.1f 离 %.0f 宽 %.2f\n",grand.look,off,sea->gaze,sea->gazeTo,n.haste,d.len(),n.cameraRig.width);
        if(fabs(off)>.14||fabs(sea->gaze-sea->gazeTo)>.03)grand.faced=0;else if(!grand.faced){grand.faced=CACurrentMediaTime();if(grand.due<0&&grand.until){grand.until=max(grand.until,grand.faced+3.5);fprintf(stderr,"SPOT faced\n");}}else if(grand.due>=VISTA_SIGHT&&grand.until&&CACurrentMediaTime()-grand.faced>1.1){if(townTest)fprintf(stderr,"SIGHT faced，离 %.0f，抬眼 %.3f，地平线 %.3f\n",d.len(),sea->gaze,sea->p.horizon);[self grandDone];}      // 名胜：真的望见了，停一停，再摊开画
        if(townTest&&grand.due<VISTA_SIGHT&&grand.until&&CACurrentMediaTime()>grand.until)fprintf(stderr,"WONDER faces %.0f\n",fabs(off)*180/M_PI);
    }
    else sea->gazeTo=0;
    if(grand.until&&CACurrentMediaTime()>grand.until)[self grandDone];
    if(titled||waking120||grand.until||hud->building||hud->ranked||hud->deed||hud->room||hud->vista||hud->told||hud->chart||hud->menu||duty.up||engaged.load())return;
    if(grand.due>=0){if(CACurrentMediaTime()>grand.at&&!duty.out&&!frozen){grand.look=-1;[self openVista:grand.due];}return;}
    CoreBooks b;core_books(&b);if(!b.seq)return;auto &n=sea->nav;
    if(n.came>=0){                                          // 照海图开过来的：停下，抬眼看它，名号写一会儿
        const int k=n.came;n.came=-1;const char *name=MARKS[k].wonder>=0?WONDER[MARKS[k].wonder].name:"";for(auto &s:SIGHT)if(!strcmp(s.key,MARKS[k].name))name=s.name;if(k==Sea::endMark(0))name="冰里的船";if(k==Sea::endMark(1))name="无名礁";fprintf(stderr,"SPOT %d there %s at %.0f，差 %.1f\n",k,name,passage::rel(passage::Pilot::markAt(k),n.pos).len(),passage::rel(passage::Pilot::viewAt(k),n.pos).len());
        hud->rank.low=1;put97(hud->rank.name,@(name));put97(hud->rank.note,@"到了");hud->ranked=YES;hud.needsDisplay=YES;grand.until=CACurrentMediaTime()+6;grand.faced=0;if(!n.cameraRig.still())grand.look=k,grand.came=true;return;
    }
    static const bool still=getenv("MARK_SEE")!=nullptr;const auto off=passage::rel(n.pos,n.sea.ports[n.last].road);if(!still&&!n.berthed&&off.len()>90)for(int s=0;s<SIGHTS;s++){      // 名胜：离了码头，离山脚六百来米；马夫拉盖好前、盖好后各一张
        if(![self sighting:s of:b])continue;const int k=sea->sightMark(s);const double far=passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},n.pos).len()-sea->sights[k].mesh->wide*MARKS[k].big;
        n.gazing=true;if(CACurrentMediaTime()-grand.shut<5){sea->twain104=true;return;}      // 刚看完一张，隔一隔；船先慢着，别把这处走过去（加的斯离直布罗陀才五百米）
        const bool turn=n.look({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell});grand.due=VISTA_SIGHT+s;grand.faced=0;grand.until=grand.at=CACurrentMediaTime()+(turn?8:1);grand.came=false;if(turn)grand.look=k;memset(&hud->rank,0,sizeof hud->rank);hud->ranked=YES;hud.needsDisplay=YES;fprintf(stderr,"SIGHT %d %s at %.0f\n",s,SIGHT[s].name,far);return;      // 界面收起来；许看的，镜头往那边带一点，不许看的（刚出港、自动航行、快档）过一秒直接摊开画
    }
    for(int w=0;w<WONDERS;w++){
        const int k=sea->wonderMark(w,true);if(k<0)continue;const auto d=passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},n.pos);const double far=d.len();if(far>820)grand.near[w]=false;
        const int state=b.wonder[w].state;if(far>(isCanal(w)&&state==WS_BUILT?DAM_NEAR:560)||grand.near[w]||!sea->sights[k].mesh||(state!=WS_BUILDING&&state!=WS_BUILT)||(state==WS_BUILT&&grand.saw>>w&1))continue;grand.near[w]=true;const bool done=state==WS_BUILT,fresh=!done&&b.wonder[w].left>WONDER[w].days-4;
        hud->rank.low=1;put97(hud->rank.name,@(WONDER[w].name));put97(hud->rank.note,done?(isCanal(w)?@"开坝放水":@"落成了"):fresh?[NSString stringWithFormat:isCanal(w)?@"动工了　%d 天后挖通":@"动工了　%d 天后落成",b.wonder[w].left]:[NSString stringWithFormat:isCanal(w)?@"挖到百分之 %d　还要 %d 天":@"盖到百分之 %d　还要 %d 天",int(b.wonder[w].part/(isCanal(w)?WONDER_DUG:1)*100),b.wonder[w].left]);
        hud->ranked=YES;hud.needsDisplay=YES;grand.until=CACurrentMediaTime()+(done?isCanal(w)?11.5:6.5:fresh?6:4);if(done){grand.due=w;grand.at=grand.until;sea->sights[k].hoist=0;[self homeRing:HS_BELL];}else if(fresh)[self homeRing:HS_SEAL];
        if((done||fresh)&&n.look({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell}))grand.look=k,grand.came=false;
        fprintf(stderr,"WONDER near %d state %d part %.3f left %d shown %.3f\n",w,state,b.wonder[w].part,b.wonder[w].left,sea->sights[k].shown);return;
    }
}
