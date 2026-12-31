// ---------- 手势：直接碰天空、海面和船 ----------
// 天空 按住停一停，左划换天气、右划换时辰（一上来就划的是转头看，见 skyTake）；海面 点一下船开到那里去（绕开岸和停船，见 goto.inc）、左右拖转头看、往上拖推远往下拖拉近；从船上、罗经上拖起也一样，只有自己调帆时罗盘归帆（haul.inc）；触屏左下按住推是舵轮；滚轮、两指 拉近推远。升降帆只在键盘上。横竖一开头就认定，中途不换。
STAGE_TOUCH
-(NSPoint)canvas:(NSEvent*)ev{
    NSPoint u=[self convertPoint:ev.locationInWindow fromView:nil];NSSize z=self.bounds.size;double fit=min(z.width/1920,z.height/1080);return NSMakePoint(u.x/fit,(z.height-u.y)/fit);
}
-(NSSize)sheet{NSSize z=self.bounds.size;double fit=min(z.width/1920,z.height/1080);return NSMakeSize(z.width/fit,z.height/fit);}
-(BOOL)heaven:(NSPoint)u{NSSize z=self.sheet;return u.y<max(110.,double(sea->horizonLine())*z.height)+34;}
// 海面上离镜头前后 depth、左右 side、比水面高 up 的一点，落在画布哪里；和反过来，画布上一点是哪处海面。取景照中间那一块定，见 screen.h
-(CGPoint)glass:(double)side deep:(double)depth up:(double)up{
    auto &p=sea->p;NSSize z=self.sheet;return CGPointMake(z.width/2+MIDDLE_H*1.015*side/depth,(z.height-MIDDLE_H)/2+MIDDLE_H*(p.horizon+(p.eye-up)*1.015/depth));
}
-(simd_double2)water:(NSPoint)u{
    auto &p=sea->p;NSSize z=self.sheet;const double v=(u.y-(z.height-MIDDLE_H)/2)/MIDDLE_H-p.horizon,depth=p.eye*1.015/max(.004,v);return {(u.x-z.width/2)/MIDDLE_H/1.015*depth,depth};
}
-(BOOL)aboard:(NSPoint)u{                                   // 船在画面上占的那一块
    auto &p=sea->p;const double size=sea->unit(sea->caravel),k=1.015*MIDDLE_H/p.distance*size;const CGPoint at=[self glass:p.focus.x deep:p.distance up:0];const double x=at.x,y=at.y;
    return fabs(u.x-x)<(4+14*fabs(cos(p.yaw)))*k&&u.y<y+2*k&&u.y>y-25*k;
}
-(int)partyAt:(NSPoint)u{const int j=[self shipAt:u];return j<0?-1:sea->party104(j);}      // 点着的是不是另外那两支里的船
-(int)shipAt:(NSPoint)u{                                   // 点着别家第几条船：远的船小，手指周围多给一点
    int best=-1;double least=1e9;if(sea->hush104||duty.up)return -1;
    for(int j=sea->mine97();j<sea->count;j++){if(sea->joined97>>j&1)continue;const CGPoint at=[self spot:sea->chart97(sea->escorts[j].at)];if(at.x<-900)continue;auto &v=sea->escorts[j].view;
        const double k=1.015*MIDDLE_H*v.scale/max(1.f,v.distance),dx=fabs(u.x-at.x),dy=at.y-u.y,pad=18*sv_scale();if(dx>18*k+pad||dy<-4*k-pad||dy>28*k+pad)continue;if(const double d=hypot(dx,dy-10*k)/(20*k+pad);d<least)least=d,best=j;}
    return best;
}
-(BOOL)onRose:(NSPoint)u{[hud mine];double r;CGPoint o=sv_dial(&r);return hypot(u.x-o.x,u.y-o.y)<r+16;}
-(void)drawWeather:(double)by{                              // by：往前拉了几重天
    static NSString *const N[6]={@"晴朗",@"多云涌浪",@"风暴",@"薄云长涌",@"风暴云隙",@"海雾"};
    sea->frontDemo=false;sea->handOpenSky(weather);sea->handRing=max(hand.base,sea->handRing+by);weather=Sea::handSkyAt(sea->handRing+.5);skies.held=true;[hud say:N[weather] at:CGPointMake(self.sheet.width/2,172) mark:fmod(sea->handRing,6)/6 of:6];[self notch];
}
-(void)drawHours:(double)by{
    sea->manualTime=true;sea->handSpin+=by;double h=sea->displayHour+sea->handSpin;h-=24*floor(h/24);int m=int(h*60)%1440;
    NSString *s=h<4.5?@"深夜":h<7?@"拂晓":h<11?@"上午":h<13?@"正午":h<16.5?@"午后":h<19?@"黄昏":h<23?@"夜晚":@"深夜";[hud say:[NSString stringWithFormat:@"%@　%d:%02d",s,m/60,m%60] at:CGPointMake(self.sheet.width/2,172) mark:h/24 of:24];[self notch];
}
// 转头看的时候手指常常就落在天上，从前一划时辰就变了（内测 某位玩家）。所以天空要先抓住：按够 SkyHold 秒、到那一刻手指真停着（最近 SkyCalm 秒没挪出 SkyStill；慢慢扫着的不算停），手上轻轻一震、写一行字，再拖过 SkyDead 才开始变。一上来就划的都是转头。
// 刚划完天空、手指又落回天上的，是接着划，不用再停
static constexpr double SkyHold=.34,SkyCalm=.15,SkyStill=5,SkyDead=22,SkySlop=26,SkyAgain=.8;      // 几个数怎么挑的见 qa/输入/划天空.py
static double skyLeft97=0;static int skyHint97=0;
-(BOOL)skyRoom:(NSPoint)u{return u.y<max(110.,double(sea->horizonLine())*self.sheet.height);}
-(void)skyWait{                                             // 手指刚落在天上
    hand.since=hand.stillAt=CACurrentMediaTime();hand.still=hand.from;if(getenv("SKY_LOG"))fprintf(stderr,"[天空] 落指 %.0f,%.0f 天边 %.0f\n",hand.from.x,hand.from.y,double(sea->horizonLine())*self.sheet.height);if(![self skyRoom:hand.from]||[self hauling:hand.from]||(sv_finger()&&[self wheelRoom:hand.from]))return;
    if(hand.since-skyLeft97<SkyAgain){hand.kind=15;return;}[self performSelector:@selector(skyTake) withObject:nil afterDelay:SkyHold];
}
-(void)skyTake{
    std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea||!hud||hand.kind!=1||([self page]&&[self page]!=3)||hud->told||townTask||engaged.load())return;
    const double now=CACurrentMediaTime(),wait=max(hand.since+SkyHold,hand.stillAt+SkyCalm)-now;if(wait>.002){[self performSelector:@selector(skyTake) withObject:nil afterDelay:wait];return;}
    hand.kind=15;hand.from=hand.last;skyHint97=9;[hud say:@"左划换天气　右划换时辰" at:CGPointMake(self.sheet.width/2,172) mark:0 of:0];[self notch];
}
-(void)skyDrop{[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(skyTake) object:nil];}
-(void)look:(double)by{auto &n=sea->nav;n.view+=by;n.cameraRig.touch(n.view);}
// 正推着左下的舵轮、或正转着罗盘上的帆，另一根手指落在别处：各管各的，不凑成一对去捏合（app/ios/view.m 叫）。它落在罗盘上是调帆，落在左下是推舵，别处是转头、推拉。只点一下：点在钮上就按那个钮，别处不算
static struct{NSPoint from,at;int way;}side97;               // way：1 转头 2 推拉 3 调帆 4 推舵
-(BOOL)stageSteering{return sea&&(hand.kind==9||hand.kind==12);}
-(void)stageBeside:(NSEvent*)ev{
    auto &at=side97.at;auto &way=side97.way;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(ev.type==NSEventTypeLeftMouseUp){if(way==4&&sea)[self wheelOff];else if(!way&&sea)[self besideTap];way=0;return;}if(!sea||!hud||hud->chart||hud->menu||hud->told||townTask||engaged.load())return;const NSPoint u=[self canvas:ev];
    if(ev.type==NSEventTypeLeftMouseDown){if([self moorAt:u]){way=5;[self moorFlip];return;}at=side97.from=u;way=hand.kind==9&&[self hauling:u]?3:hand.kind==12&&[self wheelRoom:u]?4:0;return;}
    if(way==5)return;if(way==4){at=u;[self wheel:u from:side97.from];return;}if(way==3){[self trimFrom:at to:u];at=u;return;}const double dx=u.x-at.x,dy=u.y-at.y;
    if(!way){if(hypot(dx,dy)<9)return;way=fabs(dx)>fabs(dy)?1:2;}at=u;if(way==1)[self look:-dx*1.43*display_drag()/self.sheet.width];else [self lensBy:-dy/560];
}
// 左手推着舵、转着帆，右手点右上那排钮、左边那张纸条：照常按下去，舵不断；翻开了哪一页，就先把头一根松开
-(void)besideTap{
    if(!hud||!hud->snapshot||hud->chart||hud->menu||hud->told||townTask||engaged.load())return;const SVHit *hits;const int n=sv_hits([self page],&hits),i=[self under:side97.from of:hits count:n];if(i<0||hits[i].pick>=0||!hits[i].key[0])return;
    NSString *key=@(hits[i].key);[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:hits[i].code]];
    if(sea&&hud&&[self page]&&hand.kind){if(hand.kind==9)[self wheelOff];hand.kind=0;}
}
// 鼠标按住右键拖（app/input.m 收）：左右转头、上下推拉远近，和左键拖一个快慢，横竖也是一开头就认定。左键空着，照样点海面、点钮
-(void)stageTurn:(NSPoint)by first:(BOOL)on{
    static int way;if(on)way=fabs(by.x)>fabs(by.y)?1:2;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(waking120||titled||leaping||!sea||!hud||!hud->snapshot||townTask||engaged.load()||hud->chart||hud->menu||hud->plate||hud->told||hud->room||hud->vista||hud->deed||hud->building||duty.up)return;
    const NSSize z=self.sheet;const double fit=self.bounds.size.width/z.width;if(way==1){[self grasp];[self look:-by.x/fit*1.43*display_drag()/z.width];}else [self lensBy:-by.y/fit/560];
}
-(void)stageLet{std::lock_guard<std::recursive_mutex> lock(sceneGate);if(sea)[self settle];}      // 第二根手指落下，头一根原来按着的不算点
-(void)lensBy:(double)by{if(sea->nav.berthed)return;[self grasp];reachBy(by);}
-(void)settle{                                              // 松手：天气停在最近的一重
    std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea)return;
    if(hand.kind==9)[self wheelOff];
    [self skyDrop];if(hand.kind==2||hand.kind==3)skyLeft97=CACurrentMediaTime();
    if(hand.kind==2&&sea->handVeil){sea->handRing=floor(sea->handRing+.7);weather=Sea::handSkyAt(sea->handRing);[self drawWeather:0];}
    [self latch];hand.kind=0;
}
-(void)grasp{                                               // 停住时间时也能换天色：只让画面走，船不动
    if(frozen&&!hud->chart)halted=NO;
}
// 手指底下是哪一处：正好点中的优先；没点中，把矮的窄的撑到一根手指那么大，再挑最近的。都没有才算点在纸的空白上。-1 什么都不是
-(int)under:(NSPoint)u of:(const SVHit*)hits count:(int)n{
    int blank=-1;for(int i=0;i<n;i++)if(CGRectContainsPoint(hits[i].r,u)){if(hits[i].key[0]||hits[i].pick>=0)return i;if(blank<0)blank=i;}
    const float tap=hud.screen.tap;int best=-1;double least=1e9;if(tap>0)for(int i=0;i<n;i++)if(hits[i].key[0]||hits[i].pick>=0){const CGRect r=hits[i].r;if(!CGRectContainsPoint(CGRectInset(r,min(0.,(r.size.width-tap)/2),min(0.,(r.size.height-tap)/2)),u))continue;
        const double d=hypot(max(max(r.origin.x-u.x,u.x-CGRectGetMaxX(r)),0.),max(max(r.origin.y-u.y,u.y-CGRectGetMaxY(r)),0.));if(d<least)least=d,best=i;}
    return best>=0?best:blank;
}
-(int)page{return hud->vista?2:hud->room?6:hud->deed?7:hud->told?5:hud->chart?1:hud->menu?4:hud->plate?2:hud->bare?3:0;}
-(void)bare:(BOOL)on{                                       // 赏景：面板全收，海天和手势都在；点一下回来
    hud->bare=on;hud->hot=0;hud.needsDisplay=YES;if(on){[NSCursor setHiddenUntilMouseMoves:YES];[hud say:@"点一下　面板回来" at:CGPointMake(self.sheet.width/2,172) mark:0 of:0];hud->cueEnd+=1;}
}
-(void)menu:(BOOL)on{                                       // 设置页开着时停船，合上就接着走。靠着港船本来就停着，海、旗和小船照常动
    static BOOL held;if(on==hud->menu)return;hud->menu=on;hud->hot=0;if(on){held=!frozen&&!sea->nav.berthed;if(held)halted=frozen=YES;}else if(held){halted=frozen=NO;last=0;}[self refreshRoute];
}
-(BOOL)reportKey:(NSEvent*)ev{                              // 战报摊开时别的键都不管用：先让它摆完，再按一次收起来
    if(!hud||!hud->told)return NO;BOOL go=[@[@36,@76,@49,@53] containsObject:@(ev.keyCode)];if(!go||ev.isARepeat)return YES;
    if([hud telling]){[hud hasten];return YES;}[hud fold];halted=frozen=NO;last=0;if(waking120){folded120=YES;return YES;}[self refreshRoute];if(![self unwrap])[self onward];return YES;
}
-(BOOL)handKey:(NSEvent*)ev{                                // 赏景 F、设置 Esc 和设置页里的几行
    if(!hud||!sea||hud->chart)return NO;NSString *s=ev.charactersIgnoringModifiers.lowercaseString;BOOL esc=ev.keyCode==53;
    if(hud->menu){
        if(ev.isARepeat)return YES;if(esc)[self menu:NO];
        else if([s isEqualToString:@"1"]){[self menu:NO];display_full_set(-1);}
        else if([s isEqualToString:@"2"]){if(display_here())display_fine_set(-1);hud.needsDisplay=YES;}
        else if([s isEqualToString:@"3"]){sea->manualTime=true;sea->dayLength=sea->dayLength?0.f:sea->cycleSeconds;skyHeld(!sea->dayLength);[self refreshRoute];}
        else if([s isEqualToString:@"0"]){steadySet(!steadyView);hud.needsDisplay=YES;}
        else if([s isEqualToString:@"-"]){if(display_here())display_drag_flip();hud.needsDisplay=YES;}
        else if([s isEqualToString:@"4"]){[self menu:NO];hud->plate=YES;}
        else if([s isEqualToString:@"7"]){[self menu:NO];[self endVoyage:19];}
        else if([s isEqualToString:@"8"]&&display_here()){[self menu:NO];[self endVoyage:20];}
        else if([s isEqualToString:@"6"])[self openPage:12];else if([s isEqualToString:@"9"])[self openPage:25];
        else if([s isEqualToString:@"5"]){int k=hand_fixed()+1;if(k==HAND_TOUCH&&!STAGE_FINGER)k++;hand_fix(k>HAND_KEYS?-1:k);hud.needsDisplay=YES;}      // 自动 → 触屏 → 手柄 → 键鼠；没有触屏的机器跳过触屏
        return YES;
    }
    BOOL f=[s isEqualToString:@"f"];if(!esc&&!f)return NO;if(!ev.isARepeat){if(hud->bare)[self bare:NO];else if(f){hud->plate=NO;[self bare:YES];}else [self menu:YES];}return YES;
}
// 鼠标右键：手上摊着的那一样收起来，和它左上角的返回、Esc 走同一条路。海面上没有可收的就不动（Esc 在那里是翻开设置，不能照递）
-(void)stageBack{
    if(titled){[(id)core_street() stageBack];return;}       // 标题上的页是内核画的
    std::unique_lock<std::recursive_mutex> lock(sceneGate,std::defer_lock);if(!waking120)lock.lock();if(!hud||(!waking120&&(!sea||townTask||engaged.load()||leaping)))return;
    if(hud->told||(!waking120&&!hud->building&&!hud->ranked&&(hud->plate||hud->chart||hud->vista||hud->room||hud->deed||hud->menu||hud->bare)))[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\033" charactersIgnoringModifiers:@"\033" isARepeat:NO keyCode:53]];
}
// 点海图：记号、海名、图上的海。放大以后同一根手指还要拖图，所以等抬手才算
-(BOOL)overChart:(NSPoint)u{const Screen on=[hud screen];return hud->chart&&sv_chartOver(&on,u.x);}
-(void)chartTap:(NSPoint)u clicks:(NSInteger)clicks{
    u=[hud inkAt:u];
    const SVHit *hits;const int n=sv_hits(1,&hits);int i=[self under:u of:hits count:n];
    if(i>=0&&hits[i].pick>=0&&!hits[i].code){double least=1e9;for(int k=sv_chartTop();k<n;k++)if(hits[k].pick>=0&&!hits[k].code&&CGRectContainsPoint(hits[k].r,u)){const double d=hypot(CGRectGetMidX(hits[k].r)-u.x,CGRectGetMidY(hits[k].r)-u.y);if(d<least)least=d,i=k;}}      // 几个记号叠着，认当中离手指最近的
    if(i<0||hits[i].pick<0){hud->sail=0;if([self chartPoint:u])[hud unfold];hud.needsDisplay=YES;return;}      // 点在空处：舰队的牌子收起来
    if(hits[i].pick>=GOOD_HEAD){[hud taste:hits[i].pick-GOOD_HEAD];return;}
    if(hits[i].pick>=SAIL_HEAD){[hud unfold];[hud look:hits[i].pick-SAIL_HEAD];return;}
    if(hits[i].r.size.width<300&&!CGRectContainsPoint(CGRectInset(hits[i].r,-10,-10),u)&&[self leaps]&&[self chartPoint:u]){[hud unfold];hud->sail=0;return;}      // 瞬间移动开着，图上的海也选得中：记号要点得准才算选港
    if(hits[i].pick>=SEA_HEAD&&hits[i].code){[hud turn:hits[i].pick-SEA_HEAD];return;}      // 世界图上的海名
    auto at=std::find(hud->links.begin(),hud->links.end(),hits[i].pick);if(at==hud->links.end())return;[hud unfold];[hud choose:at-hud->links.begin()];if(clicks==2&&*at<SEA_HEAD)[self book:*at];
}
// 海图上点了一下：压在图上头的标题、海名、“去某某海”和右边那张纸先认，再认图
-(void)chartPress:(NSPoint)u clicks:(NSInteger)clicks{
    const SVHit *hits;const int n=sv_hits(1,&hits);if([self overChart:u]){int on=0;for(int k=0;k<sv_chartTop()&&!on;k++)on=CGRectContainsPoint(hits[k].r,u);if(!on){[self chartTap:u clicks:clicks];return;}}
    const int i=[self under:u of:hits count:n];if(i<0)return;const SVHit q=hits[i];
    if(q.pick>=GOOD_HEAD){[hud taste:q.pick-GOOD_HEAD];return;}
    if(q.pick>=SAIL_HEAD){[hud unfold];[hud look:q.pick==SAIL_OFF?-1:q.pick-SAIL_HEAD];return;}
    if(q.pick>=SEA_HEAD&&q.code){[hud turn:q.pick-SEA_HEAD];return;}      // 上头那排海名，或者世界图上的海名
    if(q.pick>=0){auto at=std::find(hud->links.begin(),hud->links.end(),q.pick);if(at==hud->links.end())return;[hud unfold];[hud choose:at-hud->links.begin()];if(clicks==2&&*at<SEA_HEAD)[self book:*at];return;}
    if(!q.key[0])return;NSString *key=@(q.key);hud->plate=NO;[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:q.code]];
}
-(void)mouseDown:(NSEvent*)ev{
    if(titled){if(!board)[self hoist];else if(const int k=[board pick:[self convertPoint:ev.locationInWindow fromView:nil]];k>=0)core_pick(k);return;}      // 开场点一下，不等了；标题上点选单。标题盖满这一层，用这一层的坐标：手机上标题那层自己是倒着放的，用它换算会翻两次
    if(waking120){                                          // 见 voyage.inc
        if(!hud||!hud->told)return;if([hud telling]){[hud hasten];return;}
        NSPoint u=[self canvas:ev];const SVHit *hits;const int n=sv_hits(5,&hits);
        for(int i=0;i<n;i++)if(CGRectContainsPoint(hits[i].r,u)&&hits[i].key[0]){NSString *key=@(hits[i].key);[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:ev.timestamp windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:hits[i].code]];return;}
        return;
    }
    if(leaping){arriveSoon=YES;return;}                      // 到岸页正演着：点一下，装好了就走
    std::lock_guard<std::recursive_mutex> lock(sceneGate);
    if(!sea||!hud||!hud->snapshot||townTask||engaged.load())return;NSPoint u=[self canvas:ev];hand=Hand97{};
    if([hud telling]){[hud hasten];return;}
    if(hud->vista){[self shutVista];return;}const SVHit *hits;int n=sv_hits([self page],&hits);if(hud->room){[self roomTap:u hits:hits count:n];return;}if(hud->deed){[self deedTap:u hits:hits count:n];return;}if(grand.until){[self grandDone];return;}if(hud->building||hud->ranked){[self hurry:YES];return;}
    if([self page]==1){                                     // 海图：从哪儿起手都拖得动，所以哪儿都等抬手才算点。按在名册上，竖着拖是翻名册
        hand.from=hand.last=u;hand.kind=13;hand.clicks=int(ev.clickCount);if(const int i=sv_finger()&&![self overChart:u]?[self under:u of:hits count:n]:-1;i>=0&&hits[i].pick>=0&&hits[i].pick<SAIL_HEAD&&!hits[i].code&&hits[i].r.size.width>300)hand.kind=10,hand.base=hits[i].r.size.height;
        return;
    }
    if(const int i=[self under:u of:hits count:n];i>=0){
        if(!hits[i].key[0])return;NSString *key=@(hits[i].key);hud->plate=NO;
        [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:ev.timestamp windowNumber:self.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:hits[i].code]];return;
    }
    if([self moorAt:u]){[self moorFlip];return;}
    if(hud->told)return;if(hud->menu){[self menu:NO];return;}if(hud->plate){hud->plate=NO;hud.needsDisplay=YES;return;}
    hand.from=hand.last=u;hand.kind=1;[self skyDrop];[self skyWait];
}
-(void)mouseDragged:(NSEvent*)ev{
    if(waking120)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea||!hand.kind||townTask||engaged.load())return;
    NSPoint u=[self canvas:ev];double dx=u.x-hand.last.x,dy=u.y-hand.last.y,ax=u.x-hand.from.x,ay=u.y-hand.from.y;NSSize z=self.sheet;
    if(hand.kind==10||hand.kind==11){                      // 拖名册；横着拖是拖图
        if(hand.kind==10&&hypot(ax,ay)<14)return;if(hand.kind==10&&fabs(ax)>fabs(ay)){hand.kind=14;hand.last=u;if(hud->chart)[hud drag:CGPointMake(ax,ay)];return;}hand.kind=11;const int by=int((hand.last.y-u.y)/hand.base);if(!by||!hud->chart)return;hand.last.y-=by*hand.base;
        const Screen on=[hud screen];const int rows=sv_rows(&on),n=int(hud->links.size()),was=hud->listAt==hud->selected?hud->listTop:[hud listFrom:rows];hud->listTop=clamp(was+by,0,max(0,n-rows));hud->listAt=int(hud->selected);hud.needsDisplay=YES;return;
    }
    if(hand.kind==13||hand.kind==14){if(hand.kind==13&&hypot(ax,ay)<(sv_finger()?14:6))return;if(hand.kind==13&&hud->slim&&ax<0&&fabs(ax)>fabs(ay)&&![self overChart:hand.from]){hand.kind=0;[hud unfold];hud.needsDisplay=YES;return;}if(hand.kind==13)hand.last=hand.from,dx=ax,dy=ay;hand.kind=14;hand.last=u;if(hud->chart)[hud drag:CGPointMake(dx,dy)];return;}      // 拖海图：不算点了哪座港
    if(hand.kind==1){
        const BOOL up=[self skyRoom:hand.from];if(up&&hypot(u.x-hand.still.x,u.y-hand.still.y)>SkyStill)hand.still=u,hand.stillAt=CACurrentMediaTime();if(hypot(ax,ay)<(up?SkySlop:9)){if(up)hand.last=u;return;}BOOL level=fabs(ax)>fabs(ay);[self skyDrop];      // 手指落稳要滚一下，停着等的时候让得宽些
        if([self hauling:hand.from])hand.kind=12;
        else if(sv_finger()&&[self wheelRoom:hand.from]){hand.kind=9;[self grasp];}
        else if(level){hand.kind=4;if(up&&skyHint97<2){skyHint97++;[hud say:@"按住天空停一停再划，换天气、时辰" at:CGPointMake(z.width/2,172) mark:0 of:0];}}
        else hand.kind=7;
    }
    if(hand.kind==15){                                      // 天空在手里：横着拖够一段才变，从那儿算起；竖着拖还是推拉
        if(hypot(ax,ay)<SkyDead)return;hand.last=u;if(fabs(ax)<=fabs(ay)){hand.kind=7;return;}
        hand.kind=ax<0?2:3;if(hand.kind==2){sea->handOpenSky(weather);hand.base=sea->handRing;}[self grasp];return;
    }
    if(hand.kind==12)[self trimFrom:hand.last to:u];
    hand.last=u;
    if(hand.kind==2)[self drawWeather:-dx/240];
    else if(hand.kind==3)[self drawHours:dx/64];
    else if(hand.kind==7)[self lensBy:-dy/560];
    else if(hand.kind==4){[self grasp];[self look:-dx*1.43*display_drag()/z.width];}
    else if(hand.kind==9)[self wheel:u from:hand.from];
}
-(void)mouseUp:(NSEvent*)ev{
    if(waking120)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);[self hurry:NO];[self skyDrop];if(!sea||!hand.kind)return;if(getenv("SKY_LOG"))fprintf(stderr,"[天空] 抬手：%d\n",hand.kind);if(hand.kind==15)hand.kind=1;      // 按得久一点的点，照样算点
    if(hand.kind==9&&side97.way==3){[self wheelOff];hand.kind=12;hand.last=side97.at;side97.way=0;return;}if(hand.kind==12&&side97.way==4){hand.kind=9;hand.from=side97.from;hand.last=side97.at;side97.way=0;return;}      // 先按下的那根抬了，还按着的接着干
    if(hand.kind==13||hand.kind==14){const BOOL tap=hand.kind==13;const NSPoint u=hand.from;hand.kind=0;if(tap&&[self page]==1)[self chartPress:u clicks:hand.clicks];return;}
    if(hand.kind>=10){                                     // 名册上点了一行：选它，名册不动
        const SVHit *hits;const int n=sv_hits([self page],&hits),tap=hand.kind==10;hand.kind=0;if(!tap||!hud->chart)return;
        if(const int i=[self under:hand.from of:hits count:n];i>=0&&hits[i].pick>=0){
            auto at=std::find(hud->links.begin(),hud->links.end(),hits[i].pick);if(at==hud->links.end())return;const Screen on=[hud screen];const int rows=sv_rows(&on);
            const int top=hud->listAt==hud->selected?hud->listTop:[hud listFrom:rows];[hud choose:at-hud->links.begin()];if(*at<SEA_HEAD)hud->listTop=top,hud->listAt=int(hud->selected);if(hand.clicks==2&&*at<SEA_HEAD)[self book:*at];}
        return;
    }
    if(hand.kind==1&&hud->bare)[self bare:NO];
    else if(hand.kind==1&&[self onRose:hand.from]){if([self hauling:hand.from])[hud haul];}      // 点罗经不算点底下的海面；自己调帆时说一声吃到几成
    else if(hand.kind==1&&[self onStrand:hand.from]&&[self lower]){hand.kind=0;return;}   // 点岸边：放下小艇
    else if(hand.kind==1&&[self knock:hand.from]){hand.kind=0;return;}                    // 大本营：点房子进门
    else if(hand.kind==1&&!sea->nav.berthed&&[self aboard:hand.from])[self openPage:10];      // 点自己的船：上甲板
    else if(const int k=hand.kind==1&&!sea->nav.berthed?[self partyAt:hand.from]:-1;k>=0){      // 点另外那支船队：往后追击、宣战、细看说的就是它
        const bool up=sea->front104(k);if(up)sea->picked104=sea->elapsedVoyage;if(getenv("STREAM_LOG"))fprintf(stderr,"PICK104 %d %d\n",up,sea->foe104.id);
        [hud say:up?word(sea->who104()+"的船队"):sea->hunt97?@"正追着一支　先停追再换":sea->also104[k].f.lost||sea->also104[k].spared?@"那支船队走远了":@"眼下换不了" at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];[self refreshRoute];}
    else if(hand.kind==1&&!sea->nav.berthed&&sea->fled104()&&[&]{const int j=[self shipAt:hand.from]-sea->mine97();return j>=0&&j<sea->fled104();}())[hud say:[self fledSays] at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];      // 点打散的残船：说是谁的、几条，不开打
    else if(const int fort=hand.kind==1?[self fortAt97:hand.from]:-1;fort>=0&&fort==[self raidNow]){eyed=fort;[self refreshRoute];}      // 点打得到的炮台：纸条上亮出进攻
    else if(const int city=hand.kind==1?[self cityAt:hand.from]:-1;city>=0){      // 点城：在锚地就入港，不在就开过去靠上
        eyed=city;auto &n=sea->nav;      // 刚出港时城占着大半个画面，点海面容易点到它：头一下只问，再点才回去
        if([self askBack:city])eyed=-1;
        else if(n.nearby==city&&n.canDock()&&n.door==city)[self comeIn];else if(n.nearby==city&&n.canDock())[self enter];else{[self goTo:hand.from city:city];[self refreshRoute];}
    }
    else if(hand.kind==1&&!sea->nav.berthed&&![self heaven:hand.from]){   // 点海面、点空着的岸：都是往那儿开。派人探索只认纸条上那颗钮和 K（内测 某位玩家：贴着岸点哪儿都算上岸，开不走）
        eyed=-1;[self goTo:hand.from city:-1];[self refreshRoute];
    }
    [self settle];
}
-(void)scrollWheel:(NSEvent*)ev{
    if(waking120)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea||!hud||!hud->snapshot||townTask||engaged.load()||hud->plate||hud->menu||hud->told||hud->room||hud->vista||hud->deed||hud->building||duty.up)return;
    double k=ev.hasPreciseScrollingDeltas?1:12,dx=ev.scrollingDeltaX*k,dy=ev.scrollingDeltaY*k;
    if(hud->chart&&[self overChart:[self canvas:ev]]){      // 指着图：滚轮放大缩小，两根手指一起划是挪图。指着名册照旧翻名册
        if(sv_finger()&&ev.hasPreciseScrollingDeltas){const double q=1/min(self.bounds.size.width/1920,self.bounds.size.height/1080);[hud drag:CGPointMake(dx*q,dy*q)];}else [hud grow:CHART_WHEEL(ev.scrollingDeltaY,ev.hasPreciseScrollingDeltas) at:[self canvas:ev]];return;}
    if(hud->chart){rolled+=dy;int by=int(rolled/26);if(by){rolled-=by*26;[hud step:-by];}return;}
    if(ev.phase==NSEventPhaseBegan||(!hand.kind&&ev.phase==NSEventPhaseNone&&ev.momentumPhase==NSEventPhaseNone))hand=Hand97{};
    if(!hand.kind){if(fabs(dx)+fabs(dy)<.5)return;BOOL level=fabs(dx)>fabs(dy);
        hand.kind=!level?8:![self heaven:[self canvas:ev]]?4:dx<0?2:3;if(hand.kind==2){sea->handOpenSky(weather);hand.base=sea->handRing;}}
    [self grasp];
    if(hand.kind==2)[self drawWeather:-dx/240];else if(hand.kind==3)[self drawHours:dx/64];else if(hand.kind==4)[self look:-dx*1.43*display_drag()/self.sheet.width];
    else if(hand.kind==8)[self lensBy:-dy*(ev.hasPreciseScrollingDeltas?.0022:.005)];
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(settle) object:nil];[self performSelector:@selector(settle) withObject:nil afterDelay:.3];
}
-(void)magnifyWithEvent:(NSEvent*)ev{if(waking120)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(sea&&hud&&hud->chart&&!hud->told&&!engaged.load()&&!duty.up){[hud grow:max(.2,1+ev.magnification) at:[self canvas:ev]];return;}if(!sea||!hud||hud->menu||hud->told||engaged.load()||duty.up)return;[self lensBy:-log(max(.2,1+ev.magnification))/log(passage::FollowCamera::Far)];}      // 两指张开一倍，东西就大一倍
#if !TARGET_OS_IPHONE
-(void)updateTrackingAreas{
    [super updateTrackingAreas];for(NSTrackingArea *a in self.trackingAreas.copy)if(a.owner==self)[self removeTrackingArea:a];
    [self addTrackingArea:[[NSTrackingArea alloc]initWithRect:NSZeroRect options:NSTrackingMouseMoved|NSTrackingActiveInKeyWindow|NSTrackingInVisibleRect owner:self userInfo:nil]];
}
#endif
-(void)mouseMoved:(NSEvent*)ev{                             // 光标跟着能做的事变；指着哪处，哪处的凹槽填朱
    if(!hud||!hud->snapshot||townTask||engaged.load())return;if(duty.up)return;NSPoint u=[self canvas:ev];const SVHit *hits;int n=sv_hits([self page],&hits),at=-1;
    for(int i=0;i<n&&at<0;i++)if(CGRectContainsPoint(hits[i].r,u))at=i;int hot=at<0?0:hits[at].pick>=0?1001+hits[at].pick:hits[at].key[0]?hits[at].code+1:0;if(hot!=hud->hot){hud->hot=hot;hud.needsDisplay=YES;}
    std::unique_lock<std::recursive_mutex> lock(sceneGate,std::try_to_lock);if(!lock||!sea)return;BOOL page=hud->told||hud->chart||hud->plate||hud->menu;
    [at>=0?(hits[at].key[0]||hits[at].pick>=0?NSCursor.pointingHandCursor:NSCursor.arrowCursor):page?NSCursor.arrowCursor:[self cityAt:u]>=0||[self onStrand:u]?NSCursor.pointingHandCursor:!hud->bare&&[self onRose:u]?sea->trim120.live?NSCursor.pointingHandCursor:NSCursor.arrowCursor:[self heaven:u]?NSCursor.resizeLeftRightCursor:[self aboard:u]?NSCursor.pointingHandCursor:NSCursor.arrowCursor set];
}
