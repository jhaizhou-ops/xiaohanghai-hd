// 在 Windows 上开窗口开船：海、船、城、掌舵、镜头都是 main/ 里正式游戏那几份源码，这里只管窗口、节奏和把键鼠手柄接到舵上。
// 海图、面板、文字还没搬来（苹果的 CoreText 画的），所以没有界面；按键见 window.cpp。鼠标手势照 main/coasts/sailing/source/gesture.inc、goto.inc，手柄照 pad.inc——等整个 OceanView 编过来，这几段就撤。
// 场面照旧用环境变量给（SHIP_CODE、MATES、ORIGIN、HOUR、SEA）；没给就是里斯本外海带两条僚船。REC=文件 录像，DRIVE=“秒:键值 …” 自己开，见 drive()
#include "deck.inc"
#include "stage.h"
#include "app/screen.h"
static void nap(double s){stage_until(stage_now()+s);}
static HandPad stick;static std::mutex stickGate;static std::atomic<uint64_t> hits{0};
static void padSea(const HandPad *p){static uint64_t was;hits|=p->down&~was;was=p->down;std::lock_guard<std::mutex> g(stickGate);stick=*p;}
struct Helm{                                                // 正式游戏里 OceanView 干的那些
 Sea *sea;int weather=0;bool frozen=false;NSPoint from{},was{};int kind=0;double base=0;int w=1,h=1;
 double fit()const{return min(w/1920.,h/1080.);}NSSize sheet()const{return NSMakeSize(w/fit(),h/fit());}
 bool heaven(NSPoint u)const{return u.y<max(110.,double(sea->horizonLine())*sheet().height)+34;}
 simd_double2 water(NSPoint u)const{auto &p=sea->p;const NSSize z=sheet();const double v=(u.y-(z.height-MIDDLE_H)/2)/MIDDLE_H-p.horizon,depth=p.eye*1.015/max(.004,v);return {(u.x-z.width/2)/MIDDLE_H/1.015*depth,depth};}
 passage::V chartAt(NSPoint u)const{auto &p=sea->p;const auto at=water(u);const double k=p.scale/.699;auto q=passage::seaEye({(at.x-p.focus.x)/k,(at.y-p.focus.y)/k},sea->nav.view);if(const double l=q.len();l>2600)q=q*(2600/l);return sea->nav.pos+q;}
 void look(double by){auto &n=sea->nav;n.view+=by;n.cameraRig.touch(n.view);}
 void zoom(double by){if(!sea->nav.berthed)reachBy(by);}
 bool goTo(NSPoint u){
  using namespace passage;auto &n=sea->nav;V to=chartAt(u);int port=-1;n.landmark=-1;
  if(n.sea.distance(to)<=1){double near=230;for(int i=0;i<int(n.sea.ports.size());i++){if(n.unseen(i))continue;auto &s=n.sea.ports[i];const double d=min(rel(s.town,to).len(),rel(s.road,to).len());if(d<near)near=d,port=i;}
   if(port>=0&&rel(n.sea.ports[port].road,n.pos).len()<24)port=-1;if(port>=0)to=n.sea.ports[port].road;}
  vector<Hull> lie;for(auto &o:sea->giveWay.moored)if(!o.id&&rel(o.hull.at,n.pos).len()<1600)lie.push_back(o.hull);
  auto go=[&](const vector<Hull> &shun){const Seek way{n.sea,shun};V q=to;return (port>=0||way.settle(q,n.pos))&&n.seek(way,way.route(n.pos,q),port);};auto all=lie;sea->line97.bulk(all);
  const bool ok=go(all)||go(lie);fprintf(stderr,"[去] %.0f,%.0f 港 %d %s\n",to.x,to.y,port,ok?"走":"过不去");return ok;
 }
 void arrive(){auto &n=sea->nav;if(n.bound&&n.harbour>=0&&n.rail&&n.rail->length()-n.run<2.5)n.reach();if(n.bound||n.harbour<0)return;const int port=n.harbour;n.harbour=-1;if(!n.automatic&&!n.berthed&&n.nearby==port&&n.canDock())n.dock();}
 void sky(double by){sea->frontDemo=false;sea->handOpenSky(weather);sea->handRing=max(base,sea->handRing+by);weather=Sea::handSkyAt(sea->handRing+.5);}
 void hours(double by){sea->manualTime=true;sea->handSpin+=by;}
 void drag(NSPoint u){
  const double dx=u.x-was.x,dy=u.y-was.y,ax=u.x-from.x,ay=u.y-from.y;
  if(kind==1){if(hypot(ax,ay)<9)return;const bool level=fabs(ax)>fabs(ay);kind=!level?7:!heaven(from)?4:ax<0?2:3;if(kind==2){sea->handOpenSky(weather);base=sea->handRing;}}
  was=u;if(kind==2)sky(-dx/240);else if(kind==3)hours(dx/64);else if(kind==7)zoom(-dy/560);else if(kind==4)look(-dx*1.43/sheet().width);
 }
 void drop(){if(kind==1&&!heaven(from))goTo(from);if(kind==2){sea->handRing=floor(sea->handRing+.7);weather=Sea::handSkyAt(sea->handRing);}kind=0;}
 void act(const StageDo &d){
  auto &n=sea->nav;const NSPoint u=NSMakePoint(d.x,d.y);
  if(d.act!=DO_MOVE)fprintf(stderr,"[动] %d %.2f %.0f,%.0f｜舵 %.3f 帆 %.2f 看 %.3f 远 %.3f 倍速 %.0f 停 %d 自由 %d\n",d.act,d.v,d.x,d.y,n.order,n.sail,n.view,passage::FollowCamera::reach,double(n.zoom),frozen,passage::FollowCamera::roam);
  switch(d.act){
   case ACT_STEER:if(!n.berthed)n.steer(d.v*.2618);frozen=false;break;case DO_SAIL:if(!n.berthed){n.manual();n.sail=clamp(n.sail+double(d.v),0.,1.);}frozen=false;break;case DO_STOP:n.manual();n.sail=0;break;
   case DO_RESUME:n.resume();break;case ACT_SPEED:if(n.riding())n.zoom=n.zoom==1?n.swift():1;break;case ACT_LOCK:passage::FollowCamera::roam=!passage::FollowCamera::roam;n.cameraRig.touch(n.view);n.cameraRig.peek=0;break;
   case ACT_LOOK:look(d.v*.09);break;case DO_ZOOM:zoom(d.v*.06);break;case ACT_PAUSE:frozen=!frozen;break;case ACT_CAST:if(n.berthed)n.castOff();else if(n.canDock())n.dock();break;
   case DO_DOWN:kind=1;from=was=u;break;case DO_MOVE:if(kind)drag(u);break;case DO_UP:if(kind)drop();break;case DO_WHEEL:zoom(-d.v*.06);break;
  }
 }
 void pad(double dt){
  HandPad p;{std::lock_guard<std::mutex> g(stickGate);p=stick;}auto &n=sea->nav;const uint64_t b=hits.exchange(0);auto tap=[&](int a,float v=0){act({a,v,0,0,0});};
  if(b&PAD_L)tap(ACT_PAUSE);if(b&PAD_RS)tap(ACT_LOCK);if(b&PAD_R)tap(n.riding()?ACT_SPEED:DO_RESUME);if(b&(PAD_A|PAD_Y))tap(ACT_CAST);if(b&PAD_B&&n.riding())n.manual();if(frozen)return;
  const float l=hypotf(p.lx,p.ly),r=hypotf(p.rx,p.ry);if(l>.35f&&!n.berthed){if(n.riding()||n.swing)n.helm();n.sail=1;n.order=n.course+passage::delta(n.view-atan2(p.ly,p.lx),n.course);}
  if(r>.2f){look(-p.rx*fabsf(p.rx)*1.5*dt);zoom(-double(p.ry*fabsf(p.ry))*.6*dt);}
 }
};
// 自己开，给测试和录像用：DRIVE="2:S1 4:S1 8:Z.5 12:G1200,700 40:Q"。S 打舵几下 L 转头（弧度，摊在一秒里）Z 推拉 G 点画布哪里 V 倍速 T 时辰 Q 退；K 键码 M 点 D 拖 W 滚轮 I 缩成图标，这几样给窗口发真消息
struct Cue{double at;char k;float a,b;};
static vector<Cue> drive(){vector<Cue> v;if(const char *s=getenv("DRIVE")){Cue c;int n=0;while(sscanf(s," %lf:%c%n",&c.at,&c.k,&n)==2){s+=n;c.a=c.b=0;n=0;if(*s!=' '&&sscanf(s,"%f%n",&c.a,&n)==1)s+=n;n=0;if(sscanf(s,",%f%n",&c.b,&n)==1)s+=n;v.push_back(c);}}return v;}
static double at(vector<double> v,double q){if(v.empty())return 0;sort(v.begin(),v.end());return v[min(v.size()-1,size_t(v.size()*q))];}
int main(){@autoreleasepool{
 for(auto &e:std::initializer_list<pair<const char*,const char*>>{{"SHIP_CODE","14"},{"MATES","14,8"},{"SHOT","3"},{"ORIGIN","11"},{"HOUR","10"},{"WORLD_TEST","1"}})setenv(e.first,e.second,0);
 stage_glass();void *win=stage_window("大航海时代4","正在备海……头一次打开要译着色器，约一两分钟");int w,h;stage_size(&w,&h);const auto z=Sea::opening(w,h);const double t0=stage_now();
 alignas(64) static unsigned char room[sizeof(Sea)];Sea &sea=*new(room) Sea(z.x,z.y);sea.rig=0;if(getenv("WIND")){sea.wind=atof(getenv("WIND"));sea.customWind=true;}if(getenv("SHOT"))sea.shot=atoi(getenv("SHOT"));
 Helm helm{&sea};helm.weather=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;hand_pad_to(padSea);hand_listen();unsigned frame=0;for(int i=0;i<45;i++)@autoreleasepool{sea.draw(helm.weather,(i-45)/15.f,1.f/15,frame++,nil,nil,nil,true);}
 fprintf(stderr,"[开船] %s，窗口 %dx%d，海先画 %dx%d，屏幕 %.0f Hz，备好 %.1f 秒\n",sea.dev.name.UTF8String,w,h,z.x,z.y,stage_hz(),stage_now()-t0);
 if(const char *r=getenv("REC"))stage_reel(r,getenv("REC_EVERY")?atoi(getenv("REC_EVERY")):2);
 auto cues=drive();size_t cue=0;double turning=0,turnLeft=0;FrameMotion motion;float time=0;bool tells=false;double last=0,shown=0,hold=.004,card=.002;std::deque<double> work;double busy=.008,start=0,said=0;bool fresh=true;vector<double> gaps,gpu,cpu;unsigned late=0,index=0;struct Out{Cmd c;};std::deque<Out> out;
 while(!stage_closed())@autoreleasepool{
  if(!stage_shown()){nap(.05);fresh=true;continue;}
  // 一张占几次刷新：取最接近 60 帧的整数，屏幕再快也不多画；间隔匀比数字高要紧
  const double tick=1/stage_hz();const int beats=max(1,int(lround(stage_hz()/60)));const double span=beats*tick;
  // 显卡闲得下来就等上一张上了屏再画这一张，手到眼最短；忙不过来就叠一张
  const bool easy=busy<span*.8;const double told=stage_wait(easy?1:2);double up=told;
  tells|=told>0;if(!told&&index&&!tells){                                           // 驱动不说几时上的屏（英特尔）：等那张画完，按显卡做完的时刻算
   const size_t back=easy?1:2;while(out.size()>=back&&out[out.size()-back].c.status<MTLCommandBufferStatusCompleted)nap(.0003);up=out.size()>=back?out[out.size()-back].c.GPUEndTime:0;}
  if(up){if(shown&&!fresh&&up>shown){const double g=up-shown;gaps.push_back(g);late+=g>span*1.5;}shown=up;}else shown=0;
  // 开工时刻等距排，一张一格；再慢慢挪相位，让每张做完时落在两次刷新当中，早晚抖一点也还是那次刷新上屏。落后半格以上就从现在重新排
  double due=last+span;if(easy&&last&&!fresh){if(told){double e=fmod(due+hold+card-told,tick)/tick-.35;e-=round(e);due-=clamp(e*tick*.1,-2e-4,2e-4);}if(stage_now()>due+tick*.5)due=stage_now();stage_until(due);}else{if(last&&!fresh)stage_until(due);due=max(due,stage_now());}
  stage_size(&w,&h);helm.w=max(1,w);helm.h=max(1,h);StageDo d;while(stage_next_do(&d))helm.act(d);
  id<CAMetalDrawable> to=stage_drawable(win,w,h);if(!to){nap(.01);fresh=true;continue;}
  const double now=stage_now();sea.pickTier();sea.tickBegan=CACurrentMediaTime();sea.adaptTargets(to.texture);
  const float dt=motion.advance(due,due-last,!last||fresh||helm.frozen);last=due;fresh=false;if(!helm.frozen)time+=dt;if(!start)start=now;
  while(cue<cues.size()&&now-start>=cues[cue].at){auto &c=cues[cue++];if(c.k=='S')helm.act({ACT_STEER,c.a});else if(c.k=='L')turning=c.a,turnLeft=1;else if(c.k=='Z')helm.zoom(c.a);else if(c.k=='G')helm.goTo(NSMakePoint(c.a,c.b));else if(c.k=='V')helm.act({ACT_SPEED});else if(c.k=='T')helm.hours(c.a);else if(c.k=='K')stage_poke(0,int(c.a),0);else if(c.k=='M')stage_poke(1,int(c.a),int(c.b));else if(c.k=='D')stage_poke(2,int(c.a),int(c.b));else if(c.k=='W')stage_poke(3,int(c.a),0);else if(c.k=='I')stage_poke(4,0,0);else if(c.k=='Q')goto done;}
  if(turnLeft>0){const double u=min(turnLeft,double(dt));helm.look(turning*u);turnLeft-=u;}
  stage_hold=easy?due+hold:0;helm.pad(dt);helm.arrive();Cmd c=sea.draw(helm.weather,time,helm.frozen?0.f:dt,frame++,to.texture,nil,to);index++;cpu.push_back(stage_ready-now);
  work.push_back(stage_ready-due);if(work.size()>240)work.pop_front();if(index%30==0){vector<double> v(work.begin(),work.end());hold+=(clamp(at(v,.97)+.0003,.001,span*.6)-hold)*.5;}      // 留给处理器的工夫：照最近四秒里慢的那几张算
 
  if(index==1){start=now;stage_hint("");}out.push_back({c});while(out.size()>3&&out.front().c.status>=MTLCommandBufferStatusCompleted){const double g=out.front().c.GPUEndTime-out.front().c.GPUStartTime;out.pop_front();gpu.push_back(g);card+=(g-card)*.05;busy+=((g+cpu.back())-busy)*(g+cpu.back()>busy?.3:.03);}
  if(!said)said=now;if(now-said>=5){said=now;fprintf(stderr,"[帧] %.0f 秒 每秒 %.1f 张（该 %.1f）间隔毫秒 中位 %.2f 九九 %.2f 最长 %.2f 晚了 %u｜显卡 %.2f 处理器 %.2f 九九 %.2f｜画 %dx%d｜船 %.1f,%.1f 航向 %.2f 速 %.2f\n",now-start,gaps.size()/max(1e-6,accumulate(gaps.begin(),gaps.end(),0.)),1/span,1e3*at(gaps,.5),1e3*at(gaps,.99),1e3*at(gaps,1),late,1e3*at(gpu,.5),1e3*at(cpu,.5),1e3*at(cpu,.99),sea.W,sea.H,sea.nav.pos.x,sea.nav.pos.y,sea.nav.course,sea.nav.speed);gaps.clear();gpu.clear();cpu.clear();late=0;}
 }
 done:nap(.2);fflush(0);exit(0);
}}
