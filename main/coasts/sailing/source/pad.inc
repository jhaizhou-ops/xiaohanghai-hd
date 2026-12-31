// ---------- 海上的手柄 ----------
// 手柄在 app/input.m 听；这里把它变成海上的动作。钮走和键盘同一条路（keyDown），所以能做的事一样多；左摇杆掌舵、右摇杆转头看和拉远近，每帧照杆子走。
// 打仗时先不接：海战那一套另做。
static HandPad stickNow;static __weak OceanView *padView;static std::mutex stickGate;
static void padSea(const HandPad *p){                        // 主线程上来
    static uint64_t was;OceanView *v=padView;const uint64_t hit=p->down&~was;was=p->down;
    const bool mine=v&&[v padMine];{std::lock_guard<std::mutex> g(stickGate);stickNow=mine?*p:HandPad{};}
    if(mine)[v padHold:p->down];if(mine&&hit)[v padHit:hit];
}
-(BOOL)padMine{return (self.window.firstResponder==self||deed.pen)&&!engaged.load();}      // 给大本营起名时焦点在输入框里，手柄照样能收笔
-(void)padHold:(uint64_t)down{if(hud&&hud->building)[self hurry:(down&PAD_A)!=0];}
-(void)padOn{padView=self;hand_pad_to(padSea);hand_listen();__weak OceanView *me=self;[NSNotificationCenter.defaultCenter addObserverForName:STAGE_AWAY object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *x){[me turnUp:0];}];}      // 切去别的窗口，抬手也收不到。航程文件不在这儿等：手机退到后台要先让内核存完（encounter.inc 的 keep），重进读的是它那份，等在前头它就晚存半秒
-(void)padHit:(uint64_t)b {
    auto key=[&](unsigned short code,NSString *s){[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:s charactersIgnoringModifiers:s isARepeat:NO keyCode:code]];};
    if(waking120){if(hud&&hud->told&&b&(PAD_A|PAD_B))key(36,@"\r");return;}
    if(titled){if(!board&&b)[self hoist];return;}           // 标题：光标和确定由内核收（front.m 的 padRead），这里只管开场按一下不等了
    BOOL chart=NO,menu=NO,told=NO,plate=NO,berthed=NO,riding=NO,hunt=NO;{std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea||!hud||townTask)return;chart=hud->chart;menu=hud->menu;told=hud->told;plate=hud->plate;berthed=sea->nav.berthed;hunt=!(sea->nav.door>=0&&!(sea->nav.bound&&hud->raid))&&(hud->raid||(sea->nav.sight<1e8&&sea->nav.foes&&(sea->nav.hunting||sea->nav.notice.empty())));riding=sea->nav.riding();}
    const bool ok=b&PAD_A,back=b&PAD_B;
    if(told){if(ok||back)key(36,@"\r");return;}
    if(hud->vista){if(ok||back)key(53,@"\033");return;}
    if(hud->room||hud->deed){const int c=ok?36:back?53:b&PAD_LEFT?123:b&PAD_RIGHT?124:b&PAD_UP?126:b&PAD_DOWN?125:0;if(c)[self focusKey:c];return;}
    if(berthed&&b&(PAD_LEFT|PAD_RIGHT)&&[self roveDoor:b&PAD_LEFT?-1:1])return;if(berthed&&back&&doorPick){doorPick=0;return;}
    if(chart){
        if(ok)key(36,@"\r");else if(back||b&PAD_X)key(46,@"m");else if(b&PAD_Y)key(5,@"g");else if(b&PAD_PLUS)key(17,@"t");else if(b&PAD_ZR)key(16,@"y");else if(b&PAD_ZL)key(8,@"c");else if(b&PAD_MINUS)key(11,@"b");else if(b&PAD_LS)key(3,@"f");
        else if(b&PAD_UP)key(126,@"");else if(b&PAD_DOWN)key(125,@"");else if(b&PAD_LEFT)key(123,@"");else if(b&PAD_RIGHT)key(124,@"");else if(b&PAD_L)key(12,@"q");else if(b&PAD_R)key(14,@"e");return;}
    if(menu){                                               // 上下挑一行，确定就办
        static const unsigned short K[11]={18,19,27,20,29,21,25,23,22,26,28};static NSString *const S[11]={@"1",@"2",@"-",@"3",@"0",@"4",@"9",@"5",@"6",@"7",@"8"};int at=-1;for(int i=0;i<11;i++)if(hud->hot==K[i]+1)at=i;const int from=display_here()?0:3,last_=from?9:10;
        if(back||b&PAD_PLUS){key(53,@"");return;}if(ok&&at>=0){key(K[at],S[at]);return;}
        const int d=b&PAD_UP?-1:b&PAD_DOWN?1:0;if(d||at<0){int to=at<0?from:at+d;to=to<from?last_:to>last_?from:to;
        hud->hot=K[to]+1;hud.needsDisplay=YES;}return;}
    if(plate&&(ok||back)){key(4,@"h");return;}
    if(hud->bare&&(ok||back||b&PAD_LS)){key(3,@"f");return;}
    if(b&PAD_PLUS){key(53,@"");return;}if(b&PAD_MINUS){key(4,@"h");return;}
    if(b&PAD_X){key(46,@"m");return;}
    if(!berthed&&b&PAD_DOWN){[self openPage:10];return;}if(!berthed&&b&PAD_LEFT&&([self raidNow]>=0||[hud seaNow].foes)){key(38,@"j");return;}if(!berthed&&b&PAD_RIGHT&&hud->probe){key(40,@"k");return;}if(!berthed&&b&PAD_UP){if(hud->omen[0])[self openPage:13];else if(hud->spy)key(15,@"r");return;}      // ← 追击、进攻，→ 探索，↑ 眼下的事；没有事时是细看
    if(berthed){if(ok)key(35,@"p");else if(b&PAD_Y)key(36,@"\r");return;}
    if(b&PAD_ZR){key(16,@"y");return;}
    // 岸边有宝藏、小艇放得下去的时候，确定键先登岸；旁边那支船队用十字键左去追。原来船队先抢了这颗键，手柄登不了岸（内测 某位玩家）。钮上写的键名跟着换，见 instruments.m 的 key_
    if(ok){if(hunt&&!hud->land)key(38,@"j");else key(36,@"\r");}else if(b&PAD_Y)key(37,@"l");else if(b&PAD_R){if(!riding&&[hud seaNow].resume)key(45,@"n");else key(9,@"v");}      // 打过舵、航线还在：RB 接着走；正走着就是换倍速
    else if(b&PAD_L)key(49,@" ");else if(b&PAD_RS)key(8,@"c");else if(b&PAD_LS)key(3,@"f");
    else if(back&&riding){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->nav.manual();}      // 不去了，自己掌舵
}
// 键盘按着转舵。系统的连发要等半秒到一秒才来，靠它就是先转一点、停一下、突然加快，船拐过头，人也晕
static struct{int way;double since;}turnKey;
-(void)turnHeld{if(!turnKey.way)return;if(!sea||hud->chart||hud->menu||hud->told||frozen||townTask||engaged.load()||sea->nav.berthed){turnKey.way=0;return;}const double t=CACurrentMediaTime()-turnKey.since;sea->nav.hold(turnKey.way,t);static const bool tell=getenv("STREAM_LOG");static int beat;if(tell&&!(beat++%6))fprintf(stderr,"TURN %.2f 船头 %.3f 每秒 %.3f\n",t,sea->nav.course,sea->nav.rudderRate);}
-(void)turnUp:(int)way{if(!turnKey.way||(way&&way!=turnKey.way))return;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(sea)sea->nav.ease(turnKey.way,helm120::Key::drop(float(CACurrentMediaTime()-turnKey.since),float(sea->nav.rudderRate)));turnKey.way=0;}      // way 0：不管哪边都算松开
-(BOOL)becomeFirstResponder{hand_again();return [super becomeFirstResponder];}
-(BOOL)resignFirstResponder{[self turnUp:0];return [super resignFirstResponder];}      // 翻开一页，抬手的事就送到别处去了
-(void)chartStick{                                         // 海图摊开时海是停的，每帧那一趟不走，由起在主线程的那只表来看：右摇杆上推放大、下推缩小
    float y;{std::lock_guard<std::mutex> g(stickGate);y=stickNow.ry;}if(hud&&hud->chart&&fabsf(y)>.2f&&!hud->told&&!duty.up)[hud grow:CHART_STICK(y,1/60.f)];
}
// 走查：HELM_DRILL=push 50 1 —— 开船四秒后往右推舵轮五成、一秒；pad 推左杆；key 按右方向键（几成不看）。走的就是手指、手柄、键盘那几条路，每六格记一行 DRILL：过了几秒、船头转了几度
-(void)drill:(const char*)plan stick:(HandPad*)p step:(float)dt{
    static char what[8];static float much,secs;static double t=-4,from,sum,last;static int n,on;if(!n)sscanf(plan,"%7s %f %f",what,&much,&secs);auto &c=sea->nav;t+=dt;if(t<0){last=from=c.course;n=1;return;}
    sum+=passage::delta(c.course,last);last=c.course;const bool press=t<secs;
    if(!strcmp(what,"pad"))p->lx=press?much/100:0,p->ly=press?.05f:0;
    else if(!strcmp(what,"key")){if(press!=on){on=press;dispatch_async(dispatch_get_main_queue(),^{NSEvent *e=[NSEvent keyEventWithType:press?NSEventTypeKeyDown:NSEventTypeKeyUp location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\uF703" charactersIgnoringModifiers:@"\uF703" isARepeat:NO keyCode:124];if(press)[self keyDown:e];else [self keyUp:e];});}}
    else if(press||on){on=press;const float k=much/100;dispatch_async(dispatch_get_main_queue(),^{std::lock_guard<std::recursive_mutex> lock(self->sceneGate);const double r=300*sv_scale()*.42;const NSPoint a=NSMakePoint(300,700);if(press)[self wheel:NSMakePoint(a.x+r*k,a.y-8) from:a];else [self wheelOff];});}
    if(!(n++%6))fprintf(stderr,"DRILL %.2f %.1f\n",t,sum*180/M_PI);
}
-(void)padStep:(float)dt {                                  // 每帧，画之前；锁已经拿着
    [self turnHeld];HandPad p;{std::lock_guard<std::mutex> g(stickGate);p=stickNow;}static const char *const drill=getenv("HELM_DRILL");if(drill)[self drill:drill stick:&p step:dt];static bool pull,pulled;const bool lt=p.down&PAD_ZL;if(!sea||hud->chart||hud->menu||hud->told||frozen){pull=lt;pulled=true;return;}auto &n=sea->nav;
    if(lt&&!pull)pulled=false;if(pull&&!lt&&!pulled&&!n.berthed)dispatch_async(dispatch_get_main_queue(),^{std::lock_guard<std::recursive_mutex> lock(self->sceneGate);[self trimFlip];});pull=lt;      // 左扳机：点一下换自动、手动；按着推右摇杆是拨帆
    const float l=hypotf(p.lx,p.ly),r=hypotf(p.rx,p.ry);static bool held;static int way;static helm120::Stick stick;const bool on=stick.steady(l,dt);
    static float grip;const float gripped=grip;grip=p.down&PAD_B?grip+dt:0;if(gripped<.45f&&grip>=.45f&&!n.berthed)dispatch_async(dispatch_get_main_queue(),^{[self moorFlip];});      // 按住 B：停泊、启航。点一下 B 还是原来的意思
    const bool free=n.cameraRig.still();if(l>(free?stick.Touch:stick.Light)&&!n.berthed){                                 // 规矩在 helm120.h 的 Stick
        if(on){n.grip();if(!n.moored)n.sail=1;const float by=free?stick.point(passage::delta(n.view-atan2(p.ly,p.lx),n.course),l,n.reins):helm120::lead(helm120::rudder(p.lx),n.reins);      // 画面右边是 view，往里是 view-90°
            if(by!=0)n.tiller(by),way=by>0?1:-1;else{if(n.guided())n.helm();else n.deeds++;if(way)n.ease(way,helm120::settle(n.rudderRate)),way=0;}}
        held=true;}
    else if(helmOn&&(hand.kind==9||hand.kind==12)&&!n.berthed)[self helmStep];
    else if(held){if(way)n.ease(way,helm120::settle(n.rudderRate));way=0;held=false;}      // 松开就稳住
    if(lt&&sea->trim120.live){if(fabsf(p.rx)>.2f){pulled=true;sea->haulTrim(-p.rx*fabsf(p.rx)*50*dt);dispatch_async(dispatch_get_main_queue(),^{[self->hud haul];});}return;}
    if(r>.2f){[self look:-p.rx*fabsf(p.rx)*1.5*dt];reachBy(-double(p.ry*fabsf(p.ry))*.6*dt);}
}
