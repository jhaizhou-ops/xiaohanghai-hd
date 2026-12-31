float yawOffsetC=getenv("DUEL_VIEW_C")?atof(getenv("DUEL_VIEW_C")):0.f;
bool duel=getenv("SEA_DUEL")!=nullptr;
static unsigned option34(const char *name,int fallback,int end=33){
 auto s=getenv(name);if(!s)return fallback;
 char *tail;long n=strtol(s,&tail,10);
 if(tail==s||*tail||n<0||n>end){fprintf(stderr,"Invalid %s\n",name);exit(2);}
 return unsigned(n);
}
unsigned lead34=option34("SHIP_CODE",15),enemy34=option34("ENEMY_CODE",14);
unsigned enemyEnds34=(unsigned[]){0,1,2,3,4,6}[option34("ENEMY_ENDS",0,5)];
// Everyone beside the two flagships: friends of the first, then of the second.
// Where a voyage has led them together, so has their place and heading.
struct Berth97 {unsigned code=0;simd_float2 at{};float turn=0;} berths97[seats97];
int ours97=0,theirs97=0,allies97=0;bool met97=false;float metYaw97=0,metWind97=0,metGust97=1,metSail97=.75f;int metMark97=0;simd_float4 metLens97{},metAir97{},metRipple97{};float metTide97=0;unsigned ends97[crowd97]{};
int fleet97()const{return 2+ours97+theirs97;}
// How the original arms its ships, by catalogue code: batteries (24 guns each,
// four at most) in a fleet one meets, and whether bow and stern guns go with
// them. Types it never arms sail as they are built. Our own ships are as
// built too, unless refitted: a junk has no battery at all.
struct Arms98 {int banks;bool ends;};
static Arms98 armed98(unsigned code){
 static constexpr signed char banks[34]={1,1,-1,2,3,3,4,3,4,1,-1,2,2,1,-1,4,-1,4,-1,4,-1,2,4,4,2,2,4,0,2,3,1,1,2,4};
 if(banks[code]>=0)return {banks[code],true};
 return {shipPlan[Chart::slot[code]].batteries,false};
}
static constexpr unsigned pair98=16; // no battery: only the two guns every ship has
bool allied97(int k)const{return k>=2+ours97-allies97&&k<2+ours97;}   // another fleet that fights on our side: the last of ours
bool stranger97(int slot)const{return duel?met97&&(slot==1||slot>=2+ours97-allies97):slot>mine97()&&slot<=count;}
// Bow and stern pieces, and the yards that carry them where they can differ.
void dress98(int slot,unsigned code,bool foe){
 const unsigned h=Chart::slot[code];const bool armed=foe&&armed98(code).ends;
 ends97[slot]=armed?3:0;
 if(Yard::enabled(h))locker.item[slot][Yard::key(h)]=armed?Yard::preset(h,6):Yard::stock(h);
}
unsigned code97(int k)const{return k==0?lead34:k==1?enemy34:berths97[k].code;}
void roster97(){
 int n=2;
 for(int s=0;s<2;s++){
   int &many=s?theirs97:ours97;many=0;
   const char *c=getenv(s?"ENEMY_MATES":"MATES");
   while(c&&*c&&many<4){
     char *tail;long v=strtol(c,&tail,10);
     if(tail==c||v<0||v>33){fprintf(stderr,"Invalid %s\n",s?"ENEMY_MATES":"MATES");exit(2);}
     berths97[n++].code=unsigned(v);many++;c=*tail==','?tail+1:tail;
   }
 }
}
// Each fleet in line ahead behind its flagship, as the original sails and fights.
float size111(int k)const{const auto f=[&](int i){return unit(Chart::slot[code97(i)],fameAt(i));};return f(k)/f(0);}
float astern111(int k)const{ // from her flagship's middle to hers
 const int aid=2+ours97-allies97,foes=2+ours97;if(k<2||k==aid&&k<foes)return 0;
 const int flag=k>=foes?1:k>=aid?aid:0;float d=0,last=size111(flag);
 for(int j=flag==1?foes:flag?aid+1:2;j<=k;j++){float s=size111(j);d+=Duel::Fight::room111(last,s);last=s;}
 return d;
}
// 走查用，FOE_SPOT=前头多远,右边多远,船头比我右偏多少度：单对单时敌船摆在哪、朝哪
static const float* spot97(){static float at[3];static const bool on=[]{const char *s=getenv("FOE_SPOT");return s&&sscanf(s,"%f,%f,%f",at,at+1,at+2)==3;}();return on?at:nullptr;}
simd_float2 place97(int k,simd_float2 f,simd_float2 r){
 if(const float *at=count==1&&!met97?spot97():nullptr)return f*at[0]+r*at[1];
 if(met97)return bearing(p.yaw)*berths97[k].at.x+across(bearing(p.yaw))*berths97[k].at.y;
 const float K=fight->lens102();if(count==1)return (-r*43.f+f*4.f)*K;
 bool foe=k==1||k>=2+ours97;
 static const float far=getenv("FOE_FAR")?atof(getenv("FOE_FAR")):0,mates=getenv("MATES_FAR")?atof(getenv("MATES_FAR")):0;      // 出图用：敌队、僚舰摆到前头多远，见 qa/旗号
 return (far&&foe?f:-f)*astern111(k)+(foe?(-r*74.f+f*4.f)*K+f*far:k>1?f*mates:simd_float2{});
}
unsigned battleEnds(const Params &v,int k){
 unsigned bits=Yard::enabled(v.hull)?Yard::guns(v.rigFit):k?ends97[k]:(unsigned[]){0,1,2,3,4,6}[activeEnds()];
 if(Chart::oared(v.hull)&&(v.batteries&1)&&!(bits&4))bits|=1;
 return bits;
}
NSString* model34(int k){
 if(const unsigned shell=fameAt(k);shell&&!ownShell(int(shell)))return [NSString stringWithFormat:@"model/legend/%s_war",SHELL[shell].mesh];      // 换了船壳的，封板、炮口圈认的是自己那份网的点号，不能拿底船的（qa/越界/炮口圈.py）
 return [NSString stringWithFormat:@"model/naval34/%s",Duel::models34[code97(k)]];
}
bool probe34=false;unsigned skip34=0;const bool blind114=getenv("BLIND_SIM")!=nullptr;
bool chaseG=getenv("CHASE_G")!=nullptr;
bool showDemo=duel&&getenv("DUEL_DEMO");
bool duelTrace=duel&&getenv("DUEL_TRACE");
bool battleHUD=duel&&!getenv("DUEL_CLEAN");
Duel::Fight *fight=duel?new Duel::Fight:nullptr;
CS mastPS52,contactPS53,crownPS; Buf crowns,crownIndices;
struct BatteryFrame {Buf data;bool probes=false,heat=false;simd_float2 track52{},off{};float lean=0;Cmd done;float eye=0,scale=1,t=0;unsigned serial=0;
 struct Ask{Duel::Fight::RequestC gun;simd_float4 aim;};std::vector<Ask> asks;Buf mouths;simd_float2 focus{},at[seats97]{};float yaw[seats97]{};double war=0;};      // 这一拍要开火的炮，和各船当时在哪、朝哪
// Water depth and hull attitude come back from the GPU. Always use the reading
// of the same age and wait for it if need be. Taking whichever frame happened
// to be finished let the speed of the machine decide who sank, and when.
static constexpr float readAge85=.05f;
// 钟按这个长短数，仗的快慢只跟着它走。推的时候一张画推一拍，画得慢拍子就拉长，最长 1/30 秒，再慢才分两拍：
// 每一拍显卡都要把水和船全套重算，照 1/60 秒补齐，越慢补得越多。所以同一局在快慢不同的机器上，战况会差一点（作者 2026-12-25：性能要紧，打仗的结果可以动）
static inline const int pace85=getenv("PACE85")?atoi(getenv("PACE85")):TARGET_OS_IPHONE?60:120;
static int turns85(int beats){return beats*30>pace85?2:1;}
float span85=0; // simulated seconds since the last picture
unsigned shown85=0;
BatteryFrame artillery[16];
unsigned batteryTick=0,batterySeen=0;
std::vector<BatteryFrame*> landing120;             // 读回来了、等着放的
// 走查用，GPU_BAD=样子：把显卡读回来的数装坏，看炮还响不响。crown 开头的是炮口整份，lip 只坏位置，door 说炮门没开（后头不接）；pose 船姿，port 炮门；load 浪打在船身和桨上的力，heat 破洞、火离水多高，mast 断桅探到哪儿；后头 0、1、nan、big 是坏成什么样，tilt 只歪一点
static void spoil120(const char *what,simd_float4 *q,int n){
 static const std::string bad=getenv("GPU_BAD")?:"";if(bad.empty()||bad.rfind(what,0))return;const auto how=bad.substr(strlen(what));
 for(int j=0;j<n;j++)if(how=="tilt")q[j].x+=.01f;else if(how=="big")q[j]*=1e6f;else q[j]=how=="nan"?NAN:float(how=="1");
}
static constexpr float Off120=3,Far120=5;           // 显卡量的炮口离自己算的多远算坏，船模的格子（船长 36）。正常机器上 34 型 751 门全量过，船上最多差 1.62，见 交接/交付/海战.md
// 离水多高、断桅探到哪儿：不是数的当没读到（w 小于 -100 就是没读到）
static void unread120(simd_float4 *q,int n){for(int j=0;j<n;j++)if(!std::isfinite(simd_length_squared(q[j]))||q[j].w>200)q[j]={0,0,0,-1000};}
unsigned raw120=0;                                   // 这一仗哪几样读回的原数记过了
// 显卡读回的几样，每仗各记一行原数：有几个不是数、几个全零，每条船头两个是多少
void rawLine120(int which,const char *what,const simd_float4 *q,int each){
 if(raw120>>which&1||fight->clock<3)return;raw120|=1u<<which;const int n=each*(which==3?1:fight->n);int bad=0,zero=0;
 for(int j=0;j<n;j++)bad+=!std::isfinite(simd_length_squared(q[j])),zero+=simd_reduce_max(simd_abs(q[j]))==0;
 fprintf(stderr,"[读回] %s：%.1f 秒，%d 个里不是数 %d、全零 %d；",what,fight->clock,n,bad,zero);
 for(int j=0;j<n;j+=which==3?1:each)for(int i=j;i<j+(which==3?1:2);i++)fprintf(stderr," %g %g %g %g%s",q[i].x,q[i].y,q[i].z,q[i].w,i+1<n?"，":"");
 fputc('\n',stderr);
}
int told120[3]{};                                   // 船姿、炮口、打歪的炮管各报过几回
void readyGuns(float dt){
 auto &g=*fight;
 g.sampleAge+=dt;
 BatteryFrame *due85=nullptr;
 for(auto &s:artillery)
   if(s.serial>batterySeen && g.clock-s.t>=readAge85-1.e-4f && (!due85||s.serial>due85->serial))due85=&s;
 if(due85){
   auto &s=*due85;
   [s.done waitUntilCompleted];
   memcpy(g.sample,s.data.contents,sizeof(g.sample));for(auto &m:g.sample)spoil120("pose",&m.a,4),spoil120("port",m.ports,60);
   g.wetTime53=s.heat?s.t:-1.f;
   if(s.heat){
      auto ptr=(const char*)s.data.contents+sizeof(g.sample)+sizeof(g.probe52);
      memcpy(g.wet53,ptr,sizeof(g.wet53));
      memcpy(g.rigSample54,ptr+sizeof(g.wet53),sizeof(g.rigSample54));
      memcpy(g.lipDepth,ptr+sizeof(g.wet53)+sizeof(g.rigSample54),sizeof(g.lipDepth));
      spoil120("heat",&g.wet53[0],int(std::size(g.wet53)));spoil120("heat",&g.rigSample54[0],int(std::size(g.rigSample54)));spoil120("heat",&g.lipDepth[0][0],int(sizeof g.lipDepth/16));
      rawLine120(0,"火离水",&g.wet53[0],6);rawLine120(1,"桅火离水",&g.rigSample54[0],3);rawLine120(2,"破洞离水",&g.lipDepth[0][0],16);
      unread120(&g.wet53[0],int(std::size(g.wet53)));unread120(&g.rigSample54[0],int(std::size(g.rigSample54)));unread120(&g.lipDepth[0][0],int(sizeof g.lipDepth/16));
      for(auto &point:g.rigSample54)point.xz+=s.track52;
   }
   if(s.probes){
      memcpy(g.probe52,(const char*)s.data.contents+sizeof(g.sample),sizeof(g.probe52));
      spoil120("mast",&g.probe52[0],int(std::size(g.probe52)));rawLine120(4,"断桅",&g.probe52[0],30);unread120(&g.probe52[0],int(std::size(g.probe52)));for(auto &point:g.probe52)point.xy+=s.track52;
      g.probeClock52=s.t;
   }else g.probeClock52=-1;
   for(auto &m:g.sample)m.o.y=(m.o.y+s.eye)/s.scale;
   if(chase116()){      // 量的那一拍到现在，镜头又转了一点：方向和位置跟过来
      const float by=lean116-s.lean;auto now=[&](simd_float2 at)->simd_float2{return eye116(swing116(at-s.off,-s.lean));};
      for(auto &m:g.sample)for(auto *q:{&m.a,&m.b,&m.c}){const auto v=swing116(simd_make_float2(q->x,q->z),by);q->x=v.x;q->z=v.y;}
      if(s.heat)for(auto &q:g.rigSample54){const auto v=now(simd_make_float2(q.x,q.z));q.x=v.x;q.z=v.y;}
      if(s.probes)for(auto &q:g.probe52)q.xy=now(q.xy);
   }
   for(auto &o:artillery)if(o.serial>batterySeen&&o.serial<=s.serial&&o.asks.size())landing120.push_back(&o);
   std::sort(landing120.begin(),landing120.end(),[](auto *a,auto *b){return a->serial<b->serial;});
   for(int k=0;k<g.n;k++)if(!g.shipless(k)&&!g.upright120(k,g.sample[k])){
      const auto &m=g.sample[k];if(told120[0]++<3)fprintf(stderr,"[炮] 显卡读回的船姿不对，当她平浮着：%.1f 秒 第 %d 条 头 %g %g %g 顶 %g %g %g 侧 %g %g %g 浮 %g\n",g.clock,k,m.a.x,m.a.y,m.a.z,m.b.x,m.b.y,m.b.z,m.c.x,m.c.y,m.c.z,m.o.y);
      g.level120(k);++g.flat120;
   }
   g.valid=true;batterySeen=s.serial;g.sampleAge=max(0.f,g.clock-s.t);
 }
 // 一秒都没有船姿读回来：不等了，都当平浮着
 if(g.clock>1&&(!g.valid||g.sampleAge>1)){if(told120[0]++<3)fprintf(stderr,"[炮] 船姿一秒没读回来，当平浮着，%.1f 秒\n",g.clock);for(int k=0;k<g.n;k++)if(!g.shipless(k))g.level120(k);g.valid=true;g.sampleAge=0;}
}
void sampleMasts52(id<MTLComputeCommandEncoder> e){
 auto &s=artillery[batteryTick%16];
 s.probes=s.heat=false;
 for(int k=0;k<fight->n;k++){
   s.probes|=fight->wreck[k].broken||(fight->sinking(k)&&fight->gone[k]<23.f);
   s.heat|=view97(k).draft53.w>0||fight->wreck[k].used;
 }
 if(!s.probes&&!s.heat)return;
 s.track52=track;
 [e setBytes:&p length:sizeof(p) atIndex:0];
 [e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:1];
 for(int k=0;k<fight->n;k++){
   // What the fight goes by is her gear as it is trimmed, not as it is fended off.
   Params v=view97(k);v.fend107=0;asBase(v);
   [e setBytes:&v length:sizeof(v) atIndex:1];
   [e setBuffer:body97(k) offset:0 atIndex:3];
   if(s.probes){
     [e setComputePipelineState:mastPS52];
     [e setBuffer:s.data offset:sizeof(fight->sample)+k*30*16 atIndex:4];
     [e dispatchThreads:MTLSizeMake(30,1,1) threadsPerThreadgroup:MTLSizeMake(30,1,1)];
   }
   if(s.heat){
     [e setComputePipelineState:contactPS53];
     [e setBuffer:s.data offset:(sizeof(fight->sample)+sizeof(fight->probe52)) atIndex:4];
     simd_float4 lips[16]{};
     auto &w=fight->wreck[k];
     for(int j=0;j<w.used;j++){
        auto hole=w.holes[j];
        float y=hole.y-.59f*hole.w;
        float z=copysignf(fight->beam54(k,hole.x,y),hole.z);
        lips[j]={hole.x,y,z,1};
     }
     [e setBytes:lips length:sizeof(lips) atIndex:5];
     [e dispatchThreads:MTLSizeMake(25,1,1) threadsPerThreadgroup:MTLSizeMake(25,1,1)];
   }
 }
 // The following wake-crossing encoder rebinds slots 0..3.
}
void collectBattery(id<MTLBlitCommandEncoder> bl,Cmd cmd){
 if(p.dt<=0)return;
 auto &s=artillery[batteryTick%16];
 s.done=cmd;s.serial=++batteryTick;s.t=fight->clock;s.lean=lean116;s.off=off116;s.eye=p.eye;s.scale=p.scale;
 for(int k=0;k<fight->n;k++){
   unsigned off=k*sizeof(Duel::Sample);
   [bl copyFromBuffer:body97(k) sourceOffset:0 toBuffer:s.data destinationOffset:off size:64];
   [bl copyFromBuffer:paint97(k) sourceOffset:(512+2*140*40)*16 toBuffer:s.data destinationOffset:off+64 size:60*16];
 }
}
uint64_t fitted97=~0ull;
void startDuel(){
 if(!met97)roster97();
 const int all=fleet97();
 for(auto &w:wrecks97)w={};
 for(auto &b:blaze85)b={};
 for(int k=2;k<all;k++){
   // The rest of a fleet is fitted out as its flagship is.
   int flag=k>=2+ours97-allies97;auto &own=books[k][Chart::slot[code97(k)]].input;
   own=books[flag][Chart::slot[code97(flag)]].input;
   if(auto men=getenv(flag?"SAILORS_1":"SAILORS"))muster.sailors[k][Chart::slot[code97(k)]]=int(clamp(strtol(men,nullptr,10),0L,9999L));
 }
 if(!getenv("LATINA_ENDS")&&!Yard::enabled(Chart::slot[lead34])&&Chart::slot[lead34]>=2){
    caravel=Chart::slot[lead34];activeEnds()=Yard::guns(Yard::source(lead34))&3;
 }
 if(!getenv("ENEMY_ENDS"))enemyEnds34=Yard::guns(Yard::source(enemy34))&3;
 ends97[1]=enemyEnds34;
 for(int k=2;k<all;k++){
   bool foe=k>=2+ours97;const char *set=getenv(foe?"ENEMY_ENDS":"LATINA_ENDS");
   ends97[k]=set?(foe?enemyEnds34:(unsigned[]){0,1,2,3,4,6}[clamp(atoi(set),0,5)]):Yard::guns(Yard::source(code97(k)))&3;
 }
 for(int k=1;k<all;k++){
   unsigned h=Chart::slot[code97(k)];
   if(getenv(k==1||k>=2+ours97?"ENEMY_ENDS":"LATINA_ENDS")&&Yard::enabled(h)&&!getenv(("RIG_MATE"+std::to_string(k)).c_str())){
     auto &rig=locker.item[k][Yard::key(h)];rig=Yard::ends(rig,ends97[k]);
   }
 }
 if(met97)for(int k=1;k<all;k++)dress98(k,code97(k),stranger97(k));
 if(!mastPS52){
   contactPS53=compute(@"deckContact53");
   mastPS52=compute(@"mastContact52");
   waterStopPS=render(@"waterStopC",@"depthC");
   crownPS=compute(@"crownC");
   crowns=[dev newBufferWithLength:60*seats97*sizeof(Duel::Fight::Crown) options:MTLResourceStorageModeShared];
   for(auto &s:artillery)s.mouths=[dev newBufferWithLength:60*seats97*sizeof(Duel::Fight::Crown) options:MTLResourceStorageModeShared];
   for(auto &s:artillery)
      s.data=[dev newBufferWithLength:sizeof(fight->sample)+sizeof(fight->probe52)+sizeof(fight->wet53)+sizeof(fight->rigSample54)+sizeof(fight->lipDepth) options:MTLResourceStorageModeShared];
 }
#ifdef VOYAGE97
   if(auto q=getenv("FAME34"))for(int k=0;*q&&k<seats97;){char *e;const long s=strtol(q,&e,10);if(e==q){q++;continue;}auto &f=fits103[k++];int v[9],n=0;if(*e==':'&&sscanf(e,":%d:%d:%d:%d:%d:%d:%d:%d:%d%n",v,v+1,v+2,v+3,v+4,v+5,v+6,v+7,v+8,&n)==9){f.gun=v[0];f.banks=v[1];f.need=v[2];f.cap=v[3];f.stout=v[4];f.flags=v[5];for(int j=0;j<3;j++)f.mast[j]=v[6+j];e+=n;}f.flags|=shellBits(int(s));q=e;}      // 出片、自检：各座是哪副船壳（shells.h 的号，4 是龟船），1 号座是敌方旗舰，如 1,0,2,4；要连桅和炮一起照图纸，写成 号:炮:炮台:最少:最多:耐久:标志:桅0:桅1:桅2
#endif
 const uint64_t dressed=code97(0)+100*uint64_t(all)+1000*uint64_t(code97(1))+100000*uint64_t(fameAt(0))+10000000*uint64_t(fameAt(1));
 if(fitted97!=dressed||all>2){
   fitted97=dressed;
   for(int k=0;k<all;k++)prepareWaterStopC(k);
   NSMutableData *rings=[NSMutableData dataWithLength:60*seats97*50*4];
   for(int k=0;k<all;k++){
      NSData* record=packed([model34(k) stringByAppendingString:@".pack"],{5},[](const std::vector<NSData*> &b){return b[0].length>0;})[0];
      if(!record.length){goods_lost(model34(k).UTF8String);continue;}
      if(record.length!=Duel::ships34[code97(k)].count*50*4)abort();
      memcpy((char*)rings.mutableBytes+k*60*50*4,record.bytes,record.length);
   }
   crownIndices=[dev newBufferWithBytes:rings.bytes length:rings.length options:MTLResourceStorageModeShared];
 }
 caravel=Chart::slot[lead34];identity=Chart::mark(caravel);shot=0;count=all-1;rig=0;
 mixed=true;customWind=steady=true;yaw=.78f+yawOffsetC;wind=(getenv("DUEL_WIND")?atof(getenv("DUEL_WIND")):1.14f)+yawOffsetC;throttle=.75f;
 if(met97){yaw=metYaw97;wind=metWind97;windGain=metGust97;throttle=metSail97;identity=metMark97;}
 helm=turn46=spin=frontDemo=practice=showLines=cut=inspect=false;
}
// 航速用的风和水流（speed112.h）：风力是原版的级数，含阵风；水流按船在海图上的位置查。
float idle112=0;bool ram105=false;                // 出片时正一路贴上去，自动舵手让开，见 stage105.inc
float hurry112=1;                                 // 战钟比自然秒快多少；开战前是 1
void airs112(){
 auto &g=*fight;g.windward112=wind+(met97?0:lean116);g.air112={128,max(0,int(lroundf(windGain*7))-3),0,0};
#ifdef VOYAGE97
 if(met97){
 g.windward112+=float(nav.view);
 double x=nav.pos.x/passage::cell;x-=2500*floor(x/2500);
 const uint8_t w=seaFlow112[clamp(int(nav.pos.y/passage::cell/50),0,24)][clamp(int(x/50),0,49)];
 g.air112.flow=(128+(w&15)*16+64-int(lroundf(wind*128/float(M_PI))))&255;g.air112.rate=w>>4;
 }
#endif
 if(g.war<=0&&g.hand112&&!g.laid112)g.yard112=Duel::best112(g.head112(heading),128);      // 手动也从摆好的帆开始；布阵时自己摆过就照他的
}
#include "chase129.inc"
void battleSetup(unsigned frame,float t,float dt){
 auto &g=*fight;
 if(!frame){
   batterySeen=batteryTick;
   for(int &v:told120)v=0;raw120=0;g.reset(duelTrace);g.span102=Duel::grid102(metresOf(Chart::slot[code97(0)],fameAt(0)));g.muster97(ours97,theirs97,allies97);for(int k=0;k<g.n;k++)g.code[k]=code97(k);look97={};back97=0;rouseBeast();g.useMesh=true;g.pursuit=chaseG;
#ifdef VOYAGE97
   siege104();
#endif
   g.moor127=false;throttle=1,g.hand112=!showDemo&&handTrim(),g.laid112=false,g.yard112=0;                              // 原版只有全帆、半帆、收帆，开战全帆
 }
 airs112();hurry112=t>=0?g.brisk112():1;if(const float calm=helm120::natural(g.span102);t>=0)churn120=helm120::churn(hurry112/calm,velocity*calm);else churn120=hurry112;
 if(frame<45)return;
 readyGuns(dt);
 if(g.result)return;
 g.heave128(yaw,g.clock<=0);
 if(chaseG&&showDemo){
   // Both helms execute a turn, independently integrated by the two pilots.
   float t=g.clock;
   yaw=.78f+yawOffsetC+(t>5.2f?1.65f:0.f);
   g.assist=false;
 }else if(showDemo&&!ram105){
   g.assist=true;
 }
 if(static const bool board=getenv("BOARD114");board&&t>=0)for(int k=2;k<g.n;k++)if(g.mine111(k)&&!g.order111[k].what&&!g.lost[k])for(int j=getenv("HUNT_LORD")?1:2;j<g.n;j++)if(g.side[j]&&!g.lost[j]){g.command111(k,j==1?Duel::Fight::Fire111:Duel::Fight::Board111,j,{});break;}
 // 点了敌船：照她给的航向打舵。走查 HUNT129=1 一开打就点敌旗舰，后来谁近点谁；=2 每一条都贴上去接舷
 if(static const bool hunt=getenv("HUNT129");hunt&&t>=0){g.assist=false;if(g.prey129<0&&!g.result)if(const int k=!g.lost[1]&&g.side[1]?1:g.nearest111(0);k>0)g.prey129=k,g.close130=*getenv("HUNT129")=='2';}
 if(t>=0)if(const float by=chaseStep129(dt);!std::isnan(by)){g.assist=false;yaw=heading+clamp(by,-1.35f,1.35f);
   if(count>1){auto shy=clear97(0,track,(groundVelocity-current)/hurry112,heading,1.f,g.close130?g.prey129:-1);if(simd_length_squared(shy)>.04f){auto go=bearing(yaw)*max(6.f,velocity)+shy;yaw=heading+clamp(remainderf(atan2f(go.y,go.x)-heading,6.2831853f),-1.35f,1.35f);}}}
 // 和原程序录的画面对着看：全帆，每 TURN_PLAN 拍把航向往同一边打 40/256 圈，和 qa/船速/并排.md 里原程序那边一样
 static const bool still=getenv("HERO_STILL");if(still&&t>=0)throttle=0,g.assist=false;      // 出图用：自己停着，看两队在远处打
 // 停泊的尺子（qa/停泊）：MOOR_TEST=1 开打两秒停泊，到 24 秒推舵右转 90 度；MOOR_TEST=0 不停泊，4 秒时转。朝向按海面量，镜头转不算
 static const char *const hold=getenv("MOOR_TEST");if(hold&&t>=0){static float from=NAN;const float lie=heading-lean116;g.assist=false;if(!g.moor127)throttle=1;if(*hold=='1'&&t>=2)g.moor127=true;if(t>=(*hold=='1'?24:4)&&std::isnan(from))from=lie;yaw=heading+(std::isnan(from)?0:clamp(remainderf(from-float(M_PI_2)-lie,6.2831853f),-1.32f,1.32f));
  static int beat;if(!(beat++%6))fprintf(stderr,"MOOR %.3f %.4f %.4f %.5f %.4f\n",t,track.x,track.y,lie,velocity);}
 static const char *const plan=getenv("TURN_PLAN");if(plan&&t>=0){static const float from=heading;g.assist=false;throttle=1;yaw=from+int(t*60/atof(plan))*40*float(M_PI)/128;}
 // 到第几秒起按着舵，往左转九十度（逗号后头可以另给弧度，负的往右），转够了直着开。转了多少照海面量、一路累着算：跟随视角里画面跟着船转，拿画面上的朝向比，永远转不到，还会左右翻
 static const char *const bolt=getenv("BOLT_AT");if(bolt&&t>=atof(bolt)){static const float by=strchr(bolt,',')?atof(strchr(bolt,',')+1):1.6f;static float last=heading-lean116,done=0;const float now=heading-lean116;done+=remainderf(now-last,6.2831853f);last=now;g.assist=false;yaw=heading+clamp(by-done,-1.3f,1.3f);}      // 看被咬住了甩不甩得脱、顶着岸离不离得开
 static const char *const canvas=getenv("HELM_ORDER");      // 同一个舵手，全程只许用这一档帆：1 全帆 .5 半帆 0 停泊
 if(g.assist&&g.dist>0){
   float delta=g.sight[0].angle;
   {                                // 出样片、跑测试的舵手：船快，照一秒多以后的位置打舵；够得着了或要转大弯时收成半帆，远了张满追
     static const bool lord=getenv("HUNT_LORD");const int foe=lord&&!g.lost[1]?1:g.foe[0];const float ahead=1.2f;const auto me=track+(groundVelocity-current)/hurry112*ahead,him=g.b[foe].at+g.b[foe].vel*ahead;
     const auto way=g.orders(0,me,him,g.b[foe].vel,heading,windHere97(track),float(g.war));
     delta=remainderf(atan2f(way.y,way.x)-heading,6.2831853f);throttle=simd_length(him-me)>g.reach102(0)&&fabsf(delta)<.6f?1.f:.5f;
     // 够得着却好一会儿没有一舷对得上：两边并着走谁也不开炮，那就转舷
     idle112=g.dist<g.reach102(0)&&!g.sight[0].open?idle112+dt:0;if(idle112>1.2f)delta=g.sight[0].angle;if(idle112>3.f)idle112=0;
   }
   yaw=heading+clamp(delta,-1.35f,1.35f);
   if(canvas&&!strcmp(canvas,"stop2")){             // 像人那样打：满帆靠上去，够得着了停下来转舷对准，打两轮；挨了打、够不着了、对了十来秒还没开成炮，就启航走上五秒
     static double from=0;static int shots=0,left=0;const int now=g.points102(0);throttle=1;
     if(!g.moor127){if(g.war-from>5&&g.dist<g.reach102(0)*.92f)g.moor127=true,from=g.war,shots=g.hp[0].volleys,left=now;}
     else{yaw=heading+clamp(g.sight[0].angle,-1.32f,1.32f);if(g.hp[0].volleys-shots>=2||now<left||g.dist>g.reach102(0)*1.05f||g.war-from>12)g.moor127=false,from=g.war;}
   }else if(canvas){throttle=max(.5f,float(atof(canvas)));g.moor127=atof(canvas)<.1;}
   if(count>1){
     auto shy=clear97(0,track,(groundVelocity-current)/hurry112,heading,1.f);
     if(simd_length_squared(shy)>.04f){
       auto go=bearing(yaw)*max(6.f,velocity)+shy;yaw=heading+clamp(remainderf(atan2f(go.y,go.x)-heading,6.2831853f),-1.35f,1.35f);
     }
   }
 }
}
// Where she is, how she lies and how big she is, for whoever steers near her.
struct Hull97 {simd_float2 at,axis,vel;float size;};
// 半宽，一倍大的船算：玩家捏的照图纸，和占地同一个数，别的都是 5.1
#ifdef VOYAGE97
float girth97(int k)const{return k<=count&&crafted(k)?float(wide112(k,k?hullAt97(k-1):unsigned(caravel))*17.8/passage::GiveWay::flagHalf):5.1f;}
#else
float girth97(int)const{return 5.1f;}
#endif
Hull97 hull97(int k){
 if(!k)return {track,bearing(p.yaw),(groundVelocity-current)/hurry112,1.f};
 auto &s=escorts[k-1];return {s.at,bearing(s.yaw),s.velocity,size97[k-1]};
}
void constrain97(int seat,simd_float2 &at,float angle,float ratio){
 // Resolve on the shallowest of the four separating axes. The real
 // collision hull is narrower than this conservative waterline box.
 auto b=bearing(angle);const float ours=girth97(seat);
 for(int k=0;k<=count;k++){
   if(k==seat||beast97(k)||(duel&&count>1&&fight->lost[k]&&fight->wreck[k].sink>7.f)||(k&&!fleetFrame))continue;
   auto o=hull97(k);auto a=o.axis;const float theirs=girth97(k);
   simd_float2 gap=at-o.at,normal{};
   float best=1e6f;bool apart=false;
   for(auto axis:{a,across(a),b,across(b)}){
     auto support=[&](simd_float2 f,float girth){return 17.8f*fabsf(simd_dot(f,axis))+girth*fabsf(simd_dot(across(f),axis));};
     float proj=simd_dot(gap,axis);
     float depth=o.size*support(a,theirs)+ratio*support(b,ours)+1.6f-fabsf(proj);
     if(depth<=0){apart=true;break;}
     if(depth<best){normal=proj<0?-axis:axis;best=depth;}
   }
   if(!apart)at+=normal*best;
 }
}
// A lookout for every ship: how to steer to pass clear of the others. Weighs
// heavier the sooner and the closer they would meet.
simd_float2 clear97(int seat,simd_float2 at,simd_float2 vel,float angle,float ratio,int prey=-1){
 simd_float2 turn{};auto f=bearing(angle),s=across(f);
 for(int k=0;k<=count;k++){
   if(k==seat||k==prey||beast97(k)||(duel&&fight->lost[k]&&fight->wreck[k].sink>7.f))continue;
   auto o=hull97(k);simd_float2 gap=o.at-at;float far=simd_length(gap);
   if(far>78.f)continue;
   auto rate=o.vel-vel;float pace=simd_length_squared(rate);
   float soon=pace>.01f?clamp(-simd_dot(gap,rate)/pace,0.f,7.f):0.f;
   auto miss=gap+rate*soon;
   float need=9.f+9.f*ratio+9.f*o.size+13.f*o.size*fabsf(simd_dot(o.axis,s));
   float short_=need-simd_length(miss);
   if(short_<=0.f)continue;
   // Pass on the side she already lies to. Dead ahead, bear away to starboard.
   float side=simd_dot(miss,s);if(fabsf(side)<1.5f)side=simd_dot(gap,s)-.5f;
   float press=min(1.f,short_/(.55f*need))*(1.f-soon/9.f);
   turn+=s*(side>0?-1.f:1.f)*(11.f*press);
   if(simd_dot(gap,f)>0&&soon<4.f)turn-=f*(3.f*press);
 }
 return turn;
}
#include "marks111.inc"
#include "colours127.inc"
#include "brawl114.inc"
#include "tally115.inc"
#include "turn116.inc"
float back97=0;          // how far the lens has drawn off for room
float over104=0; // how far the lens has risen above a shore astern
simd_float2 look97{}; // from the flagship to what the lens keeps beside her
simd_float2 turn112{};int looked112=1;float away114=1;          // 镜头退远了几倍
// 镜头退远了，船和镜头之间的雾不跟着变厚，不然船身染得和海水一个颜色，看着发虚。着色器里雾的远近乘 1-0.62×这个数
float clear114()const{return min(1.f,(1-(1-.62f*survey111)/(away114*reach116()))/.62f);}
void battleStep(float t,float dt,unsigned frame){
 auto &g=*fight;auto &w=escorts[0];
 g.b[0]={track,(groundVelocity-current)/hurry112,p.yaw,1.f};
 for(int k=0;k<g.n;k++)g.flare102[k]=girth97(k)-5.1f;
 // 走查用：FORGE_SNAP="座位,第几根桅,几秒"，到点那根桅就断；几处用分号隔开
 if(static const char *snap=getenv("FORGE_SNAP");snap)for(const char *q=snap;q&&*q;q=strchr(q,';'),q=q?q+1:q){int s=-1,m=0;float at=0;sscanf(q,"%d,%d,%f",&s,&m,&at);if(s>=0&&s<g.n&&m>=0&&m<3&&g.clock>=at)g.wreck[s].strain[m]=1;}
 // 走查用：FORGE_SPLIT="座位,几秒"，到点龙骨从中间打断，船沉
 if(static const char *split=getenv("FORGE_SPLIT");split){static bool done=false;int s=-1;float at=0;sscanf(split,"%d,%f",&s,&at);if(!done&&s>=0&&s<g.n&&g.clock>=at){done=true;auto &w=g.wreck[s];for(int i=0;i<24;i++)w.observe({.5f+.35f*(i%5),.3f+.45f*(i%4),i&1?-4.f:4.f},i&1?-1.f:1.f,1.f,false);w.powderHit({1.2f,1,0},4);g.hp[s].hull=0;}}
 for(int k=1;k<g.n;k++){auto &s=escorts[k-1];g.b[k]={s.at,s.velocity,s.yaw,s.view.scale/p.scale};}
 // 走查用（qa/捏船/靠.py）：规则量的缝，和画出来的外框的缝
 if(static const bool log=getenv("GAP_LOG");log)for(int i=0;i<g.n;i++)for(int j=i+1;j<g.n;j++)if(!g.lost[i]&&!g.lost[j]&&!g.walled(i)&&!g.walled(j)){const auto wide=[&](int k){const unsigned f=fameOf(k?escorts[k-1].view:p);return ownShell(int(f))?ownBroad(int(f)):5.1f;};const float a=wide(i)-5.1f,b=wide(j)-5.1f,rule=g.gap102(i,j);if(rule>4)continue;
   const float x=g.flare102[i],y=g.flare102[j];g.flare102[i]=a,g.flare102[j]=b;const float shape=g.gap102(i,j);g.flare102[i]=x,g.flare102[j]=y;fprintf(stderr,"GAP102 %.3f %d %d rule=%.2f shape=%.2f\n",g.clock,i,j,rule,shape);}
#ifdef VOYAGE97
 if(g.shore104.on)stand104(dt);
#endif
 for(int k=0;k<g.n;k++){
   auto &v=view97(k);
   g.rigCells[k]=v.rigFit;g.endsG[k]=battleEnds(v,k)&3;g.mountedC[k]=v.batteries;
   // Both ordnance values are resolved by staff() from the active outfits.
   g.plates[k]=plateFor(v.hull,k,k?escorts[k-1].outfit:rig);g.ironSkin[k]=g.plates[k]>0;
   g.gun57[k]=g.walled(k)?1:int(v.ordnance);      // 炮台用 1 号炮（df2f0）
   g.beak102[k]=v.rigFit&0x100000;
#ifdef VOYAGE97
   g.fit103[k]=fits103[k];g.beak102[k]|=fits103[k].ram();
#endif
   if(g.log&&frame==45)fprintf(stderr,"ARMED97 %d code=%u ends=%u banks=%u gun=%d 威力%d 射程%.0f米 最近%.0f米\n",k,g.code[k],g.endsG[k],v.batteries,g.gun57[k],Duel::piece101[g.gun57[k]],g.reach102(k)*p.stow.z,g.closest102()*p.stow.z);
 }
 static constexpr float Idle129=12;
 // 教一句怎么挑敌船，旗舰就自己追：开打说一回；没学会（真挑过才算，喊过不算）、自己掌着舵又 Idle129 秒没打响一轮，再说一回，一仗就这两回。
 // 12 秒：会打的人头一轮九成五在 11.2 秒以内，过了它就不像在打了；直走不管的一半九秒就出了战场，再短也多救不了几个（qa/海战84/多久没响.py）
 // 停着船、贴着舷打接舷、鲸还没惹，本来就不该响炮，不算在里头
 {const float dt=g.clock-g.seen129;g.seen129=g.clock;if(g.laid101[0]!=g.laid129)g.laid129=g.laid101[0],g.idle129=0;else if(g.prey129>=0)g.idle129=0;else if(dt>0&&!g.moor127&&!g.grappled102(0)&&!(g.beast&&!g.fish.roused))g.idle129+=dt;
  if(g.told129<2&&!g.result&&!g.departed&&g.prey129<0&&(g.told129?g.idle129>Idle129:g.clock>1.5f)){static const bool quiet=getenv("WORLD_TEST")||showDemo;const char *force=getenv("POINT129");g.told129++;g.idle129=0;if(force||(!quiet&&!option_get(OPTION_CHASE_DONE)))g.speak119(Duel::Point119,g.post119(1));}}
 if(met97&&frame==44)for(int k=0;k<g.n;k++)Duel::rejoin98(g,k,wounds98[k]);
 if(frame==44&&met97){
#ifdef VOYAGE97
   commission102();
#endif
   g.lots^=unsigned(fabsf(track.x)*977.f)^unsigned(metTide97*131.f);g.charge101^=g.lots;g.lots111^=g.lots;g.die102^=g.lots;g.die117^=g.lots;
   // 单挑、群战那一串也要一场一个样，赶在 party105 排第一局之前。原版开机后头一次掷骰时按钟播种（8c4e0：time、srand），不随存档，所以读档重来结果不同；这里真玩时加一个真随机数。
   // 走查和对拍只认地方和时刻，同一场次次一样；SOLO_SEED 指定哪串就是哪串
   static const bool fixed=getenv("WORLD_TEST")||getenv("MEET97");static const char *const seed=getenv("SOLO_SEED");
   g.solo105.dice=seed?unsigned(atoi(seed)):(g.solo105.dice^g.lots)*2654435761u^(fixed?0:arc4random());}
 for(int k=0;k<g.n;k++){auto &crew=books[k][view97(k).hull].crew;g.men[k]=crew.current;g.need102[k]=crew.required;}
 if(frame==44)g.dread103();
 if(frame>=45)g.update(dt,p.windSea.xy-p.windSea.zw,showDemo);landShots120();
 for(int k=0;k<g.n;k++)muster.sailors[k][view97(k).hull]=g.men[k];
 p.lost97=0;
 for(int k=0;k<g.n;k++){
   Params &v=view97(k);
   auto &h=g.hp[k];
   auto &wound=g.wreck[k];
   float stage=g.went(k);if(stage>0.f&&stage<90.f)p.lost97|=1u<<k;
   v.fracture52=wound.fracture(stage);
   // With the crew off the braces, canvas loses tension under its own
   // weight. Do not run an automatic harbour furl while the rig is falling.
   if(!stage)wrecks97[k].set=v.reef;
   else{
     // A slack square course must not reel its foot UP the yard.
     // Battened rigs release at their own flooded steps in batten.inc.
     v.reef=wrecks97[k].set;
     float unload=Duel::ease51(.14f,2.64f,stage);
     float air=(1.f-.87f*unload)*(1.f-Duel::ease51(1.6f,7.f,wound.sink));
     v.pressure*=air;
     v.trianglePressure*=air;
     v.flow.z*=1.f-.85f*unload;
     v.flow.w*=air;
   }
   v.damage51={wound.sink,wound.roll+wound.kick,wound.pitch,stage};
   auto &blow=g.reaction[k];
   v.strike53=blow.pose;v.flex53=blow.flex;
   auto contact=blow.contact-track;
   p.impactWake53[k]={contact.x,contact.y,blow.force,blow.age};
   v.rig51={wound.angle(0),wound.angle(1),wound.angle(2),float(wound.used)};
   for(int band=0;band<3;band++)v.fire51[band]=max(wound.cell[0][band].heat,wound.cell[1][band].heat);
   v.fire51.w=wound.load;
   auto &burst=g.blast54[k];
   float age=burst.age;
   float flash=0;
   if(age>=-.45f&&age<1.6f){
     flash=age<0?.22f*Duel::ease51(-.42f,0.f,age):
           expf(-age*7.8f)+(age>=.13f?.62f*expf(-8.f*(age-.13f)):0.f);
   }
   v.blastLocal54={burst.local.x,burst.local.y,burst.local.z,burst.power};
   v.blastInfo54={age,flash*burst.power,0,clear114()};
   auto source=burst.origin-track;
   p.ventWake54[k]={source.x,source.y,burst.power,age};
   auto air=p.windSea.xy-p.windSea.zw-g.b[k].vel;
   air*=.84f/(12.f+simd_length(air));
   v.draft53={air.x,air.y,g.clock,(age>=-.45f&&age<1.4f)?burst.power:0.f};
   for(int m=0;m<3;m++){
     v.fuse54[m]=g.fuse54[3*k+m];
     v.draft53.w=max(v.draft53.w,v.fuse54[m].y);
   }
   for(int idx=0;idx<6;idx++){
      v.hearth53[idx]=g.burn53[6*k+idx];
      v.draft53.w=max(v.draft53.w,v.hearth53[idx].y);
   }
   for(int n=0;n<wound.used;n++)v.breach51[n]=wound.holes[n];
   // Retire the upright hull's dry-deck exclusion as its low rail
   // submerges. Waiting for the keel alone leaves a vertical cutout when
   // a shallow galley rolls past 90 degrees.
   float deckDrop=wound.sink;
   if(stage>0){
      float lost=wound.halfBeam*fabsf(sinf(wound.roll))+12.f*fabsf(sinf(wound.pitch));
      deckDrop=max(deckDrop,min(2.4f,lost));
      if(fabsf(wound.roll)>.94f)deckDrop=max(deckDrop,2.4f);
   }
   p.wake51[k]={stage,wound.fallSide,wound.fallEnd,deckDrop};
   v.battery50={1.f-h.hull*.01f,1.f-h.rig*.01f,float(h.side),float(k+1)};
   v.stowG=uint32_t(g.stowG[k]);v.stowHi=uint32_t(g.stowG[k]>>32);
   for(int i=0;i<60;i++){
      v.aimC[i]=g.aimC[k][i];
      v.aimC[i].w=g.stampC[k][i]>0?g.clock-g.stampC[k][i]:-1.f;
   }
   if(ownShell(int(fameOf(v))))ownAims(v,k);
   v.gun50={h.lastGun.x,h.lastGun.y,h.lastGun.z,h.flash/.12f};
   v.impact50={h.lastHit.x,h.lastHit.y,h.lastHit.z,h.hit/.52f};
   for(int j=0;j<12;j++)v.times50[j/4][j%4]=h.firedAt[j]>0?g.clock-h.firedAt[j]:10.f;
 }
 for(int k=1;k<g.n;k++){
   auto &v=view97(k);v.lost97=p.lost97;
   memcpy(v.wake51,p.wake51,sizeof(p.wake51));memcpy(v.impactWake53,p.impactWake53,sizeof(p.impactWake53));memcpy(v.ventWake54,p.ventWake54,sizeof(p.ventWake54));
 }
 // The lens holds the flagship and whoever she is fighting. It swings over
 // to the next one instead of jumping there.
 const int seen=g.result==1&&g.fate102[g.down120()]!=6?g.down120():g.foe[0];
 // Met at sea, ships keep the size they had there. The figures below are for
 // the scale of a battle by itself.
 const float room97=met97?.699f/.546f:1.f;
 simd_float2 rel=(g.walled(seen)?(g.b[seen].at-track)*p.scale:view97(seen).focus-p.focus)/room97;
 if(count>1){
   // 同一条敌船贴着跟，不落后：船快了，慢慢追会把两条旗舰都丢出画面。换人时从原来的地方转过去
   if(frame<=45)turn112={};else if(seen!=looked112)turn112=look97-rel;
   looked112=seen;turn112*=expf(-dt*2.2f);look97=rel=rel+turn112;
 }
 // Fit hull, masthead, and the trailing wakes with constant world scale.
 float dz=.5f*fabsf(rel.y);
 float eye=28.9f+.030f*fabsf(rel.x);
 float nearZ=max(41.5f,eye*1.40f)+fabsf(sinf(view97(seen).yaw))*5.2f;
 float centre=dz+max(nearZ,(.5f*fabsf(rel.x)+16.f)*1.39f);
 float shake=g.kick*(1.02f*sinf(g.clock*52.f)+.42f*sinf(g.clock*32.f));
 shake+=.25f*g.reaction[0].flex.z*sinf(g.clock*39.f);
 const float jolt=steadyView?0.f:1.f;    // 少晃：开炮、挨炮镜头不抖
 shake*=jolt;
 float follow=((g.result==1&&!g.walled(g.down120()))||g.result==2)&&!g.fate102[g.result==1]?Duel::ease51(.15f,3.15f,g.finish)*(g.beast&&g.result==1?1.f-Duel::ease51(5.f,8.5f,g.finish):1.f-.62f*Duel::ease51(11.5f,18.f,g.finish)):0.f;
 simd_float2 anchor={-.5f*rel.x-1.5f+shake,centre-.5f*rel.y};
 if(follow>0){
   auto offset=g.result==1?rel:simd_float2{};
   auto &loser=g.b[seen*(g.result==1)];
   float z=loser.scale*(37.3f+6.f*fabsf(sinf(loser.yaw)))+5.f;
   // Step aside when the victor lies between the lens and the wreck.
   auto victor=g.result==1?-rel:rel;
   float across=victor.x/(fabsf(victor.x)+2.f);
   float hides=Duel::ease51(4.f,17.f,-victor.y)*(1.f-Duel::ease51(12.f,30.f,fabsf(victor.x)));
   anchor+=(simd_float2{15.f*hides*across,z}-offset-anchor)*follow;
   eye+=(loser.scale*22.6f+1.f-eye)*follow;
 }
 // In a fleet somebody may sail right under the lens. Draw off and up until
 // every hull in the picture has room, then close in again.
 if(count>1){
   float need=0;
   for(int k=0;k<g.n;k++){
     if(g.wreck[k].sink>9.f)continue;
     auto at=anchor+(view97(k).focus-p.focus)/room97;float size=g.b[k].scale;
     float wide=17.f*size;
     float in=Duel::sat((.80f*max(at.y,14.f)+wide+10.f-fabsf(at.x))/12.f)*Duel::sat((at.y+34.f)/16.f);
     need=max(need,in*(40.f+14.f*size-at.y)*1.5f);
   }
   need=min(need,54.f);
   if(frame<=45)back97=need;else back97+=(need-back97)*(1.f-expf(-dt*(need>back97?1.15f*min(3.f,hurry112):.42f)*(jolt||g.result?1.f:.4f)));
   anchor.y+=back97;eye+=.33f*back97;
 }
 // 船速照原版是一秒六七个船身。原版的船只占屏宽二十分之一，看着不快；镜头拉得近，同样的船速就像飞。按倍数退远，俯角不变
 // 收场再慢慢拉回来看沉船。LENS_FAR 可以换一档看
 static const float far114=getenv("LENS_FAR")?atof(getenv("LENS_FAR")):1.8f;
 if(frame<=45)away114=far114;
 else if(const bool grip=g.gripped128();g.beast&&!g.result&&(grip||away114<far114-.01f))away114+=((grip?1.f:far114)-away114)*(1-expf(-dt*(grip?2.2f:.7f)));      // 海怪扑上来就推近，看清它怎么咬；松了口再退回去
 else if(g.result)away114+=(1-away114)*(1-expf(-dt*1.1f));
 anchor.y*=away114;eye*=away114;
 // 玩家盯着自己的船走位：两边拉得再开，她也不出画面、桅顶不钻到顶条底下。塞不下就让敌船先出画面，屏幕边上有标记指着
 if(const float hold=!g.result?1.f:1.f-Duel::ease51(0.f,1.6f,g.finish);hold>0){
   constexpr float focal=1.015f,horizon=.072f;const float mast=24*g.b[0].scale,top=(roof111>0?roof111:.12f)+.05f;
   anchor.y+=(min(anchor.y,max(80.f,focal*max(eye-mast,1.f)/(top-horizon)))-anchor.y)*hold;
   const float side=(.5f*p.width/min(p.height,p.width*.5625f)-rim111-.08f)*anchor.y/focal;anchor.x+=(clamp(anchor.x,-side,side)-anchor.x)*hold;
 }
 if(tail116>0)tail116Lens(anchor,eye,level116,rel,shake);
 if(steadyView&&g.result&&frame>45){const float k=1-expf(-dt*(anchor.y<calm116.y?.2f:.7f));calm116+=(simd_float3{anchor.x,anchor.y,eye}-calm116)*simd_float3{1-expf(-dt*.7f),k,k};anchor=calm116.xy;eye=calm116.z;}else calm116={anchor.x,anchor.y,eye};      // 少晃：打完去看沉船，一回慢慢挪到，凑近比退远慢，不先扎近又被别的船顶远
 // Separate the initial kick from the slower pressure recoil.
 for(int k=0;k<g.n;k++){
    auto &burst=g.blast54[k];float age=burst.age;
    if(age<0||age>.96f)continue;
    float gain=jolt*burst.power*(k?.74f:1.f)*(k<2?1.f:Duel::sat(1.6f-simd_length(g.b[k].at-track)/60.f));
    float first=expf(-9.f*age)*cosf(41.f*age);
    float second=age>=.13f?expf(-5.f*(age-.13f))*sinf(27.f*(age-.13f)):0.f;
    anchor.x+=(k?-1.f:1.f)*gain*(.55f*first-.39f*second);
    anchor.y+=gain*.84f*expf(-4.f*age)*sinf(14.f*age);
    eye+=gain*(.68f*first+.46f*second);
 }
 // Tight, unaltered gunnery take for film capture. Shift only the lens,
 // keeping the simulation's shared camera origin and sample coordinates.
 bool detail15=getenv("BATTERY_LENS15")!=nullptr;
 if(detail15){
   float range=24.8f+1.2f*sinf(.74f*g.clock);
   float x=4.2f-1.72f*g.clock;
   anchor=simd_float2{-p.scale*(x*cosf(p.yaw)+4.5f*sinf(p.yaw)),range-p.scale*(x*sinf(p.yaw)-4.5f*cosf(p.yaw))};
   eye=3.15f*p.scale+range*.32f;
 }
 if(getenv("CLOSE_C")){
   float x=g.clock<4.f?(g.clock<2.13f?6.35f:-6.0f):g.clock<9.5f?-4.31f:1.68f;
   if(getenv("AFT_C")&&g.clock<4.f)x=-6.f;
   float y=g.clock<4.f?2.52f:g.clock<9.5f?3.73f:1.26f;
   float z=g.clock<4.f?4.7f:4.21f;
   float range=19.7f;
   anchor=simd_float2{-p.scale*(x*cosf(p.yaw)+z*sinf(p.yaw)),range-p.scale*(x*sinf(p.yaw)-z*cosf(p.yaw))};
   eye=y*p.scale+range*.32f;
 }
 // A review lens follows the opponent in her own frame. Both views
 // receive the same offset, including across impacts and recoil.
 if(const char *view=getenv("FOCUS14")){
   float x=atof(view),y=getenv("HEIGHT14")?atof(getenv("HEIGHT14")):2.48f;
   float a=cosf(w.view.yaw),b=sinf(w.view.yaw),z=4.14f;
   float range=20.f;
   anchor=simd_float2{-w.view.scale*(x*a-z*b),range-w.view.scale*(x*b+z*a)}-rel;
   eye=y*w.view.scale+range*.32f;
 }
 if(auto lens=getenv("LENS_G")){
   int k=atoi(lens);
   auto &ship=k?w.view:p;
   float x=atof(getenv("CAM_X")?:"18.7"),y=atof(getenv("CAM_Y")?:"7.6"),z=atof(getenv("CAM_Z")?:"0");
   float r=atof(getenv("CAM_R")?:"20");
   float a=cosf(ship.yaw),b=sinf(ship.yaw);
   anchor=simd_float2{-ship.scale*(x*a-z*b),r-ship.scale*(x*b+z*a)}-(k?rel:simd_float2{});
   eye=y*ship.scale+r*(getenv("CENTER_34")?.42168f:.32f);
 }
 // 出片、测试用：LOOK114=哪条船,多远,多高  镜头盯着她。BOARD114=1：僚舰一开战就去跟对面的僚舰接舷
 if(static const char *const look=getenv("LOOK114");look){int k=0;float r=60,up=.4f;int man=0;sscanf(look,"%d,%f,%f,%d",&k,&r,&up,&man);k=min(k,g.n-1);const int j=g.grappled102(k)?g.held102[k]:k;const auto d=(.5f*(g.b[k].at+g.b[j].at)-g.b[0].at)*p.scale;anchor={-d.x,r*p.scale-d.y};eye=r*p.scale*up;
   if(man){static Duel::P spot{8,4,0};Duel::P sum{};int n=0;for(auto &q:men114)for(auto &m:q)if(m.on==k&&m.st==Man114::Fight)sum+=m.at,n++;if(n)spot+=(sum/float(n)-spot)*(1-expf(-dt*3));const auto w=g.place51(k,spot);const auto e=(simd_float2{w.x,w.z}-g.b[0].at)*p.scale;anchor={-e.x,r*p.scale-e.y};eye=r*p.scale*up+w.y*p.scale;}}      // 盯着她甲板上正打的那一处
 float level=detail15?.18f:.072f;if(tail116>0&&!detail15)level+=(level116-level)*Duel::ease51(0,1,tail116);
#ifdef VOYAGE97
 // With a shore astern the lens would stand among its trees: it rises over them and looks down instead.
 if(met97){
   const float want=Duel::sat((4.f-float(nav.sea.distance(chart97(track-anchor*(room97/p.scale)))))/56.f);
   if(frame<=45)over104=want;else over104+=(want-over104)*(1.f-expf(-dt*(want>over104?1.1f:.5f)));
   const float up=.85f*over104*eye;eye+=up;level-=1.015f*up/anchor.y;
 }
#endif
 if(met97&&g.clock<3.4f){
   // Begin with the voyage's own lens and draw over to that of the battle.
   float k=1.f-Duel::ease51(.2f,3.4f,g.clock);auto from=metLens97*p.scale/room97;
   anchor+=(simd_float2{from.x,from.y}-anchor)*k;eye+=(from.z-eye)*k;level+=(metLens97.w-level)*k;
 }
 anchor*=room97;eye*=room97;shake*=room97;
 keep111(anchor,eye+shake*.48f,level);
 static const bool lensLog97=getenv("STREAM_LOG");
 if(lensLog97&&frame>=45)fprintf(stderr,"LENS97 %u t=%.3f at=%.2f,%.2f eye=%.2f level=%.3f back=%.2f rel=%.1f,%.1f kick=%.2f track=%.1f,%.1f yaw=%.3f v=%.2f\n",frame,g.clock,anchor.x,anchor.y,eye,level,back97,rel.x,rel.y,g.kick,track.x,track.y,p.yaw,velocity);
 place111();
#ifdef VOYAGE97
 glass114(t);cam114();
#endif
 if(g.log&&frame>=45){                            // 两条旗舰在画面哪儿：0–1 是画面里
   const auto me=onGlass(p.focus,-p.eye),him=onGlass(g.walled(seen)?p.focus+(g.b[seen].at-track)*p.scale:view97(seen).focus,-p.eye);fprintf(stderr,"FRAME112 %.3f %.3f,%.3f %.3f,%.3f %d\n",g.clock,me.x,me.y,him.x,him.y,seen);}
 fleetLog97(dt);
 if(g.log&&frame>=45&&int(g.clock*4.f)!=int((g.clock-dt)*4.f))
   fprintf(stderr,"DUEL %.4f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d %d %.3f %.3f %.3f %.3f %d\n",
     g.clock,track.x,track.y,p.yaw,w.at.x,w.at.y,w.yaw,g.dist,g.sight[0].angle,g.sight[1].angle,g.sight[0].open,g.sight[1].open,g.hp[0].hull,g.hp[1].hull,g.hp[1].rig,g.sampleAge,g.live);
}

float room111(simd_float2 at)const{ // 离岸多远，海图格
#ifdef VOYAGE97
 return float(nav.sea.distance(chart97(at)));
#else
 return 999;
#endif
}
void fleetLog97(float dt){
 auto &g=*fight;
 if(!g.log||g.n==2||int(g.clock)==int(g.clock-dt))return;
 for(int k=0;k<g.n;k++)fprintf(stderr,"FLEET97 %.2f %d side=%d foe=%d hull=%.1f rig=%.1f at=%.1f,%.1f yaw=%.2f fired=%d hits=%d gone=%.1f way=%d mark=%d v=%.1f lag=%.0f room=%.0f men=%d\n",g.clock,k,g.side[k],g.foe[k],g.hp[k].hull,g.hp[k].rig,g.b[k].at.x-track.x,g.b[k].at.y-track.y,g.b[k].yaw,g.hp[k].fired,g.hp[k].hits,g.went(k),g.way111(k),g.mark111[k],simd_length(g.b[k].vel),simd_length(g.trail111[g.head111[k]].back(g.b[g.head111[k]].at,g.b[g.head111[k]].f(),g.lag111(k))-g.b[k].at),room111(g.b[k].at),g.men[k]);
}
// 炮口的准确位置要把船身那份公式整个走一遍，很贵。只算用得着的：这一拍要开火的，和画面上还喷着火舌的（见 draw50.inc）
void measureCrowns(id<MTLComputeCommandEncoder> e,bool picture){
 uint64_t want[seats97]{},fire[seats97]{};auto &g=*fight;auto &s=artillery[batteryTick%16];s.asks.clear();
 for(int j=0;j<g.requested;j++){auto r=g.requests[j];fire[r.k]|=1ull<<r.i;s.asks.push_back({r,g.aimC[r.k][r.i]});}
 if(g.requested){s.war=g.war;s.track52=track;s.focus=p.focus;for(int k=0;k<g.n;k++)s.at[k]=g.b[k].at,s.yaw[k]=g.b[k].yaw;}g.requested=0;
 if(picture)for(int k=0;k<g.n;k++)for(int i=0;i<60;i++)if(const float when=g.stampC[k][i],age=g.clock-when;when>0&&age>=0&&age<=.124f)want[k]|=1ull<<i;
 if(picture){      // 显卡量不对的那几门，火舌从处理器算的炮口喷出来
   auto out=(Duel::Fight::Crown*)crowns.contents;
   for(int k=0;k<g.n;k++)for(int i=0;i<60;i++)if(want[k]>>i&1&&g.proof120[k][i]==2){const auto at=g.mouth120(k,i);const simd_float2 xz=p.focus+(at.xz-track)*p.scale;out[60*k+i]={{xz.x,at.y*p.scale-p.eye,xz.y,0},simd_make_float4(simd_normalize(g.toWorldG(k,g.aimC[k][i].xyz)),0),{},{}};want[k]&=~(1ull<<i);}
 }
 [e setThreadgroupMemoryLength:48*16 atIndex:0];[e setThreadgroupMemoryLength:48*16 atIndex:1];
 for(int pass=0;pass<2;pass++)for(int k=0;k<fight->n;k++){
   const uint64_t set=(pass?want:fire)[k];if(!set||!hullMesh[meshOf(view97(k))])continue;      // 当背景的那片海，远船没有精细模
   uint8_t list[60];int many=0;for(int i=0;i<60;i++)if(set>>i&1)list[many++]=i;
   auto& v=view97(k);const bool own=ownShell(int(fameOf(v)));[e setComputePipelineState:own?ownRun(crownPS,@"crownC"):crownPS];
   [e setBytes:&v length:sizeof(v) atIndex:0];[e setBytes:list length:sizeof(list) atIndex:6];
   [e setBuffer:own?ownMuzzles(v,k):hullMesh[meshOf(v)] offset:0 atIndex:1];
   [e setBuffer:body97(k) offset:0 atIndex:2];
   [e setBuffer:paint97(k) offset:0 atIndex:3];
   [e setBuffer:crownIndices offset:0 atIndex:4];
   [e setBuffer:pass?crowns:s.mouths offset:0 atIndex:5];
   [e dispatchThreadgroups:MTLSizeMake(many,1,1) threadsPerThreadgroup:MTLSizeMake(48,1,1)];
 }
}
// 炮口是 0.05 秒前那一拍量的：按船从那时到现在挪了多少、转了多少，搬到眼下的位置再离膛。
// 从前是开火那一拍停下来等显卡当场算完，手机上一等就是一整格
// 炮管多长：照船模上炮口那一圈点量一回，一门一回
void measure120(int k,int i){
 float &far=fight->barrel120[k][i];if(far!=0||!crownIndices)return;far=.6f;
 if(const auto &v=view97(k);ownShell(int(fameOf(v)))){float at[3];memcpy(at,(const char*)ownMuzzles(v,k).contents+i*24,12);fight->nozzle120[k][i]={at[0],at[1],at[2]};far=-1;return;}      // 玩家捏的船：炮口照图纸
 const Buf mesh=hullMesh[meshOf(view97(k))];const auto ring=(const uint32_t*)crownIndices.contents+(i+60*k)*50;if(!mesh.contents||!ring[0]||ring[0]>24)return;
 Duel::P sum=0;for(uint32_t j=1;j<=ring[0];j++){if((ring[j]+1)*24>mesh.length)return;float at[3];memcpy(at,(const char*)mesh.contents+ring[j]*24,12);sum+=Duel::P{at[0],at[1],at[2]};}
 const auto to=sum/float(ring[0])-fight->pinG(k,i),axis=fight->localAxisG(k,i);const float along=simd_dot(to,axis);if(along>.2f&&along<6&&simd_length(to)<7)far=along*(float[]){.82f,.89f,.63f,1,1.12f,.77f}[min(unsigned(view97(k).ordnance),5u)],fight->nozzle120[k][i]=to-axis*along;
}
void landShots120(){
 auto &g=*fight;
 for(auto *frame:landing120){
  const auto &s=*frame;const auto data=(const Duel::Fight::Crown*)s.mouths.contents;
  for(const auto &ask:s.asks){
    const auto req=ask.gun;const int k=req.k,i=req.i;auto tip=data[i+60*k];spoil120("crown",&tip.lip,4);spoil120("lip",&tip.lip,1);if(static const bool shut=getenv("GPU_BAD")&&!strcmp(getenv("GPU_BAD"),"door");shut)tip.lip.w=1;auto &st=g.portG[k][i];st.asked=false;
    float yaw=atan2f(simd_dot(tip.bore.xyz,g.rightG(k,i)),simd_dot(tip.bore.xyz,g.localAxisG(k,i)));
    float err=simd_length(tip.bore.xyz-ask.aim.xyz);
    // 打不打由处理器定：装好了、炮门开着、转过去不打穿自家船
    if(!g.available(k,i)||g.result||g.lost[k]||float(g.war)<st.ready||!g.passageG(k,i,st.yaw,st.pitch)||g.count>=int(g.balls.size())){++g.blocked;continue;}
    // 显卡那份只修准。先认真假：朝向和下的令对得上，在船上的位置、在海上的位置都离处理器自己算的不远。界线见 交接/交付/海战.md
    measure120(k,i);const auto own=g.lip120(k,i);
    const auto turned=[&](simd_float2 v){const float by=g.b[k].yaw-s.yaw[k],c=cosf(by),n=sinf(by);return simd_float2{c*v.x-n*v.y,n*v.x+c*v.y};};
    const auto seen=Duel::lift(g.b[k].at+turned(s.track52+(tip.lip.xz-s.focus)/s.scale-s.at[k]),(tip.lip.y+s.eye)/s.scale),mine=g.mouth120(k,i);
    const float off=simd_length(tip.local.xyz-own),far=simd_length(seen-mine)/g.b[k].scale;const bool good=err<=.003f&&off<Off120&&far<Far120;
    // 那一拍门还没开全：炮管也没到位，这一炮不算，下一拍再来。它一直说没开，自己数着早该开了，就不听它的
    if((tip.lip.w>=.002f||tip.axis.w>0)&&st.lid>-.45f){++g.blocked;if(g.log)fprintf(stderr,"SHUT120 %.3f %d %d %g %g\n",g.clock,k,i,tip.lip.w,tip.axis.w);continue;}
    if(g.log)fprintf(stderr,"SEEN120 %.3f %d %d err=%.5f off=%.4f far=%.4f heel=%.3f turn=%.3f kick=%.2f\n",g.clock,k,i,err,off,far,g.sample[k].b.y,g.b[k].yaw-s.yaw[k],g.clock-g.stampC[k][i]);
    g.proof120[k][i]=good?1:2;
    if(!good){
      // 船身打凹了，炮管会跟着歪；原版的炮打不坏，照打，炮弹从处理器算的炮口出去。只为日志分清楚：整条船量得对的炮多，是这门歪了；不对的多，是显卡算错
      int right=0,wrong=0;for(auto v:g.proof120[k])right+=v==1,wrong+=v==2;const bool bent=right>wrong;
      if(told120[bent?2:1]++<(bent?2:6))fprintf(stderr,"[炮] 显卡量的炮口不对，%s：%.1f 秒 第 %d 条第 %d 门（炮 %u）口 %g %g %g %g 轴 %g %g %g %g 船上 %g %g %g %g 朝 %g %g %g；该在 %.2f %.2f %.2f 朝 %.3f %.3f %.3f，差 %.4f %.2f %.2f\n",bent?"这门炮管打歪了，照打":"用自己算的",g.clock,k,i,g.code[k],
        tip.lip.x,tip.lip.y,tip.lip.z,tip.lip.w,tip.axis.x,tip.axis.y,tip.axis.z,tip.axis.w,tip.local.x,tip.local.y,tip.local.z,tip.local.w,tip.bore.x,tip.bore.y,tip.bore.z,own.x,own.y,own.z,ask.aim.x,ask.aim.y,ask.aim.z,err,off,far);
      ++(bent?g.bent120:g.own120);
    }
    if(g.log)fprintf(stderr,"TRAIN %.5f %d %d %.5f %.5f %.6f %.6f %.5f\n",g.clock,k,i,yaw*180/M_PI,asinf(tip.bore.y)*180/M_PI,err,g.traverseG(k,i)*180/M_PI,g.solutionG(k,i).yaw*180/M_PI);
    const float turn=g.b[k].yaw-s.yaw[k],c=cosf(turn),n=sinf(turn);const auto round=[&](simd_float2 v){return simd_float2{c*v.x-n*v.y,n*v.x+c*v.y};};
    const auto start=!good?mine:Duel::lift(g.b[k].at+round(s.track52+(tip.lip.xz-s.focus)/s.scale-s.at[k]),(tip.lip.y+s.eye)/s.scale),bore=simd_normalize(g.toWorldG(k,g.aimC[k][i].xyz)),go=Duel::lift(turned107(bore.xz,turn-(chase116()?lean116-s.lean:0)),bore.y);      // 炮管一直在追目标，方向用这一拍指着的；船姿读回来时已经补过镜头转的，只差船自己转的
    auto &v=view97(k);
    const auto port=good?tip.local.xyz:own;if(good)g.sample[k].ports[i]={tip.lip.w,tip.axis.w,0,tip.local.w};
    const int shot=st.rounds;g.releaseC(req,start,go,port);if(st.rounds>shot)st.ready-=float(g.war-s.war);      // 间隔从下令那一拍算起，照原版，不许被晚离膛的这一截拉长
    v.gun50={port.x,port.y,port.z,1};
    if(ownShell(int(fameOf(v))))ownAims(v,k);else v.aimC[i].w=0;
    if(g.log)fprintf(stderr,"CROWN %.6f %d %d %.4f %.4f %.4f\n",g.clock,k,i,start.x,start.y,start.z);
  }
 }
 landing120.clear();
}

PS waterStopPS;
Buf sealedC[seats97];int sealedCountC[seats97]{};
void prepareWaterStopC(int k){
 NSData *data=packed([model34(k) stringByAppendingString:@".pack"],{4},[](const std::vector<NSData*> &b){return b[0].length>=24;})[0];
 if(data.length<24){goods_lost(model34(k).UTF8String);sealedCountC[k]=1;sealedC[k]=[dev newBufferWithLength:24 options:MTLResourceStorageModeShared];return;}
 sealedCountC[k]=int(data.length/24);
 if(!sealedCountC[k]||data.length<24*sealedCountC[k])abort();
 sealedC[k]=[dev newBufferWithBytes:data.bytes length:24*sealedCountC[k] options:MTLResourceStorageModeShared];
}
void excludeOceanC(id<MTLRenderCommandEncoder> r){
 for(int k=0;k<fight->n;k++){
   if(beast97(k)||crafted(k))continue;
   auto &v=view97(k);
   if(!v.rig51.w||v.fracture52.y>.41f||v.damage51.x>3.f||
      fabsf(v.damage51.y)>.40f||fabsf(v.damage51.z)>.23f)continue;
   [r setRenderPipelineState:waterStopPS];[r setDepthStencilState:ztest];
   [r setVertexBytes:&v length:sizeof(v) atIndex:0];
   [r setVertexBuffer:sealedC[k] offset:0 atIndex:1];
   [r setVertexBuffer:body97(k) offset:0 atIndex:2];
   [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:sealedCountC[k]];
 }
}
#include "solo105.inc"
