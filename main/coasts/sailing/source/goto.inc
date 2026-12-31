// ---------- 点哪儿去哪儿 ----------
// 点海面：船自己开到那处，绕开岸、浅滩和停着的船，到了收住；船上抛下一只浮标，在海里，见 buoy.inc。点港口：开到它的锚地靠上去。
// 找路在 seek.hpp，走法在 pilot.hpp（和自动航行同一套，只是没有航路表）。一打舵、一动罗经就作罢。
-(passage::V)chartAt:(NSPoint)u {                            // 画布上一点是海图上哪里；远到天边的收在看得清的地方
    auto &p=sea->p;const auto at=[self water:u];const double k=p.scale/.699;
    auto q=passage::seaEye({(at.x-p.focus.x)/k,(at.y-p.focus.y)/k},sea->nav.view);if(const double l=q.len();l>2600)q=q*(2600/l);return sea->nav.pos+q;
}
-(int)cityAt:(NSPoint)u {                                    // 手指点着的是不是一座城：房子、城墙、城里的街才算，水上一律不算（cityhit.inc）
    if(!sea||sea->nav.berthed)return -1;auto &p=sea->p;auto &n=sea->nav;NSSize z=self.sheet;      // 远处的城立在天边上，所以不拿 heaven 挡
    return sea->cityOn122((u.x-z.width/2)/MIDDLE_H/1.015,((u.y-(z.height-MIDDLE_H)/2)/MIDDLE_H-p.horizon)/1.015,[&](int i){return i<97?!n.shut[i]:sea->home.mine&&i==sea->home.site;});      // 97 往后是补给站，只有自己的大本营算城
}
static unsigned asked;
-(void)goTo:(NSPoint)u city:(int)port {
    using namespace passage;auto &n=sea->nav;V to=[self chartAt:u];n.landmark=-1;
    if(port>=0)to=n.sea.ports[port].road;
    // 点在岸上：开到离那儿最近、停得下的水面（seek.hpp 的 settle），不替玩家进港。以前是“离哪座港近就去那座港”
    vector<Hull> lie;for(auto &o:sea->giveWay.moored)if(!o.id&&rel(o.hull.at,n.pos).len()<1600)lie.push_back(o.hull);
    if(port<0&&n.fareTo(to,lie)){asked++;[self refreshRoute];return;}      // 赶着路点开阔海面：往那边去，到了不停
    [self sail:to port:port past:lie at:u again:0];
}
// 排路要几十毫秒，手机上更久：在旗舰和队伍的副本上、后台里算，这工夫船照原样走，算完换上，迟两三张画面。
// 回来时又点了别处、动过舵、换了一片海、进了港、开了打，这一份就作废
-(void)sail:(passage::V)to port:(int)port past:(vector<passage::Hull>)lie at:(NSPoint)u again:(int)again {
    using namespace passage;struct Errand{Pilot ship;Column line;vector<Hull> lie;bool ok=false;};
    auto e=make_shared<Errand>(Errand{sea->nav,sea->line97,std::move(lie)});const unsigned mine=++asked,deeds=e->ship.deeds;__weak OceanView *view=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{e->ok=setOut(e->ship,e->line,e->lie,to,port);dispatch_async(dispatch_get_main_queue(),^{
        OceanView *me=view;if(!me||mine!=asked||!me->sea||me->sea->nav.atlas!=e->ship.atlas||me->townTask||me->engaged.load())return;std::lock_guard<std::recursive_mutex> lock(me->sceneGate);auto &n=me->sea->nav;if(n.berthed||n.deeds!=deeds)return;
        if(!e->ok){[me->hud say:@"那边过不去" at:CGPointMake(u.x,u.y-56) mark:0 of:0];return;}
        if(!n.take(e->ship)){if(again<2){[me sail:to port:port past:std::move(e->lie) at:u again:again+1];return;}if(!setOut(n,me->sea->line97,e->lie,to,port))return;}      // 这工夫里刚好转完了头，照新的样子重排；两回都赶不上就当场排
        n.through=port<0&&n.open(to);[me refreshRoute];
    });});
}
// ---------- 纸条上的入港 ----------
// 离锚地还远就给，按下去当场就进城，不等船滑进泊位、收到 0 节。给哪座港由 pilot.hpp 的 haven 定。
// 岸上有古迹、敌队在前、说好要打、正追着船、点的是另一座城的炮台时，圈外先不给，纸条让给它们
static double askedAt=-9;                                   // 刚出港又点“入港”，什么时候问的那一句
-(void)doorSign {
    if(!sea)return;auto &n=sea->nav;n.hearth=sea->home.mine&&sea->home.on&&sea->home.site>=RULES_PORTS?sea->home.site:-1;int at=n.haven(sea->home.mine?sea->home.site:-1,sea->siege104of.port);
    if(at<0&&n.outward&&!n.berthed&&!n.automatic&&!n.bound&&n.last<RULES_PORTS&&!n.shut[n.last]&&n.last!=sea->siege104of.port&&(n.miles-n.departureMiles<passage::Pilot::Offer/2||CACurrentMediaTime()-askedAt<3))at=n.last;      // 刚起锚、没走出多远（有的港船队摆在离锚地两格外，所以按走了多远算）：纸条上也给，按下去先问一句（askBack）
    if(at>=0&&!n.canDock()&&!(n.bound&&n.harbour==at)&&(hud->hailOn||hud->boatOn||sea->hunt97||sea->foe104.sworn||(hud->raid&&hud->raid!=at+1)))at=-1;
    n.door=at;
}
// 刚出港又要回去：头一下只问，三秒里再点才回。纸条上的「入港」、回车、手柄确定、点着那座城都是这一条，免得还没出去就误进（内测 某位玩家），也不用真打方向掉头（内测 某位玩家）
-(BOOL)askBack:(int)city {
    auto &n=sea->nav;const double now=CACurrentMediaTime();if(city!=n.last||!n.outward||n.berthed||n.bound||n.automatic||now-askedAt<3){if(city==n.last)n.outward=false,askedAt=-9;return NO;}
    askedAt=now;[hud say:@"刚出港　再点一下就回去" at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];return YES;
}
-(void)comeIn {
    auto &n=sea->nav;const int port=n.door;if(n.berthed||port<0||hud->told||engaged.load()||[self askBack:port])return;
    if(!n.canDock()||n.nearby!=port){std::lock_guard<std::recursive_mutex> lock(sceneGate);n.manual();n.pos=n.sea.ports[port].road;n.nearby=port;n.lastGap=n.sea.distance(n.pos);n.speed=n.sail=n.gather=0;}      // 船替玩家摆到泊位上，这一张不上屏，街景盖过来
    if(port<RULES_PORTS)hud->landing=CACurrentMediaTime();
    [self enter];if(!n.berthed||n.last!=port||port>=RULES_PORTS){hud->landing=0;return;}      // 村庄、补给站照旧先问停不停；自己的大本营靠上就好
    dispatch_async(dispatch_get_main_queue(),^{if(self->sea&&self->sea->nav.berthed&&self->sea->nav.last==port)[self visitTown];});      // 进城要把整片海收掉：叫我们的人（每拍一次的 refreshRoute）后头还在用它，等这一拍走完再进，不然闪退（2026-12-27）
}
-(void)cameIn {                                             // 点着城开过去、海图上选了港开过去：到跟前自己进城（海图那样 作者 2026-12-27 定）。路过的港不进，半路改自己掌舵也不进
    if(hud->landing&&!townTask&&!hud->told&&CACurrentMediaTime()-hud->landing>3){hud->landing=0;hud.needsDisplay=YES;}      // 三秒还没进城（有话拦下了）：照常摊开港务页
    static int booked=-1;auto &n=sea->nav;const int due=n.automatic&&n.legs.size()==1?n.goal:-1,to=n.bound?n.harbour:due;
    if(to>=0&&to==n.door&&hud->raid!=to+1&&passage::rel(n.pos,n.sea.ports[to].road).len()<passage::Pilot::Near){booked=-1;[self comeIn];return;}
    if(due<0&&booked>=0&&!n.riding()&&n.last==booked)n.harbour=booked;      // 倍率高，一拍就越过了那 60 格、已经停在锚地
    booked=due;
    if(n.bound&&n.harbour>=0&&n.rail&&n.rail->length()-n.run<2.5)n.reach();      // 剩下一点点不用蹭到底：越近越慢，要多等六七秒
    if(n.bound||n.harbour<0||hud->told)return;const int port=n.harbour;n.harbour=-1;      // 正有人说话：等说完再进
    if(n.automatic||n.berthed||n.nearby!=port||!n.canDock()||engaged.load())return;
    if(hud->raid==port+1)[self enter];else{n.door=port;[self comeIn];}
}
// ---------- 攻打港口 ----------
// 点一座城照旧是开过去、靠上去；点过的那座打得到了，底下的纸条上才多一项“进攻”，平时不露面。盟友拦下、“可以吗”、守城的喊话都由内核说。
// 直接点炮台也算，只亮纸条，船不动。
-(int)fortAt97:(NSPoint)u {                                  // 手指点着的是不是一座立着的炮台：和 cityAt 一样看整条视线，先碰着谁
    if(!sea||sea->nav.berthed||[self heaven:u])return -1;using namespace passage;auto &n=sea->nav;auto &p=sea->p;const auto at=[self water:u];const double k=p.scale/.699,x=at.x/at.y,far=min(at.y,1200*k);
    auto look=[&](double depth){return n.pos+seaEye({(x*depth-p.focus.x)/k,(depth-p.focus.y)/k},n.view);};const V a=look(0),d=rel(look(far),a);const double l=max(1.,d.dot(d));int port=-1;double first=1.15;
    for(int i=0;i<97;i++)if(auto &b=sea->batteries104[i];b.stands){const V c=rel(b.at,a);const double t=c.dot(d)/l;if(t<0||t>=first)continue;const V o=c-d*min(t,1.);if(o.len()<42)first=t,port=i;}
    return port;
}
// raidable、raid: 在 watch.inc：眼下攻得动哪座港，没有是 -1；攻它。
static int eyed=-1;                                         // 点过的那座城
-(int)raidNow{return !sea||!hud||sea->nav.berthed||engaged.load()?-1:[self raidable];}
-(BOOL)raidIt{const int port=[self raidNow];if(port<0)return NO;eyed=-1;sea->nav.harbour=-1;[self raid:port];return YES;}      // 不往港里靠了，免得话没说完先进了港
-(void)raidSign{if(sea&&(sea->nav.berthed||engaged.load()))eyed=-1;const int port=eyed<0?-1:[self raidNow],v=port>=0&&port==eyed?port+1:0;if(hud&&v!=hud->raid){hud->raid=v;hud.needsDisplay=YES;}}      // refreshRoute 里叫，一秒十来回
// ---------- 左手舵轮（触屏才有） ----------
// 拇指落在左下哪里，舵轮就出现在哪里，不碰的时候不显示，半透明压在海面上；往哪边推，船头就转向画面上的那一边。松手保持这个航向。一推就不再往原来点的地方去。
-(BOOL)wheelRoom:(NSPoint)u{NSSize z=self.sheet;return !sea->nav.berthed&&!hud->bare&&u.x<z.width*.40&&u.y>z.height*.40;}
-(CALayer*)wheelLayer{
    static CALayer *l;if(l)return l;CGImageRef im=sv_wheel();if(!im)return nil;
    l=[CALayer layer];l.contents=(__bridge id)im;l.opacity=0;CGImageRelease(im);[hud.layer addSublayer:l];return l;
}
static BOOL helmOn;static NSPoint helmTo;static int helmWay;      // 拇指推了多远（轮子半径算一），规矩在 helm120.h。手指不动、船在转，也要每格接着算，见 padStep
// 停船、开船：触屏点左边那只铜钮，键盘 Z 或 X，手柄按住 B（钮照样露着，底下写“按住 B”，点它也行）。规矩在 pilot.hpp 的 moor。钮的样子和海战同一个（sv_moor）
-(void)moorFlip{std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea||sea->nav.berthed)return;auto &n=sea->nav;if(n.moored)n.weighed();else n.moor();[hud say:!n.moored?@"开船":hand_now()==HAND_KEYS?@"停船　⟦← →⟧ 原地掉头":@"停船　推舵原地掉头" at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];[self refreshRoute];}
// 电脑上手柄换鼠标去点它，那一下手里已经算鼠标了：刚收掉的三分之一秒里照样点得着，免得船往钮底下的海面开
static double moorSeen;
// 铁锚露不露面只在这一处判，海战那头是 frayhud.inc 的 moorShown。海面上真能停泊才露：翻开任何整页、演剧情、海战、单挑、登岸、进城都收
-(BOOL)moorable{return !waking120&&!titled&&!townTask&&!engaged.load()&&!duty.up&&!leaping&&sea&&hud&&hud.unpaged&&!sea->nav.berthed;}
-(BOOL)moorShown{const Screen s=[hud screen];return sv_moorHand(&s)&&self.moorable;}
-(BOOL)moorAt:(NSPoint)u{if(!self.moorable||(!self.moorShown&&CACurrentMediaTime()-moorSeen>.3))return NO;const Screen on=[hud screen];return CGRectContainsPoint(CGRectInset(sv_moorBox(&on),-8,-8),u);}
-(void)moorShow{                                            // 主线程那只表每拍叫一次（watch.inc 的 standWatch）。不能只跟着 refreshRoute：翻开一页海就停了，那一趟不走，铁锚收不掉
    static CALayer *l;static int was=-1;static const char *word;static double px,seat;const BOOL on=self.moorShown;if(on)moorSeen=CACurrentMediaTime();
    if(!l){if(!on||!hud->slot[SV_RANK].layer)return;l=[CALayer layer];l.opacity=0;[hud.layer insertSublayer:l below:hud->slot[SV_RANK].layer];}      // 垫在所有整页底下
    [CATransaction begin];[CATransaction setDisableActions:YES];
    if(on){
        const double fit=self.bounds.size.width/self.sheet.width,k=fit*(self.window?self.window.backingScaleFactor:2);const int as=sea->nav.moored;const char *w=hand_word(ACT_MOOR);
        if(as!=was||px!=k||w!=word){word=w;const Screen scr=[hud screen];const CGRect b=sv_moorBox(&scr);was=as;px=k;__block CGImageRef m=nil;dispatch_sync(sv_desk(),^{m=sv_moor(&scr,as,k);});l.contents=(__bridge id)m;CGImageRelease(m);l.bounds=CGRectMake(0,0,b.size.width*fit,b.size.height*fit);l.position=CGPointMake(CGRectGetMidX(b)*fit,self.bounds.size.height-CGRectGetMidY(b)*fit);}
    }
    if(on){const Screen scr=[hud screen];const CGRect b=sv_moorBox(&scr);if(b.origin.y!=seat){[CATransaction begin];[CATransaction setAnimationDuration:b.origin.y<seat?.12:.35];l.position=CGPointMake(CGRectGetMidX(b)*self.bounds.size.width/self.sheet.width,self.bounds.size.height-CGRectGetMidY(b)*self.bounds.size.width/self.sheet.width);[CATransaction commit];seat=b.origin.y;}}      // 给舵轮让位、落回来
    if(l.opacity!=on)fprintf(stderr,"[铁锚] 海上%s\n",on?"露":"收");fade97(l,on);[CATransaction commit];
}
-(void)helmStep{
    auto &n=sea->nav;n.grip();                              // 每帧来：拇指按住不动、船头已经转到位，也还是推着
    const float by=n.cameraRig.still()?helm120::Stick::point(passage::delta(n.view-atan2(helmTo.y,helmTo.x),n.course),hypot(helmTo.x,helmTo.y),n.reins):helm120::lead(helm120::rudder(helmTo.x),n.reins);
    if(by!=0)n.tiller(by),helmWay=by>0?1:-1;else [self helmDrop];
}
-(void)helmDrop{if(helmWay&&sea){auto &n=sea->nav;n.ease(passage::delta(n.order,n.course)>0?1:-1,helm120::settle(n.rudderRate));}helmWay=0;}      // 松手回正
-(void)wheel:(NSPoint)u from:(NSPoint)c{                    // c：拇指头一下按在哪
    auto &n=sea->nav;NSSize z=self.sheet;const double ax=u.x-c.x,ay=c.y-u.y,far=hypot(ax,ay),fit=self.bounds.size.width/z.width,size=300*sv_scale();
    helmOn=far>16*sv_scale();helmTo=NSMakePoint(ax/(size*.42),ay/(size*.42));if(!helmOn)[self helmDrop];
    if(helmOn){
        if(n.riding()||n.swing)n.helm();else n.deeds++;n.grip();if(!n.moored)n.sail=1;[self helmStep];
    }
    CALayer *l=[self wheelLayer];if(!l)return;
    // 轮子跟着手转，推到边上正好打满
    const double turn=n.cameraRig.still()?std::clamp(passage::delta(n.order,n.course)*1.3,-2.2,2.2):std::clamp(double(helmTo.x),-1.,1.)*2.2;
    [CATransaction begin];[CATransaction setDisableActions:YES];l.bounds=CGRectMake(0,0,size*fit,size*fit);
    CGPoint at=CGPointMake(std::clamp(double(c.x),size*.55,z.width-size),std::clamp(double(c.y),size,z.height-size*.55));if(self.moorShown){const Screen on=[hud screen];at=sv_moorPart(&on,at,size/2,sv_logFoot(*hud->omen!=0),z.height-size*.55);}
    l.position=CGPointMake(at.x*fit,self.bounds.size.height-at.y*fit);[CATransaction commit];[self moorShow];
    [CATransaction begin];[CATransaction setAnimationDuration:.10];l.transform=CATransform3DMakeRotation(-turn,0,0,1);l.opacity=.80;[CATransaction commit];
}
-(void)wheelOff{helmOn=NO;[self helmDrop];sv_moorDown();[self moorShow];CALayer *l=[self wheelLayer];[CATransaction begin];[CATransaction setAnimationDuration:.45];l.opacity=0;l.transform=CATransform3DIdentity;[CATransaction commit];}
