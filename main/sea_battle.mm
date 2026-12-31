// 单独出海、单独打一场，和航行里的海战：窗口、按键、离线出帧
#include "sea.h"
static void check(Cmd cb){
 [cb waitUntilCompleted];if(cb.error){NSLog(@"%@",cb.error);exit(2);}
}
#include "pcm56.h"
#include "stage105.inc"
#include "frayhud.inc"
// 非有不可的素材三回都没读出来（sea.h 的 packed）：硬画不下去。等手上这一拍画完、画面的锁放开了，存档、跟玩家说、退。goods_say 由各平台的外壳给；没给的是离屏出图那些程序，照旧当场停
std::atomic<bool> goodsLost{false};void (*goods_say)();
void goods_lost(const char *what){fprintf(stderr,"[RED] [读盘] 少了它画不下去：%s\n",what);fflush(stderr);if(!goods_say)abort();if(goodsLost.exchange(true))return;
 dispatch_async(dispatch_get_main_queue(),^{[NSNotificationCenter.defaultCenter postNotificationName:@"备份前存盘" object:nil];fprintf(stderr,"[读盘] 存过档了，跟玩家说\n");goods_say();});}
// 着色器库：读不出来一样重读三回，再不成说人话退
id<MTLLibrary> goods_lib(id<MTLDevice> dev,NSString *path){for(int go=1;;go++){NSError *e=nil;const char *at=path.UTF8String;id<MTLLibrary> lib=pack_feign(at)?nil:[dev newLibraryWithURL:[NSURL fileURLWithPath:path] error:&e];if(lib){if(go>1)pack_tell(at,go,nullptr,0);return lib;}pack_tell(at,go,e?e.localizedDescription.UTF8String:"开着色器库",int(e.code));if(go==3)goods_halt(at);usleep(200000);}}
#ifdef VOYAGE97
static const bool atlasLost=[]{passage::lost=goods_halt;passage::feign=pack_feign;return true;}();
#endif
// 海还没造好就缺了东西，没有能顶一下的：就停在这儿等那边说完退。造海在后台的不碍主线程；主线程自己造的（刚打开游戏）没有档要存，当场说
void goods_halt(const char *what){if(!NSThread.isMainThread||!goods_say||goodsLost)goods_lost(what);else{goodsLost=true;fprintf(stderr,"[RED] [读盘] 少了它造不成海：%s\n",what);goods_say();
#ifndef PORT_GAME
  for(;;)[NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:1]];
#endif
 }for(;;)usleep(200000);}
int battleShots(int argc,char **argv){@autoreleasepool{      // 离线出帧：单独出海、单独打一场
 if(argc<6){fprintf(stderr,"usage: ocean [raw|test] rig(1-5) width[xheight] frames fps [start time]\n");return 1;}
 int s=atoi(argv[2])-1,w=atoi(argv[3]),h=strchr(argv[3],'x')?atoi(strchr(argv[3],'x')+1):w*9/16,n=atoi(argv[4]),fps=atoi(argv[5]);
 if(s<0||s>=5||w<320||w%4||fps<1||n<1)return 1;
 float start=argc>6?atof(argv[6]):0;
 bool raw=strcmp(argv[1],"raw")==0;
 const auto kept=std::make_unique<Sea>(w,h);Sea &sea=*kept;      // 太大，不放栈上
 if(getenv("SHOWN_H"))sea.tall123=float(atof(getenv("SHOWN_H")))/h;      // 离屏出画小了的那一档：上屏有多高，远近细节照它判
 if(sea.duel&&Sea::pace85%fps){fprintf(stderr,"海战每秒固定 %d 拍，帧率须能整除它\n",Sea::pace85);return 1;}
 const int beats=sea.duel?Sea::pace85/fps:1,turns=sea.duel?Sea::turns85(beats):1;const double span=1./(double(fps)*turns);sea.probe34=sea.duel&&!raw&&getenv("NAVAL_PROBE");
 // 跳段：NAVAL_SKIP=格数，或者 NAVAL_SKIP=solo——跳到两条旗舰快贴上才开始录，一贴上就单挑，格数从单挑那一刻算起。船速、骰子怎么改都录得到
 const bool await105=sea.duel&&raw&&getenv("NAVAL_SKIP")&&!strcmp(getenv("NAVAL_SKIP"),"solo");sea.skip34=await105?~0u>>1:sea.duel&&raw?turns*Sea::option34("NAVAL_SKIP",0,n-1):0;unsigned lead34=sea.skip34;
 const int film105=n;bool met105k=false;if(await105)n=180*fps;Reel56 reel;reel.open(sea.duel&&raw);
 sea.rig=s;
 if(!getenv("RIG_06")&&!getenv("SHIP_CODE")&&!getenv("LATINA_ENDS"))
    sea.locker.item[0][Yard::key(0)]=Yard::legacyGalleon(s);
 if(getenv("GUN"))sea.gunOverride=clamp(atoi(getenv("GUN")),0,5); s=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;
 if(getenv("GUN")&&sea.caravel>=2)sea.pickedGun[sea.caravel]=sea.gunOverride;
 if(getenv("PLATE"))sea.armorOverride=clamp(atoi(getenv("PLATE")),0,2);
 if(getenv("BANKS"))sea.banksOverride=clamp(atoi(getenv("BANKS")),0,15);
 if(getenv("WIND")){sea.wind=atof(getenv("WIND"));sea.customWind=true;}
 if(getenv("YAW"))sea.yaw=atof(getenv("YAW"));
 if(getenv("SHOT"))sea.shot=atoi(getenv("SHOT"));
 sea.runup=getenv("RUNUP")!=nullptr;sea.veer=getenv("VEER")!=nullptr;sea.helm=getenv("COURSE")!=nullptr;sea.ramp=getenv("RAMP")!=nullptr;sea.inspect=getenv("DOCK")!=nullptr;
 if(getenv("FLEET")){sea.count=atoi(getenv("FLEET"))==3?2:4;sea.practice=getenv("DRILL")!=nullptr;}
 if(getenv("FLEET_TURN") && sea.count){
    sea.turn46=true;sea.helm=sea.practice=false;
    sea.side46=atof(getenv("FLEET_TURN"))<0?-1.f:1.f;
 }
#ifdef VOYAGE97
 if(sea.duel){Meeting97 m;if(Sea::file97("MEET97",m,false)){sea.meet97(m);s=m.weather;}sea.startDuel();}
#else
 if(sea.duel)sea.startDuel();
#endif
 if(getenv("THROTTLE"))sea.throttle=clamp(float(atof(getenv("THROTTLE"))),0.f,1.4f);
 sea.spin=getenv("SPIN")!=nullptr; Tex out=sea.make(w,h,MTLPixelFormatBGRA8Unorm);
 size_t size=w*h*4; Buf buf[3];vector<Cmd> q[3];
 if(raw)for(auto& b:buf)b=[sea.dev newBufferWithLength:size options:MTLResourceStorageModeShared];
 for(int a=0;a<45;a++){@autoreleasepool{auto c=sea.draw(s,start+(a-45)*.066667f,.066667f,a,out,nil,nil,a<40);if(a==44)check(c);}}
 vector<double> ms;auto begin=chrono::steady_clock::now();Stage105 solo;int k105=0;
 CGContextRef hud[3]{};if(raw&&sea.duel&&getenv("RAW_HUD"))for(auto &c:hud)c=CGBitmapContextCreate(NULL,w,h,8,w*4,CGColorSpaceCreateWithName(kCGColorSpaceSRGB),(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
 for(int i=0;i<n+3;i++){@autoreleasepool{
    int j=i%3;
    if(i>=3){double busy=0;for(auto c:q[j]){check(c);busy+=(c.GPUEndTime-c.GPUStartTime)*1000;}ms.push_back(busy);q[j].clear();
      if(hud[j]&&unsigned(i-3)*turns>=lead34){auto a=(const uint8_t*)CGBitmapContextGetData(hud[j]);auto b=(uint8_t*)buf[j].contents;dispatch_apply(h,dispatch_get_global_queue(0,0),^(size_t y){for(size_t x=y*w*4;x<(y+1)*w*4;x+=4)if(int k=255-a[x+3];k<255)for(int i=0;i<3;i++)b[x+i]=uint8_t(min(255,a[x+i]+(b[x+i]*k+127)/255));});}
      if(raw&&unsigned(i-3)*turns>=lead34&&fwrite(buf[j].contents,1,size,stdout)!=size)return 3;}
    if(await105&&i<n&&lead34==~0u>>1&&sea.fight->dist>0&&sea.fight->dist<34){lead34=i*turns;sea.skip34=0;}
    if(await105&&!met105k&&i<n&&sea.fight->solo105.called){met105k=true;if(lead34==~0u>>1){lead34=i*turns;sea.skip34=0;}n=min(n,i+film105);}
    sea.weave116(double(i)/fps);
    if(i<n&&sea.duel){                                     // 单挑也照出：一格一格走，不等钟
      sea.frame105=k105+45;sea.time105=start+float(k105*span);solo.quiet=true;
      if(solo.watch(sea)||!solo.over()){sea.skip34=sea.skip34>unsigned(turns)?sea.skip34-turns:0;q[j].push_back(nil);q[j].clear();shoot105(solo,sea,s,1./fps,out,raw?buf[j]:nil,reel);if(hud[j]&&unsigned(i)*turns>=lead34)[FrayHUD paint:sea solo:solo.over()?nullptr:&solo on:hud[j] width:w];continue;}
    }
    if(i<n)for(int b=0;b<turns;b++){const int k=k105++;
      bool show=b+1==turns;
      q[j].push_back(sea.draw(s,start+float(k*span),float(span),k+45,out,raw&&show?buf[j]:nil,nil,!show));reel.push(sea,k*span,(k+1)*span);
    }
    if(i<n&&hud[j]&&unsigned(i)*turns>=lead34)[FrayHUD paint:sea solo:nullptr on:hud[j] width:w];
 }}
#ifdef VOYAGE97
 if(sea.duel){auto q=sea.parting97();Sea::file97("PART97_OUT",q,true);}
#endif
 if(await105&&!met105k)fprintf(stderr,"NAVAL_SKIP=solo：三分钟里没打成单挑（旗舰没贴上，或者有一方命不够）\n");
 double dt=chrono::duration<double>(chrono::steady_clock::now()-begin).count();
 if(auto file=getenv("FRAY_OUT");file&&sea.duel)[FrayHUD still:sea to:@(file)];
 if(sea.leverResult34){auto a=(int*)sea.leverResult34.contents;auto t=min_element(a,a+n*turns)-a;fprintf(stderr,"LEVER34 %ld %.5f\n",long(t),a[t]*.00001);}
 sort(ms.begin(),ms.end());
 fprintf(stderr,"%s %s scene=%d %dx%d %d frames GPU_ms p50=%.3f p95=%.3f p99=%.3f max=%.3f wall_s=%.2f fps=%.2f\n",sea.dev.name.UTF8String,argv[1],s+1,w,h,n,ms[n/2],ms[int(n*.95)],ms[int(n*.99)],ms.back(),dt,n/dt);
 return 0;
}}
@interface BattleView:MTKView<MTKViewDelegate,NSWindowDelegate>{
  Sea* sea;
  int state,weather;
  float time;
  double last,stepRemainder,previousStep60,owed85;
  unsigned beat85;
  std::atomic<uint64_t> deliveryCounts63;
  Delivery63 delivery63;
  unsigned frame;
  BOOL frozen;
  id sailingActivity;
  bool lowLatency64;
  AVAudioEngine *engine53;
  std::shared_ptr<Mixer56> mixer53;
  Stage56 stage56;
  BOOL mute50; unsigned previousRig[seats97][4]; unsigned editingRig;
  CAMetalDisplayLink *displayClock API_AVAILABLE(macos(14.0));
  BOOL resting126;                                          // 上一格世界是停着的
  BOOL left120;                                             // 已经交班给航行，只等淡出
  void (^home97)(int); // set when a voyage has opened this battle
  FrayHUD *fray;
  Stage105 stage105; // 旗舰单挑上屏

}
@end
@interface BattleView(Pad)-(BOOL)padDuel;-(void)padHit:(uint64_t)b;@end
static __weak BattleView *padBattle;
static void padFight(const HandPad *p){                     // 主线程上来。开机就登记着，进场时按着没放的钮不算新按的
  static uint64_t was;static bool flung;BattleView *v=padBattle;const bool mine=v&&v.window.firstResponder==v;{std::lock_guard<std::mutex> l(padGate);padStick=mine?*p:HandPad{};}
  uint64_t d=p->down;if(mine&&[v padDuel]){const float far=hypotf(p->lx,p->ly);flung=far>(flung?.4f:.65f);if(flung)d|=fabsf(p->ly)>fabsf(p->lx)?p->ly>0?PAD_UP:PAD_DOWN:p->lx<0?PAD_LEFT:PAD_RIGHT;}
  const uint64_t hit=d&~was;was=d;if(mine&&hit)[v padHit:hit];
}
static const bool padReady=(hand_pad_to(padFight),true);
@implementation BattleView
#include "fill.inc"
#include "yardMenu.inc"
#include "chart.inc"
#include "sounds56.inc"
-(BOOL)acceptsFirstResponder{return YES;}
STAGE_TOUCH
// 手柄：在 app/input.m 听。单挑、群战里十字键（或拨一下左杆）出招，A 点刀、放斩、翻过收场页，X 自动，RB 两倍速，Y 跳过；别的归界面那一层（frayhud.inc）
-(BOOL)becomeFirstResponder{padBattle=self;hand_listen();hand_again();return [super becomeFirstResponder];}
-(BOOL)padDuel{return !stage105.over();}
-(void)padHit:(uint64_t)b{
  if(!stage105.over()){
    const unichar c=b&PAD_UP?0xF700:b&PAD_DOWN?0xF701:b&PAD_LEFT?0xF702:b&PAD_RIGHT?0xF703:b&(PAD_A|PAD_B)?'\r':b&PAD_X?'n':b&PAD_R?'2':b&PAD_Y?'3':0;if(c)stage105.press([NSString stringWithCharacters:&c length:1]);return;}
  [fray padHit:b];
}
// 鼠标右键：点一下只收设置页和图解，打着、单挑着不动；按住拖是转视角
-(void)stageTurn:(NSPoint)by first:(BOOL)on{if(stage105.over()&&fray)[fray turn:by first:on];}
-(void)stageBack{if(stage105.over()&&fray&&(fray->menu||fray->plate))[fray key:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\033" charactersIgnoringModifiers:@"\033" isARepeat:NO keyCode:53]];}
-(void)keyUp:(NSEvent*)ev{if((ev.keyCode==123||ev.keyCode==124)&&fray)[fray turnUp:ev.keyCode==123?-1:1];}
-(BOOL)resignFirstResponder{if(fray)[fray turnUp:0];return [super resignFirstResponder];}      // 切走、翻开别的一页，抬手收不到
-(void)keyDown:(NSEvent*)ev{
  if(!stage105.over()){                       // 单挑
    if(ev.isARepeat)return;NSString *k=ev.charactersIgnoringModifiers.lowercaseString;stage105.press(k);
    if([k isEqualToString:@"m"])mute50=!mute50;else if([k isEqualToString:@"f"])display_full_set(-1);return;
  }
  if(fray&&[fray key:ev])return;
  if(ev.keyCode==53&&!fray){if(!home97)[NSApp terminate:nil];return;}
  NSString* str=ev.charactersIgnoringModifiers;
  if(sea && sea->duel){
    auto &g=*sea->fight;
    NSString *key=str.lowercaseString;
    if([key isEqualToString:@"m"]&&!ev.isARepeat){
      mute50=!mute50;
      if(mute50&&mixer53)mixer53->stop();
    }else if(home97&&g.result&&g.finish>2.f&&(ev.keyCode==36||ev.keyCode==76)){[self leave97];return;
    }else if([key isEqualToString:@"r"]){
      if(home97)return;
      if(mixer53)mixer53->stop();
      stage56=Stage56{};
      sea->startDuel();sea->open111();sea->hold111(false);self->time=0;frame=0;last=0;frozen=NO;
      sea->elapsedVoyage=sea->clockBias=0;sea->showDemo=false;
    }else if([key isEqualToString:@"p"]||[key isEqualToString:@" "]){if(home97&&g.result){if(g.finish>2.f&&!ev.isARepeat)[self leave97];}else if(!ev.isARepeat){sea->hold111(!sea->held111);if(sea->held111)frozen=YES;
        if(sea->held111&&mixer53)mixer53->stop();}}
    else if([key isEqualToString:@"f"]){display_full_set(-1);}
    else if([key isEqualToString:@"h"]){sea->battleHUD=!sea->battleHUD;}
#ifdef VOYAGE97
    else if([key isEqualToString:@"c"]){if(!ev.isARepeat){passage::FollowCamera::roam=!passage::FollowCamera::roam;if(!getenv("WORLD_TEST"))option_set(OPTION_VIEW_FREE,passage::FollowCamera::roam);if(fray)[fray sayView];}}
#endif
    else if([key isEqualToString:@"z"]||([key isEqualToString:@"x"]&&!sea->held111)){if(!ev.isARepeat)[fray moorFlip];}      // 停船、开船，同航行。Z 布阵、暂停时也行；X 那时是换先打谁
    else if(!g.result&&([@[@"q",@"e",@"t"] containsObject:key]||ev.keyCode==125||ev.keyCode==126)){      // 调帆，暂停时也行
       if(([key isEqualToString:@"q"]||[key isEqualToString:@"e"]))[fray trimBy:[key isEqualToString:@"q"]?4:-4];      // 原版的 L、R，一下 4/256 圈
       else if([key isEqualToString:@"t"]){if(!ev.isARepeat)[fray trimFlip];}
       else if(ev.keyCode==126&&g.moor127){if(!ev.isARepeat)[fray moorFlip];}
       else if((ev.keyCode==125||ev.keyCode==126)){if(!ev.isARepeat)sea->throttle=ev.keyCode==126?(sea->throttle<.1f?.5f:1.f):(sea->throttle>.75f?.5f:0.f);[fray saySail];}      // 原版只有全帆、半帆、收帆
    }
    else if(!g.result&&!frozen){
       if(ev.keyCode==123||ev.keyCode==124){
         sea->yaw=sea->heading+clamp(remainderf(sea->yaw-sea->heading,6.2831853f)+(ev.keyCode==123?.12f:-.12f),-1.32f,1.32f);
       }
    }
    return;
  }
  if([str isEqualToString:@" "]){frozen=!frozen;return;}
  if([str isEqualToString:@"f"]){display_full_set(-1);return;}
  if([str isEqualToString:@"r"]){time=0;frame=0;if(sea)sea->passage68.manual=sea->passage68.fast=false;if(sea)sea->elapsedVoyage=sea->clockBias=sea->signalTime46=0;return;}
  if(!sea)return;
  if((ev.keyCode==123||ev.keyCode==124) && (ev.modifierFlags&NSEventModifierFlagShift)){
     [self selectStandard:(Muster::catalogue[sea->caravel]+(ev.keyCode==124?1:33))%34];
     return;
  }
  if((ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"s"]){
    bool fresh=sea->count!=4;
    if(fresh){sea->count=4;sea->shot=0;time=0;frame=0;}
    sea->side46=sea->turn46?-sea->side46:1.f;
    sea->signalTime46=time;
    if(frame)sea->yaw=sea->heading;
    sea->spin=sea->helm=sea->practice=sea->closeRanks=sea->runup=sea->showLines=sea->cut=false;
    sea->turn46=true;sea->manualWheel46=false;
    self.window.subtitle=@"编队改向 · Shift S 反向转舵 · Shift V 运镜 · Shift C 跟航";
    return;
  }
  if((ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"v"] && sea->count==4){
    sea->shot=sea->shot==21?0:21;
    self.window.subtitle=sea->shot==21?@"旗舰与护航 · Shift V 回全景":@"全队视角 · Shift V 连续运镜";
    return;
  }
  if(ev.keyCode==123||ev.keyCode==124){
    sea->takeHelm46();
    if(sea->count){sea->manualWheel46=true;sea->practice=false;}
  }
  if([@[@"m",@"s",@"x",@"d",@"l",@"a",@"y",@"z",@"k",@"j",@"8",@"\t"] containsObject:str]){
    sea->takeHelm46();sea->manualWheel46=false;
  }
  if(sea->caravel==Chart::slot[11] && [str isEqualToString:@"j"]){
     sea->alternate=!sea->alternate;[self selectStandard:11];return;
  }
  if(ev.keyCode==123 || ev.keyCode==124){
    if(sea->spin){sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
    sea->spin=sea->helm=false;sea->yaw+=ev.keyCode==123?-.23f:.23f;
  }
  if(ev.keyCode==126||ev.keyCode==125){
    if(sea->spin){sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
    sea->runup=false;sea->spin=false;sea->throttle=clamp(sea->throttle+(ev.keyCode==126?.25f:-.25f),0.f,1.25f);
    self.window.subtitle=[NSString stringWithFormat:@"航速档位 %.0f%%",sea->throttle*100];
  }
  auto &book=sea->book();
  auto &load=book.input;
  if([str isEqualToString:@"\t"]){
    sea->cut=!(sea->cut&&sea->showLines);sea->showLines=sea->cut;sea->count=0;sea->shot=3;
    sea->spin=sea->helm=false;sea->showLoad=true;time=0;frame=0;return;
  }
  if([str isEqualToString:@"/"] || [str isEqualToString:@";"] || [str isEqualToString:@"'"] || [str isEqualToString:@"\\"]){
    if([str isEqualToString:@"/"])load.trade=load.trade>=.999f?0.f:min(1.f,load.trade+.25f);
    if([str isEqualToString:@";"])load.food=load.water=load.water>=.999f?0.f:min(1.f,load.water+.25f);
    if([str isEqualToString:@"'"])load.bias=load.bias>.5f?-1.f:load.bias<-.5f?0.f:1.f;
    if([str isEqualToString:@"\\"]){
        auto &spec=shipPlan[sea->caravel];
        int maxRooms=min(4,spec.batteries+spec.trade+spec.supplies+spec.marines-book.rooms.guns-1);
        load.marines=(book.rooms.quarters+1)%(maxRooms+1);
    }
    sea->showLoad=true;return;
  }
  if(Plating::forged(sea->caravel)&&!sea->count&&(ev.modifierFlags&NSEventModifierFlagShift)&&[str.lowercaseString isEqualToString:@"h"]){
     sea->cut=sea->showLines=false;
     sea->shot=sea->shot>=40&&sea->shot<45?sea->shot+1:40;
     self.window.subtitle=(sea->ironTrial || getenv("ARMOR_VIEW") || sea->caravel!=30)?@"⇧H 全舷 / 炮窗 / 船首 / 船尾 / 全船 / 甲片特写　⇧B 灰模":@"⇧H 全舷 / 炮窗 / 船首 / 船尾 / 全船 / 甲片特写　H 装甲";
     return;
  }
  if(sea->caravel>=7 && sea->caravel<=9 && !sea->count &&
      (sea->caravel!=7 || getenv("JUNK_FLEET")) && (ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"v"]){
     sea->cut=sea->showLines=false;
     sea->shot=sea->shot>=30&&sea->shot<35?sea->shot+1:sea->shot==35?3:30;
     self.window.subtitle=@"⇧V 同距全船 / 俯看 / 艉楼 / 船眼 / 船身 / 硬帆 / 单船近航";return;
  }
  if(sea->caravel==7 && !sea->count && (ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"v"]){
     sea->cut=sea->showLines=false;
     sea->shot=sea->shot==27?28:sea->shot==28?29:sea->shot==29?24:sea->shot==24?3:27;
     self.window.subtitle=@"⇧V 帆竹 / 船眼 / 船楼 / 低机位 / 全船　A 环视　W 海况";
     return;
  }
  if(sea->caravel>=7 && sea->caravel<=9 && !sea->count && (ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"j"]){
     sea->cut=sea->showLines=false;sea->shot=sea->shot>=36&&sea->shot<39?sea->shot+1:sea->shot==39?3:36;
     self.window.subtitle=@"⇧J 炮窗 / 艏炮 / 艉炮 / 全舷 / 整船　J 收放　⇧P 炮台　P 首尾装备";return;
  }
  if(Plating::forged(sea->caravel) && !sea->count &&
      ((Chart::oared(sea->caravel)||sea->caravel==Chart::slot[11])?((ev.modifierFlags&NSEventModifierFlagShift)&&[str.lowercaseString isEqualToString:@"j"]):[str isEqualToString:@"j"])){
     sea->secure15=!sea->secure15;
     self.window.subtitle=sea->secure15?((Chart::oared(sea->caravel)||sea->caravel==Chart::slot[11])?@"收炮闭门 · ⇧J 重新开门":@"收炮闭门 · J 重新开门"):@"炮位待命 · 浪高时自动收炮";
     return;
  }
  if(Yard::enabled(sea->caravel) && !sea->count && [str isEqualToString:@"u"]){
     sea->showLines=sea->cut=false;
     sea->shot=sea->shot==27?28:sea->shot==28?29:sea->shot==29?23:27;
     self.window.subtitle=@"U 炮窗 / 船首 / 艉廊 / 整船　J 收炮开门　G 整船";
     return;
  }
  if(Yard::enabled(sea->caravel) && !sea->count && [str isEqualToString:@"g"]){
     sea->shot=sea->shot==23?24:sea->shot==24?3:23;
     sea->showLines=sea->cut=false;
     self.window.subtitle=@"G 切换视角　A 环视　K 甲板　B 换风　W 海况"; return;
  }
  if([str isEqualToString:@"y"]){
    sea->cut=false;
    sea->showLines=!sea->showLines;sea->count=0;sea->shot=3;
    sea->spin=sea->helm=false;sea->yaw=sea->p.yaw;sea->heading=sea->yaw;
    self.window.subtitle=sea->showLines?@"型线检查 · A 环视 · 左右转向 · Y 回海面":@"全船近航 · Y 查看水下船型";
    time=0;frame=0;return;
  }
  if([str isEqualToString:@"s"]){sea->helm=!sea->helm;if(sea->helm)sea->practice=false;sea->spin=false;sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
  if([str isEqualToString:@"l"]){
    sea->runup=sea->spin=sea->helm=false;sea->yaw=sea->p.yaw;
    sea->throttle=.25f;self.window.subtitle=@"慢航 25% · X 停船";
  }
  if([str isEqualToString:@"e"] || [str isEqualToString:@"q"]){
    if(sea->spin){sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
    sea->spin=sea->runup=false;
    sea->throttle=[str isEqualToString:@"e"]?1.f:.5f;
    self.window.subtitle=sea->throttle==1?@"全帆 · 强风自动缩帆":@"半帆 · 低速航行";
    return;
  }
  if([str isEqualToString:@"x"]){sea->runup=false;sea->throttle=0;sea->yaw=sea->p.yaw;sea->spin=sea->helm=false;self.window.subtitle=@"减速停船 · 按 ↑ 加速";}
  if((sea->ironTrial || getenv("ARMOR_VIEW") || sea->caravel!=30) && Plating::forged(sea->caravel) && !sea->count && !sea->duel && (ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"b"]){
    sea->clayPreview=!sea->clayPreview;
    self.window.subtitle=sea->clayPreview?@"灰模检查　H 切装甲　⇧H 切机位　⇧B 看材质":@"材质检查　H 切装甲　⇧H 切机位　⇧B 看灰模";return;
  }
  if((ev.modifierFlags&NSEventModifierFlagShift) && [str.lowercaseString isEqualToString:@"b"] &&
     sea->caravel==30 && !sea->count && !sea->showLines){
      auto &pass=sea->passage68;pass.fast=pass.manual?!pass.fast:pass.ramp<.5f;pass.manual=true;
      self.window.subtitle=pass.fast?@"高速破浪 · Shift B 恢复巡航":@"巡航 · Shift B 高速破浪";return;
  }
  if([str isEqualToString:@"b"]){sea->sweep=false;sea->customWind=true;sea->veer=!sea->veer;sea->wind=sea->heading;self.window.subtitle=sea->veer?@"来风左右变化":@"结束变风";}
  if([str isEqualToString:@"d"]){
    sea->runup=!sea->runup;sea->spin=sea->helm=false;
    time=0;frame=0;frozen=NO;
    self.window.subtitle=sea->runup?@"静止 → 加速 → 全速 → 停船":@"手动航行";
  }
  if(sea->caravel>=7 && sea->caravel<=9 && [str.lowercaseString isEqualToString:@"u"] && (ev.modifierFlags&NSEventModifierFlagShift)){
    bool &up=sea->raised[sea->caravel-7];up=!up;
    self.window.subtitle=up?@"提舵 · 舵效降低 · Shift U 下放":@"降舵 · 恢复舵效";return;
  }
  if([str isEqualToString:@"u"]){
    sea->currentMode=(sea->currentMode+1)%4;
    auto d=Sea::bearing(sea->heading);
    sea->current=sea->currentMode==1?d*2.8f:sea->currentMode==2?d*(-2.8f):sea->currentMode==3?Sea::across(d)*2.8f:simd_float2{0,0};
    sea->displayWind=true;
  }
  if([str isEqualToString:@"i"]){sea->showLoad=false;sea->displayWind=!sea->displayWind;if(!sea->displayWind)self.window.subtitle=@"";}
  if([str isEqualToString:@"-"]||[str isEqualToString:@"="]||[str isEqualToString:@"+"]){
    sea->windGain=clamp(sea->windGain+([str isEqualToString:@"-"]?-.25f:.25f),0.f,1.5f);
    sea->displayWind=true;
  }
  if([str isEqualToString:@"v"]){sea->customWind=true;sea->sweep=false;sea->wind+=.523599f;self.window.subtitle=@"风向偏转 30°";}
  if(!sea->met97&&((ev.keyCode==33)||(ev.keyCode==30)||[str.lowercaseString isEqualToString:@"t"])){
    int &actual=sea->muster.sailors[0][sea->caravel];
    if(![str.lowercaseString isEqualToString:@"t"])actual=clamp(book.crew.current+(ev.keyCode==33?-1:1)*((ev.modifierFlags&NSEventModifierFlagShift)?10:1),0,book.crew.capacity);
    else if(ev.modifierFlags&NSEventModifierFlagShift)actual=min(book.crew.capacity,book.crew.required);
    sea->showLoad=true;
    return;
  }
  if([str isEqualToString:@"n"]){
    if(Yard::iberian(sea->caravel)){
      sea->identity=sea->identity?0:1;
      self.window.subtitle=sea->identity?(sea->caravel?@"轻盖伦 · 骑士团十字（美术推定）":@"大盖伦 · 斜十字与城堡（美术推定）"):@"素帆与本色旗";return;
    }
    if(sea->caravel>=7 && sea->caravel<=9){
      sea->identity=sea->identity?0:1;
      self.window.subtitle=sea->identity?@"中式船 · 本色硬帆与彩旗":@"中式船 · 本色硬帆与素旗";
      return;
    }
    if(sea->caravel>=18){
      sea->identity=sea->identity==9?0:9;
      self.window.subtitle=sea->identity?@"船队纹饰 · 美术推定":@"素帆与本色旗";
      return;
    }
    if(sea->caravel==17){
      sea->identity=sea->identity==8?0:8;
      self.window.subtitle=sea->identity?@"末次船 · 末字商印（原创）":@"本色 · 无纹";
      return;
    }
    if(sea->caravel==16){
      sea->identity=sea->identity==7?0:7;
      self.window.subtitle=sea->identity?@"九鬼嘉隆 · 左三巴纹（美术推定）":@"本色 · 无纹";
      return;
    }
    if(sea->caravel==15){
      sea->identity=sea->identity==6?0:6;
      self.window.subtitle=sea->identity?@"九鬼守隆 · 七曜纹（美术推定）":@"本色 · 无纹";
      return;
    }
    if(sea->caravel==14){
      sea->identity=sea->identity==5?0:5;
      self.window.subtitle=sea->identity?@"能岛村上 · 上字纹（美术推定）":@"本色 · 无纹";
      return;
    }
    sea->identity=(sea->identity+1)%(sea->caravel==13?5:4);
    if(sea->identity==4){self.window.subtitle=@"威尼斯 · 圣马可翼狮（美术推定）";return;}
    self.window.subtitle=(Chart::oared(sea->caravel)&&sea->identity==2)?@"加莱 · 圣地亚哥剑十字主题（美术推定）":(@[@"本色 · 无徽",@"葡萄牙 · 基督骑士团",@"1588 年巴尔德斯分舰队 · 圣地亚哥",@"私家罗盘 · 虚构"])[sea->identity];
    return;
  }
  if([str isEqualToString:@"`"] || ev.keyCode==50){
    sea->caravel=sea->caravel==7?8:sea->caravel==8?9:7;sea->identity=Chart::mark(sea->caravel);sea->shot=3;time=0;frame=0;
    self.window.subtitle=Chart::oared(sea->caravel)?sea->galleyTitle():sea->caravel==9?@"29 · 三桅大船 · ` 换船 · Shift U 提舵":sea->caravel==7?@"28 · 福建海船 · ` 换船 · Shift U 提舵":@"27 · 近海小船 · ` 换船 · Shift U 提舵";
    return;
  }
  if(ev.keyCode==36||ev.keyCode==76||[str isEqualToString:@"\r"]){
    sea->caravel=sea->caravel==5?6:5;if(sea->identity>=4)sea->identity=1;sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->caravel==5?@"05 · 轻盖伦 · 回车换船 · Tab 剖舱 · M 混编":@"04 · 卡瑞克 · 回车换船 · Tab 剖舱 · M 混编";
    return;
  }
  if([str isEqualToString:@"9"]){
    sea->caravel=sea->caravel==3?4:3;if(sea->identity>=4)sea->identity=1;
    sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->caravel==3?@"02 · 方帆卡拉维尔 · 9 瑙船 · Y 型线 · M 编队":@"03 · 瑙船 · 9 方帆卡拉维尔 · Y 型线 · M 编队";
    return;
  }
  if([str isEqualToString:@"7"]){
    if(sea->caravel!=2){sea->caravel=2;if(sea->identity>=4)sea->identity=1;sea->shot=3;frame=0;time=0;}
    self.window.subtitle=@"01 · 双桅拉丁帆卡拉维尔 · T 水手 · Y 型线 · M 混编";
    return;
  }
  if([str isEqualToString:@"6"]){
    if(sea->caravel!=1){
       sea->caravel=true;if(sea->identity>=4)sea->identity=1; sea->shot=3; frame=0; time=0;
    }
    self.window.subtitle=@"三桅卡拉维尔 · T 水手 · M 混编";
    return;
  }
  if([str isEqualToString:@"("] || (ev.keyCode==25 && (ev.modifierFlags&NSEventModifierFlagShift))){
    sea->caravel=sea->caravel==14?15:sea->caravel==15?16:sea->caravel==16?17:14;sea->shot=3;sea->identity=sea->caravel-9;time=0;frame=0;
    self.window.subtitle=sea->galleyTitle();return;
  }
  if([str isEqualToString:@"*"] || (ev.keyCode==28 && (ev.modifierFlags&NSEventModifierFlagShift))){
    sea->caravel=sea->caravel==11?10:sea->caravel==10?12:sea->caravel==12?13:11;
    if(sea->caravel==13)sea->identity=4;
    else if(sea->identity>=4)sea->identity=2;
    sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->galleyTitle();return;
  }
  if((Chart::oared(sea->caravel)||sea->caravel>=18) && [str isEqualToString:@"k"]){
    if(sea->count){sea->count=0;frame=0;time=0;}
    sea->shot=sea->shot==6?3:6;
    self.window.subtitle=sea->caravel>=18?(sea->shot==6?@"甲板近观 · K 返回整船":@"整船航行 · K 近观"):sea->caravel==17?(sea->shot==6?@"末次船 · 货舱与双橹室 · K 返回整船":@"末次船 · K 近观"):sea->caravel==16?(sea->shot==6?@"铁甲船 · 双橹室 · K 返回整船":@"铁甲船 · K 近观"):sea->caravel==15?(sea->shot==6?@"安宅船 · 楯墙与橹列 · K 返回整船":@"安宅船 · K 近观"):sea->caravel==14?(sea->shot==6?@"关船 · 双舷橹手 · K 返回整船":@"关船 · K 近观"):sea->shot==6?@"双舷桨阵 · K 返回整船":@"加莱桨帆船 · K 桨手近观";
    return;
  }
  if(Chart::oared(sea->caravel) && [str isEqualToString:@"j"]){
    sea->rowMode=(sea->rowMode+1)%3;
    self.window.subtitle=sea->rowTitle();return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"h"]){
    sea->activePlate()=(sea->activePlate()+1)%3;
    sea->haveShadows62=false;
    self.window.subtitle=[NSString stringWithFormat:@"追加装甲 %d 层",sea->activePlate()];return;
  }
  if(sea->caravel>=2 && [str.lowercaseString isEqualToString:@"p"] && (ev.modifierFlags&NSEventModifierFlagShift)){
    load.banks=(book.rooms.guns+1)%(Chart::groupLimit(sea->caravel)+1);sea->showLoad=true;return;
  }
  if((sea->caravel>=2||!sea->caravel) && [str isEqualToString:@"p"]){
    if(Yard::enabled(sea->caravel)){[self cycleEnds];return;}
    sea->activeEnds()=(sea->activeEnds()+1)%6;
    // Individual early ship selections stay in earlyEnds.
    sea->haveShadows62=false;
    self.window.subtitle=(@[@"标准首尾装备",@"艏炮",@"艉炮",@"艏炮和艉炮",@"撞角",@"撞角和艉炮"])[sea->activeEnds()];return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"g"]){
    int& gun=sea->pickedGun[sea->caravel];gun=(int(sea->p.ordnance)+1)%6;sea->haveShadows62=false;
    self.window.subtitle=(@[@"霰弹",@"曲射",@"加农曲射",@"加农",@"重加农",@"连射"])[gun];return;
  }
  if(sea->caravel && [@[@"h",@"g",@"p",@"j",@"k"] containsObject:str]){
    self.window.subtitle=@"此功能限盖伦船 · 1–5 切回盖伦船";return;
  }
  if([str isEqualToString:@"h"]){
    int a=sea->armorOverride<0?sea->plating[state]:sea->armorOverride;
    sea->armorOverride=(a+1)%3;sea->haveShadows62=false;
    self.window.subtitle=[NSString stringWithFormat:@"试装 · 装甲 %d 层",sea->armorOverride];
  }
  if([str isEqualToString:@"p"]){
    int b=sea->p.batteries;load.banks=-1;
    sea->banksOverride=(1<<((__builtin_popcount(b)+1)%5))-1;
    self.window.subtitle=[NSString stringWithFormat:@"试装 · 侧舷炮仓 %d 组",__builtin_popcount(sea->banksOverride)];
  }
  if([str isEqualToString:@"g"]){
    int g=sea->gunOverride<0?sea->defaults[state]:sea->gunOverride;
    if(state==0||state>=3||sea->banksOverride>0){sea->gunOverride=(g+1)%6;
      self.window.subtitle=(@[@"霰弹",@"曲射",@"加农曲射",@"加农",@"重加农",@"连射"])[sea->gunOverride];}
    else self.window.subtitle=@"此预设没有外露炮位";
  }
  if([str isEqualToString:@"j"]){
    if(sea->count){sea->count=0;time=0;frame=0;}
    sea->shot=(sea->shot>=12&&sea->shot<14)?sea->shot+1:12;
    self.window.subtitle=(@[@"交接望远镜",@"帆布和补缀",@"收缆与板缝"])[sea->shot-12];
  }
  if([str isEqualToString:@"k"]){
    if(sea->count){sea->count=0;time=0;frame=0;}
    sea->shot=(sea->shot>=8&&sea->shot<11)?sea->shot+1:8;
    self.window.subtitle=(@[@"拉索",@"舵位与海图",@"巡甲板与瞭望",@"木板与铁甲"])[sea->shot-8];
  }
  if([str isEqualToString:@"8"]){
    if(sea->count){sea->count=0;time=0;frame=0;}
    sea->shot=sea->shot==15?3:15;
    self.window.subtitle=sea->shot==15?@"整船迎浪 · 8 返回近航 · R 重播":@"整船近航 · 8 迎浪 · R 重播";
    return;
  }
  if([str isEqualToString:@"z"]){
    if(sea->count){sea->count=0;sea->shot=0;time=0;frame=0;}
    else if(!sea->caravel && (ev.modifierFlags & NSEventModifierFlagShift))sea->shot=(sea->shot+1)%15;
    else sea->shot=sea->shot==0?3:sea->shot==3?2:sea->shot==2?1:0;
    self.window.subtitle=(@[@"全船",@"航行远景",@"跟航",@"整船近航",@"船首卷浪",@"低位迎浪",@"甲板值更",@"舷炮特写",@"拉索",@"舵位",@"船首瞭望",@"船板近景",@"换岗",@"补帆细节",@"收缆细节"])[sea->shot];
  }
  if([str isEqualToString:@"a"]){sea->helm=false;sea->spin=!sea->spin;sea->yaw=sea->p.yaw-(sea->spin?.27f*time:0);sea->heading=sea->p.yaw;}
  if([str isEqualToString:@"m"]){
    sea->showLines=sea->cut=false;
    editingRig=0;sea->sisterRig=false;
    sea->count=sea->count==4?0:sea->count+2;
    sea->practice=false;sea->closeRanks=false;
    sea->shot=0;time=0;frame=0;
    self.window.subtitle=sea->count?@"舰队 · C 收拢或展开 · S 转向":@"单船";
  }
  if([str.lowercaseString isEqualToString:@"c"] && (ev.modifierFlags&NSEventModifierFlagShift)){
    if(sea->count!=4){sea->count=4;sea->practice=true;sea->showLines=sea->cut=false;time=0;frame=0;}
    sea->shot=sea->shot==20?0:20;
    sea->newSky=true;
    self.window.subtitle=sea->shot==20?@"后列跟航 · Shift C 回到全队 · C 变阵":@"五船编队 · Shift C 跟随后列";
    return;
  }
  if([str isEqualToString:@"c"] && sea->count){
    sea->practice=false;sea->closeRanks=!sea->closeRanks;
  }
  if([str isEqualToString:@"w"]){
    sea->frontDemo=false;weather=(weather+1)%6;sea->newSky=true;
    self.window.subtitle=(@[@"晴朗",@"多云涌浪",@"风暴",@"薄云长涌",@"风暴云隙",@"海雾"])[weather];
  }
  if([str isEqualToString:@"o"]||[str isEqualToString:@"."]||[str isEqualToString:@","]){
    bool cycle=[str isEqualToString:@"o"];
    sea->manualTime=true;sea->hour=sea->displayHour;sea->clockBias=0;
    sea->dayLength=cycle && !sea->dayLength?sea->cycleSeconds:0.f;
    if(sea->dayLength)sea->clockBias=-sea->elapsedVoyage*24.f/sea->dayLength;
    if(!cycle){
       float times[]={6.18f,12.5f,17.78f,22.5f};int k=0;
       if([str isEqualToString:@"."]){while(k<4 && times[k]<sea->hour+.04f)k++;k=k%4;}
       else {k=3;while(k>=0 && times[k]>sea->hour-.04f)k--;if(k<0)k=3;}
       sea->hour=times[k];
    }
    sea->newSky=true;
    int mins=int(sea->hour*60+.5f)%1440;
    self.window.subtitle=[NSString stringWithFormat:@"%02d:%02d · %@",mins/60,mins%60,sea->dayLength?@"昼夜流转":@"固定时刻"];
  }
  if([str isEqualToString:@"0"]){
    sea->frontDemo=!sea->frontDemo;
    self.window.subtitle=sea->frontDemo?@"循环风暴 · W 恢复手动":@"手动海况";
  }
  int value=str.intValue;
  if(value>0&&value<=5){
     if(sea->caravel){sea->caravel=false;sea->identity=Chart::mark(0);frame=0;time=0;}
     state=value-1;sea->rig=state;
     [self setRigValue:Yard::legacyGalleon(state) label:@"大盖伦"];
     sea->gunOverride=sea->banksOverride=sea->armorOverride=-1;self.window.subtitle=@"";}
}
// Signal the visible interactive workload without keeping the system awake
// when idle. Relinquish the activity as soon as the window is covered.
// Hand the window back to the voyage. Safe to call more than once.
-(NSView*)hitTest:(NSPoint)at
#if TARGET_OS_IPHONE
 withEvent:(UIEvent*)e{return left120?nil:[super hitTest:at withEvent:e];}
#else
 {return left120?nil:[super hitTest:at];}                      // 交了班只剩一张画，点按归航行那层
#endif
-(void)leave97{
  // 时钟先不停：航行那边把海面重新开出来要一会儿，战场接着动，战报的纸盖上了才停（retire97）
  auto done=home97;if(!done)return;home97=nil;[fray retire];left120=YES;
  if(sea->ab120){__block double seen=CACurrentMediaTime(),worst=0;__block int n=0;[NSTimer scheduledTimerWithTimeInterval:1/60. repeats:YES block:^(NSTimer *t){const double now=CACurrentMediaTime();worst=max(worst,now-seen);seen=now;if(++n==240){[t invalidate];fprintf(stderr,"LEAVE120 主线程最长一停 %.0f 毫秒\n",1e3*worst);}}];}
  if(sailingActivity)[NSProcessInfo.processInfo endActivity:sailingActivity];
  sailingActivity=nil;
  [self quiet50];
  done(sea->fight->result);
}
-(void)updateSailingActivity{
  BOOL visible=(self.window.occlusionState & NSWindowOcclusionStateVisible)!=0;
  if(@available(macOS 14.0,*)){
     if(displayClock && displayClock.paused==visible){
        // Do not accumulate an invisible queue or apply elapsed wall time on return.
        last=stepRemainder=0;
        delivery63={};deliveryCounts63.store(0,std::memory_order_relaxed);
        if(sea)sea->haveShadows62=false;
        displayClock.paused=!visible;
     }
  }
  // Use the latency-sensitive activity only while the fast display
  // link is actively servicing this visible window. Never use it for
  // offline exports, 60 Hz sessions, or background work.
  bool live64=false;
  if(@available(macOS 14.0,*))live64=visible && displayClock && sea && sea->fastPanel49;
  if(sailingActivity && (!visible || live64!=lowLatency64)){
    [NSProcessInfo.processInfo endActivity:sailingActivity];sailingActivity=nil;
  }
  if(visible && !sailingActivity){
    lowLatency64=live64;
    NSActivityOptions work=NSActivityUserInitiatedAllowingIdleSystemSleep;
    if(live64)work|=NSActivityLatencyCritical;
    sailingActivity=[NSProcessInfo.processInfo beginActivityWithOptions:work reason:@"海上实时试航"];
  }
}
-(void)windowDidChangeOcclusionState:(NSNotification*)note{[self updateSailingActivity];}
// 节拍器留几拍。手机上一律两拍：只留一拍，赏景收掉面板以后就张张迟到，掉到每秒二十八张。来由见 clock.inc，航行那处一样
static float lead60(bool ahead){
#if TARGET_OS_IPHONE
   return 2;
#else
   return ahead?2:1;
#endif
}
-(void)startClock:(CAMetalLayer*)layer API_AVAILABLE(macos(14.0)){
   displayClock=[[CAMetalDisplayLink alloc]initWithMetalLayer:layer];
   // Let ProMotion schedule complete frames on native refreshes instead
   // of pinning the compositor to alternate ticks. Keep 60 on fixed panels.
   sea->fastPanel49=self.window.screen.maximumFramesPerSecond>=120 && !sea->lock60;
   float ceiling=display_hz()==30?30.f:sea->fastPanel49?120.f:60.f;
   displayClock.preferredFrameRateRange=CAFrameRateRangeMake(min(60.f,ceiling),ceiling,ceiling);
   displayClock.preferredFrameLatency=lead60(false);
   displayClock.delegate=(id<CAMetalDisplayLinkDelegate>)self;
   [self updateSailingActivity];
   [displayClock addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
-(void)windowWillClose:(NSNotification*)note{
  if(@available(macOS 14.0,*))[displayClock invalidate];
  if(sailingActivity)[NSProcessInfo.processInfo endActivity:sailingActivity];
  sailingActivity=nil;[NSApp terminate:nil];
}
-(void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)size{}
// Compile pipelines and settle the initial scene before taking the first drawable.
-(void)prepareVoyage:(Sea*)built{
   if(!sea){sea=built;
     state=sea->rig=0;
     if(sea->duel||getenv("SHIP_CODE")||getenv("OCEAN_ATLAS")||sea->caravel>=18){
       [self selectStandard:Muster::catalogue[sea->caravel]];
       if(sea->duel){
          sea->startDuel();if(!home97)weather=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;[self duelAudio50];
          if(sea->fleet97()>2)self.window.title=[NSString stringWithFormat:@"小航海时代　·　海战　｜　我方 %d 艘 对 敌方 %d 艘",1+sea->ours97,1+sea->theirs97];
          else if(sea->fight->shore104.on||sea->siege97())self.window.title=[NSString stringWithFormat:@"小航海时代　·　海战　｜　%@炮台",@(frayNames.fort)];
          else if(sea->beastMet)self.window.title=[NSString stringWithFormat:@"小航海时代　·　海战　｜　%@",sea->beastName()];
          else self.window.title=[NSString stringWithFormat:@"小航海时代　·　海战　｜　%@ 对 %@",@(Chart::label[sea->lead34]),@(Chart::label[sea->enemy34])];
          self.window.subtitle=@"← → 转舵　↑ ↓ 帆　空格 暂停　Esc 设置";
       }else if(getenv("JUNK_FLEET") && sea->caravel>=7 && sea->caravel<=9){
          sea->shot=31;sea->count=0;sea->steady=true;sea->throttle=1.f;weather=1;
          sea->customWind=true;sea->wind=-1.29f;sea->yaw=-.61f;
          self.window.subtitle=@"中式三船 · Shift V 换机位　W 海况　↑ ↓ 调速";
       }else if(sea->passage68.trial && sea->caravel==30){
          sea->shot=15;sea->count=0;sea->steady=true;sea->throttle=1.25f;weather=0;
          sea->customWind=true;sea->wind=-1.98f;sea->yaw=-2.87f;
          self.window.subtitle=@"高速破浪 · 3 秒加速　17 秒减速　Shift B 手动切换高速";
       }else if(getenv("RIDGE67")){
          sea->shot=0;sea->count=4;sea->steady=true;sea->throttle=1.f;weather=1;
          sea->customWind=true;sea->wind=-.95f;sea->yaw=-.26f;
          self.window.subtitle=@"五舰越峰 · Shift C 后列跟拍　W 海况　V 风向";
       }else if(getenv("RUNOFF66")){
          sea->shot=5;sea->count=0;sea->steady=true;sea->throttle=1.25f;weather=2;
          sea->customWind=true;sea->wind=-1.47f;sea->yaw=-.83f;
          self.window.subtitle=@"浪后昂首 · 15 号战列舰　W 海况　↑ ↓ 调速　S 转向";
       }else if(getenv("CROSS66")){
          sea->shot=20;sea->count=4;sea->practice=true;sea->steady=true;sea->throttle=1.f;
          sea->customWind=true;sea->wind=-.46f;sea->yaw=-.12f;
          self.window.subtitle=@"穿浪护航 · 第三护航位　Shift C 全队　C 变阵　W 海况";
       }else if(getenv("SWELL65")){
          sea->shot=3;sea->count=0;sea->steady=true;sea->throttle=1.25f;
          sea->customWind=true;sea->wind=-1.40f;sea->yaw=-.73f;weather=1;
          self.window.subtitle=@"巨浪与长沫 · 125%　W 海况　← → 航向　↑ ↓ 调速　S 转向";
       }else if(getenv("HEAVY64")){
          sea->shot=5;sea->count=0;sea->steady=true;sea->throttle=1.25f;
          sea->customWind=true;sea->wind=-.61f;sea->yaw=.08f;weather=0;
          self.window.subtitle=@"重舰劈浪 · 125%　W 海况　S 转向　Q 半速　E 巡航　X 停船";
       }else if(sea->sideLens61){
          sea->shot=5;sea->count=0;sea->steady=true;sea->throttle=.95f;
          sea->helm=true;sea->customWind=true;sea->wind=-.61f;sea->yaw=.08f;
          self.window.subtitle=@"舷边碎浪 · S 开关转舵　Q 半速　E 巡航　X 停船　W 海况";
       }else if(sea->waveLens59){
          sea->shot=5;sea->count=0;sea->steady=true;sea->throttle=.93f;
          sea->helm=true;sea->customWind=true;sea->wind=-1.13f;sea->yaw=-.29f;
          self.window.subtitle=@"迎浪跟拍 · S 切换自动转舵　Q 半速　E 巡航　W 海况";
       }else if(getenv("WATERLINE77")){
          sea->shot=5;sea->count=0;sea->steady=true;sea->throttle=.75f;weather=0;
          sea->customWind=true;sea->wind=-.88f;sea->yaw=-.12f;
          self.window.subtitle=@"浪尖与舷侧 · ↑ ↓ 调速　X 停船　W 海况　S 转向";
       }else if(getenv("SIDE_PASS58")){
          sea->shot=5;sea->count=0;sea->steady=true;sea->throttle=.84f;
          sea->customWind=true;sea->wind=-.76f;sea->yaw=-.02f;
          self.window.subtitle=@"轻盖伦 · 舷侧观浪　S 转向　Q 半速　E 巡航　X 停泊　W 海况";
       }else if(getenv("STORM_PASS")){
          sea->shot=0;sea->count=4;sea->frontDemo=true;sea->steady=true;
          sea->customWind=true;sea->wind=-1.f;sea->yaw=-.45f;
          self.window.subtitle=@"风暴护航 · 0 天气循环 · W 手动海况 · Shift V 运镜";
       }else if(getenv("FLEET_TURN")){
          sea->shot=21;sea->count=4;sea->turn46=true;sea->steady=true;
          sea->side46=atof(getenv("FLEET_TURN"))<0?-1.f:1.f;
          sea->customWind=true;sea->wind=-.95f*sea->side46;sea->yaw=-.42f*sea->side46;
          self.window.subtitle=@"旗舰改向 · R 重播 · Shift V 全景或运镜 · Shift C 跟航 · Shift S 反向";
       }else if(getenv("WAKE_PASS")){
          sea->shot=0;sea->count=4;sea->practice=true;sea->steady=true;
          sea->wind=-.46f;sea->yaw=-.12f;
          self.window.subtitle=@"穿越尾流 · Shift C 跟随后列或回到全队 · C 手动变阵";
       }
     }else if(getenv("OCEAN_GALLEY")){
       sea->shot=3;sea->yaw=sea->caravel>=14?-.34f:.31f;sea->wind=sea->caravel>=14?-.91f:1.34f;sea->customWind=true;sea->throttle=1.f;
       self.window.subtitle=sea->galleyTitle();
     }else if(getenv("OCEAN_EAST")){
       sea->yaw=-.23f;sea->shot=3;sea->wind=-1.28f;sea->customWind=true;sea->throttle=1.f;
       self.window.subtitle=Chart::oared(sea->caravel)?sea->galleyTitle():sea->caravel==9?@"29 · 三桅大船 · ` 换船 · Shift U 提舵":sea->caravel==7?@"28 · 福建海船 · ` 换船 · Shift U 提舵 · Tab 剖舱":@"27 · 近海小船 · ` 换船 · Shift U 提舵 · Tab 剖舱";
     }else if(getenv("OCEAN_YARD28")){
       sea->yaw=-.46f;sea->shot=3;sea->wind=-1.09f;sea->customWind=true;sea->throttle=1.f;
       self.window.subtitle=sea->caravel==5?@"05 · 轻盖伦 · 回车换船 · Y 型线 · Tab 剖舱 · M 混编":@"04 · 卡瑞克 · 回车换船 · Y 型线 · Tab 剖舱 · M 混编";
     }else if(getenv("OCEAN_TRIM")){
        sea->yaw=-.32f;sea->shot=3;sea->wind=-.99f;sea->customWind=true;sea->throttle=0;
     }else if(getenv("OCEAN_IBERO")){
        sea->shot=3;sea->yaw=-.47f;sea->wind=-.93f;sea->customWind=true;sea->throttle=1.f;
        self.window.subtitle=sea->caravel==3?@"02 · 方帆卡拉维尔 · 9 瑙船 · Y 型线 · M 编队":@"03 · 瑙船 · 9 方帆卡拉维尔 · Y 型线 · M 编队";
     }else if(getenv("OCEAN_VOYAGE")){
        sea->shot=3;sea->yaw=2.67f;sea->wind=1.94f;sea->customWind=true;
        sea->throttle=1.f;
        self.window.subtitle=@"O 启停昼夜 · , / . 选择时刻 · W 海况 · 0 风暴循环 · S 转向 · M 混编";
     }else if(getenv("OCEAN_REEF")){
        sea->shot=3;sea->yaw=-.28f;sea->wind=-1.02f;sea->customWind=true;
        sea->displayWind=true;sea->throttle=1;
        self.window.subtitle=@"Q 半帆 · E 全帆 · X 停泊 · W 海况 · −/= 调风";
     }else if(getenv("OCEAN_LATINA")){
       sea->shot=3;sea->yaw=-.16f;sea->wind=-1.05f;sea->customWind=true;
       sea->throttle=.85;sea->steady=true;sea->sweep=true;
       self.window.subtitle=@"01 · 双桅拉丁帆卡拉维尔 · W 海况 · Y 型线 · M 混编";
     }else if(getenv("OCEAN_LINES")){
        sea->showLines=true;sea->yaw=-.08f;sea->shot=3;sea->spin=true;sea->wind=-.73f;sea->customWind=true;
        self.window.subtitle=@"型线检查 · A 停止环视 · 1–5 盖伦船 · 6 三桅  7 双桅 · Y 回海面";
     }else if(getenv("OCEAN_PASS")){
        sea->shot=3;sea->yaw=0;sea->wind=-.99f;sea->customWind=true;sea->throttle=.75f;
        sea->steady=true;sea->sweep=true;
        self.window.subtitle=@"卡拉维尔换风 · T 查水手 · [ ] 调整 · 1–5 盖伦 · M 混编";
     }else if(getenv("OCEAN_WIND")){
        sea->shot=3;sea->yaw=-.18f;sea->wind=-.18f;sea->customWind=true;sea->veer=true;sea->displayWind=true;
        sea->throttle=.75f;weather=0;
     }else if(getenv("OCEAN_CARAVEL")){
        weather=3;sea->shot=3;sea->yaw=-.28f;sea->wind=-1.13f;sea->customWind=true;sea->throttle=.96f;
        self.window.subtitle=@"卡拉维尔 · N 切换帆徽 · S 转向 · M 混编";
     }else if(getenv("OCEAN_MIXED")){
        state=sea->rig=4;sea->count=4;sea->practice=false;sea->helm=true;
        sea->yaw=-.12f;sea->throttle=1.12f;
        self.window.subtitle=@"混编航行 · N 全队帆徽 · C 收拢或展开";
     }else if(getenv("OCEAN_DAWN")){
        sea->shot=3;sea->yaw=-.21f;sea->wind=-1.07f;sea->customWind=true;sea->throttle=.9f;
        self.window.subtitle=@"晨光 · 8 迎浪 · V 转风 · S 转向 · W 海况";
     }else if(getenv("OCEAN_STORM")){
        state=sea->rig=4;weather=2;sea->shot=3;sea->yaw=-.78f;sea->wind=-1.31f;
        sea->throttle=1.25f;sea->customWind=true;sea->locked=true;
        if(getenv("OCEAN_BREAKER"))sea->shot=15;
        self.window.subtitle=@"巨浪试航 · 8 换视角 · R 重播 · Z 远近 · W 海况 · ← → 转向";
     }else if(getenv("OCEAN_GALLERY")){
        weather=3;sea->shot=3;sea->yaw=2.26f;sea->wind=1.73f;sea->customWind=true;
        self.window.subtitle=@"船尾窗廊 · 1–5 配置 · ← → 转向 · S 蛇行 · M 编队";
     }else if(getenv("OCEAN_CRUISE")){
        weather=3;sea->shot=3;sea->yaw=-.78f;sea->wind=-1.31f;sea->customWind=true;
        self.window.subtitle=@"整船近航 · Z 远近 · W 海况 · S 蛇行 · B 变风";
     }else if(getenv("OCEAN_WATCH")){
        sea->shot=12;sea->throttle=.65f;sea->yaw=-.33f;sea->wind=-.86f;sea->customWind=true;
        self.window.subtitle=@"船首换岗 · J 细节镜头 · K 岗位 · R 重播";
     }else if(getenv("OCEAN_HANDS")||getenv("OCEAN_WOOD")){
        bool wood=getenv("OCEAN_WOOD")!=nullptr;
        sea->shot=wood?11:8;sea->throttle=.65f;sea->yaw=wood?-.145f:-.39f;
        sea->wind=sea->yaw-.53f;sea->customWind=true;
        self.window.subtitle=wood?@"船板近景 · 1 木船 5 铁甲":@"K 轮换拉索、舵位、瞭望与船板";
     }else if(getenv("OCEAN_PORTS")){
        state=sea->rig=4;weather=1;sea->shot=7;sea->throttle=1.25f;
        sea->yaw=-.18f;sea->wind=-.74f;sea->customWind=true;
        self.window.subtitle=@"舷炮收放 · W 海况 · G 炮型 · Z 全船";
     }else if(getenv("OCEAN_FLEET")){
        state=sea->rig=4;sea->count=4;sea->practice=false;sea->helm=true;
        sea->yaw=-.1f;sea->throttle=1.12f;
        self.window.subtitle=@"五船编队 · S 转向 · C 收拢或展开 · M 单船";
     }else if(getenv("OCEAN_DECK")){
        state=sea->rig=0;sea->shot=6;sea->yaw=-.12f;sea->throttle=.65f;
        self.window.subtitle=@"甲板值更 · Z 全船";
     }else if(getenv("OCEAN_HEAVY")){
        state=sea->rig=4;weather=1;sea->shot=5;sea->throttle=1.25f;
        sea->yaw=-.87f;sea->wind=-1.43f;sea->customWind=true;
        self.window.subtitle=@"重装迎浪 125% · Z 全船 · R 重播";
     }else if(getenv("OCEAN_BOW")){
        sea->shot=4;sea->throttle=1.25f;sea->yaw=-.41f;sea->wind=-.98f;sea->customWind=true;
        self.window.subtitle=@"船首卷浪 125% · L 慢航 · Z 全船";
     }else{
        sea->throttle=.25f;self.window.subtitle=@"慢航 25% · X 停船";
     }
   }
   if(!frame){
     sea->cacheAtlas49=getenv("SHIP_CACHE_ATLAS") && NSProcessInfo.processInfo.physicalMemory>=16ull*1024*1024*1024;
     // Prime the window surface with the last native pre-roll frame.
     // Otherwise the compositor can coalesce the first few display-link
     // presents, showing one frame early and then holding it for four ticks.
     id<CAMetalDrawable> opening=nil;
     if(@available(macOS 14.0,*)){
        if(!displayClock)opening=[(CAMetalLayer*)self.layer nextDrawable];
     }
#ifdef VOYAGE97
     if(opening){sea->pickTier();sea->adaptTargets(opening.texture);}      // 这一张也是画小再放大，不先说好就只画满左上角
#endif
     Tex initial=sea->make(sea->W,sea->H,MTLPixelFormatBGRA8Unorm);
     // 四十五步里头一步补尾流，末三步出整张，中间留九步让帆旗和水晃开就够
     // 有一批显卡没算成（多半是人正好切走），就从头再走一遍；还不成也照样开场，下一格接着画，别为一格把程序退了
     for(bool again=false;;again=true){
        bool bad=false;vector<Cmd> all;
        for(int i=0;i<45;i=i?i+1:34){frame=i;
           Tex target=i==44 && opening?opening.texture:initial;
           all.push_back(sea->draw(weather,(i-45)/15.f,1.f/15,frame++,target,nil,nil,i<42));
        }
        [all.back() waitUntilCompleted];for(Cmd c:all)if(c.error){if(!bad)NSLog(@"RED 开战前那几格没画成%@：%@",again?@"，照样开场":@"，重来",c.error);bad=true;}
        if(!bad||again)break;
     }
     if(opening)[opening present];
     if(sea->duel)sea->open111();
   }
}
-(void)drawInMTKView:(MTKView*)v{
  // On current systems the view clock is the sole render driver.
  if(@available(macOS 14.0,*))return;
  [self paintDrawable:self.currentDrawable target:0.];
}
-(void)metalDisplayLink:(CAMetalDisplayLink*)link needsUpdate:(CAMetalDisplayLinkUpdate*)update API_AVAILABLE(macos(14.0)){
#ifdef _WIN32
    stage_underway();
#endif
  bool fast=self.window.screen.maximumFramesPerSecond>=120 && !sea->lock60;
  bool previous=sea->fastPanel49 && !sea->budget49.paced;
  if(sea->fastPanel49!=fast){sea->fastPanel49=fast;[self updateSailingActivity];}
  [self paintDrawable:update.drawable target:update.targetPresentationTimestamp];
  // Change the native range only on transitions. No manual frame drops
  // or competing timer, even while the driver drains a backlog.
  bool next=fast && !sea->budget49.paced;
  float latency66=lead60(next && delivery63.ahead66);
  if(link.preferredFrameLatency!=latency66)
     link.preferredFrameLatency=latency66;
  if(next!=previous){
    // Rate switches shift the next predicted presentation by one 120 Hz
    // interval. Keep simulation time continuous across that phase change.
    if(last>0.)last+=(next?-1.:1.)/120.;
    float hz=next?120.f:60.f;
    link.preferredFrameRateRange=CAFrameRateRangeMake(60,hz,hz);
  }
  if(const float now=link.preferredFrameRateRange.maximum;(now==30)!=(display_hz()==30)){const float hz=display_hz();link.preferredFrameRateRange=CAFrameRateRangeMake(hz,hz,hz);}      // “老电脑”那档，仗里当场换
}
-(void)paintDrawable:(id<CAMetalDrawable>)d target:(CFTimeInterval)deadline{
  @autoreleasepool{
   if(!d||goodsLost)return;
   if(!sea)return;
   // 量测：主线程这一张真在算多久（不含等显卡），连等带算多久
   struct Busy120{bool on;double wall,cpu;static double now(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e3+t.tv_nsec*1e-6;}
     Busy120(bool o):on(o){if(on)wall=CACurrentMediaTime(),cpu=now();}~Busy120(){if(on)fprintf(stderr,"CPU120 %.3f %.3f\n",now()-cpu,1e3*(CACurrentMediaTime()-wall));}} busy120(sea->ab120&&frame>=45&&!left120);
#ifdef VOYAGE97
   sea->tickBegan=CACurrentMediaTime();sea->pickTier();sea->adaptTargets(d.texture);      // 慢了就画小、画完放大，和航行同一套
#else
   sea->resize(int(d.texture.width),int(d.texture.height));
#endif
   double now=deadline>0.?deadline:CACurrentMediaTime();
   double elapsed=last && now>last?min(.06,now-last):1./60;
   if(sea->duel){                                          // 单挑：海战整场停住，画面、钟、按键都归它，打完再接着走
      sea->frame105=frame;sea->time105=time;
      if(stage105.watch(*sea)||!stage105.over()){
         last=now;stepRemainder=previousStep60=owed85=0;frozen=NO;stage105.step(*sea,weather,elapsed,d.texture,d,nil,mixer53.get(),mute50);[fray bout:&stage105];return;
      }
      [fray bout:nullptr];
   }
   // Follow the observed refresh rather than a fixed 60 Hz ceiling.
   // Isolated late callbacks must not advance the ship several ticks at
   // once. If cadence really drops, adapt on the second interval and let
   // outstanding time drain smoothly. No waiting on the rendering thread.
   if(!last || !frame || frozen){stepRemainder=0;previousStep60=0;}
   double step=elapsed;
   if(!frozen && frame && last && deadline>0.){
      double common=previousStep60>0?min(previousStep60,elapsed):1./60;
      double nominal=common<.0125?1./120:clamp(common,1./60,1./30);
      previousStep60=elapsed;
      double available=elapsed+stepRemainder;
      double excess=max(0.,available-nominal);
      double pay=min(.08*excess,nominal*.16);
      stepRemainder=clamp(excess-pay,0.,.05);
      step=available-stepRemainder;
   }
   float dt=step;const bool fresh126=!last||now-last>.3;      // 刚从后台、单挑回来：手机退后台时没有通知，看钟断没断
   if(static const char *t=getenv("DT");t&&!frozen)dt=step=atof(t);      // 走查，见 clock.inc
   last=now;
   if(!frame){
     // Replay and hull changes share the live-cut budget. Integrate the
     // entire voyage pre-roll on CPU and start a clean GPU history at 36.
     // Initial preparation and offline renders still run all 45 GPU steps.
     constexpr unsigned seedStart=36;
     for(int i=0;i<45;i++)sea->draw(weather,(i-45)/15.f,1.f/15,frame++,nil,nil,nil,true,sea->duel?0:seedStart);
     last=now;
     if(sea->duel)sea->open111();
   }
   if(!frozen&&!sea->duel)time+=dt;
   if(sea->duel){
      frozen=sea->still111(elapsed,fray&&fray->menu);
      // The battle keeps its own clock in fixed beats. A picture lives through
      // all that are due in one stride, or two when it is very late: turns85.
      const double beat=1./Sea::pace85;
      if(frame==45){beat85=0;owed85=0;}
      // 停着又没人碰：这张不画也不送，屏幕留着上一张；界面那几层照常走
      static const bool log126=getenv("STILL_LOG");static int skipped126=0,painted126=0;static double told126=0;
      const bool rest126=frozen&&frame>=45&&!sea->fight->result&&fray&&!getenv("ALWAYS_DRAW")&&sea->same126(weather,int(d.texture.width),int(d.texture.height),now,fresh126||!resting126);
      if(log126&&(rest126?++skipped126:++painted126,now-told126>=1)){fprintf(stderr,"STILL126 停 %d 画 %d 不画 %d\n",int(frozen),painted126,skipped126);skipped126=painted126=0;told126=now;}
      if(resting126&&!frozen){delivery63={};deliveryCounts63.store(0,std::memory_order_relaxed);}      // 歇着的时候没送画，别当成掉帧
      resting126=frozen;
      if(rest126){[fray tick];return;}
      if(!frozen){
         owed85+=step;
         int due=clamp(int(lround(owed85/beat)),1,4);
         owed85=clamp(owed85-due*beat,-beat,beat);
         const int turns=Sea::turns85(due);const double span=due*beat/turns;
         for(int k=1;;k++){
            time=float((int(beat85)-1)*beat+k*span);if(k==turns)break;
            sea->draw(weather,time,span,frame++,nil,nil,nil,true);
            [self soundEvents50];
         }
         beat85+=due;dt=span;
      }else dt=beat;
   }
   // Ignore the transient wash rebuild on the first frames of a live cut.
   // This work is not part of the ongoing cost of drawing the new vessel.
   if(frame>=51)sea->budgetStep49();else sea->budget49.lead75={};
   if(deadline>0.){
      // No drawable, texture or command buffer is retained by the tally.
      // One packed count prevents a miss being attributed to the next bin.
      const uint64_t counts=deliveryCounts63.exchange(0,std::memory_order_relaxed);
      if(!frame || frame<=46)delivery63={};
      delivery63.tick(sea->budget49,sea->fastPanel49,uint32_t(counts),uint32_t(counts>>32));
      if(sea->fastPanel49 && !sea->budget49.paced){
         [d addPresentedHandler:^(id<MTLDrawable> obj){
             uint64_t delta=obj.presentedTime>0.?1ull:0x100000001ull;
             self->deliveryCounts63.fetch_add(delta,std::memory_order_relaxed);
         }];
      }
   }
   Cmd rendered=sea->draw(weather,time,frozen?0.f:dt,sea->duel&&frozen?frame:frame++,d.texture,nil,d);
#ifdef VOYAGE97
   static const bool costLog97=getenv("STREAM_LOG");
   if(costLog97){
      static std::vector<double> cost,gap;static double seen=0;
      double now=CACurrentMediaTime();cost.push_back(sea->cost97);if(seen)gap.push_back(1000*(now-seen));seen=now;
      if(gap.size()>=60){
         auto at=[](std::vector<double> v,double q){std::sort(v.begin(),v.end());return v.empty()?0:v[size_t(q*(v.size()-1))];};
         fprintf(stderr,"BATTLE_MS clock=%.1f gpu=%.2f/%.2f gap=%.2f/%.2f limited=%d\n",sea->fight->clock,at(cost,.5),at(cost,.95),at(gap,.5),at(gap,.95),sea->budget49.resolution.limited);cost.clear();gap.clear();
      }
   }
#endif
   sea->track49(rendered,sea->commit49,deadline);
   if(sea->duel){
     if(!fray){
        fray=[[FrayHUD alloc]initWithFrame:self.bounds];fray->sea=sea;fray->halt=&frozen;fray->mute=&mute50;fray->home=home97!=nil;__weak BattleView *me=self;
        fray->press=^(NSString *key,unsigned short code){BattleView *v=me;if(!v)return;v->fray->passing=YES;[v keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:v.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:code]];if(v->fray)v->fray->passing=NO;};
        [self addSubview:fray];
     }
     [fray tick];[fray tapTest];
   }
   if(sea->duel&&!frozen&&!left120)[self soundEvents50];
   if(home97&&sea->fight->result){
     // 大字念完就摊开战报，不等人点；打赢海怪，水手还有话说
     if(sea->fight->finish>(sea->fight->beast&&(sea->fight->result==1||sea->fight->departed)?17.f:sea->fight->told120()+3.5f)){__weak BattleView *view=self;dispatch_async(dispatch_get_main_queue(),^{[view leave97];});}
     else if(frame%30==0)self.window.subtitle=sea->fight->beast&&(sea->fight->result==1||sea->fight->departed)?sea->beastSays():sea->fight->result==1?(sea->fight->fate102[1]==6?@"敌旗舰逃走，我方得胜　　↵ 看战报":sea->fight->walled(sea->fight->down120())?@"炮台降旗，我方得胜　　↵ 看战报":sea->fight->fate102[1]?@"俘获敌旗舰，我方得胜　　↵ 看战报":@"敌旗舰沉没，我方得胜　　↵ 看战报"):sea->fight->result==2?@"旗舰失利　　↵ 看战报":@"两军脱离　　↵ 看战报";
   }
   if(home97&&sea->fight->beast&&(!sea->fight->result||sea->fight->result==1)&&frame%15==0)self.window.subtitle=sea->beastSays();
   if(sea->showLoad && frame%6==0){
     const auto& s=sea->book();auto crew=s.crew;
     auto &spec=shipPlan[sea->caravel];
     if(Chart::oared(sea->caravel)){
       self.window.subtitle=[NSString stringWithFormat:@"%02d · 水手 %d / 需 %d / 限 %d · 桨橹手 %.0f · 甲板 %d · 吃水 %.2f m · 纵倾 %+.2f° · 货仓 %d · 炮台 %d · 水兵室 %d",
         spec.code,crew.current,crew.required,crew.capacity,(sea->caravel==13||sea->caravel>=16?4:2)*sea->p.banks.z,crew.onDeck,spec.metres*(s.sink-spec.keel),atan(s.trim)*57.29578,s.rooms.holds,s.rooms.guns,s.rooms.quarters];
     }else self.window.subtitle=[NSString stringWithFormat:@"%02d  船长 %.1fm   静吃水 %.2fm   纵倾 %+.2f°   货仓 %d · %.0f%%   粮水 %.0f%%   炮 %d   水兵室 %d   水手 %d / 需 %d / 限 %d   值班 %d%@",
      spec.code,35*spec.metres,spec.metres*(s.sink-spec.keel),atan(s.trim)*57.29578,s.rooms.holds,s.input.trade*100,s.input.water*100,s.rooms.guns,s.rooms.quarters,crew.current,crew.required,crew.capacity,crew.onDeck,crew.current<crew.required?@" · 缺员":@""];
   }else if(sea->displayWind && frame%12==0){
     auto wind=sea->p.windSea;
     float leeway=simd_dot(Sea::bearing(sea->heading),sea->current);
     NSString* stream=simd_length(sea->current)<.01?@"无流":leeway>1.4?@"顺流":leeway< -1.4?@"逆流":@"横流";
     int minutes=int(sea->displayHour*60.f+.5f)%1440;
     if(Chart::oared(sea->caravel)){
       auto &v=sea->p;
       NSString *mode=sea->rowTitle();
       if(v.banks.w>0)mode=[mode stringByAppendingFormat:@" · %@ %.0f%%",v.banks.w>=1.f?@"锁桨":sea->banks[0].securing?@"收桨":@"展开",100*v.banks.w];
       self.window.subtitle=[NSString stringWithFormat:@"%@ · 指令 %.0f%% · 帆 %.0f%% · %.0f 对桨橹 · 每分 %.0f 循环 · 左右 %.0f / %.0f%% · 疲劳 %.0f%% · 对水 %.1f · 对地 %.1f",
         mode,100*sea->throttle,100*clamp((v.reef.x-.026f)/.974f,0.f,1.f),v.banks.z,v.rowing.z*60,100*v.banks.x,100*v.banks.y,100*v.rowing.w,v.speed,simd_length(sea->groundVelocity)];
     }else self.window.subtitle=[NSString stringWithFormat:@"%02d:%02d · %@ · 指令 %.0f%% · 主帆 %.0f%% · %@ · 真风 %.1f · 视风 %.1f · 对水 %.1f · 对地 %.1f · 流 %+.1f",minutes/60,minutes%60,stream,sea->throttle*100,sea->p.reef.x*100,sea->p.reef.z>.5f?@"抓稳":@"值班",
       hypotf(wind.x,wind.y),sea->p.flow.z*22,sea->p.speed,simd_length(sea->groundVelocity),leeway];
   }

  }
}
@end
#if !TARGET_OS_IPHONE                                     // 单独开海战的窗口，Mac 上试东西用
int battleLive(){
 [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
 auto screen=NSScreen.mainScreen.visibleFrame;
 double w=floor(min(1440.,min(.9*screen.size.width,screen.size.height*1.51))/16)*16;
 NSRect bounds=NSMakeRect(0,0,w,w*9/16);
 auto win=[[NSWindow alloc]initWithContentRect:bounds styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
 win.title=@"远航    ·    船册选船   ⇧ ← → 换船   W 海况   S 转舵   M 编队   T 配载";
 win.releasedWhenClosed=NO;
 auto view=[[BattleView alloc] initWithFrame:bounds device:MTLCreateSystemDefaultDevice()];
 view.colorPixelFormat=MTLPixelFormatBGRA8Unorm;view.preferredFramesPerSecond=60;
 CAMetalLayer *layer=(CAMetalLayer*)view.layer;
 layer.backgroundColor=NSColor.blackColor.CGColor;
 view.paused=YES;
 // Leave one spare drawable for a late compositor on high-refresh
 // panels. Keep the usual one-frame request and avoid an extra slot
 // on locked and 60 Hz screens.
 if(@available(macOS 14.0,*)){
    layer.maximumDrawableCount=(!getenv("SAIL_LOCK_60") && win.screen.maximumFramesPerSecond>=120)?3:2;
 }
 win.animationBehavior=NSWindowAnimationBehaviorNone;
 win.delegate=view;win.contentView=view;win.contentMinSize=NSMakeSize(960,540);
 // Let AppKit service its launch timers while the device creates
 // pipelines and textures. Only the main queue owns the view, events,
 // pre-roll and presentation. Never tick a partially initialised sea.
 const int width=int(view.drawableSize.width),height=int(view.drawableSize.height);
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
   @autoreleasepool{
     Sea *built=new Sea(width,height);
     dispatch_async(dispatch_get_main_queue(),^{
       [view prepareVoyage:built];
       if(!getenv("SEA_DUEL"))[view buildChart];
       [win center];[win makeFirstResponder:view];
       [win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
       [win displayIfNeeded];[view updateSailingActivity];
       if(@available(macOS 14.0,*)){
          dispatch_async(dispatch_get_main_queue(),^{
             [view startClock:layer];
          });
       }else{
          view.delegate=view;
          view.paused=NO;
       }
     });
   }
 });
 [NSApp run];return 0;
}
#endif
#ifdef VOYAGE97
#include "aboard97.inc"           // 海战接到航行的窗口里
#endif
