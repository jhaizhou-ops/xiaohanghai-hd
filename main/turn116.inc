// 海战的追尾镜头（作者 2026-12-24 定）：镜头挂在旗舰后上方，船头总往画面里去，左手推哪边就往哪边。
// 画面的坐标就是战局的坐标，镜头从不转。要转，就把整场仗绕着旗舰转过去一点：船、炮弹、烟、航迹、命令去的地方，一样不漏，互相的关系一点不变。
// 海、岸、天认的是 nav.view（同航行）。战局里凡是记着位置、方向、朝向的，都要在 turn116 里有一行；漏掉的那样东西会跟着镜头在海上乱漂。
// 「底」是从不转的那套坐标：画面上一点 = 转 lean116 再加 off116。显卡里存着的水花、沉船的水池、烟和浪花的花纹认它，见 water_frame.metal.inc 的 base116、eye116。
float lean116=0,spun116=0,spin116=0;simd_float2 off116{};       // 一共转了多少；这一拍转了多少；转得多快
float tail116=0;                                             // 追尾镜头进来几成
static simd_float2 swing116(simd_float2 v,float a){const float c=cosf(a),s=sinf(a);return {c*v.x-s*v.y,s*v.x+c*v.y};}
simd_float2 base116(simd_float2 at)const{return swing116(at-off116,-lean116);}
simd_float2 eye116(simd_float2 at)const{return swing116(at,lean116)+off116;}
bool chase116()const{
#ifdef VOYAGE97
 static const bool off=getenv("LENS_STILL")!=nullptr;return !off&&duel;
#else
 return false;
#endif
}
void turn116(float by){
#ifdef VOYAGE97
 auto &g=*fight;const simd_float2 o=track;const float c=cosf(by),s=sinf(by);
 auto dir=[&](simd_float2 &v){v={c*v.x-s*v.y,s*v.x+c*v.y};};
 auto at=[&](simd_float2 &v){v-=o;dir(v);v+=o;};
 auto dir3=[&](simd_float3 &v){v={c*v.x-s*v.z,v.y,s*v.x+c*v.z};};
 auto at3=[&](simd_float3 &v){v.x-=o.x;v.z-=o.y;dir3(v);v.x+=o.x;v.z+=o.y;};
 nav.view+=by;heading+=by;yaw+=by;p.yaw+=by;dir(groundVelocity);dir(p.move);
 for(int j=0;j<count;j++){auto &e=escorts[j];at(e.at);dir(e.station);dir(e.velocity);e.yaw+=by;e.signal+=by;e.tangent+=by;e.view.yaw+=by;}
 dir(heart104-=o);heart104+=o;
 for(auto &q:aground114)q.order+=by;
 for(auto &q:helm129)q.want+=by,q.lay+=by;
 // 战局。风向 windward112 每拍照 nav.view 重算（airs112），这里不转
 for(int k=0;k<g.n;k++){auto &b=g.b[k];at(b.at);dir(b.vel);b.yaw+=by;
   for(auto *q:{&g.sample[k].a,&g.sample[k].b,&g.sample[k].c}){simd_float3 v=q->xyz;dir3(v);q->xyz=v;}
   at(g.reaction[k].contact);at(g.blast54[k].origin);at(g.order111[k].to);
   for(auto &v:g.trail111[k].at)at(v);
   for(int m=0;m<3;m++){auto &q=g.poles52[3*k+m];at(q.ripple);for(auto &v:q.prior){simd_float2 u=v.xy;at(u);v.xy=u;}auto &r=g.rigSample54[3*k+m];simd_float3 u=r.xyz;at3(u);r.xyz=u;}
   auto &w=wrecks97[k];for(auto &q:w.gulps)at(q.at);for(auto &q:w.vent)at(q.center);for(unsigned i=0;i<w.made;i++){at(w.pieces[i].at);dir(w.pieces[i].velocity);w.pieces[i].heading+=by;}}
 for(auto &v:g.probe52){simd_float2 u=v.xy;at(u);v.xy=u;}
 for(int i=0;i<g.count;i++){at3(g.balls[i].pos);dir3(g.balls[i].vel);}
 for(auto &q:g.salvo111)dir(q.rel);
 for(int i=0;i<g.live;i++){at3(g.particles[i].pos);dir3(g.particles[i].v);}
 for(int i=0;i<g.haze84;i++){at3(g.puffs84[i].pos);dir3(g.puffs84[i].v);}
 for(auto &q:g.flares84)at3(q.pos);for(auto &q:g.press84)at(q.at);
 dir(look97);dir(turn112);
 if(g.beast){auto &f=g.fish;for(auto &v:f.q)at3(v);at3(f.head_);dir3(f.dir);dir3(f.vel);dir(f.carry);dir(f.toward_);dir(f.spring);dir(f.drift);for(auto &v:f.wake){simd_float3 u=v.xyz;at3(u);v.xyz=u;}
   for(auto &arm:f.limb)for(auto &v:arm)at3(v);for(auto &v:f.aim_)at3(v);for(auto &arm:f.nape)for(auto &v:arm)dir3(v);
   for(auto &v:f.flesh)at3(v);for(auto *q:{f.lag1,f.lag2,f.port})for(int j=0;j<Shark::joints;j++)dir3(q[j]);dir3(f.stay);dir3(f.want_);
   for(auto &v:waded89){simd_float2 u=v.xy;at(u);v.xy=u;}at(slam89);dir(g.shoal);at(g.blood[0]);at(g.blood[1]);at(g.sunk);}
 lean116=remainderf(lean116+by,2*float(M_PI));off116=o+swing116(off116-o,by);
#endif
}
// 看哪边：船头那边，敌船近了就朝她偏过去，正横最多五十五度，正后方不偏——两条船都在画面里，自己的船头总还往里。
// 转得有提前量：船一直在转弯，光追是追不上的；一秒最多转一百五十度
float peek116=0,aim116=0,sweep116=0,beam116=1;Steady::Hand steered116;float hand116=9;      // hand116：玩家的手离开舵几秒，打着就由 frayhud 归零
// 手指拖的：跟随时拖开看一眼，松手一会儿自己转回船后；自由时放在哪边就是哪边。航行那边是 compass.hpp，同一个开关
float drag116=0,over116=0,idle116=9;
bool roam116()const{
#ifdef VOYAGE97
 return passage::FollowCamera::roam;
#else
 return false;
#endif
}
bool byHand116()const{return roam116()||(idle116<1.6f&&fabsf(over116)>.05f);}      // 眼下看的方向是玩家自己转的
// 收场看沉船：挑一个没有别的船挡着、看得见船侧、又不用转太多的角度，绕过去
float rest116=0;bool rested116=false;
float clear116(int k)const{
 auto &g=*fight;float best=0,least=1e9;
 for(int i=0;i<24;i++){
   const float by=(i+1)/2*(i&1?1:-1)*float(M_PI)/12;float bad=.9f*fabsf(by)+1.6f*fabsf(sinf(g.b[k].yaw+by));
   for(int j=0;j<g.n;j++)if(j!=k&&!(g.lost[j]&&g.wreck[j].sink>6)){const auto d=swing116(g.b[j].at-g.b[k].at,by);const float size=g.b[j].scale;if(d.y<10&&d.y>-135)bad+=7*Duel::sat((26*size+9-fabsf(d.x))/12)*Duel::sat((d.y+135)/30);}
   if(bad<least)least=bad,best=by;
 }
 return best;
}
// 贴着俘获了敌旗舰：凑近看两条船并排，见 duel50.inc 的取景。隔得远的（水手被炮打光了）看不全两条，照旧跟自己的船
bool prize116()const{auto &g=*fight;return g.result==1&&!g.walled(g.down120())&&g.fate102[1]==4&&simd_length(g.b[1].at-g.b[0].at)<70;}
void follow116(float dt,unsigned frame){
 spun116=0;auto &g=*fight;const int down=g.result==1?g.down120():0;      // 分出胜负的那条船
 // 打完了只有真有船在沉、海怪死了、炮台降旗，才离开自己的船去看；脱离、俘获、被俘、敌旗舰逃走，都接着跟
 const float on=chase116()&&frame>=45&&(!g.result||g.result==3||(!g.walled(down)&&!g.sinking(down)&&!(down&&g.beast)&&!prize116()))?1.f:0.f;
 if(frame<45){rested116=false;lean116=spin116=tail116=peek116=sweep116=drag116=over116=0;idle116=9;off116={};aim116=heading;}
 if(dt<=0||frame<45)return;
 tail116=clamp(tail116+(on>0?dt/1.1f:-dt/(steadyView?4.f:1.6f)),0.f,1.f);      // 后一样：打完了离开自己的船去看沉船
 if(const float pull=drag116;pull!=0&&on>0){drag116=0;idle116=0;spin116=0;over116-=pull;spun116=pull;turn116(pull);aim116-=pull;return;}
 idle116+=dt;if(roam116()&&on>0){over116=0;spin116*=expf(-dt*9.f);peek116=0;aim116=heading-lean116;sweep116=0;if(fabsf(spin116)>1e-4f){spun116=spin116*dt;turn116(spun116);}return;}
 if(idle116>1.6f)over116*=expf(-dt*2.6f);
 float want=0;if(const int foe=g.foe[0];on>0&&(!g.lost[foe]||g.fate102[foe]==4)){const auto d=g.b[foe].at-track;const float far=simd_length(d)/max(1.f,g.reach102(0)),off=remainderf(atan2f(d.y,d.x)-heading,2*float(M_PI));want=.96f*sinf(off)*(1-Duel::ease51(1.5f,3.2f,far));
  if(const float close=g.beast?1.f:1-Duel::ease51(42,78,simd_length(d));close>0){if(off*beam116<-.2f)beam116=-beam116;want-=.42f*close*beam116*max(0.f,cosf(off));}}      // 海怪、贴上来的船，正对着看会被自己的帆挡住：总错开二十来度，露在船的一侧
 peek116+=(want-peek116)*(1-expf(-dt*3.2f));
 constexpr float quick=5.f,most=2.6f;const float aim=heading+peek116+over116,round=remainderf(aim-lean116-aim116,2*float(M_PI))/dt;aim116=aim-lean116;sweep116+=(clamp(round,-3.f,3.f)-sweep116)*(1-expf(-dt*7.f));
 const int gone=g.result==1&&!g.walled(g.down120())?1:g.result==2?0:-1;const bool pair=prize116(),look=chase116()&&gone>=0&&(g.sinking(gone)||pair);if(!look)rested116=false;else if(!rested116&&g.finish>.7f)rested116=true,rest116=clear116(gone);
 if(rested116&&pair){const auto d=g.b[1].at-g.b[0].at;const float a=atan2f(d.y,d.x);rest116=remainderf((cosf(a)<0?float(M_PI):0)-a,2*float(M_PI));}      // 转到一左一右，谁也不挡谁
 if(look&&rested116){const float left=rest116,pace=clamp(left*1.5f,steadyView?-.16f:-.62f,steadyView?.16f:.62f);spin116+=(pace-spin116)*(1-expf(-dt*2.2f));if(fabsf(spin116)>1e-5f){spun116=spin116*dt;rest116-=spun116;turn116(spun116);}return;}
 if(steadyView&&idle116>1.6f){                               // 少晃：和航行同一个转法，见 steady.hpp
  const float off=remainderf(float(M_PI_2)-aim,2*float(M_PI));steered116.step(on>0,hand116,off,spin116,45*Steady::deg);      // 追着敌船自己转、被海怪拖着转，偏出四十五度也跟回来，不然看的是自己的船头
  hand116+=dt;
  const float go=on*float(Steady::pace(off)),push=float(Steady::Push)*dt;spin116+=steered116.on?float(Steady::haul(off,spin116,-sweep116))*dt:clamp(go-spin116,-push,push);if(fabsf(spin116)<1e-5f)return;spun116=spin116*dt;turn116(spun116);return;
 }
 const float go=on*clamp(-sweep116+remainderf(float(M_PI_2)-aim,2*float(M_PI))*quick*.6f,-most,most);spin116+=(go-spin116)*(1-expf(-dt*9.f));
 if(fabsf(spin116)<1e-5f)return;spun116=spin116*dt;turn116(spun116);
}
// 自己的船在画面下半当中，船头朝里；船舷两边够得着的海都看得见。敌船在跟前、快出画面了就退远一点，最多退六成
// 走查：HELM_WEAVE=1.5 一只假手，每边这么多秒左右连着打满舵，打 WEAVE_FOR 秒松手。航行、海战都认
void weave116(double at){
#ifdef VOYAGE97
 static const double each=getenv("HELM_WEAVE")?atof(getenv("HELM_WEAVE")):0,till=getenv("WEAVE_FOR")?atof(getenv("WEAVE_FOR")):1e9;if(each<=0||at>=till)return;const int side=int(at/each)&1?-1:1;
 if(!duel){nav.grip();nav.tiller(helm120::lead(side,nav.reins));}else if(!fight->result)fight->assist=false,hand116=0,yaw=heading+helm120::lead(side,helm120::reins(fight->swing112(0)));
#endif
}
float level116=.24f,far116=1;simd_float3 calm116{};
// 玩家推拉的远近，和航行同一个数（compass.hpp）
float reach116(float dt=0)const{
#ifdef VOYAGE97
 return passage::FollowCamera::reached(dt);
#else
 return 1;
#endif
}
void tail116Lens(simd_float2 &anchor,float &eye,float &level,simd_float2 foe,float shake){
 constexpr float focal=1.015f;const float pull=reach116(p.dt),near=74*pull,high=35*pull;auto &g=*fight;const float size=max(.8f,g.b[0].scale),half=.5f*p.width/min(p.height,p.width*.5625f)-rim111-.06f;
 float want=1;const float reach=1.6f*g.reach102(0)*p.scale;
 if(!g.result&&simd_length(foe)<reach){const float need=max(focal*fabsf(foe.x)/half-foe.y,30.f-foe.y);want=clamp(need/(near*size),1.f,1.7f);}
 far116+=(want-far116)*(1-expf(-p.dt*(want>far116?2.6f:.9f)*(steadyView?.3f:1.f)));
 const float w=Duel::ease51(0,1,tail116),d=near*size*far116;
 const simd_float2 to={shake-pull*.10f*foe.x*Duel::sat(1-simd_length(foe)/reach),d};level=.24f;
 anchor+=(to-anchor)*w;eye+=(high*size*far116-eye)*w;
}
