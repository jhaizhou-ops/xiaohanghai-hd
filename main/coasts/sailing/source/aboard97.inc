// 海战接到航行的窗口里：同一片海、同一段岸，在已经出海的窗口上打。敌船还远时就在后台造好。
static __weak BattleView *stage97=nil;
@interface BattleView(Hosted)
-(void)host97:(Sea*)built weather:(int)w over:(void(^)(int))done;
-(void)state97:(Parting97*)out;
-(int)hear97:(float)level;
-(Sea*)war97;-(void)say97:(NSString*)s;
-(void)retire97:(Then120)then;
+(void)sink97:(Sea*)old then:(Then120)then;
@end
@implementation BattleView(Hosted)
-(void)host97:(Sea*)built weather:(int)w over:(void(^)(int))done{
   home97=[done copy];weather=w;
   [self prepareVoyage:built];
}
-(void)state97:(Parting97*)out{if(sea)*out=sea->parting97();out->hush=mute50;}
-(Sea*)war97{return sea;}
-(void)say97:(NSString*)s{[fray tell:s];}
-(int)hear97:(float)level{shellLoud=level;if(engine53&&engine53.mainMixerNode.outputVolume!=level)engine53.mainMixerNode.outputVolume=level;return (mute50?1:0)|(sea&&sea->fight->result?2:0);}
// 屏上留住最后一格（图层自己攥着），后面的海拆掉。显卡手上可能还有几张没画完，等它画完再拆
-(void)retire97:(Then120)then{if(@available(macOS 14.0,*)){[displayClock invalidate];displayClock=nil;}stage105.halt();fray->sea=nullptr;Sea *old=sea;sea=nullptr;[BattleView sink97:old then:then];}
+(void)sink97:(Sea*)old then:(Then120)then{
   dispatch_async(dispatch_get_global_queue(then?QOS_CLASS_USER_INTERACTIVE:QOS_CLASS_UTILITY,0),^{
      if(old)@autoreleasepool{
         old->scrap();                                       // 画布不等驱动慢慢清，画完当场还
         Cmd last=[old->queue commandBuffer];[last commit];[last waitUntilCompleted];
         delete old->fight;delete old;
      }
      if(then)then();
   });
}
@end
// Built ahead, while the enemy is still a sail on the horizon. Main thread only.
// 一回只造一场。造着的那场作废了（炮台那场没造完，船队先到了）、又要另一场，就记在 next 里，手上这场一完接着造：
// 从前这一声请求没人记，造完发现作废就扔，接战那边一直等下去，画面停死（2026-12-29 内测 某位玩家，赫德拉姆长崎那一仗）
static struct Slip97{Sea *sea=nullptr;bool building=false,again=false,plain=false;unsigned want=0,job=0,mind=0,forced=0;std::vector<unsigned> crew;void (^then)(void)=nil;Meeting97 (^ask)(void)=nil;Meeting97 next;} slip97;
static std::atomic<int> step97{0};static std::atomic<double> stepAt97{0};      // 后台造到第几步、几时到的这一步
static const char *const steps97[]={"还没起头","等别处造完","开海面","摆船","画头一张","画第二张","等显卡画完","交回来"};
static std::vector<unsigned> crew97(const Meeting97 &m){
   std::vector<unsigned> v{unsigned(m.friends),unsigned(m.enemies),unsigned(m.weather),unsigned(m.beast),unsigned(m.fort),unsigned(m.allies)};
   for(int k=0;k<2+m.friends+m.enemies;k++)v.push_back(m.ship[k].code);
   return v;
}
void battle97Drop(){
   slip97.want++;slip97.then=nil;slip97.ask=nil;slip97.again=false;slip97.crew.clear();
   if(Sea *old=slip97.sea){slip97.sea=nullptr;[BattleView sink97:old then:nil];}
}
void battle97Prepare(const Meeting97 *from){
   const Meeting97 m=*from;auto crew=crew97(m);
   if(slip97.building){if(slip97.crew.empty())slip97.next=m,slip97.again=true;return;}      // crew 空着：手上那场已经作废
   if(slip97.sea&&slip97.crew==crew)return;
   battle97Drop();slip97.crew=crew;slip97.building=true;const unsigned ticket=slip97.want,job=++slip97.job;const bool plain=slip97.plain;
   auto at97=[job](int k){dispatch_async(dispatch_get_main_queue(),^{if(job==slip97.job)step97=k,stepAt97=CACurrentMediaTime();});};at97(0);
   char at[120];snprintf(at,sizeof(at),"%.4f,%.4f,%.6f,%.6f",m.x,m.y,m.view,m.course);
   const Sea::Env105 want{{"SEA_DUEL","1"},{"STEADY","1"},{"SHIP_CODE",std::to_string(m.ship[0].code)},{"ENEMY_CODE",std::to_string(m.ship[1].code)},{"HOUR",std::to_string(m.hour)},{"DAY_CYCLE",std::nullopt},{"SEA",std::to_string(m.weather+1)},{"AT97",at},{"DEST",std::nullopt},{"DUEL_DEMO",m.demo?std::optional<std::string>("1"):std::nullopt}};
   const simd_int2 size=Sea::shown;
   // A pool thread's stack is too small for a battle's reset.
   NSThread *yard=[[NSThread alloc] initWithBlock:^{@autoreleasepool{
      at97(1);Away::Job busy;Sea::Build105 one(want,plain);double began=CACurrentMediaTime();at97(2);
      if(static const char *const lag=getenv("LAG97");lag&&!plain)usleep(useconds_t(atof(lag)*1e6));      // 走查：装作造得慢
      Sea *built;@autoreleasepool{Sea::rehearse120=true;built=new Sea(size.x/4,size.y/4);Sea::rehearse120=false;}                 // 热身用小画布就够，开打时照窗口重开
      // One tick and one picture now, unseen: the first ever use of the
      // battle's shaders takes the driver seconds, and must not hold up the start.
      at97(3);built->dry120=true;built->meet97(m);built->startDuel();
      if(!plain){
      at97(4);@autoreleasepool{built->draw(m.weather,-3,1.f/15,0,nil,nil,nil,true);}
      Tex pane=built->make(built->W,built->H,MTLPixelFormatBGRA8Unorm);
      at97(5);Cmd first=built->draw(m.weather,-3.f+1.f/15,1.f/15,1,pane);at97(6);[first waitUntilCompleted];pane=nil;}
      built->rest();built->dry120=false;at97(7);
      if(getenv("STREAM_LOG"))fprintf(stderr,"BATTLE97 built %.2f s\n",CACurrentMediaTime()-began);
      Away::home(^{
         const bool mine=job==slip97.job;if(mine)slip97.building=false;
         if(ticket!=slip97.want||!mine){
            [BattleView sink97:built then:nil];
            if(mine&&slip97.again){slip97.again=false;auto go=slip97.then;auto ask=slip97.ask;const Meeting97 m=slip97.next;fprintf(stderr,"[备战] 造好的那场用不上了，接着造要打的%s\n",go?"，已经接战等着":"");battle97Prepare(&m);slip97.then=go;slip97.ask=ask;}
            return;
         }
         slip97.sea=built;
         if(auto go=slip97.then){slip97.then=nil;slip97.ask=nil;go();}
      });
   }}];
   yard.stackSize=8<<20;yard.qualityOfService=NSQualityOfServiceUserInitiated;[yard start];
}
void battle97Names(int mine,const char *me,int theirs,const char *them,const char *fort){
   frayNames={};frayNames.bust[0]=mine;frayNames.bust[1]=theirs;strlcpy(frayNames.who[0],me,48);strlcpy(frayNames.who[1],them,48);strlcpy(frayNames.fort,fort,48);
}
void (^battle97Deck)(void)=nil;
void battle97Lay(NSView *sheet){
   BattleView *b=stage97;if(!b)return;
#if TARGET_OS_IPHONE
   if(sheet)[sheet.superview insertSubview:b belowSubview:sheet];else [b.superview addSubview:b];
#else
   if(sheet)[sheet.superview addSubview:b positioned:NSWindowBelow relativeTo:sheet];else [b.superview addSubview:b positioned:NSWindowAbove relativeTo:nil];
#endif
   if(!sheet)[b.window makeFirstResponder:b];
}
Sea *battle97Sea(){BattleView *b=stage97;return b?[b war97]:nullptr;}
void battle97Say(NSString *s){BattleView *b=stage97;if(b)[b say97:s];}
bool battle97Late(){return slip97.then!=nil;}
// 接战以后等着的这段一直有人看着，不许没完没了。没人在造就当场补造；同一步八秒没动静（核显平常整场才造一两秒），不排练、另造一场直接开打
static void mind97(unsigned mind){
   dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
      if(!slip97.then||mind!=slip97.mind)return;
      static double seen=0;const double now=CACurrentMediaTime();if(now-seen>5||Away::one().off())stepAt97=now;seen=now;      // 刚开始看，或者人切走过：从现在重新数
      const double still=CACurrentMediaTime()-stepAt97;const bool stuck=slip97.building&&slip97.forced<2&&still>(getenv("STUCK97")?atof(getenv("STUCK97")):step97==1?40:8);      // 等别处造完的那一步多等些：那边造着的是另一片海，环境不能抢
      static double said=0;if(slip97.building&&still>4&&CACurrentMediaTime()-said>4)said=CACurrentMediaTime(),fprintf(stderr,"[备战] 接战了还在等：%s，这一步 %.0f 秒了\n",steps97[step97.load()&7],still);
      if((!slip97.building&&!slip97.sea)||stuck){
         fprintf(stderr,stuck?"[RED] [备战] 卡在“%s”，不等了，不排练另造一场\n":"[RED] [备战] 等着开打，却没人在造（%s），补造\n",steps97[step97.load()&7]);
         auto go=slip97.then;auto ask=slip97.ask;const Meeting97 m=ask();if(stuck)slip97.building=false,slip97.plain=true,slip97.forced++;
         battle97Prepare(&m);slip97.plain=false;slip97.then=go;slip97.ask=ask;
      }
      mind97(mind);
   });
}
int battle97Hear(float level){return stage97?[stage97 hear97:level]:0;}
void battle97Open(NSWindow *win,Meeting97(^start)(void),void(^ready)(void),void(^over)(const Parting97*,Curtain120)){
   void (^go)(void)=^{
      Sea *built=slip97.sea;slip97.sea=nullptr;slip97.crew.clear();
      const Meeting97 m=start();NSView *under=win.contentView;
      double began=CACurrentMediaTime();
      built->meet97(m);
      const simd_int2 full=Sea::canvas(under),c=Sea::opening(full.x,full.y,true);built->wake(c.x,c.y);
      BattleView *view=[[BattleView alloc] initWithFrame:under.bounds device:built->dev];
      view.colorPixelFormat=MTLPixelFormatBGRA8Unorm;view.preferredFramesPerSecond=60;
      view.paused=YES;
      view.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
      CAMetalLayer *layer=(CAMetalLayer*)view.layer;
      layer.backgroundColor=NSColor.blackColor.CGColor;
      layer.maximumDrawableCount=win.screen.maximumFramesPerSecond>=120&&!getenv("SAIL_LOCK_60")?3:2;
      view.alphaValue=0;
      [under addSubview:view];stage97=view;
      __block id watch=nil;
      [view host97:built weather:m.weather over:^(int result){
         if(watch)[NSNotificationCenter.defaultCenter removeObserver:watch];watch=nil;
         BattleView *gone=stage97;Parting97 last{};[gone state97:&last];last.result=result;if(built->beastMet)last.shot=built->framedOut89();else if(built->siege97())last.shot=built->framedOut89(1944,672);
         __block BOOL let=NO;
         over(&last,{^(NSView *hud){
#if TARGET_OS_IPHONE
            [hud.superview insertSubview:gone belowSubview:hud];                          // 手机上窗口最外面那层不是航行的视图，要插进仪表自己那一层才算数
#else
            [hud.superview addSubview:gone positioned:NSWindowBelow relativeTo:hud];
#endif
         },^(Then120 then){if(let)return;let=YES;[gone retire97:then];},^{
            [NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=.3;gone.animator.alphaValue=0;} completionHandler:^{[gone removeFromSuperview];}];
         }});
      }];
      // 不挑是谁发的：手机上这是“程序回到前台”，由程序发，不是窗口发；只认窗口就永远收不到，在后台停下的画面钟没人再开
      watch=[NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidChangeOcclusionStateNotification object:nil queue:nil usingBlock:^(NSNotification*){[stage97 updateSailingActivity];}];
      [win makeFirstResponder:view];
      if(@available(macOS 14.0,*))[view startClock:layer];
      if(getenv("STREAM_LOG"))fprintf(stderr,"BATTLE97 opened %.2f s\n",CACurrentMediaTime()-began);
      // Same sea, same wind, same place on the screen: let one melt into
      // the other instead of cutting.
      [NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=.8;view.animator.alphaValue=1;} completionHandler:^{Away::home(^{ready();sv_tidy();});}];
   };
   if(slip97.sea)go();
   else{
      if(!slip97.building||(slip97.crew.empty()&&!slip97.again)){Meeting97 m=start();battle97Prepare(&m);}
      slip97.then=go;slip97.ask=[start copy];slip97.forced=0;mind97(++slip97.mind);
   }
}
