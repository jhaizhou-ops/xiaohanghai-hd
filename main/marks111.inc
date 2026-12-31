// 布阵和暂停时的画面：镜头升起来看全场，海面上画出队形、去向、目标。只动镜头和线条，不碰战局。
PS markPS111;
struct Mark111 {simd_float4 at,how,ink;};
float survey111=0;     // 镜头升到几成；画面程序按真实时间推
int chosen111=-1;   // 点中的僚舰
bool deploy111=false;     // 正在开战布阵
float rim111=.06f,roof111=0,floor111=0;          // 画面两边各留多宽不放船，按中间那块 1080 高算，下同；顶条底下、小纸条上沿在画面几成高的地方，0 是没有界面。界面照贴边的结果给
bool held111=false;                              // 玩家让世界停着
bool commands111()const{for(int k=2;k<fight->n;k++)if(fight->mine111(k)&&!fight->lost[k])return true;return false;}
// 停和走都从这里过：停下时镜头升起，放开后先把镜头还回原处，世界才接着走——停多久、看了哪里，都不进战局。
// seconds 是真实过去的时间；返回这一拍世界停不停。
void hold111(bool on){held111=on;if(!on){deploy111=false;chosen111=-1;}fight->paused=on;}
void open111(){survey111=0;hold111(false);fight->stake111();if(!fight->beast&&(!fight->walled(1)||fight->shore104.raid)&&!showDemo){hold111(true);deploy111=true;auto &g=*fight;
  // 每条僚舰先照她上一仗定的打法，要改当场改；没定过的照旧跟着旗舰
  g.signed111=true;for(int k=2;k<g.n;k++)if(g.mine111(k)&&g.order111b[k])g.plan111[k]={order_way(g.order111b[k]),order_prey(g.order111b[k])};
  static const bool tell=getenv("STREAM_LOG");if(tell)for(int k=2;k<g.n;k++)if(g.mine111(k))fprintf(stderr,"ORDER111 布阵 第 %d 条 %d/%d 账上 %d\n",k-1,g.plan111[k].way,g.plan111[k].prey,g.order111b[k]);
  g.dist=g.sight[0].range=simd_length(g.b[g.foe[0]].at-g.b[0].at);
  // 来打港口的：船头还朝着外海，就先往炮台那边转，不然一开战照原航向冲出战场。玩家自己给了方向就听玩家的
  if(g.shore104.raid){const auto d=g.b[g.shore104.seat].at-g.b[0].at;const float off=remainderf(atan2f(d.y,d.x)-heading,2*float(M_PI));if(fabsf(off)>float(M_PI)/3)bound120=heading+off-copysignf(float(M_PI)/4,off);}}}
float bound120=NAN;       // 开战给自己的船先定的航向，HUD 接过去就清掉
bool still111(float seconds,bool menu){
 const bool aloft=survey111>0;                    // 镜头回到原处的那一张也要画完：船位是按镜头存的，浪接着它算
 const bool rise=held111&&(deploy111||commands111())&&!fight->result&&(!menu||survey111>0);
 survey111=clamp(survey111+(rise?seconds:-seconds)/(deploy111?1.8f:.9f),0.f,1.f);
#ifdef VOYAGE97
 if(held111||aloft){using L=passage::FollowCamera;L::reached(seconds);if(fabs(L::reach-L::drawn)<.0002)L::drawn=L::reach;}      // 世界停着也推得动镜头；走着的时候在 tail116Lens 里推。尾巴越走越慢，差不到半个像素就落到位，画面才好停
#endif
 return held111||aloft;
}
// 最远的桅顶连小签要在顶条底下，最近的船身要在纸条上头；塞不进就再退远、升高一点
void tuck111(float &near,float deep,float &up,float &sky)const{
 constexpr float focal=1.015f;const float mast=30*p.scale,keel=20*p.scale;
 for(int i=0;i<40;i++){
   const float low=floor111-focal*up/(near-keel),high=roof111+.075f-focal*(up-mast)/(near+deep);
   if(high<=low||i==39){sky=clamp(min(sky,low),high,max(high,low));return;}
   near*=1.04f;up=max(up,.5f*near)*1.01f;
 }
}
// 一眼看全：升到所有还在水上的船都进画面为止
void surveyLens111(simd_float2 &anchor,float &eye,float &level){
 const float k=survey111*survey111*(3-2*survey111);if(k<=0)return;
 auto &g=*fight;float lo[2]={1e6,1e6},hi[2]={-1e6,-1e6};
 simd_float2 at[seats97];int m=0;
 for(int i=0;i<g.n;i++)if(!g.lost[i]||g.went(i)>0){auto d=(g.b[i].at-g.b[0].at)*p.scale;at[m++]=d;for(int c=0;c<2;c++)lo[c]=min(lo[c],d[c]),hi[c]=max(hi[c],d[c]);}
 constexpr float focal=1.015f;const float wide=.5f*p.width/min(p.height,p.width*.5625f);const float x=.5f*(lo[0]+hi[0]);
 const float deep=hi[1]-lo[1];float near=max(118*p.scale,.55f*deep);
 for(;near<900*p.scale;near+=2){bool in=true;for(int i=0;i<m&&in;i++)in=fabsf(at[i].x-x)+24*p.scale<(wide-rim111)*(near+at[i].y-lo[1])/focal;if(in)break;}
 // 离远了就升高，前后拉得开就再升高，贴着岸时战局的镜头已经抬过树顶，只升不降；整队摆在画面当中，最近的一条不落到底下的小纸条上
 float up=max(max(.50f*near,.62f*deep),eye/reach116());const float mean=.5f*focal*up*(1/near+1/(near+deep));float sky=clamp(min(.60f-mean,.80f-focal*up/near),-.30f,.075f);
 if(floor111>0)tuck111(near,deep,up,sky);
 const simd_float2 to={-x,near-lo[1]};anchor+=(to-anchor)*k;eye+=(up-eye)*k;level+=(sky-level)*k;
}
// 世界停着，画面就只跟下面这些数走。和上一张一样、又多画过几张（白沫、天、船影要几张才沉得下来），就不必再画，手机歇着。
// 每格都比，不靠别处来报“该画了”：往后停着时画面又多跟了什么数，要添进来；漏了也有每秒一张兜底，不会一直停在旧画面上
std::vector<float> seen126;int calm126=0;double drew126=0;
bool same126(int scene,int w,int h,double now,bool fresh){
 auto &g=*fight;float pull=1;
#ifdef VOYAGE97
 pull=float(passage::FollowCamera::drawn);
#endif
 std::vector<float> v{float(scene),float(w),float(h),p.width,p.height,float(shrunk123),survey111,pull,lean116,rim111,roof111,floor111,unit115,push105,displayHour,g.clock,
   float(chosen111),float(held111*8+deploy111*4+roam116()*2+battleHUD)};
 for(int k=0;k<g.n;k++){const auto &o=g.order111[k];const auto &l=g.plan111[k];v.insert(v.end(),{float(o.what),float(o.foe),o.to.x,o.to.y,float(l.way),float(l.prey),float(g.lost[k])});}
 if(fresh||v!=seen126)calm126=0;seen126=std::move(v);
 if(calm126>=12&&now-drew126<1)return true;
 calm126++;drew126=now;return false;
}
// 战局定下的镜头，布阵和暂停时再在它上面抬高
struct Lens111 {simd_float2 at;float eye,level,pull;simd_float2 cam,focus[seats97];} lens111{};
void keep111(simd_float2 at,float eye,float level){lens111.at=at;lens111.eye=eye;lens111.level=level;lens111.pull=reach116();lens111.cam=p.cam;for(int k=0;k<fight->n;k++)lens111.focus[k]=view97(k).focus;}
void place111(){
 const float more=tail116<1?1:reach116()/lens111.pull;auto at=lens111.at*more;float eye=lens111.eye*more,level=lens111.level;      // 停着时玩家又推拉了
 surveyLens111(at,eye,level);close105(at,eye);
 const auto delta=at-lens111.focus[0];p.cam=lens111.cam-delta;
 for(int k=0;k<fight->n;k++){auto &v=view97(k);v.focus=lens111.focus[k]+delta;v.distance=v.focus.y;v.eye=eye;v.horizon=level;v.cam=p.cam;}
#ifdef VOYAGE97
 // 城的摆位是照挪镜头以前算的，这里跟着重算；不然城留在原处，船像停在广场上，镜头一动岸就在海上漂
 if(chartSlot>=0&&p.chart.w&&cityTransform(chartSlot,false))for(int k=0;k<fight->n;k++){auto &v=view97(k);v.chart=p.chart;v.portTurn=p.portTurn;}
#endif
}
// 世界停着的一张画面：船、风、浪、炮一样都不推算，只挪镜头。推算哪怕走零秒也会动到读数，停过的一仗就和没停过的不一样了。
void freeze111(){
 place111();poseBeast();
 simd_float2 atlas={floorf(p.cam.x/.1875f)*.1875f,floorf(p.cam.y/.1875f)*.1875f};
 p.shift=atlas-previousFoam;previousFoam=atlas;p.move={};
 for(int k=1;k<fight->n;k++){auto &v=view97(k);v.t=p.t;v.dt=p.dt;v.frame=p.frame;v.shift={};v.move={};v.blastInfo54.w=clear114();}
 p.blastInfo54.w=clear114();
#ifdef VOYAGE97
 for(int k=0;k<fight->n;k++)view97(k).travelStep={0,0,1,0};
#endif
}
void drawMarks111(id<MTLRenderCommandEncoder> r){
 auto &g=*fight;if(g.result||push105>0)return;
 static Mark111 list[96];int n=0;const float on=survey111;
 constexpr simd_float3 gold={1.f,.90f,.66f},red={.93f,.25f,.16f},faint={.80f,.79f,.70f};   // 红只给玩家下的命令
 auto put=[&](simd_float4 at,simd_float4 how,simd_float3 c,float a){if(n<96&&a>.01f)list[n++]={at,how,{c.x,c.y,c.z,a}};};
 auto rel=[&](simd_float2 v){return v-g.b[0].at;};
 auto line=[&](simd_float2 a,simd_float2 b,bool head,float w,float bend,float dash,simd_float3 c,float o){a=rel(a);b=rel(b);put(simd_make_float4(a.x,a.y,b.x,b.y),simd_make_float4(head?1.f:0.f,w,bend,dash),c,o);};
 auto ring=[&](simd_float2 c,float x,float y,float yaw,float w,float dash,simd_float3 ink,float o){c=rel(c);put(simd_make_float4(c.x,c.y,x,y),simd_make_float4(2,w,yaw,dash),ink,o);};
 auto around=[&](int k,float more,float w,float dash,simd_float3 c,float o){ring(g.b[k].at,(21.f+more)*g.b[k].scale,(9.5f+more)*g.b[k].scale,g.b[k].yaw,w,dash,c,o);};
 // 从船边量起，免得线从甲板底下穿出来
 auto rim=[&](int k,simd_float2 dir,float more){auto f=bearing(g.b[k].yaw);const float c=fabsf(simd_dot(dir,f)),s=fabsf(simd_dot(dir,across(f)));return g.b[k].scale/max(.05f,hypotf(c/(21.f+more),s/(9.5f+more)));};
 // 弯多少才不从别的船身上穿过去
 auto clearer=[&](simd_float2 a,simd_float2 b,int k,int foe){
   const auto d=b-a,n=across(d);float best=1e9,use=0;
   for(int i=0;i<13;i++){
     const float bend=(i+1)/2*(i&1?.07f:-.07f);float bad=6*fabsf(bend);
     for(int j=0;j<g.n;j++)if(j!=k&&j!=foe&&!g.lost[j])for(int s=1;s<12;s++){const float t=s/12.f;const auto q=a+d*t+n*(2*bend*t*(1-t))-g.b[j].at,f=g.b[j].f();const float x=simd_dot(q,f)/(23*g.b[j].scale),z=simd_dot(q,across(f))/(12*g.b[j].scale);bad+=max(0.f,1-hypotf(x,z));}
     if(bad<best)best=bad,use=bend;
   }
   return use;
 };
 // 自己的炮打得到哪里：够得着那么远的一段弧，两头两条虚线。画对着敌船的那一面；没有哪面对着，就画转得最少的那面。
 // 弧上粗的一段是装填到哪儿了，满了是一整条；够得着又对上了，变红
 if(battleHUD&&!g.shipless(0)&&!g.lost[0]){
   const auto &a=g.sight[0];const auto d=g.b[g.foe[0]].at-g.b[0].at;const float to=atan2f(d.y,d.x),far=g.reach102(0);static const int side[4]={-1,1,2,3};static const float mid[4]={-1.5707963f,1.5707963f,0,3.1415927f};float half[4]{};
   for(int i=0;i<60;i++)if(g.mountedG(0,i)){const int s=g.batteryG(0,i);float &h=half[s==-1?0:s==1?1:s==2?2:3];h=max(h,g.traverseG(0,i));}
   int face=-1;float least=1e9;for(int i=0;i<4;i++)if(half[i]>0){const float off=a.bearing&&a.side==side[i]?-9:fabsf(remainderf(to-g.b[0].yaw-mid[i],6.2831853f))-half[i];if(off<least)least=off,face=i;}
   if(face>=0){
     const bool hot=a.bearing&&a.inRange;const float m=g.b[0].yaw+mid[face],h=half[face],load=a.bearing?clamp(1-a.wait/g.reload(0),0.f,1.f):1,o=hot?.92f:.62f;const auto ink=hot?red:gold;const auto c=rel(g.b[0].at);
     put(simd_make_float4(c.x,c.y,far,h),simd_make_float4(3,.42f,m,0),ink,o*.62f);if(load>.02f)put(simd_make_float4(c.x,c.y,far-2.2f,h*load),simd_make_float4(3,1.05f,m,0),ink,o);
     for(int i=-1;i<2;i+=2){const auto u=bearing(m+i*h);line(g.b[0].at+u*(rim(0,u,4.f)),g.b[0].at+u*far,false,.40f,0,5.f,ink,o*.60f);}
   }
 }
 int aimed[seats97]{};                            // 1 有船要炮击它，2 有船要跟它接舷
 auto bound=[&](int k,int foe,bool board,float o){
   auto d=g.b[foe].at-g.b[k].at;const float l=simd_length(d);if(l<1)return;d/=l;
   const auto a=g.b[k].at+d*rim(k,d,2.f),b=g.b[foe].at-d*(board?g.b[foe].scale*4.f:rim(foe,d,7.f));if(simd_dot(b-a,d)<6)return;
   line(a,b,true,board?1.15f:.95f,clearer(a,b,k,foe),board?0.f:3.6f,red,o);aimed[foe]|=board?2:1;   // 接舷一道实线，炮击一串弹点
 };
 if(on>0&&g.prey129>=0&&!g.lost[g.prey129])bound(0,g.prey129,g.close130,.85f*on);      // 自己这条打谁，停着时和僚舰一样画
 if(g.n>2){
 // 敌方的长蛇阵淡淡提一笔；有一条出了队就算打散，不再画
 bool whole[seats97];for(int h=0;h<g.n;h++)whole[h]=true;
 for(int k=0;k<g.n;k++)if(const int h=g.head111[k];k!=h&&!g.lost[k]&&(g.way111(k)!=Duel::Fight::Follow111||simd_length(g.trail111[h].back(g.b[h].at,g.b[h].f(),g.lag111(k))-g.b[k].at)>40))whole[h]=false;
 for(int k=0;k<g.n;k++){
   if(g.lost[k]||g.shipless(k))continue;const int h=g.head111[k];const bool ours=!g.side[k];const float o=on*(ours?.80f:.58f);
   if((ours||whole[h])&&k!=h&&g.way111(k)==Duel::Fight::Follow111&&!g.lost[h]){ // 长蛇阵：一节一节连到前一条船
     int fore=h;for(int j=h+1;j<k;j++)if(g.line111[j]==g.line111[k]&&!g.lost[j]&&g.way111(j)==Duel::Fight::Follow111)fore=j;
     const auto &t=g.trail111[h];const auto now=g.b[h].at,f=g.b[h].f();const float a=g.lag111(fore)*(fore!=h),b=g.lag111(k);
     auto p0=simd_length(t.back(now,f,a)-g.b[fore].at)<14?t.back(now,f,a+20*g.b[fore].scale):g.b[fore].at-g.b[fore].f()*20*g.b[fore].scale,p1=g.b[k].at+g.b[k].f()*20.f*g.b[k].scale;
     if(simd_length(p1-p0)>3&&simd_dot(p0-p1,g.b[fore].at-g.b[k].at)>0)line(p0,p1,false,ours?.80f:.60f,0,4.2f,ours?gold:faint,o);
   }
   if(!g.mine111(k))continue;
   const auto &c=g.order111[k];
   if(c.what==Duel::Fight::Move111){
     const float o=.34f+.62f*on;auto d=c.to-g.b[k].at;const float l=simd_length(d);
     if(l>8)line(g.b[k].at+d/l*rim(k,d/l,2.f),c.to-d/l*11.f,true,.80f,clearer(g.b[k].at,c.to,k,k),8.f,gold,o);
     ring(c.to,8.5f,8.5f,0,.60f,0,gold,o);const simd_float2 u={4.4f,4.4f},w={4.4f,-4.4f};line(c.to-u,c.to+u,false,.80f,0,0,red,o);line(c.to-w,c.to+w,false,.95f,0,0,red,o);
   }else if(c.what)bound(k,c.foe,c.what==Duel::Fight::Board111,.34f+.62f*on);
   else if(int foe=g.choose111(k);foe>=0&&g.plan111[k].way!=Duel::Fight::Follow111&&on>0)bound(k,foe,g.plan111[k].way==Duel::Fight::Close111,.85f*on);
 }
 for(int k=0;k<g.n;k++)if(aimed[k]&&!g.lost[k]&&!g.walled(k))around(k,4.f,.70f,aimed[k]&2?0.f:9.f,red,.30f+.65f*on);
 if(chosen111>1&&chosen111<g.n&&!g.lost[chosen111]){around(chosen111,3.4f,1.30f,0,gold,on);around(chosen111,7.4f,.45f,0,gold,.85f*on);}
 }
 if(!n)return;
 if(!markPS111)markPS111=render(@"markV111",@"markF111");
 [r setDepthStencilState:zread];[r setRenderPipelineState:markPS111];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];
 if(n*sizeof(Mark111)<=4096)[r setVertexBytes:list length:n*sizeof(Mark111) atIndex:1];else [r setVertexBuffer:[dev newBufferWithBytes:list length:n*sizeof(Mark111) options:MTLResourceStorageModeShared] offset:0 atIndex:1];
 [r setVertexTexture:dis atIndex:0];[r setVertexTexture:seen86 atIndex:1];[r setFragmentTexture:noise atIndex:0];
 [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:98 instanceCount:n];
}
