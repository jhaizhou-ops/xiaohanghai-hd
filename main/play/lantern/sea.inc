// ---------- 地下黑市：划天空对暗号 ----------
// 靠着一座有灯的城，划时辰、划天气就像拧保险箱：过半个钟头轻响一声，对上一样“咔”一下，两样都对，松手时锁开，岸上亮起一点灯，港务页的“进城”变成“上岸”。
// 哪座城、什么天气、几点，问 play/lantern/lamp.h。震动只在手机和带触感的触控板上有。
static constexpr double LAMP_SHORE=46;                     // 灯离锚地多远，往岸里
enum{CLACK_TICK,CLACK_CLICK,CLACK_OPEN};
static struct{int port=-1,step=-1;bool time=false,sky=false,open=false,shown=false;CALayer *glow=nil;AVAudioPlayer *sound[3]={};}lock97;
-(void)clack:(int)k {
    static NSString *const N[3]={@"tick",@"click",@"open"};AVAudioPlayer *s=lock97.sound[k];
    if(!s){NSError *e=nil;s=[[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:[NSString stringWithFormat:@"../../play/lantern/art/%@.wav",N[k]]] error:&e];if(!s)NSLog(@"开锁缺声音 %@ %@",N[k],e);lock97.sound[k]=s;}
    s.volume=homeHush()?0:coreAir.loud/1000.f;s.currentTime=0;[s play];
#if TARGET_OS_IPHONE
    static const UIImpactFeedbackStyle how[3]={UIImpactFeedbackStyleLight,UIImpactFeedbackStyleRigid,UIImpactFeedbackStyleHeavy};static UIImpactFeedbackGenerator *hand3[3];if(!hand3[k])hand3[k]=[[UIImpactFeedbackGenerator alloc] initWithStyle:how[k]];
    [hand3[k] impactOccurred];[hand3[k] prepare];if(k==CLACK_OPEN)dispatch_after(dispatch_time(DISPATCH_TIME_NOW,130*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[hand3[CLACK_OPEN] impactOccurred];});
#else
    [NSHapticFeedbackManager.defaultPerformer performFeedbackPattern:k?NSHapticFeedbackPatternLevelChange:NSHapticFeedbackPatternAlignment performanceTime:NSHapticFeedbackPerformanceTimeNow];
#endif
    if(townTest)fprintf(stderr,"LAMP clack %d at %.3f\n",k,CACurrentMediaTime());
}
-(int)lampPort {                                           // 眼前这座有灯的城，没有是 -1。没靠上的，认纸条上那颗钮进的是哪座：灯、钮上的字、按下去见不见得到人，说的是同一座城、同一句判断
    if(!lamp_on()||!sea||!sea->ledger103)return -1;auto &n=sea->nav;const int p=n.berthed?n.last:n.door>=0?n.door:n.canDock()?n.nearby:-1;return p>=0&&p<97&&lamp_sky(p,0)>=0?p:-1;
}
-(double)hourDrawn {double h=sea->displayHour+sea->handSpin;return h-24*floor(h/24);}
-(BOOL)lampOpen {const int p=[self lampPort];return p>=0&&lamp_sky(p,weather)>0&&lamp_hour([self hourDrawn]);}
-(void)notch {                                             // 手还划着
    auto &l=lock97;const int p=[self lampPort];if(p<0){l.port=-1;return;}const double h=[self hourDrawn];const int k=int(h*2);
    const bool t=lamp_hour(h),s=lamp_sky(p,weather)>0;if(p!=l.port){l.port=p;l.step=k;l.open=false;l.time=t&&hand.kind==2;l.sky=s&&hand.kind==3;}     // 本来就对着的那一样不响
    if((t&&!l.time)||(s&&!l.sky))[self clack:CLACK_CLICK];else if(k!=l.step)[self clack:CLACK_TICK];
    l.step=k;l.time=t;l.sky=s;if(!t||!s)l.open=false;
}
-(void)latch {                                             // 松手：差不到半个钟头就替他拨正
    if([self lampPort]<0)return;auto &l=lock97;const double off=[self hourDrawn]-LAMP_FROM;if(hand.kind==3&&fabs(off)<.5&&off<.02)[self drawHours:.05-off];
    if((hand.kind==2||hand.kind==3)&&[self lampOpen]&&!l.open){l.open=true;[self clack:CLACK_OPEN];}
}
-(void)bearLamp {                                          // 上岸：把暗号带给内核；从岸上回来天就亮了
    const BOOL on=[self lampOpen];coreAir.lamp=on?sea->nav.last+1:0;if(on){std::lock_guard<std::recursive_mutex> gate(sceneGate);sea->hour=fmodf(sea->hour+5,24);lock97.open=false;}
}
-(void)lampGlow {                                          // 每帧：岸上那点灯
    auto &l=lock97;std::lock_guard<std::recursive_mutex> gate(sceneGate);const BOOL on=[self lampOpen]&&!townTask&&!hud->chart&&!hud->menu&&!hud->told;if(sea)sea->dayRests=l.open&&[self lampOpen];if(hud->lamp!=on){hud->lamp=on;hud.needsDisplay=YES;if(sea&&getenv("STREAM_LOG"))fprintf(stderr,"LAMP %d hour=%.2f sky=%d event=%x\n",on,[self hourDrawn],weather,duty.state);}
    if(!on){if(![self lampOpen])l.shown=false;if(l.glow)l.glow.hidden=YES;return;}
    if(!l.glow){
        CAGradientLayer *g=[CAGradientLayer layer];g.type=kCAGradientLayerRadial;g.startPoint=CGPointMake(.5,.5);g.endPoint=CGPointMake(1,1);g.bounds=CGRectMake(0,0,64,64);g.compositingFilter=nil;
        auto c=[](double r,double q,double b,double a){return (__bridge id)CGColorCreateSRGB(r,q,b,a);};g.colors=@[c(1,.93,.72,1),c(1,.74,.34,.75),c(1,.55,.18,.2),c(1,.45,.1,0)];g.locations=@[@0,@.08,@.35,@1];
        CAKeyframeAnimation *a=[CAKeyframeAnimation animationWithKeyPath:@"opacity"];a.values=@[@.85,@1,@.78,@.95,@.7,@.92,@.85];a.duration=2.3;a.repeatCount=HUGE_VALF;[g addAnimation:a forKey:@"wick"];l.glow=g;[self.layer insertSublayer:g below:hud.layer];
    }
    // 灯在城边那一处岸上。船头背着城的时候它在画面外（内测 某位玩家 就没看见）：亮起来、手也松开了，镜头转过去一回，和来了白鲸、龙卷风一样；视线锁着的、玩家自己又转开的，不再动
    auto &n=sea->nav;const auto &port=n.sea.ports[[self lampPort]];const auto shore=passage::rel(port.town,port.road);const passage::V lit=port.road+shore*(min(LAMP_SHORE,shore.len())/max(1.,shore.len()));
    const CGPoint a=[self spot:lit];const NSSize z=self.sheet;const double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);
    if(!l.shown&&!hand.kind&&!duty.up){l.shown=true;if((a.x<90||a.x>z.width-90)&&!n.berthed&&!n.cameraRig.still()){const double to=passage::delta(passage::rel(lit,n.pos).angle()+M_PI_2,n.view);n.cameraRig.glance(n.view+to+(to<0?.42:-.42));}}
    [CATransaction begin];[CATransaction setDisableActions:YES];l.glow.hidden=a.x<0;if(static const bool tell=getenv("STREAM_LOG");tell)if(static int beat;++beat%60==0)fprintf(stderr,"GLOW %.0f %.0f\n",a.x,a.y);l.glow.position=CGPointMake(a.x*fit,self.bounds.size.height-a.y*fit);[CATransaction commit];
}
