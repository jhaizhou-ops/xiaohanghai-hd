// Host side of a beast: its mesh, and what every pass needs to draw it.
// A spine of 25 joints, and one more for each arm of the squid.
struct BeastPose {simd_float4 form,mood,gape,life,cut[12],at[9*Shark::joints],up[9*Shark::joints],limbs;} beastPose{};Buf beastNow;unsigned beastSpan=0;int beastKind=0;
PS beastPS,beastWetPS,beastMirrorPS,beastCastPS;Buf beastMesh,beastFaces;unsigned beastCount=0;
int beastMet=0;bool adriftMet=false;static constexpr const char *beastNames[4]={"鲨鱼","怪鱼","大墨鱼","白鲸"};
NSString *beastName()const{return @(beastNames[fight?fight->kindred():0]);}
std::string carvedMet;                        // set by a voyage that ran into one
std::function<simd_float2(simd_float2)> beastShore;          // how the land lies there, where there is land
std::function<float(simd_float2,simd_float2*)> beastRoom;      // 离导航岸线多远，和往外的方向
// 海怪也不进陆地：头压岸就只留顺着岸的那份，按转弯的快慢拐到顺岸的方向；后头每一节往外顶、再从头往后按原来的节长接回去，
// 来回几遍，整条身子贴着岸弯过去。画出来的岸最多往海里鼓 9.5，见 aground.inc
void offland114(const Shark::P *was,float dt){
 auto &f=fight->fish;const bool wild=f.mood==Shark::Lunge||f.mood==Shark::Hold;
 {const float need=wild?11.f:14.f;simd_float2 out{},at={f.q[0].x,f.q[0].z},from={was[0].x,was[0].z};float room=beastRoom(at,&out);
  if(room<need){
    const float had=beastRoom(from,nullptr);at-=out*min(0.f,simd_dot(at-from,out));
    if((room=beastRoom(at,&out))<need){if(room<had)at=from,room=beastRoom(at,&out);if(room<need)at+=out*min((need-room)/.699f,30.f*dt);}
    if(!wild){const float in=f.dir.x*out.x+f.dir.z*out.y;if(in<.1f){simd_float2 go=simd_float2{f.dir.x,f.dir.z}+out*(.1f-in);if(simd_length(go)<.2f)go=across(out);go=simd_normalize(go);f.dir=f.swing(f.dir,simd_normalize(simd_float3{go.x,f.dir.y,go.y}),2.4f*dt);}}
    f.q[0].x=at.x;f.q[0].z=at.y;
  }}
 if(fight->kin==0xcb)return;
 auto push=[&](float most){bool any=false;for(int i=1;i<Shark::joints;i++){simd_float2 out{};const float room=beastRoom(simd_float2{f.q[i].x,f.q[i].z},&out);if(room<10.5f){any=true;const float by=min((10.5f-room)/.699f,most);f.q[i].x+=out.x*by;f.q[i].z+=out.y*by;}}return any;};
 auto link=[&]{for(int i=1;i<Shark::joints;i++){const auto v=f.q[i]-f.q[i-1];const float l=simd_length(v);if(l>1e-3f)f.q[i]=f.q[i-1]+v*(f.link/l);}};
 static float bent=0;bool any=false;for(int k=0;k<5&&push(3);k++)any=true,link();
 bent=any?1.f:max(0.f,bent-dt);if(bent<=0)return;
 // 弯过去、直回来都要时间，不许整条身子一下甩过去
 const float quick=1.8f*max(12.f,f.speed)*dt;
 for(int i=1;i<Shark::joints;i++){const simd_float2 run={f.q[i].x-was[i].x,f.q[i].z-was[i].z};const float l=simd_length(run);if(l>quick){f.q[i].x=was[i].x+run.x*quick/l;f.q[i].z=was[i].z+run.y*quick/l;}}
 link();push(1);
}
void rouseBeast(){
 auto &g=*fight;const char *trial=getenv("BEAST");g.beast=beastMet||(trial&&strcmp(trial,"0"));
 g.kin=beastMet?beastMet:trial&&strlen(trial)==2?int(strtol(trial,nullptr,16)):0xcc;g.calmly=getenv("BEAST_CALM");if(g.beast)shapeBeast(g.kin);
 g.hide=g.kin==0xca?800:g.kin==0xcb?600:g.kin==0xcd?999:500;g.carved=carvedMet;
 if(auto left=getenv("BEAST_LEFT");g.beast&&left)g.hp[1].hull=float(atof(left))*100/g.hide;
 if(auto left=getenv("BEAST_OURS");g.beast&&left)g.hp[0].hull=float(atof(left));   // percent, to try a defeat
}
// What the lookout calls. The lines are the original's.
NSString *beastSays()const{
 auto &g=*fight;
 NSString *n=beastName();
 if(g.result==1)return [NSString stringWithFormat:@"打败%@！　　↵ 看战报",n];
 if(g.departed)return @"白鲸逃跑了　　↵ 看战报";
 if(g.eaten&&g.clock-g.eaten<6)return [NSString stringWithFormat:@"鲨鱼吃了%@！",@(g.carved.c_str())];
 return g.clock<6&&g.kin!=0xcd?@"哇！妖，妖怪！！":[NSString stringWithFormat:@"%@ %d / %d　我方旗舰 %d%%",n,int(ceilf(g.hp[1].hull*.01f*g.hide)),g.hide,int(ceilf(g.hp[0].hull))];
}
bool siege97()const{                          // up against a harbour's battery, see siege.inc
#ifdef VOYAGE97
 return fortMet>=0;
#else
 return false;
#endif
}
bool beast97(int seat)const{return duel&&fight&&fight->finned(seat);}
void prepareBeast(){
 beastPS=render(@"beastV",@"beastF");beastWetPS=render(@"beastV",@"beastWetF");beastMirrorPS=render(@"beastMirrorV",@"beastMirrorF");
 beastCastPS=render(@"beastCastV",@"castF");
 shapeBeast(0xcc);
}
void shapeBeast(int kin){
 if(beastKind==kin)return;beastKind=kin;auto form=Shark::shape(kin);beastCount=unsigned(form.faces.size());
 static_assert(sizeof(Shark::Point)==40,"beast stride");
 beastMesh=[dev newBufferWithBytes:form.points.data() length:form.points.size()*sizeof(Shark::Point) options:MTLResourceStorageModeShared];
 beastFaces=[dev newBufferWithBytes:form.faces.data() length:form.faces.size()*4 options:MTLResourceStorageModeShared];
}
// Moves it on, and lays the seat it sits in over it. The unseen hull there
// goes along: its heave is the sea's, and its wave is the fish's.
void swim(int j,float dt,simd_float2 &at,simd_float2 &a){
 auto &g=*fight;auto &ship=escorts[j];auto &fish=g.fish;
 g.b[0]={track,groundVelocity-current,p.yaw,1.f};
 if(!fleetFrame)g.rouse(at,bearing(p.yaw),1);
 auto was=fish.mid();if(beastShore)g.shoal=beastShore(was);Shark::P stood[Shark::joints];std::copy_n(fish.q,Shark::joints,stood);g.hunt(fleetFrame?dt:0.f);if(beastRoom&&fleetFrame&&dt>0)offland114(stood,dt);g.bleeds(dt);g.whirl(fleetFrame?dt:0.f);
 at=fish.mid();a=fish.heading();
 ship.velocity=(dt>0&&fleetFrame?(at-was)/dt:groundVelocity-current)/hurry112;
 ship.yaw=atan2f(a.y,a.x);ship.headway=simd_length(ship.velocity);ship.turn=0;
}
int g_kin()const{return fight?fight->kin:0xcc;}
// How much sea each part has just lifted out with it. It takes it up as it
// comes through the surface, the more the faster, and loses it in a second or two.
float shed89[225]{},stood89[225]{},poured89=-1;
void pourBeast(){
 const int n=fight->kin==0xcb?225:Shark::joints;const float now=fight->clock,dt=now-poured89;
 const bool fresh=poured89<0||dt<0||dt>.5f;const float dry=fresh?0.f:expf(-dt/1.15f);
 for(int i=0;i<n;i++){
   const float y=(beastPose.at[i].y+p.eye)/p.scale,r=i<Shark::joints?(fight->kin==0xcb?9.f:fight->fish.w0.girth()):1.6f;
   const float up=fresh||dt<=0?0.f:(y-stood89[i])/dt;
   if(fresh||dt>0){shed89[i]*=dry;if(y<-1.3f*r)shed89[i]=0;else if(y<1.6f*r)shed89[i]=max(shed89[i],Duel::ease51(1.2f,7.f,up));stood89[i]=y;}
   beastPose.at[i].w=shed89[i];
 }
 poured89=now;
}
void poseBeast(){
 for(auto &v:p.beast)v=simd_float4{};
 if(!beast97(1))return;
 auto &f=fight->fish;const float s=p.scale;
 auto view=[&](Shark::P q){auto xy=p.focus+(simd_float2{q.x,q.z}-track)*s;return simd_float4{xy.x,q.y*s-p.eye,xy.y,0};};
 for(int j=0;j<Shark::joints;j++){auto u=f.up(j);beastPose.at[j]=view(f.bone(j));beastPose.up[j]={u.x,u.y,u.z,0};}
 const float out=f.spine(.2f).y;
 const bool squid=g_kin()==0xcb;const auto H=Shark::hinged(g_kin());
 if(squid)for(int i=0;i<Shark::Swim::arms;i++)for(int j=0;j<Shark::joints;j++){auto u=f.armUp(i,j);const int k=(i+1)*Shark::joints+j;beastPose.at[k]=view(f.armAt(i,j));beastPose.up[k]={u.x,u.y,u.z,0};}
 beastPose.form={f.span*s,squid?0:f.jaw,squid?f.squeeze():0.f,Shark::Swim::armLong*s};beastPose.mood={H.band,float(fight->kindred()),.030f,f.span/31};beastPose.gape={H.s,H.y,H.raise,H.wide};
 beastPose.limbs={f.fan,f.curl,f.thrust,0};
 beastPose.life={f.eyes,f.flush,g_kin()==0xcc?Duel::sat(1.6f*f.jaw):f.lids(),fight->clock};for(int i=0;i<12;i++)beastPose.cut[i]=fight->cut[i];
 pourBeast();
 beastNow=[dev newBufferWithBytes:&beastPose length:sizeof(beastPose) options:MTLResourceStorageModeShared];
 // For the water: where it is, what breaks the surface, and how hard.
 auto rel=[&](Shark::P q){return simd_float2{q.x,q.z}-track;};
 auto mid=rel(f.spine(.5f)),fin=rel(f.spine(.41f));auto a=f.heading();
 const float back=f.spine(.38f).y+.09f*f.span,brisk=Duel::sat((f.speed-4)/9);
 const float edge=Duel::ease51(-.13f*f.span,-.03f*f.span,back)*(1-Duel::ease51(1.5f,4.f,back))*brisk;
 if(squid)mid=rel(f.spine(.35f));
 p.beast[0]={mid.x,mid.y,f.span*(squid?.95f:.62f),1};   // for as long as the seat is its, or the sea takes it for a hull
 p.beast[1]={a.x,a.y,fight->kin==0xcc?edge:0.f,0};
 p.beast[2]={fin.x,fin.y,fight->sunk.x-track.x,fight->sunk.y-track.y};
 if(fight->eddy>.03f)p.beast[1].w=fight->eddy;
 // Blood in the water: from where it bleeds now back to where it bled before.
 auto &g=*fight;if(g.bleed>.02f){
   const auto a=g.blood[0]-track,b=g.blood[1]-track;const float r=.10f*f.span+.9f*min(9.f,simd_length(a-b));
   p.beast[3]={a.x,a.y,.7f*r,g.bleed};p.beast[4]={b.x,b.y,1.3f*r,.55f*g.bleed};}
}
// Where the body stands in the water, now and when the water last moved on.
// `seconds` have passed for it in between. For what each limb says see wade89.
// `view` turns the axes the water is solved in into those of the picture.
static constexpr int limbs89=48,spots89=10+4+Shark::Swim::arms*8;
simd_float4 waded89[spots89],swim89[4+5*limbs89]{};float soaked89[spots89]{};
float slamAge89=9,slamHard89=0;simd_float2 slam89{};
void wadeBeast(float seconds,bool fresh,simd_float2 view){
 auto &f=fight->fish;const float L=f.span,big=f.w0.girth();const bool squid=fight->kin==0xcb;simd_float4 now[spots89];float wide[spots89];
 static const float at[10]={.03f,.10f,.20f,.30f,.41f,.52f,.63f,.74f,.85f,.93f},
   fin[4]={.217f,.177f,.177f,.157f},round_[10]={.35f,.5f,.6f,.75f,.9f,1,1,.95f,.75f,.45f};
 for(int i=0;i<10;i++){
   // As thick as it is drawn, or the sea closes over a back that is not there.
   auto q=f.spine(at[i]);const auto cut=L*Shark::section(fight->kin,at[i]);const auto u=f.up(int(at[i]*(Shark::joints-1)+.5f));
   const float roll=fabsf(u.y),tall=.5f*(cut.x+cut.y);q+=u*(.5f*(cut.x-cut.y));
   float half=cut.z+(tall-cut.z)*roll,low=0;wide[i]=tall+(cut.z-tall)*roll;
   // The jaw hangs under the head, and the long wings under the shoulder:
   // when it throws its head about it is these that strike the water.
   if(i<2&&!squid)low=(2.6f*f.jaw+(f.dead()?2.2f:0.f))*L/31;
   if(squid){q=f.spine(at[i]);half=wide[i]=11.5f*round_[i];}
   if(i>1&&i<5&&!squid)low=(i==4?.5f:1.f)*.075f*L*(.45f+.55f*fabsf(f.up(8).y));
   now[i]={q.x,q.z,q.y-.5f*low,half+.5f*low};
 }
 // Fins stand up from the spine, and lie down when it rolls. Flukes lie flat.
 auto blade=[&](Shark::P q,int joint,float mid,float half){auto u=f.up(joint);q+=u*(mid*L);return simd_float4{q.x,q.z,q.y,max(.3f,half*L*fabsf(u.y))};};
 auto end=f.bone(Shark::joints-1),way=Shark::Swim::unit(end-f.bone(Shark::joints-3));
 for(int i=10;i<14;i++)wide[i]=fin[i-10]*big;
 if(f.w0.fluke){auto s=simd_cross(f.up(Shark::joints-1),way)*(.13f*L);auto x=end+s,y=end-s;now[10]={x.x,x.z,x.y,.6f};now[11]={y.x,y.z,y.y,.6f};wide[10]=wide[11]=.045f*L;}
 else{now[10]=blade(end-way*(.05f*L),Shark::joints-1,.012f,.07f);now[11]=blade(end+way*(.075f*L),Shark::joints-1,.019f,.131f);}
 now[12]=blade(f.spine(.36f),9,.12f,.05f);now[13]=blade(f.spine(.47f),11,.14f,.06f);
 for(int i=0;i<Shark::Swim::arms;i++)for(int k=0;k<8;k++){
   const int j=min(24,3+3*k),n=14+8*i+k;if(!squid){now[n]=simd_float4{};wide[n]=0;continue;}
   auto q=f.armAt(i,j);const float r=f.stout(j/24.f);now[n]={q.x,q.z,q.y,r};wide[n]=r;}
 // How wet each part still is: water runs off it in a couple of seconds.
 const float dry=expf(-seconds/1.7f);
 for(int i=0;i<spots89;i++){if(fresh)waded89[i]=now[i];soaked89[i]=now[i].z-now[i].w<.3f?1.f:fresh?0.f:soaked89[i]*dry;}
 const auto flat=[&](simd_float4 v){auto a=v.xy-track;v.x=a.x*view.x+a.y*view.y;v.y=a.y*view.x-a.x*view.y;return v;};
 int n=0;simd_float2 lo{1e9f,1e9f},hi=-lo;
 auto limb=[&](int i,int j,float blunt){
   const float top=max(now[i].z+now[i].w,now[j].z+now[j].w);if(n>=limbs89||top<-9.f)return;
   auto *l=swim89+2+5*n++;l[0]=flat(now[i]);l[1]=flat(now[j]);l[2]=flat(waded89[i]);l[3]=flat(waded89[j]);
   l[4]={wide[i],wide[j],max(soaked89[i],soaked89[j]),blunt};
   const float room=max(wide[i],wide[j])+9.f;
   for(int k=0;k<4;k++){lo=simd_min(lo,l[k].xy-room);hi=simd_max(hi,l[k].xy+room);}
 };
 const bool gapes=!squid&&f.jaw>.35f;
 for(int i=0;i<9;i++)limb(i,i+1,i<2&&gapes?2.f:1.f);
 if(!squid){const int m=n;limb(10,11,1);
   // Flukes on edge drip only as long as the upper one does, not for ever off the one in the sea.
   if(n>m)swim89[2+5*m+4].z=min(soaked89[10],soaked89[11]);
   // A back fin cuts the sea only while the back under it is still down.
   if(!f.w0.fluke){const int m=n;limb(12,13,1);
     if(n>m)swim89[2+5*m+4].z*=1-Duel::ease51(-.3f,.9f,max(now[3].z+now[3].w,now[4].z+now[4].w));}}
 // Of the arms those come first that stand in the surface.
 else for(int pass=0;pass<2;pass++)for(int i=0;i<Shark::Swim::arms;i++)for(int k=0;k<7;k++){
   const int a=14+8*i+k;const float low=min(now[a].z-now[a].w,now[a+1].z-now[a+1].w);if((low<1.5f)==(pass==0))limb(a,a+1,1);}
 swim89[0]={float(n),1/max(seconds,1e-4f),0,0};swim89[1]={lo.x,lo.y,hi.x,hi.y};
 // When a thick flank has come down on the sea, the sea goes on about it for
 // seconds: a ring runs out and breaks, and what was thrown up rains back.
 if(fresh)slamAge89=9;slamAge89+=seconds;
 for(int i=2;i<8&&!fresh;i++){
   const float fall=(waded89[i].z-now[i].z)/max(seconds,1e-4f),low=now[i].z-now[i].w;
   if(squid||wide[i]<.48f*big||fall<4||low>0||waded89[i].z-waded89[i].w<-1.f)continue;
   const float hard=Duel::ease51(4,9,fall);if(slamAge89>.7f){slamHard89=0;slam89=now[i].xy;slamAge89=0;}
   slam89+=(now[i].xy-slam89)*.3f;slamHard89=max(slamHard89,hard);
 }
 auto spot=flat(simd_float4{slam89.x,slam89.y,0,0});auto lie=f.heading();
 swim89[2+5*limbs89]={spot.x,spot.y,slamAge89,slamHard89};
 swim89[3+5*limbs89]={lie.x*view.x+lie.y*view.y,lie.y*view.x-lie.x*view.y,.22f*L,.9f*big};
 for(int i=0;i<spots89;i++)waded89[i]=now[i];
}
void castBeast(id<MTLRenderCommandEncoder> r){
 if(!beast97(1)||(fight->fish.dead()&&fight->fish.age>20))return;
 [r setRenderPipelineState:beastCastPS];[r setCullMode:MTLCullModeNone];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:beastNow offset:0 atIndex:1];[r setVertexBuffer:beastMesh offset:0 atIndex:2];[r setVertexBuffer:motion offset:0 atIndex:3];
 [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:beastCount indexType:MTLIndexTypeUInt32 indexBuffer:beastFaces indexBufferOffset:0];
}
void drawBeast(id<MTLRenderCommandEncoder> r,PS how){
 if(!beast97(1)||(fight->fish.dead()&&fight->fish.age>20))return;
 [r setDepthStencilState:ztest];[r setRenderPipelineState:how];[r setCullMode:MTLCullModeNone];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:beastNow offset:0 atIndex:1];[r setVertexBuffer:beastMesh offset:0 atIndex:2];
 [r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBuffer:beastNow offset:0 atIndex:1];
 [r setFragmentTexture:craft atIndex:4];if(how==beastPS){[r setFragmentTexture:castMap atIndex:5];[r setFragmentBuffer:motion offset:0 atIndex:2];}
 [r setFragmentTexture:noise atIndex:0];[r setFragmentTexture:light atIndex:1];[r setFragmentTexture:dis atIndex:2];
 [r setFragmentTexture:how==beastWetPS?dis:seen86 atIndex:3];[r setFragmentTexture:seen86 atIndex:6];
 [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:beastCount indexType:MTLIndexTypeUInt32 indexBuffer:beastFaces indexBufferOffset:0];
}
// ---- One moment of the fight, to hang in a frame afterwards. The picture is the
// player's own: taken as it was seen, with the plates and bars left out. The
// best of a few chosen moments is kept, by how much of the beast stood in it.
Buf framed89;unsigned framedW=0,framedH=0;float framedBest=0;simd_float4 framedAt{};   // crop: left, top, width, height
bool frameNow89(Tex target){
 if(!beast97(1)||!fight->pose||fight->clock<fight->pose)return false;
 auto &g=*fight;const bool bit=g.fish.mood==Shark::Hold;g.pose=0;if(target.pixelFormat!=MTLPixelFormatBGRA8Unorm)return false;
 float x0=1,x1=0,y0=1,y1=0,score=0;const float wide=p.width/p.height;
 // What lies behind her hull and sails is not seen.
 auto lens=[&](Duel::P q){auto at=p.focus+(simd_float2{q.x,q.z}-track)*p.scale;return simd_float2{onGlass({at.x,max(at.y,1.f)},0).x,at.y};};
 auto bow=lens(g.place51(0,Duel::P{14,0,0})),stern=lens(g.place51(0,Duel::P{-14,0,0}));if(bow.x>stern.x)swap(bow,stern);
 auto see=[&](Duel::P q,float worth){
   if(auto at=lens(q);at.x>bow.x-.03f&&at.x<stern.x+.03f&&at.y>simd_mix(bow.y,stern.y,clamp((at.x-bow.x)/max(.02f,stern.x-bow.x),0.f,1.f)))worth*=.12f;
   auto xz=p.focus+(simd_float2{q.x,q.z}-track)*p.scale;const float y=q.y*p.scale-p.eye;if(xz.y<10)return;
   const auto at=onGlass(xz,y);const float u=at.x,v=at.y;if(u<.02f||u>.98f||v<0||v>.98f)return;
   x0=min(x0,u);x1=max(x1,u);y0=min(y0,v);y1=max(y1,v);score+=worth;
 };
 auto &f=g.fish;for(int j=0;j<Shark::joints;j+=2)if(auto q=f.bone(j);q.y>-1.5f)see(q+Duel::P{0,f.w0.girth(),0},min(9.f,q.y+3));
 if(g.kin==0xcb)for(int i=0;i<Shark::Swim::arms;i++)for(int j=4;j<25;j+=4)if(auto q=f.armAt(i,j);q.y>0)see(q,3+.2f*q.y);
 // Seen from the side or coming on, not from over its tail.
 const auto nose=f.bone(0)*p.scale,tail=f.bone(Shark::joints-1)*p.scale;const auto way=simd_float2{nose.x,nose.z}-simd_float2{tail.x,tail.z};const float span=max(.01f,simd_length(way));
 score*=.25f+.75f*max(abs(way.x),-.8f*way.y)/span;
 if(bit)score*=1.5f;
 if(score<=framedBest)return false;
 for(float x:{-14.f,0.f,14.f})see(g.place51(0,Duel::P{x,x?9.f:17.f,0}),0);
 framedBest=score;
 // Of the frame's own proportions, with room round what matters.
 const float shape=542.f/412.f/wide;float h=clamp(max((y1-y0)*1.25f,(x1-x0)*1.12f/shape),.55f,1.f),w=h*shape;
 framedAt={clamp(.5f*(x0+x1)-.5f*w,0.f,1-w),clamp(.5f*(y0+y1)-.5f*h,0.f,1-h),w,h};
 return true;
}
void frame89(Cmd cb,Tex target){
 framedW=unsigned(target.width);framedH=unsigned(target.height);
 if(!framed89||framed89.length<4ul*framedW*framedH)framed89=[dev newBufferWithLength:4ul*framedW*framedH options:MTLResourceStorageModeShared];
 auto b=[cb blitCommandEncoder];[b copyFromTexture:target sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(framedW,framedH,1) toBuffer:framed89 destinationOffset:0 destinationBytesPerRow:4*framedW destinationBytesPerImage:4ul*framedW*framedH];[b endEncoding];
 if(getenv("DUEL_TRACE"))fprintf(stderr,"FRAMED %.2f score=%.0f at %.2f %.2f %.2f\n",fight->clock,framedBest,framedAt.x,framedAt.y,framedAt.w);
}
// 1084 x 824, BGRA, the caller's to free.
unsigned char *framedOut89(int W=1084,int H=824){
 if(!framed89||framedBest<=0)return nullptr;auto *to=(unsigned char*)malloc(4*W*H);auto *from=(const unsigned char*)framed89.contents;
 const float kx=framedAt.z*framedW/W,ky=framedAt.w*framedH/H,ox=framedAt.x*framedW,oy=framedAt.y*framedH;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   const int a=int(ox+x*kx),b=max(a+1,int(ox+(x+1)*kx)),c=int(oy+y*ky),d=max(c+1,int(oy+(y+1)*ky));unsigned sum[3]{},n=0;
   for(int v=c;v<d&&v<int(framedH);v++)for(int u=a;u<b&&u<int(framedW);u++,n++)for(int i=0;i<3;i++)sum[i]+=from[4*(size_t(v)*framedW+u)+i];
   for(int i=0;i<3;i++)to[4*(y*W+x)+i]=n?sum[i]/n:0;to[4*(y*W+x)+3]=255;
 }
 return to;
}
