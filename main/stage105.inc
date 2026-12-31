// 白刃战上屏：旗舰贴上敌船、照原版规则打起来之后，画面从海战切到甲板，演完带着结果回来。单挑、全员一对一都走这里。
// 打的场景是 melee/scene.mm（进场给 MeleeEnter，离场交 MeleeLeave），背景也是它画；规则在 solorules105.inc。这里只管切进切出、让海战腾地方、把输入递过去。
// 窗口里和离线出片走同一段代码。
#include "app/options.h"
#include "app/shell.inc"
#include "melee/foley.h"
struct Stage105{
 // 这一场在后台开，画面不等。镜头推完才动手（go）：海战让出显存、素材寄存，白刃战开场（done）
 struct Yard{dispatch_semaphore_t go=dispatch_semaphore_create(0),done=dispatch_semaphore_create(0);Stock *stock=nil;id<Scene> bout=nil;NSString *why=nil;bool on=false,sent=false;std::atomic<bool> quit{false};} yard;
 enum{Idle,Leave,Wait,Play,Show,Close,Back,Home};int phase=Idle;double age=0,called=0;bool skip=false,quiet=false;
 struct End{int serial=0,won=0,bust[2]{-1,-1},fell[2]{};std::string name[2],say;}end;      // 单挑的收场页：谁胜、两边是谁、旗舰各折几人、败者说什么；画法在 coasts/sailing/source/verdict.inc，摆放在 frayhud.inc
 Tex still;id<MTLRenderPipelineState> plain=nil,veil=nil;id<MTLCommandQueue> lane=nil,dark=nil;Screen screen{};float swell=0;double creak=0;      // 浪多大；船身再过几秒吱呀一声
 Stock *stock=nil;id<Scene> bout=nil;MeleeLeave result{};bool told=false;double waited=0;int key=0,sky=0;bool offline=false;Mixer56 *mixer=nullptr;bool hushed=false;
 static constexpr double Fade=.28,Push=1.15,Told=3.9,Rest=7.5;       // 收场页：几秒演完、几秒自己收
 ~Stage105(){shut();}
 // 每画一格问一次：贴上以前先让白刃战在后台排好下一局，只占内存；打起来了就回 true，从此画面归这里
 bool watch(Sea &sea){
   if(yard.on)return true;                                  // 后台正动着这片海
   auto &g=*sea.fight;auto &s=g.solo105;if(!sea.duel)return false;
   if(s.all.hands.empty()&&sea.frame105>=45){sea.party105();if(!g.shipless(1)){MeleeEnter q{};q.type[0]=g.deck105();s.stage=melee_staged(&q);g.prepare105();}}      // 打海怪、打炮台没有单挑，但船上的人照样会伤、会说话
   if(g.shipless(1))return false;
   static const float ram=getenv("SOLO_RAM")?atof(getenv("SOLO_RAM")):0;if(ram>0&&!s.called&&g.clock>=ram-1){sea.ram105=true;      // 测试和出片用：一路贴上，SOLO_RAM=1 是一开战就贴，=13 是第 12 秒起。照敌船过一会儿的位置打舵，要转大弯就收半帆，不然船快了只会绕着它转圈
     const auto &a=g.b[0],&f=g.b[1];const auto to=f.at-a.at+f.vel*std::min(1.2f,simd_length(f.at-a.at)/std::max(6.f,simd_length(a.vel)));
     const float off=remainderf(atan2f(to.y,to.x)-sea.heading,6.2831853f);sea.yaw=sea.heading+std::clamp(off,-1.3f,1.3f);sea.throttle=fabsf(off)>.35f?.5f:1;g.assist=false;}
   if(s.called)return true;
   if(!s.stage)return false;const int now=s.set&&!g.result?s.serial+1:0;if(key==now)return false;
   key=now;if(!now){melee_plan(nullptr);return false;}auto e=s.enter;e.type[0]=g.deck105();e.type[1]=g.code[1];melee_plan(&e);return false;
 }
 void hand(SceneInput i){if(phase==Show)skip=true;else if(phase==Play&&bout&&!told)[bout input:i];}
 void tap(float x,float y){SceneInput i={INPUT_DOWN};i.x=x;i.y=y;hand(i);}      // 画布坐标
 void press(NSString *k){                                  // 收场页上空格、回车、Esc 都是往下走，别的键归场景
   if(!k.length)return;const unichar c=[k characterAtIndex:0];if(phase==Show&&!strchr(" \r\x1b",c))return;SceneInput i={INPUT_KEY};i.key=c;hand(i);}
 // 画一格。每一刷都画：人物每秒 24 格，铜环、火绳跟着屏幕走
 bool step(Sea &sea,int weather,double dt,Tex out,id<CAMetalDrawable> drawable,Buf read,Mixer56 *mix,bool mute){
   auto &s=sea.fight->solo105;if(!veil)build(sea,out);mixer=mix;offline=read!=nil;if(mute&&!hushed&&mix)mix->stop();shellQuiet=hushed=mute;sky=weather;      // 静音那一下要停掉混音器：光不再喂新声音，火声的底噪会一直响
   outW=int(out.width);outH=int(out.height);         // 屏幕多大只看 out：海战慢了会画小，sea.W、sea.H 是海画多大，不是屏幕
   if(phase==Idle){                                        // 海战这一格留个底，淡出去用
     phase=Leave;age=0;called=CACurrentMediaTime();skip=told=false;end={};result={};
     keep(sea);lay105(sea);
   }
   age+=dt;if(!screen.w)screen=screen_make(outW,outH,outW,outH,0,0,0,0,0);      // 窗口里由 FrayHUD 每一刷给，出片时按整幅画面算
   screen.pxW=outW;screen.pxH=outH;if(memcmp(&shellScreen,&screen,sizeof screen)){shellScreen=screen;if(bout&&phase!=Home)[bout resize];}
   if(phase==Leave&&age<Push){const double t=age/Push;sea.push105=float(t*t*(3-2*t));sea.draw(sky,sea.time105,0,sea.frame105,still);sea.push105=0;}      // 时间停在相贴的这一刻，只有镜头往里推
   if(phase==Leave&&age>=Push){phase=Wait;still=nil;}       // 黑着，等这一场开好
   if(phase==Wait&&!yard.sent){yard.sent=true;dispatch_semaphore_signal(yard.go);}
   if(phase==Wait&&yard.sent&&(read||pipesWarm>2)&&!dispatch_semaphore_wait(yard.done,read?DISPATCH_TIME_FOREVER:DISPATCH_TIME_NOW)){
     stock=yard.stock;bout=yard.bout;Stage105 *me=this;meleeDone=^(const MeleeLeave *q){me->result=*q;me->told=true;me->age=0;};
     if(!bout){NSLog(@"白刃战没有画面，按算好的结果收场：%@",yard.why);meleeDone=nil;melee_judge(&s.play,&result);told=true;}
     yard.stock=nil;yard.bout=nil;yard.why=nil;yard.on=false;phase=Play;age=0;waited=CACurrentMediaTime()-called;
   }
   if(phase==Play&&told&&(!bout||age>=.3)){                 // 交了结果：打过单挑的，单开一屏报胜败，图先在后台画 0.3 秒；别的直接回海上
     if(result.duel){phase=Show;skip=false;}else phase=Close,home();age=0;}
   if(phase==Play&&told&&result.duel&&!end.serial)judge(sea);
   if(phase==Show){                                        // 甲板上人站着，立绘和胜败由界面那一层演；点一下先演完，再点一下收
     if(option_get(OPTION_MELEE_FAST))age+=dt*.5;if(skip){skip=false;age=age<Told?Told:Rest;}if(age>=Rest){phase=Close;home();age=0;}
   }
   if(phase==Close&&age>=Fade){finish(sea);phase=Home;}
   if(phase==Home&&!dispatch_semaphore_wait(yard.done,read?DISPATCH_TIME_FOREVER:DISPATCH_TIME_NOW)){yard.on=false;phase=Back;age=0;}
   if(phase==Leave||phase==Back){Cmd c=[sea.queue commandBuffer];lay(c,plain,still,out);dim(c,out,phase==Leave?1-clamp((age-Push+Fade)/Fade,0.,1.):min(1.,age/Fade));send(sea,c,out,drawable,read);if(phase==Back&&age>=Fade){phase=Idle;still=nil;}return true;}
   if(phase==Wait||phase==Home){Cmd c=[dark commandBuffer];                       // 走自己的队，不排在后台那几十格后面
     dim(c,out,0);send(sea,c,out,drawable,read);return true;}
   if(bout&&!hushed)murmur(dt);
   Cmd c=[read?lane:dark commandBuffer];if(bout)[bout draw:SceneFrame{c,out,dt,read!=nil}];dim(c,out,!bout?0:phase==Close?1-min(1.,age/Fade):1);send(sea,c,out,drawable,read);return true;
 }
 bool over()const{return phase==Idle;}
 bool tardy()const{return phase==Wait&&CACurrentMediaTime()-called>2.5;}      // 黑得久了（头一次打开，着色器还没译完）：FrayHUD 写一行字
 void halt(){if(yard.on)shut();}                           // 海要拆了：背景还在造就先收手
 void again(Sea &sea,Tex out,Buf read){Cmd c=[sea.queue commandBuffer];send(sea,c,out,nil,read);}      // 屏幕上留着的那一格，再交一次
 private:
 // 人在甲板上，听得见船头的浪、风、船身吱呀：都是海战声音库里的录音，浪越大越响，吱呀得越勤。船上还烧着的火声照切进来时那样接着响
 void murmur(double dt){
   if(!mixer)return;using M=Mixer56;const float k=std::clamp(swell,0.f,1.f),bow=.055f+.075f*k,wind=.035f+.085f*k;mixer->ambience(M::BowL,bow,bow*.28f);mixer->ambience(M::BowR,bow*.28f,bow);mixer->ambience(M::Wind,wind,wind);
   if((creak-=dt)>0)return;static unsigned dice=68123;auto r=[&]{dice=1664525u*dice+1013904223u;return float(dice>>8)/16777216.f;};mixer->play(M::Creak,.05f+.06f*k+.03f*r(),r()-.5f,.76f+.35f*r());creak=8-4*k+5*r();}
 // 素材寄存出去。先等显卡把前头排着的画完：几片海共用一条队列，排在它后头的一格空活画完，前头就都不用了
 static void rest(id<MTLCommandQueue> lane){
   double t=CACurrentMediaTime();@autoreleasepool{Cmd c=[lane commandBuffer];[c commit];[c waitUntilCompleted];}const size_t n=shelf_rest();if(getenv("STREAM_LOG"))fprintf(stderr,"SHELF rested %.0f MB in %.1f ms\n",n/1048576.,(CACurrentMediaTime()-t)*1e3);}
 static void unrest(){const double t=CACurrentMediaTime();shelf_wake();if(getenv("STREAM_LOG"))fprintf(stderr,"SHELF awake in %.1f ms\n",(CACurrentMediaTime()-t)*1e3);}
 void judge(Sea &sea){                                     // 收场页要的几样
   auto &s=sea.fight->solo105;static int count=0;end.serial=++count;end.won=result.hurt[0].hp>0?0:1;for(int i=0;i<2;i++){auto &f=s.all.faces[result.hurt[i].id];end.bust[i]=f.bust;end.name[i]=f.name;end.fell[i]=result.crewLost[i];}
   const int id=result.hurt[!end.won].id;if(id>=0&&id<People105)end.say=farewell105[!end.won][min(8,int(tone105[id]))];
 }
 void build(Sea &sea,Tex out){
   NSError *e=nil;id<MTLLibrary> lib=[sea.dev newLibraryWithURL:[NSURL fileURLWithPath:[shell_path(@"") stringByAppendingPathComponent:@"bin/melee.metallib"]] error:&e];auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@"fullV"];auto c=d.colorAttachments[0];auto make=[&](NSString *f,MTLPixelFormat m){d.fragmentFunction=[lib newFunctionWithName:f];c.pixelFormat=m;return [sea.dev newRenderPipelineStateWithDescriptor:d error:&e];};
   plain=make(@"plainF",out.pixelFormat);c.blendingEnabled=YES;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;veil=make(@"veilF",out.pixelFormat);dark=[sea.dev newCommandQueue];if(!plain||!veil){NSLog(@"%@",e);abort();}
 }
 void lay(Cmd c,id<MTLRenderPipelineState> how,Tex from,Tex to,const void *k=nullptr,size_t n=0,bool over=false){auto p=[MTLRenderPassDescriptor renderPassDescriptor];p.colorAttachments[0].texture=to;p.colorAttachments[0].loadAction=over?MTLLoadActionLoad:MTLLoadActionDontCare;p.colorAttachments[0].storeAction=MTLStoreActionStore;auto e=[c renderCommandEncoderWithDescriptor:p];[e setRenderPipelineState:how];[e setFragmentTexture:from atIndex:0];if(n)[e setFragmentBytes:k length:n atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];}
 void dim(Cmd c,Tex to,double bright){const float k=float(bright);if(k<1)lay(c,veil,nil,to,&k,4,true);}
 // 海战眼下这一格，时间不走。切出去、切回来都拿它淡
 int outW=0,outH=0;
 void keep(Sea &sea){still=sea.make(outW,outH,MTLPixelFormatBGRA8Unorm);sea.draw(sky,sea.time105,0,sea.frame105,still);}
 void send(Sea &sea,Cmd c,Tex out,id<CAMetalDrawable> drawable,Buf read){
   if(read){auto b=[c blitCommandEncoder];[b copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(out.width,out.height,1) toBuffer:read destinationOffset:0 destinationBytesPerRow:4*out.width destinationBytesPerImage:4*out.width*out.height];[b endEncoding];}
   if(drawable)[c presentDrawable:drawable];[c commit];if(read)[c waitUntilCompleted];
 }
 // 开场：海战的画布全放掉，海上的素材寄存出去，同时把这一场开好
 void lay105(Sea &sea){
   auto &e=sea.fight->solo105.play;e.night=sea.p.skyTime.y<.3f;e.swell=sea.p.rough;lane=sea.queue;swell=e.swell;creak=1.5;
   yard.sent=false;yard.quit=false;yard.on=true;Sea *from=&sea;Yard *y=&yard;const MeleeEnter *play=&e;
   work([[NSThread alloc] initWithBlock:^{@autoreleasepool{      // 开局要的栈深，线程池里的不够
     dispatch_semaphore_wait(y->go,DISPATCH_TIME_FOREVER);
     if(!y->quit){Away::Job job;const double t=CACurrentMediaTime();from->shed(true);y->stock=[[Stock alloc] initWithQueue:from->queue];auto open=dispatch_group_create();
       dispatch_group_async(open,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{NSString *why=nil;y->bout=melee_open(y->stock,play,&why);y->why=why;});
       if(Sea::aside121)Sea::aside121(true);from->keepFine121(0);rest(from->queue);dispatch_group_wait(open,DISPATCH_TIME_FOREVER);
       if(getenv("STREAM_LOG")||from->duelTrace)fprintf(stderr,"SOLO105 ready %.2f s in the dark, %.0f MB on the card\n",CACurrentMediaTime()-t,from->dev.currentAllocatedSize/1048576.);}
     dispatch_semaphore_signal(y->done);}}]);
 }
 static void work(NSThread *t){t.stackSize=8<<20;t.qualityOfService=NSQualityOfServiceUserInitiated;[t start];}
 // 画面开始压暗就在后台把素材抄回来，到真要用时已经在了
 void home(){dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{unrest();});}
 void finish(Sea &sea){                                    // 海战一直留着没拆，这一步只交结果；放掉甲板、把海战的画布要回来在后台做，黑着等它
   const double from=CACurrentMediaTime();sea.fight->settle105(&result);for(int k=0;k<sea.fight->n;k++)sea.muster.sailors[k][sea.view97(k).hull]=sea.fight->men[k];      // 水手的底账在 muster，每拍开头从那里读
   yard.on=true;yard.sent=true;Sea *s=&sea;
   const bool page=result.duel;
   work([[NSThread alloc] initWithBlock:^{@autoreleasepool{
     if(page)usleep(50000);                                 // 收场页的立绘刚收，等它放掉再把海战的画布要回来，两份别叠着
     Away::Job job;this->strike();unrest();s->refill(sky,s->time105,s->frame105);if(Sea::aside121)Sea::aside121(false);this->keep(*s);
     if(getenv("STREAM_LOG")||s->duelTrace)fprintf(stderr,"SOLO105 mode=%d opened in %.2f s, back in %.1f ms, %.0f MB on the card\n",s->fight->solo105.play.mode,waited,(CACurrentMediaTime()-from)*1000,s->dev.currentAllocatedSize/1048576.);
     dispatch_semaphore_signal(yard.done);}}]);
 }
 void shut(){                                              // 场景整个放掉，显卡资源由资源架逐件核对
   if(yard.on){yard.quit=true;if(!yard.sent)dispatch_semaphore_signal(yard.go);dispatch_semaphore_wait(yard.done,DISPATCH_TIME_FOREVER);stock=yard.stock;yard.stock=nil;yard.bout=nil;yard.on=false;}      // 还没开好就关了
   strike();shelf_wake();
 }
 void strike(){
   meleeDone=nil;if(lane){Cmd c=[lane commandBuffer];[c commit];[c waitUntilCompleted];}
   @autoreleasepool{bout=nil;}[stock clear];stock=nil;key=0;lane=nil;
 }
};
// 出片：等东西到齐再往下走，画面上看不到卡顿；海战那条声轨在白刃战里只剩浪声、船身声，过招声另存一条，按格对齐。SOLO_HAND 是手动打的把握（0–1），没给就自动打
@interface NSObject(Film105) -(BOOL)settled;-(void)film:(float)hand;-(void)pull:(float*)stereo count:(int)n; @end
static void shoot105(Stage105 &solo,Sea &sea,int weather,double dt,Tex out,Buf read,Reel56 &reel){
 static int frame=0;static FILE *mark=getenv("SOLO_MARK")?fopen(getenv("SOLO_MARK"),"w"):nullptr;static std::vector<float> track;static __unsafe_unretained id was=nil;id b=solo.bout;
 const bool can=[b respondsToSelector:@selector(settled)];if(b&&b!=was&&can)[b film:getenv("SOLO_HAND")?atof(getenv("SOLO_HAND")):-1];was=b;if(can)for(int w=0;w<4000&&![b settled];w++)usleep(500);
 solo.step(sea,weather,dt,out,nil,read,reel.mix.get(),false);reel.roll(unsigned(lround(44100*dt)));
 if(mark){
   if(solo.bout&&can){const size_t n=size_t(lround(foley::RATE*dt)),at=track.size();track.resize(at+2*n);[(id)solo.bout pull:track.data()+at count:int(n)];}
   else if(track.size()){std::vector<int16_t> v;for(float x:track)v.push_back(int16_t(std::clamp(x,-1.f,1.f)*32767));if(FILE *f=fopen((std::string(getenv("SOLO_MARK"))+".s16").c_str(),"wb")){fwrite(v.data(),2,v.size(),f);fclose(f);}track.clear();}
   fprintf(mark,"%d %d\n",int(sea.time105*24+.01f)+frame,solo.phase);fflush(mark);}
 frame++;
}
