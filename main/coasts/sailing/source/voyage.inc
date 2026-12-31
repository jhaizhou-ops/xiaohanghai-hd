void stillHUD(Sea&,int,int,float);
int slipOnce();                                               // sea_slip.mm：船台画一张就走，备着色器用
// 新造的海走满 45 格，让浪和船身稳下来，最后一格整张画。回真就是成了。水面是一格接一格算的，有一格没算成，后头的都不作数
static bool rollUp(Sea &sea,int sky,Tex out,Away::Job *job=nullptr){
 vector<Cmd> all;
 for(int i=0;i<44;i++){if(job&&i&&job->due()){[all.back() waitUntilCompleted];job->rest();}all.push_back(sea.draw(sky,(i-45)/15.f,1.f/15,i,nil,nil,nil,true));}
 all.push_back(sea.draw(sky,-1.f/15,1.f/15,44,out));[all.back() waitUntilCompleted];
 for(Cmd c:all)if(c.error){NSLog(@"造海没走成，要重来：%@",c.error);return false;}
 return true;
}
// 后台线程造海用：没走成就等人回来从头再走，最多三趟
static void rollUp(Sea &sea,int sky,Away::Job &job){Tex out=sea.make(sea.W,sea.H,MTLPixelFormatBGRA8Unorm);for(int n=0;n<3&&!rollUp(sea,sky,out,&job);n++)job.rest();}
// 把别家船的尾流底图当场推一遍，原样写进文件：几个配方数，再逐级小图。pack/wake.py 用它装箱子、查过期
static int wakeOnce(const char *path){
 // 当场推的会带进出海那一刻的浪、自己那条船的吃水歪斜和船头朝向。这里全钉死：平海、底图认的那型船（11 型，船厂编号 20）、收着帆船身端正、11 号港的朝向、不看存档
 for(auto &k:{"FLAT_SEA","WORLD_TEST","AT_ANCHOR"})setenv(k,"1",1);setenv("SHIP_CODE","20",1);setenv("ORIGIN","11",1);for(auto &k:{"SEA_VOYAGE","AT97","DEST","OFFING_WATCH"})unsetenv(k);
 Sea::cook87()=true;const auto kept=std::make_unique<Sea>(640,360);Sea &sea=*kept;Cmd c=sea.draw(0,0,1.f/15,0,nil,nil,nil,true);[c waitUntilCompleted];if(c.error||!sea.print87)return 1;
 const double spent=(c.GPUEndTime-c.GPUStartTime)*1000;c=[sea.queue commandBuffer];auto b=[c blitCommandEncoder];size_t at=0;Buf out=[sea.dev newBufferWithLength:Sea::wide87*Sea::tall87*16 options:MTLResourceStorageModeShared];
 for(int i=0;i<Sea::levels87;i++){const int w=Sea::wide87>>i,h=Sea::tall87>>i;[b copyFromTexture:sea.print87 sourceSlice:0 sourceLevel:i sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:out destinationOffset:at destinationBytesPerRow:w*8 destinationBytesPerImage:w*h*8];at+=w*h*8;}
 [b endEncoding];[c commit];[c waitUntilCompleted];FILE *f=c.error?nullptr:fopen(path,"wb");if(!f)return 1;
 const bool ok=fwrite(Sea::recipe87,sizeof(Sea::recipe87),1,f)==1&&fwrite(out.contents,at,1,f)==1;fclose(f);fprintf(stderr,"[尾流] 推了一遍，%s，显卡 %.0f 毫秒\n",sea.dev.name.UTF8String,spent);return !ok;
}
int seaShots(int argc,char **argv){@autoreleasepool{
 if(argc==3&&!strcmp(argv[1],"wake"))return wakeOnce(argv[2]);
 if(argc==2&&!strcmp(argv[1],"yard"))return slipOnce();
 if(argc<6){fprintf(stderr,"usage: ocean [raw|test] rig(1-5) width[xheight[@points]] frames fps [start time]\n");return 1;}
 int s=atoi(argv[2])-1,w=atoi(argv[3]),h=strchr(argv[3],'x')?atoi(strchr(argv[3],'x')+1):w*9/16,n=atoi(argv[4]),fps=atoi(argv[5]);
 if(s<0||s>=5||w<320||w%4||fps<1||n<1)return 1;
 float start=argc>6?atof(argv[6]):0;
 bool raw=strcmp(argv[1],"raw")==0;
 const auto kept=std::make_unique<Sea>(w,h);Sea &sea=*kept;if(sea.streamLog)fprintf(stderr,"STARTUP %lu\n",(unsigned long)sea.dev.currentAllocatedSize);
 if(getenv("SHOWN_H"))sea.tall123=float(atof(getenv("SHOWN_H")))/h;      // 离屏出画小了的那一档：上屏有多高，远近细节照它判
 sea.rig=s;if(getenv("GUN"))sea.gunOverride=clamp(atoi(getenv("GUN")),0,5); s=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;
 if(getenv("GUN")&&sea.caravel>=2)sea.pickedGun[sea.caravel]=sea.gunOverride;
 if(getenv("PLATE"))sea.armorOverride=clamp(atoi(getenv("PLATE")),0,2);
 if(getenv("BANKS"))sea.banksOverride=clamp(atoi(getenv("BANKS")),0,15);
 if(getenv("WIND")){sea.wind=atof(getenv("WIND"));sea.customWind=true;}
 if(getenv("YAW"))sea.yaw=atof(getenv("YAW"));
 if(getenv("SHOT"))sea.shot=atoi(getenv("SHOT"));
 sea.runup=getenv("RUNUP")!=nullptr;sea.veer=getenv("VEER")!=nullptr;sea.helm=getenv("COURSE")!=nullptr;sea.ramp=getenv("RAMP")!=nullptr;sea.inspect=getenv("DOCK")!=nullptr;
 if(getenv("FLEET")){sea.count=atoi(getenv("FLEET"))==3?2:4;sea.practice=getenv("DRILL")!=nullptr;}
 if(getenv("THROTTLE"))sea.throttle=clamp(float(atof(getenv("THROTTLE"))),0.f,1.4f);
 if(getenv("TITLESEA"))sea.openAtSea97(atof(getenv("TITLESEA")));      // 标题底下那片海，从开场第几秒起
 sea.spin=getenv("SPIN")!=nullptr; Tex out=sea.make(w,h,MTLPixelFormatBGRA8Unorm);
 size_t size=w*h*4; Buf buf[3];Cmd q[3];
 if(raw)for(auto& b:buf)b=[sea.dev newBufferWithLength:size options:MTLResourceStorageModeShared];
 for(int a=0;a<45;a++){@autoreleasepool{auto c=sea.draw(s,start+(a-45)*.066667f,.066667f,a,out,nil,nil,a<40);if(a==44)check(c);}}
 const bool serial=getenv("SERIAL")!=nullptr;vector<double> ms;auto begin=chrono::steady_clock::now();
 for(int i=0;i<n+3;i++){@autoreleasepool{
    int j=i%3;
    if(i>=3){check(q[j]);ms.push_back((q[j].GPUEndTime-q[j].GPUStartTime)*1000);if(sea.nav.cameraRig.aloft>=0&&getenv("LOFT_LOG"))fprintf(stderr,"MS %d %.3f\n",i-3,ms.back());
      if(raw&&fwrite(buf[j].contents,1,size,stdout)!=size)return 3;}
    static const double pan=getenv("PANVIEW")?atof(getenv("PANVIEW")):0;if(pan){auto &m=sea.nav;m.view+=pan;m.cameraRig.reset(m.view);m.cameraRig.fixed=true;}      // PANVIEW：镜头每张匀转多少弧度，回归里查反光带用
    if(static const char *const later=getenv("REGROW");later&&!i){setenv("GROWN",later,1);sea.towns103(sea.stages);if(sea.nav.berthed)sea.faceOut97(),sea.nav.manual(),sea.nav.sail=1;}      // 走查：海照旧档造好了，露面前这座城升了档（写法同 GROWN）。次序和真出港一样（town.inc 的 launch、putToSea）：岸上重铺，摆好船队，才画头一张，然后往外直开
    sea.weave116(double(i)/fps);
    if(i<n)q[j]=sea.draw(s,start+float(i)/fps,1.f/fps,i+45,out,raw?buf[j]:nil);if(i<n&&serial)[q[j] waitUntilCompleted];     // SERIAL：一帧做完再发下一帧。三帧叠着排队时，顶点活会和上一帧重叠着计时
 }}
 double dt=chrono::duration<double>(chrono::steady_clock::now()-begin).count();stillHUD(sea,w,h,strchr(argv[3],'@')?atof(strchr(argv[3],'@')+1):0);
 sort(ms.begin(),ms.end());if(sea.streamLog)fprintf(stderr,"LAND refresh=%u reuse=%u deposits=%u\n",sea.gridRefreshes,sea.gridHits,sea.bankUpdates);
 fprintf(stderr,"%s %s scene=%d %dx%d %d frames GPU_ms p50=%.3f p95=%.3f p99=%.3f max=%.3f wall_s=%.2f fps=%.2f\n",sea.dev.name.UTF8String,argv[1],s+1,w,h,n,ms[n/2],ms[int(n*.95)],ms[int(n*.99)],ms.back(),dt,n/dt);
 return 0;
}}
#include "instruments.h"
#include "../../../play/cheat/cheat.h"
#include "skydrift.h"
#include "pacing.inc"
#include "../../../play/homeport/signs.inc"
#include "hud.inc"
#include "../../../ui/logbook/pen.h"
#include "titleboard.inc"

struct Hand97{int kind=0,clicks=0;NSPoint from{},last{},still{};double base=0,since=0,stillAt=0;};   // 1 刚按下 15 按住天空停够了，还没拖 2 天气 3 时辰 4 转头 7 竖着拖推拉远近 8 滚轮推拉 9 舵轮 10 按在海图名册上 11 拖名册 12 转帆 13 按在海图上 14 拖海图
@interface OceanView:MTKView<NSWindowDelegate,CAMetalDisplayLinkDelegate>{
  Sea* sea;                                                  // 人在城里的时候是空的，见 town.inc 的 strikeSea
  std::unique_ptr<Sea::Berthed103> berthed;
  Sea *risen;BOOL rising,called,quay;int calledPort;       // 出港：造好等着的海；正在造；内核已经睡下，等海
  int state,weather;
  float time;
  double last;
  unsigned frame;
  BOOL frozen,unsettled;                          // unsettled：海还没走稳就切到了后台，见 clock.inc 的 rollIn
  double hiddenStart;
  FrameMotion motion;
  std::recursive_mutex sceneGate;
  std::atomic<bool> surfaceVisible,hudPending,halted;
  id visibleActivity;
  NSThread *displayThread;
  CAMetalDisplayLink *ticker;
  CAMetalLayer *surface;
  bool worldTest,townTest;
  unsigned observedFrames;
  shared_ptr<WindowPace> pace;
  int smokeStep;
  BOOL turning;                                  // 在海上读了别的档，正在换过去
  BOOL townTask,townAsleep,titled;double townTime;NSView *cover;TitleBoard *board;       // 在城里（或正在进去）；内核在海上睡着，能递指令。都不是：内核还没起来。头一次开，停在标题；cover 是开场淡入前盖着的黑底；board 是标题的 logo 和选单
  std::atomic<bool> engaged;
  std::atomic<bool> asleep,sheetFull;                      // sheetFull：内核那一层整个摆上来了，没在化开
  BOOL folded120;                                          // 海面还没好，战报先收了
  std::atomic<bool> waking120;          // 打完到海面重新画出来这一段：后台要拿着场景锁装，主线程别去要锁，只认战报
  BOOL battleReady;double testEnd;
  NSString *voyageTitle;
  PilotHUD *hud;
  Hand97 hand;double rolled;
}
@end
@implementation OceanView
#include "fill.inc"
#include "hunt.inc"
#include "../../../play/homeport/ashore.inc"
#include "../../../play/homeport/room.inc"
#include "../../../play/landmark/wonder.inc"
#include "murmur.inc"
#include "watch.inc"
#include "town.inc"
#include "../../../play/homeport/deed.inc"
#include "../../../play/homeport/focus.inc"
#include "encounter.inc"
#include "risen.inc"
static BOOL leaping,arriveSoon;                            // 瞬间移动正换着地方；到岸页点过了，装好就走。见 play/cheat/leap.inc
#include "skydrift.inc"
#include "controls.inc"
#include "../../../play/cheat/leap.inc"

-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyUp:(NSEvent*)ev{if(ev.keyCode==123||ev.keyCode==124)[self turnUp:ev.keyCode==123?-1:1];if(hud&&hud->building)[self hurry:NO];if(core_street().superview)[core_street() keyUp:ev];}      // 标题上的键转给了内核，抬手也要转，不然那个键一直算按着
-(void)keyDown:(NSEvent*)ev{
    if(waking120){[self reportKey:ev];return;}                // 海面还在后台装，锁在它手上：这会儿只认战报
    std::lock_guard<std::recursive_mutex> lock(sceneGate);
  if(titled){if(board)[core_street() keyDown:ev];else [self hoist];return;}if(townTask||engaged.load())return;if(leaping){if(!ev.isARepeat)arriveSoon=YES;return;}if([self reportKey:ev])return;
  if(ev.keyCode==53 && hud && hud->plate){hud->plate=NO;hud.needsDisplay=YES;return;}
  if(ev.keyCode==53 && hud && hud->chart){[self foldMap];return;}
  if(hud&&hud->vista){if(!ev.isARepeat)[self shutVista];return;}
  if(hud&&(hud->room||hud->deed)){if(!ev.isARepeat)[self focusKey:ev.keyCode];return;}
  if(hud&&(hud->building||hud->ranked)){if(ev.keyCode==36||ev.keyCode==49)[self hurry:YES];return;}      // 按住快进，抬手见 keyUp
  if([self handKey:ev])return;
  if(ev.keyCode==53){[NSApp terminate:nil];return;}
  NSString* str=ev.charactersIgnoringModifiers;
  if(hud && hud->chart && ([str isEqualToString:@" "]||[str isEqualToString:@"r"]))return;
  if([str isEqualToString:@" "]){frozen=!frozen; halted=frozen;last=0;[self refreshRoute];return;}
  if([str isEqualToString:@"f"]&&!(hud&&hud->chart)){display_full_set(-1);return;}
  if([str isEqualToString:@"r"]&&!(sea&&sea->ledger103)){if(sea)sea->nav.reset(getenv("ORIGIN")?atoi(getenv("ORIGIN")):11);halted=frozen=NO;time=0;frame=0;if(sea)sea->elapsedVoyage=0;return;}
  if(!sea)return;
#include "keyboard.inc"

  // Player views never detach from the ship. Do not let legacy inspection
  // keys select rigging close-ups, dry dock or the free shoreline cameras.
  if(getenv("OCEAN_CAPE") && [@[@"Y",@"J",@"V",@"L",@"R",@"B",@"j",@"k",@"y",@"\t"] containsObject:str])return;
  if(frozen){halted=frozen=NO;last=0;}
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
  if([str isEqualToString:@"y"]){
    sea->cut=false;
    sea->showLines=!sea->showLines;sea->count=0;sea->shot=3;
    sea->spin=sea->helm=false;sea->yaw=sea->p.yaw;sea->heading=sea->yaw;
    self.window.subtitle=sea->showLines?@"型线检查 · A 环视 · 左右转向 · Y 回海面":@"全船近航 · Y 查看水下船型";
    time=0;frame=0;return;
  }
  if([str isEqualToString:@"s"]){sea->helm=!sea->helm;sea->spin=false;sea->yaw=sea->p.yaw;sea->heading=sea->yaw;}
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
  if([str isEqualToString:@"b"]){sea->sweep=false;sea->customWind=true;sea->veer=!sea->veer;sea->wind=sea->heading;self.window.subtitle=sea->veer?@"来风左右变化":@"结束变风";}
  if([str isEqualToString:@"d"]){
    sea->runup=!sea->runup;sea->spin=sea->helm=false;
    time=0;frame=0;frozen=NO;
    self.window.subtitle=sea->runup?@"静止 → 加速 → 全速 → 停船":@"手动航行";
  }
  if(sea->caravel>=7 && [str.lowercaseString isEqualToString:@"u"] && (ev.modifierFlags&NSEventModifierFlagShift)){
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
  if((ev.keyCode==33)||(ev.keyCode==30)||[str.lowercaseString isEqualToString:@"t"]){
    int &actual=sea->muster.sailors[0][sea->caravel];
    if(![str.lowercaseString isEqualToString:@"t"])actual=clamp(book.crew.current+(ev.keyCode==33?-1:1)*((ev.modifierFlags&NSEventModifierFlagShift)?10:1),0,book.crew.capacity);
    else if(ev.modifierFlags&NSEventModifierFlagShift)actual=min(book.crew.capacity,book.crew.required);
    sea->showLoad=true;
    return;
  }
  if([str isEqualToString:@"n"]){
    sea->identity=(sea->identity+1)%4;
    self.window.subtitle=(@[@"本色 · 无徽",@"葡萄牙 · 基督骑士团",@"1588 年巴尔德斯分舰队 · 圣地亚哥",@"私家罗盘 · 虚构"])[sea->identity];
    return;
  }
  if([str isEqualToString:@"`"] || ev.keyCode==50){
    sea->caravel=sea->caravel==7?8:7;sea->shot=3;time=0;frame=0;
    self.window.subtitle=sea->caravel==7?@"28 · 福建海船 · ` 换船 · Shift U 提舵":@"27 · 近海小船 · ` 换船 · Shift U 提舵";
    return;
  }
  if(ev.keyCode==36||ev.keyCode==76||[str isEqualToString:@"\r"]){
    sea->caravel=sea->caravel==5?6:5;sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->caravel==5?@"05 · 轻盖伦 · 回车换船 · Tab 剖舱 · M 混编":@"04 · 卡瑞克 · 回车换船 · Tab 剖舱 · M 混编";
    return;
  }
  if([str isEqualToString:@"9"]){
    sea->caravel=sea->caravel==3?4:3;
    sea->shot=3;frame=0;time=0;
    self.window.subtitle=sea->caravel==3?@"02 · 方帆卡拉维尔 · 9 瑙船 · Y 型线 · M 编队":@"03 · 瑙船 · 9 方帆卡拉维尔 · Y 型线 · M 编队";
    return;
  }
  if([str isEqualToString:@"7"]){
    if(sea->caravel!=2){sea->caravel=2;sea->shot=3;frame=0;time=0;}
    self.window.subtitle=@"01 · 双桅拉丁帆卡拉维尔 · T 水手 · Y 型线 · M 混编";
    return;
  }
  if([str isEqualToString:@"6"]){
    if(sea->caravel!=1){
       sea->caravel=true; sea->shot=3; frame=0; time=0;
    }
    self.window.subtitle=@"三桅卡拉维尔 · T 水手 · M 混编";
    return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"h"]){
    sea->activePlate()=(sea->activePlate()+1)%3;
    self.window.subtitle=[NSString stringWithFormat:@"追加装甲 %d 层",sea->activePlate()];return;
  }
  if(sea->caravel>=2 && [str.lowercaseString isEqualToString:@"p"] && (ev.modifierFlags&NSEventModifierFlagShift)){
    load.banks=(book.rooms.guns+1)%(sea->caravel>=4&&sea->caravel!=8?5:3);sea->showLoad=true;return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"p"]){
    sea->activeEnds()=(sea->activeEnds()+1)%6;
    self.window.subtitle=(@[@"标准首尾装备",@"艏炮",@"艉炮",@"艏炮和艉炮",@"撞角",@"撞角和艉炮"])[sea->activeEnds()];return;
  }
  if(sea->caravel>=2 && [str isEqualToString:@"g"]){
    int& gun=sea->pickedGun[sea->caravel];gun=(int(sea->p.ordnance)+1)%6;
    self.window.subtitle=(@[@"霰弹",@"曲射",@"加农曲射",@"加农",@"重加农",@"连射"])[gun];return;
  }
  if(sea->caravel && [@[@"h",@"g",@"p",@"j",@"k"] containsObject:str]){
    self.window.subtitle=@"此功能限盖伦船 · 1–5 切回盖伦船";return;
  }
  if([str isEqualToString:@"h"]){
    int a=sea->armorOverride<0?sea->plating[state]:sea->armorOverride;
    sea->armorOverride=(a+1)%3;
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
  if([str isEqualToString:@"z"]||[str isEqualToString:@"Z"]){
    if(getenv("OCEAN_CAPE") && (ev.modifierFlags & NSEventModifierFlagShift))return;
    if(sea->count){sea->count=0;sea->shot=0;time=0;frame=0;}
    else if(!sea->caravel && (ev.modifierFlags & NSEventModifierFlagShift))sea->shot=(sea->shot+1)%15;
    else sea->shot=sea->shot==0?3:sea->shot==3?2:sea->shot==2?1:0;
    self.window.subtitle=(@[@"全船",@"航行远景",@"跟航",@"整船近航",@"船首卷浪",@"低位迎浪",@"甲板值更",@"舷炮特写",@"拉索",@"舵位",@"船首瞭望",@"船板近景",@"换岗",@"补帆细节",@"收缆细节"])[sea->shot];
  }
  if([str isEqualToString:@"a"]){sea->helm=false;sea->spin=!sea->spin;sea->yaw=sea->p.yaw-(sea->spin?.27f*time:0);sea->heading=sea->p.yaw;}
  if([str isEqualToString:@"m"]){
    sea->showLines=sea->cut=false;
    sea->count=sea->count==4?0:sea->count+2;
    sea->practice=false;sea->closeRanks=false;
    sea->shot=0;time=0;frame=0;
    self.window.subtitle=sea->count?@"舰队 · C 收拢或展开 · S 转向":@"单船";
  }
  if([str isEqualToString:@"c"] && sea->count){
    sea->practice=false;sea->closeRanks=!sea->closeRanks;
  }
  if([str isEqualToString:@"G"] && getenv("OCEAN_CAPE")){
    NSString *path=[NSFileManager.defaultManager.currentDirectoryPath stringByAppendingPathComponent:@"atlas/index.html"];
    stage_open(path);return;
  }
  if([str isEqualToString:@"C"]){
    sea->coast=!sea->coast; self.window.subtitle=sea->coast?@"近岸":@"外海";return;
  }
  if([str isEqualToString:@"W"]){
    sea->frontDemo=sea->handVeil=false;weather=(weather+1)%6;skies.held=true;sea->gentle=false;sea->newSky=true;
    self.window.subtitle=(@[@"晴朗",@"多云涌浪",@"风暴",@"薄云长涌",@"风暴云隙",@"海雾"])[weather];
  }
  if([str isEqualToString:@"o"]||[str isEqualToString:@"."]||[str isEqualToString:@","]){
    bool cycle=[str isEqualToString:@"o"];
    sea->manualTime=true;sea->hour=sea->displayHour;
    sea->dayLength=cycle && !sea->dayLength?sea->cycleSeconds:0.f;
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
    self.window.subtitle=sea->frontDemo?@"循环风暴 · ⇧W 恢复手动":@"手动海况";
  }
  int value=str.intValue;
  if(value>0&&value<=5){
     if(sea->caravel){sea->caravel=false;frame=0;time=0;}
     state=value-1;sea->rig=state;sea->gunOverride=sea->banksOverride=sea->armorOverride=-1;self.window.subtitle=@"";}
}
-(void)windowWillClose:(NSNotification*)note{halted=true;[self finishActivity];if(ticker && displayThread)[ticker performSelector:@selector(invalidate) onThread:displayThread withObject:nil waitUntilDone:NO];[NSApp terminate:nil];}
-(void)prepareVoyage{
    warmPipes();
    [self padOn];
  @autoreleasepool{
    double stamp=CACurrentMediaTime();
    // AppKit initializes this class on the first window update, loading
    // the writing tools framework on the UI thread. Warm the class alone.
#if !TARGET_OS_IPHONE
    (void)[NSTextInputContext class];
#endif
    if(getenv("WORLD_TEST"))fprintf(stderr,"PREP input_ms=%.3f\n",1000.*(CACurrentMediaTime()-stamp));
   // SEA_DUEL 是单开一仗的走查开关，电脑上由 main/ocean.mm 领去海战那个窗口。手机、安卓一开机就到这儿：这片海读了它会当自己在打仗，可没人叫过 startDuel，头一张画就往没分配的内存里抄（安卓线 12-27、12-28、12-29 三回当成新毛病报过）
   if(!sea&&getenv("SEA_DUEL")){fprintf(stderr,"[RED] SEA_DUEL 在这儿不管用：手机、安卓没有单开一仗的窗口，照常出海。要走海战用 TEST_ENCOUNTER=1\n");unsetenv("SEA_DUEL");}
   if(!sea){const simd_int2 z=Sea::opening(self.drawableSize.width,self.drawableSize.height);sea=new Sea(z.x,z.y);
     state=sea->rig=0;
     if(getenv("OCEAN_CAPE")){
       [self trim:sea];[self openCurtain];
       weather=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;
       self.window.subtitle=@"整船近航 · ⇧G 海图 · ⇧W 海况 · 0 风暴过境 · 逗号和句号切换时刻 · O 昼夜 · Z 视距 · R 重播";
     }else{
        sea->throttle=.25f;self.window.subtitle=@"慢航 25% · X 停船";
     }
   }

    surfaceVisible=false;hudPending=false;halted=false;
    double built=CACurrentMediaTime();
    // The normal 45 simulation ticks are part of startup. No drawable
    // is held while starting Metal, decoding the chart, or preparing fonts.
    // Run the last pre-roll frame through the full render passes. This
    // primes first-use pipeline state without advancing navigation.
    [self rollIn];
    [self refreshRoute];
    [hud primeDisplay];
    if(getenv("WORLD_TEST"))fprintf(stderr,"PREP engine=%.3f hud_waves=%.3f\n",1000.*(built-stamp),1000.*(CACurrentMediaTime()-built));
  }
}
#include "clock.inc"
@end
MTKView *seaView(CGRect at){                                 // 航行的画面；开窗口是各家外壳的事
 auto view=[[OceanView alloc] initWithFrame:at device:MTLCreateSystemDefaultDevice()];
 view.colorPixelFormat=MTLPixelFormatBGRA8Unorm;view.preferredFramesPerSecond=60;view.paused=YES;view.layer.backgroundColor=NSColor.blackColor.CGColor;
#if TARGET_OS_IPHONE
 view.multipleTouchEnabled=YES;                            // 不开就只认头一根手指：捏合、推着舵另一手转头都没了。放这儿，iPhone、安卓哪家外壳都漏不掉（内测 某位玩家）
#endif
 return view;
}
#if !TARGET_OS_IPHONE                                     // 手机上开窗口在 app/ios/main.mm
#ifndef _WIN32
double prepDone(){return pipesDone;}
#include "app/prep.inc"
// 显卡程序全备好了再造海、进标题。备过的一眨眼就完，窗口还没亮就好了；头一次、换过着色器的更新要等一阵，放准备页。和手机（ios/main.mm）、Windows（port/gpu/start.mm）同一个次序
static void openSea(OceanView *sea,NSWindow *win,Prep *page,int n){
 auto show=^{[win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];};
 if(pipesWarm<99){NSView *under=win.contentView;const NSSize z=under.bounds.size;
  if(n==30||(page&&!NSEqualSizes(page.frame.size,z))){Prep *was=page;page=[[Prep alloc]initWithFrame:under.bounds];if(was)[page start:was.reached];[under addSubview:page];[was away];if(n==30)show();}      // 拉大窗口、按全屏：照新大小重摆一张
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW,20*NSEC_PER_MSEC),dispatch_get_main_queue(),^{openSea(sea,win,page,n+1);});return;}
 void(^go)(void)=^{win.contentView=sea;if(page){page.frame=sea.bounds;[sea addSubview:page];}[sea prepareVoyage];[win makeFirstResponder:sea];if(!page)show();
  dispatch_async(dispatch_get_main_queue(),^{[win displayIfNeeded];[CATransaction flush];[sea beginClock];if(page)[NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=1.2;page.animator.alphaValue=0;} completionHandler:^{[page away];}];});};
 if(page)[page finish:go];else go();
}
#endif
int seaLive(){
 [NSApplication sharedApplication];[NSApp setActivationPolicy:(getenv("WORLD_TEST")||getenv("TOWN_TEST"))?NSApplicationActivationPolicyAccessory:NSApplicationActivationPolicyRegular];

 // Initialize this app's menu bar before the first window update.
 // Otherwise HIToolbox builds it lazily in a delayed input-menu callback.
 NSMenu *bar=[NSMenu new], *appMenu=[NSMenu new];
 NSMenuItem *item=[bar addItemWithTitle:@"小航海时代" action:nil keyEquivalent:@""];
 NSMenuItem *whole=[appMenu addItemWithTitle:@"切换全屏" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];whole.keyEquivalentModifierMask=NSEventModifierFlagControl|NSEventModifierFlagCommand;      // 系统的老规矩：⌃⌘F
 [appMenu addItemWithTitle:@"退出小航海时代" action:@selector(terminate:) keyEquivalent:@"q"];
 item.submenu=appMenu; NSApp.mainMenu=bar;
 [NSApp finishLaunching];
 if((getenv("WORLD_TEST")||getenv("TOWN_TEST"))&&NSApp.active)[NSApp deactivate];
 auto screen=NSScreen.mainScreen.visibleFrame;
 double w=floor(min(1440.,min(.9*screen.size.width,screen.size.height*1.51))/16)*16;
 if(getenv("WORLD_TEST")&&getenv("QA_MONITOR"))w=min(w,640.);
 NSRect bounds=NSMakeRect(0,0,w,getenv("WIN_RATIO")?round(w/atof(getenv("WIN_RATIO"))):w*9/16);      // WIN_RATIO：宽是高的几倍，录手机样子的片子用
 bool testing=getenv("WORLD_TEST")||getenv("TOWN_TEST");
 NSWindow *win=[(testing?[NSPanel alloc]:[NSWindow alloc]) initWithContentRect:bounds styleMask:(testing?NSWindowStyleMaskNonactivatingPanel:0)|NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
 win.title=@"小航海时代";
 if(testing){
     // Optional visible monitor on busy desktops. Keep real 4K drawable
     // allocation, non-activating corner panel and click-through behaviour.
     if(getenv("QA_MONITOR")){win.level=NSFloatingWindowLevel;win.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary;if(!getenv("QA_SEE"))win.alphaValue=.004;}      // 浮着才有帧（被盖住的窗口系统不让画），但人在用这台电脑：透到看不见，鼠标也穿过去。别的会话在同一台机器上测全屏时，也跟到那一屏上去，不然整个被挡住、一格都不画。要从屏幕上录窗口的给 QA_SEE=1
     if(getenv("WIN_RATIO"))win.level=NSFloatingWindowLevel;      // 录片子的，别让旁边的窗口盖住
     win.hidesOnDeactivate=NO;win.ignoresMouseEvents=YES;
     [(NSPanel*)win setBecomesKeyOnlyIfNeeded:YES];
 }
 win.animationBehavior=NSWindowAnimationBehaviorNone;
 win.releasedWhenClosed=NO;
 auto view=(OceanView*)seaView(bounds);view.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
 win.delegate=view;win.contentMinSize=NSMakeSize(960,540);
#ifndef _WIN32
 if(!testing){NSView *under=[[NSView alloc]initWithFrame:bounds];under.wantsLayer=YES;under.layer.backgroundColor=NSColor.blackColor.CGColor;win.contentView=under;[win center];display_window((__bridge void*)win);warmPipes();openSea(view,win,nil,0);[NSApp run];return 0;}
#endif
 win.contentView=view;
 [win center];if(getenv("QA_PLACE"))display_window((__bridge void*)win);if(testing && getenv("QA_MONITOR"))[win setFrameTopLeftPoint:NSMakePoint(NSMaxX(screen)-w-8,NSMaxY(screen)-8)];[view prepareVoyage];[win makeFirstResponder:view];[win orderFrontRegardless];dispatch_async(dispatch_get_main_queue(),^{[win displayIfNeeded];[CATransaction flush];[view beginClock];});[NSApp run];return 0;
}
#endif
