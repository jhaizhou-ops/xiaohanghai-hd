// 点一条敌船，旗舰自己追上去、侧过身、绕着打（交接/交互.md“点敌船”）。只替玩家掌舵：给出的是航向，走的就是玩家那条舵，
// 帆也只用原版那两令，全帆、半帆。航速、转弯、射程、装填、谁先挨打一样不动。玩家一碰舵就撒手（fight->prey129=-1），不自己抢回来。
// 装填是整条船一口气（launchC.h 的 salvo101），左右舷不分先后，所以要紧的是：装好的那一刻，够得着，又正侧着。
// 做法：往四周各个航向都照眼下的风、船速、转得多快往前推十几秒战钟，看哪个航向炮打得早、打得多，就往哪边转。一秒真钟里重想十来回。
struct Chase129 {float want=NAN,sail=1,held=0,bend=0,lay=0,think=0,far=1e6f,slack=0,turned=0;int prey=-1;bool told=false;} chase129,helm129[Duel::Fight::Ships];      // 后一样是僚舰的，照“侧舷对射”打的走同一套，见 broad129
struct Self129 {int k;simd_float2 at;float yaw,turn,way;};      // 谁在掌舵：哪条船、在哪、船头、正转多快、走多快
// 隔着 d、她这会儿朝 run 走，一轮能中几成。原版瞄的是她开炮那一刻的位置，落点散在一个方块里，飞得越久散得越开、她也走得越远（fall111.h 的 lay111），
// 所以离得近、她横着走得慢，才打得中
float odds129(int prey,float d,simd_float2 run)const{
 auto &g=*fight;const float span=g.span102;const int beats=int(d/span)/4;const float half=max(.5f,1.5f*beats),own=.886f*sqrtf(float(g.breadth111(prey))),t=.11f*beats;
 auto part=[&](float by){return max(0.f,min(half,by+own)-max(-half,by-own))/(2*half);};return part(run.x*t/span)*part(run.y*t/span);
}
// 贴着侧面 off 弧度、隔着 d，这会儿炮打不打得出，伤人算几成：侧舷一轮算一，船头船尾的炮照原版只有几分之一（shot101）；打不着是 0
float bears129(int k,float off,float d,bool fore)const{
 auto &g=*fight;if(d<g.closest102()*1.02f||d>g.reach102(k)*.985f)return 0;
 if(fabsf(off)<.7853982f)return fabsf(off)<(g.rowing(k)?.21f:.34f)?1:0;
 const float end=float(M_PI_2)-fabsf(off);return end<(g.rowing(k)?.10f:.17f)&&g.endsG[k]&(fore?1:2)?1.f/(3*g.batteries103(k)+1):0;
}
// 往前推一遍：按 want 这个航向打舵，能打到多少。一轮算一，越晚越不值钱
float try129(const Self129 &self,int prey,float want,simd_float2 him,simd_float2 back,simd_float2 run,float bend,const float (&pace)[64],float fast,float sail,float ready,float load){
 auto &g=*fight;constexpr float step=.45f,Fade=14;constexpr int Steps=30;const float half=17.8f*.8f*(g.b[self.k].scale+g.b[prey].scale);
 simd_float2 me{};float yaw=self.yaw,turn=self.turn,way=self.way,score=0,t=0,off=0,d=0; const float top=g.swing112(self.k);
 for(int i=0;i<Steps;i++){
   turn=g.turn112(self.k,remainderf(want-yaw,2*float(M_PI)),turn,step);yaw+=turn*step;t+=step;
   const float slot=(remainderf(yaw,2*float(M_PI))+float(M_PI))*64/(2*float(M_PI));way+=(pace[int(slot)&63]*sail-way)*(1-expf(-step*.9f));
   me+=bearing(yaw)*(way*step);
   if(bend){const float a=bend*step,c=cosf(a),s=sinf(a);run={run.x*c-run.y*s,run.x*s+run.y*c};}him+=run*step;
   const auto gap=him-me;d=simd_length(gap);if(const float room=max(half+8,g.closest102()*1.12f);d<room)score-=.5f*(room-d)/room*expf(-t/Fade);      // 太近炮打不着，还会被贴上来接舷：离开这一圈。要接舷的玩家会自己开
   const auto lead=gap+back+(run-bearing(yaw)*way)*(d/g.muzzle102()),f=bearing(yaw);const float side=simd_dot(lead,across(f)),ahead=simd_dot(lead,f);off=atan2f(fabsf(ahead),fabsf(side));
   const float worth=bears129(self.k,off,d,ahead>0),odds=worth>0?odds129(prey,d,run):0;
   if(worth==1)score+=.06f*(.3f+odds);                    // 装着炮也侧着她：绕着圈打，不扭来扭去
   if(t>=ready&&worth>0){score+=worth*(.12f+odds)*expf(-t/Fade);ready=t+load;}
 }
 // 推完了还没打上的，按还差多远、那时离多近、还要转多少估一个数，远处也分得出好坏
 const float close=max(.6f,fast*.8f-simd_dot(run,(him-me)/max(1.f,d))),reach=g.reach102(self.k)*.9f,left=max(0.f,ready-t),need=max(0.f,d-reach),at=t+max(left,need/close)+(need>0?1.6f:off/max(.05f,top));
 const float then=clamp(d-close*max(left,need/close),g.closest102()*1.15f,reach);
 return score+(.12f+odds129(prey,then,run*.5f))*expf(-at/Fade)/(1-expf(-load/Fade));
}
// 贴上去接舷：往前推一遍，按 want 打舵，多早碰上、碰上以后贴得住多久。船身是实的，挤上了只会贴着船舷滑（constrain97 留 1.6），隔着 2.6 以内才算贴着（alongside102）
float board130(const Self129 &self,int prey,float want,simd_float2 him,simd_float2 run,float bend,const float (&pace)[64],float fast,float sail){
 auto &g=*fight;constexpr float step=.45f,Fade=14;constexpr int Steps=30;const auto &foe=g.b[prey],&own=g.b[self.k];
 simd_float2 me{};float yaw=self.yaw,turn=self.turn,way=self.way,lie=foe.yaw,score=0,t=0,room=0;
 for(int i=0;i<Steps;i++){
   turn=g.turn112(self.k,remainderf(want-yaw,2*float(M_PI)),turn,step);yaw+=turn*step;t+=step;
   const float slot=(remainderf(yaw,2*float(M_PI))+float(M_PI))*64/(2*float(M_PI));way+=(pace[int(slot)&63]*sail-way)*(1-expf(-step*.9f));
   me+=bearing(yaw)*(way*step);if(bend){const float a=bend*step,c=cosf(a),s=sinf(a);run={run.x*c-run.y*s,run.x*s+run.y*c};lie+=a;}him+=run*step;
   const auto gap=him-me,f=bearing(yaw),h=bearing(lie);simd_float2 out{};room=-1e6f;
   for(auto axis:{f,across(f),h,across(h)}){auto half=[&](simd_float2 u,int k,float size){return size*(17.8f*fabsf(simd_dot(u,axis))+(5.1f+g.flare102[k])*fabsf(simd_dot(across(u),axis)));};
     const float d=simd_dot(gap,axis),r=fabsf(d)-half(f,self.k,own.scale)-half(h,prey,foe.scale);if(r>room)room=r,out=d<0?-axis:axis;}
   if(room<1.6f)me-=out*(1.6f-room),room=1.6f;
   score+=(room<=2.4f?1.f:.25f*expf(-(room-2.4f)/9.f))*step*expf(-t/Fade);
 }
 const float close=max(.6f,fast*.8f-simd_dot(run,(him-me)/max(1.f,simd_length(him-me))));return score+Fade*expf(-(t+max(0.f,room-2.4f)/close)/Fade);
}
// 想一遍：往哪边转、张多少帆。k 是盯着的那条，rose 是半圈里试几个航向
void plot129(const Self129 &self,int k,Chase129 &c,int rose){
 auto &g=*fight;const auto &foe=g.b[k];const auto gap=foe.at-self.at;
   float pace[64],fast=0;for(int i=0;i<64;i++)pace[i]=!self.k&&g.moor127?0:g.way112(self.k,(i+.5f)*2*float(M_PI)/64-float(M_PI)),fast+=pace[i]/64;
   const float ready=[&]{float r=1e6f;for(int i=0;i<g.ship(self.k).count;i++)if(g.mountedG(self.k,i))r=min(r,g.portG[self.k][i].ready);return max(0.f,r-float(g.war));}(),load=g.reload(self.k);
   const simd_float2 back=g.finned(k)?g.fish.spine(.36f).xz-foe.at:simd_float2{};      // 打海怪瞄的是露出水的背，不是它正中
   const bool grab=!self.k&&g.close130;auto worth=[&](float want,float sail){return grab?board130(self,k,want,gap,foe.vel,clamp(c.turned,-.35f,.35f),pace,fast,sail):try129(self,k,want,gap,back,foe.vel,g.finned(k)?0.f:clamp(c.turned,-.35f,.35f),pace,fast,sail,ready,load);};
   float best=-1e9f,to=self.yaw,set=c.sail;if(!std::isnan(c.want))best=worth(c.want,c.sail)+.03f,to=c.want;      // 差不多就照旧，不来回摆
   for(float sail:{1.f,.5f}){if(sail!=c.sail&&c.held<1.5f)continue;const float fuss=sail!=c.sail?.04f:0;      // 全帆绕不进射程的，收成半帆；帆不一会儿一换
     for(int i=0;i<2*rose;i++){const float want=self.yaw+(i-rose+.5f)*float(M_PI)/rose;const float s=worth(want,sail)-.006f*fabsf(i-rose+.5f)/rose-fuss;if(s>best)best=s,to=want,set=sail;}}
   for(float by:{-.09f,-.045f,.045f,.09f})if(const float s=worth(to+by,set);s>best)best=s,to=to+by;
   if(set!=c.sail)c.sail=set,c.held=0;
   c.want=to;
}
// 僚舰照“侧舷对射”打（侧舷对射，或战中点名炮击）：和玩家点敌船同一套掌舵，会收帆、会算顺逆风和转弯。
// 从前一直满帆：离近了要让开，顺风冲出去三四百格，回头又斜着顶风，越走越远，剩旗舰一个人打（内测 某位玩家）。
// 每条每秒真钟想四回，错开着来；返回往哪个朝向开，帆记在 canvas111
float broad129(int j,int k,float dt){
 auto &g=*fight;auto &c=helm129[j];auto &s=escorts[j-1];const auto &foe=g.b[k];
 if(c.prey!=k)c={},c.prey=k,c.lay=foe.yaw,c.think=.05f*(j-2),c.want=atan2f((foe.at-s.at).y,(foe.at-s.at).x);
 const float beat=dt*g.brisk112();if(beat>0)c.turned+=(remainderf(foe.yaw-c.lay,2*float(M_PI))/beat-c.turned)*(1-expf(-beat/1.2f)),c.lay=foe.yaw;
 c.think-=dt;c.held+=dt;if(c.think<=0){c.think=.25f;g.canvas111[j]=1;plot129({j,s.at,s.yaw,s.turn,s.headway},k,c,12);}
 g.canvas111[j]=c.sail;return c.want;
}
// 旗舰没派炮手，装填慢一倍：布阵那一屏就提一句。旗舰的炮术是炮手加起来的，一个没派就是 0。布阵时世界停着，由界面来叫
void slack129(){
 auto &g=*fight;if(g.slack129||!g.solo105.all.any)return;g.slack129=true;if(!g.captain[0].gunnery&&g.batteries103(0)>0)g.speak119(Duel::Slack119,g.post119(1));
}
// 每拍：点了谁，就给出这会儿该往哪边转（和 heading 差多少）；没点是 NAN
float chaseStep129(float dt){
 auto &g=*fight;auto &c=chase129;int k=g.prey129;
 if(k>=0&&(g.lost[k]||g.result||k>=g.n||!g.side[k]))g.prey129=g.result?-1:g.nearest111(0),g.close130=false;      // 她沉了、降了、跑了：接着打最近的，免得一条船没人管直直开出战场。要接舷的也只接点过的那条，换了一条先开炮
 if(g.prey129<0||g.shipless(g.prey129))g.close130=false;      // 炮台、海怪接不了舷
 if(g.prey129<0){if(c.prey>=0)throttle=1;c={};return NAN;}k=g.prey129;      // 撒手时帆张回来
 const auto &foe=g.b[k];if(c.prey!=k){c={};c.prey=k;c.lay=foe.yaw;}
 const float beat=dt*g.brisk112();const auto gap=foe.at-track;const float d=simd_length(gap);
 if(beat>0){c.turned+=(remainderf(foe.yaw-c.lay,2*float(M_PI))/beat-c.turned)*(1-expf(-beat/1.2f));c.lay=foe.yaw;}
 // 追了十来秒还是够不着，也没拉近，她又确实不比我们慢：由水手说一句，一条船只说一回
 c.slack=(g.close130?!g.lately102(0,k):d>g.reach102(0))&&d>c.far-6?c.slack+dt*(simd_length(foe.vel)>velocity*.96f?1.f:0.f):0;c.far=c.slack>0?c.far:d;
 if(!c.told&&c.slack>12){c.told=true;g.speak119(Duel::Slow119,g.post119(1),k);}
 c.think-=dt;c.held+=dt;
 if(c.think<=0||std::isnan(c.want)){
   c.think=.08f;plot129({0,track,heading,turnRate,velocity},k,c,18);
 }
 throttle=c.sail;return remainderf(c.want-heading,2*float(M_PI));
}
