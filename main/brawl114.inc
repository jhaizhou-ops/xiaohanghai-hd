// 甲板上的人：仗一打起来两舷就蹲着人；和敌船贴上，贴着的那一舷就跳帮、捉对拼刀、放枪、有人倒下。
// 规则在 boarding102.h（meet102 判一次，clash114 记一次），这里只管画面，不碰掷骰。站哪儿照 decks114.inc。
// 甲板表在 battle50.h 之前引入
struct Bone114 {simd_float3 x,y,z,o;};
struct Man114 {
 enum State {Watch,Ready,Leap,Fight,Down,Climb};
 int st=Watch,home=0,on=0,look=0,foe=-1;float seed=0,since=0,when=0;           // home 哪条船的人，on 踩在哪条船上
 float x=0,home0=0,run=0;int side=1;                                              // 眼下在船舷哪一段、平时守哪一段、正跑多快
 Duel::P at{},from{},to{},hook{};float yaw=0;                                            // 眼下在 on 这条船上的位置和朝向（船模单位）
};
static constexpr float Swing114=.62f;           // 荡过去要多久
static constexpr int Crew114=44,Hands114=28,Bones114=14;
std::vector<Man114> men114[seats97];int told114[seats97]{};float shot114[seats97]{};
Buf manBones114[3];int manPart114[3][8][2]{};unsigned manFlip114=0;PS manPS114,bladePS114,ropePS114;
float dice114=.37f;float roll114(){dice114=fmodf(dice114*997.13f+.6180339f,1.f);return dice114;}
// 船模坐标到画面坐标（和 debris52 一个算法）：原点和三根轴
struct Deck114 {simd_float3 o,x,y,z;simd_float3 put(simd_float3 v)const{return o+x*v.x+y*v.y+z*v.z;}
 simd_float3 back(simd_float3 w)const{const auto d=w-o;return {simd_dot(d,x)/simd_dot(x,x),simd_dot(d,y)/simd_dot(y,y),simd_dot(d,z)/simd_dot(z,z)};}};
Deck114 deck114(int k)const{
 // 起伏、侧倾、首尾倾是显卡回读的，慢几帧，变得慢，看不出；朝向和位置得用这一帧画船的那份，不然船急转时船头的人会甩到船外
 auto &g=*fight;const Params &v=k?escorts[k-1].view:p;const auto o=g.place51(k,Duel::P{0,0,0});const float size=g.b[k].scale*p.scale;
 simd_float3 x=g.place51(k,Duel::P{1,0,0})-o,y=g.place51(k,Duel::P{0,1,0})-o,z=g.place51(k,Duel::P{0,0,1})-o;
 const float late=v.yaw-atan2f(x.z,x.x),c=cosf(late),s=sinf(late),u=size/max(.01f,simd_length(x));auto turn=[&](simd_float3 a){return simd_float3{a.x*c-a.z*s,a.y,a.x*s+a.z*c}*u;};
 Deck114 d{{v.focus.x,o.y*p.scale-p.eye,v.focus.y},turn(x),turn(y),turn(z)};if(const unsigned f=fameOf(v);ownShell(int(f))&&ownShips[f-SHELL_OWN].made){const auto &t=ownShips[f-SHELL_OWN].made->near->form;const float a=cosf(t[5]),b=sinf(t[5]);const auto Y=d.y,Z=d.z;d.o+=Y*(t[2]-a*t[2])-Z*(b*t[2]);d.y=Y*a+Z*b;d.z=Z*a-Y*b;}      // 捏得头重脚轻的船歪着，人跟着甲板斜
 return d;
}
// 这一站的甲板高、能站到多靠外、船舷顶高；站不了人时 deck 是 0
simd_float3 rail114(int k,float x)const{
 // 玩家捏的船照它自己的甲板
 const unsigned f114=fameOf(k?escorts[k-1].view:p);const auto *made=ownShell(int(f114))?ownShips[f114-SHELL_OWN].made.get():nullptr;const auto &own=decksShell[ownShell(int(f114))?0:f114];const short (*t)[3]=made?reinterpret_cast<const short(*)[3]>(made->near->stand.data()):own[18][0]?own:decks114[fight->code[k]];const float u=clamp(x+18.f,0.f,35.99f);const int i=int(u);const float f=u-i;
 if(!t[i][0]||!t[i+1][0])return 0;simd_float3 v;
 if(abs(t[i][0]-t[i+1][0])>25){const short *s=t[f<.5f?i:i+1];return {.01f*s[0],.01f*min(t[i][1],t[i+1][1]),.01f*s[2]};}      // 当中是一级台阶，就近算在一边
for(int c=0;c<3;c++)v[c]=.01f*(t[i][c]+f*(t[i+1][c]-t[i][c]));return v;
}
float tall114(int k)const{return .96f/metresOf((k?escorts[k-1].view:p).hull,fameOf(k?escorts[k-1].view:p));}             // 一米合几个船模单位
Duel::P spot114(const Man114 &m)const{const auto r=rail114(m.home,m.x);const float um=tall114(m.home);return {m.x,r.x,m.side*max(-r.y+.08f,r.y-(.55f+.55f*(int(m.seed*8)&1)+.15f*m.seed)*um)};}      // 前后两排
void muster114(int k){
 auto &g=*fight;auto &v=men114[k];v.clear();if(g.shipless(k))return;const int want=min(Hands114,g.men[k]);int n=0;
 for(int i=0;i<Hands114/2;i++)for(int s:{1,-1}){
   if(n>=want)break;const float x=-14.f+i*2.05f+roll114()*.9f;const auto r=rail114(k,x);if(r.x<=0)continue;
   Man114 m;m.home=m.on=k;m.look=(k*5+n*3)%6;m.seed=roll114();m.x=m.home0=x;m.side=s;m.at=spot114(m);m.yaw=s*float(M_PI_2);m.since=9;v.push_back(m);n++;
 }
}
void go114(Man114 &m,int st){m.st=st;m.since=0;}
// 贴上了：两边挨得近的人捉对，一个跳过去、一个在自己船上接着
void board114(int a,int b){
 auto A=deck114(a),B=deck114(b);const float unit=simd_length(A.x);struct Near{float d;int i,j;};std::vector<Near> all;
 for(int i=0;i<int(men114[a].size());i++){auto &m=men114[a][i];if(m.st>Man114::Ready)continue;const auto w=A.put(m.at);
   for(int j=0;j<int(men114[b].size());j++){auto &q=men114[b][j];if(q.st>Man114::Ready)continue;const float d=simd_length(B.put(q.at)-w)/unit;if(d<15)all.push_back({d,i,j});}}
 sort(all.begin(),all.end(),[](const Near&u,const Near&v){return u.d<v.d;});int pair=0;
 for(auto &u:all){
   auto &m=men114[a][u.i],&q=men114[b][u.j];if(m.st>Man114::Ready||q.st>Man114::Ready||pair>=8)continue;
   Man114 &jump=pair&1?q:m,&stay=pair&1?m:q;auto &J=pair&1?B:A,&S=pair&1?A:B;pair++;
   // 接的人往里退一步，跳的人落在他原来的位置
   const float step=tall114(stay.on);stay.from=stay.at;stay.to=stay.at;stay.to.z-=stay.side*1.15f*step;{const float w=rail114(stay.on,stay.at.x).y;stay.to.z=clamp(stay.to.z,-w,w);}stay.foe=int(&jump-men114[jump.home].data());
   jump.from=jump.at;jump.to=stay.at;jump.to.z+=stay.side*.12f*step;{const float w=rail114(stay.on,stay.at.x).y;jump.to.z=clamp(jump.to.z,-w,w);}jump.foe=int(&stay-men114[stay.home].data());
   jump.hook=S.back(J.put({jump.from.x*.6f,16.f,jump.side*2.5f}));jump.from=S.back(J.put(jump.from));jump.on=stay.on;jump.when=.03f*pair+.06f*roll114();go114(jump,Man114::Leap);go114(stay,Man114::Fight);stay.when=.45f;
 }
 if(fight->log){float least=1e9;for(auto &m:men114[a])for(auto &q:men114[b])least=min(least,simd_length(A.put(m.at)-B.put(q.at))/unit);fprintf(stderr,"BRAWL114 %.3f %d %d 对=%d 人 %zu %zu 最近的两个隔 %.1f 船隔 %.1f\n",fight->clock,a,b,pair,men114[a].size(),men114[b].size(),least,fight->gap102(a,b));}
}
void step114(float dt){
 auto &g=*fight;if(g.beast)return;if(g.clock<=0||p.frame<=46){for(int k=0;k<g.n;k++)muster114(k),told114[k]=g.clash114[k];return;}
 for(int k=0;k<g.n;k++){
   auto &v=men114[k];if(g.sinking(k)&&g.went(k)>5){v.clear();continue;}
   const int j=g.held102[k];const bool close=g.grappled102(k);
   if(g.clash114[k]!=told114[k]){                      // 又判了一次
     if(k<j&&g.clock-shot114[k]>.9f&&g.gap102(k,j)<9)board114(k,j);      // 已经错开了的，隔着水不荡绳子，照旧隔船舷放枪
     told114[k]=g.clash114[k];if(g.clock-shot114[k]>.9f)shot114[k]=g.clock;
     int fall=g.toll[k]>5?2:1;                          // 倒下的只从动手的人里挑
     for(int pass=0;pass<2&&fall;pass++)for(auto &m:v)if(fall&&m.st==Man114::Fight&&m.since>m.when+.25f&&roll114()<.5f){go114(m,Man114::Down);fall--;}
   }
   // 有敌船要靠上来的那一舷先站起来
   int side=0,who=-1;float least=95;for(int q=0;q<g.n;q++)if(g.side[q]!=g.side[k]&&!g.shipless(q)&&!g.lost[q])if(const float d=g.gap102(k,q);d<least)least=d,who=q;
   float meet=0;if(who>=0){                             // 照两船眼下的走法，看过一会儿最先碰上的是船舷哪一段：那一舷的人往那儿聚
     const auto &a=g.b[k],&b=g.b[who];float best=1e9;const float ahead=min(.8f,least/max(20.f,simd_length(a.vel-b.vel)));const auto off=b.at+b.vel*ahead-a.at-a.vel*ahead;
     for(int s:{1,-1})for(float x=-14;x<=14;x+=1){const auto r=rail114(k,x);if(r.x<=0)continue;const auto w=(a.f()*x+a.side()*(s*r.y))*a.scale-off;const float u=clamp(simd_dot(w,b.f())/b.scale,-14.f,14.f),d=simd_length(w-b.f()*(u*b.scale));if(d<best)best=d,meet=x,side=s;}
   }
   int crowd=0,rank=0;for(auto &m:v)crowd+=m.side==side&&m.st<=Man114::Ready;
   const auto D=deck114(k);
   for(auto &m:v){
     m.since+=dt;const float um=tall114(m.on);m.run=0;
     if(m.st<=Man114::Ready){                          // 沿着船舷跑
       const float goal=m.side==side?clamp(meet+(rank++-.5f*(crowd-1))*.72f,-14.5f,14.5f):m.home0,gone=clamp(goal-m.x,-4.6f*dt,4.6f*dt);
       if(fabsf(goal-m.x)>.12f&&fabsf(rail114(k,m.x+gone).x-rail114(k,m.x).x)<.2f)m.x+=gone,m.run=gone/dt;m.at=spot114(m);m.yaw=fabsf(m.run)>1?(m.run>0?0.f:float(M_PI)):m.side*float(M_PI_2);}
     switch(m.st){
       case Man114::Watch:if(side==m.side&&!g.lost[k])go114(m,Man114::Ready);break;
       case Man114::Ready:
         if(side!=m.side&&m.since>1.f)go114(m,Man114::Watch);
         if(close&&m.since>.1f&&least<9&&roll114()<dt*.9f){        // 没捉上对的，隔着船舷放枪
           const auto out=g.b[k].side()*float(m.side);const auto w=g.place51(k,m.at+Duel::P{0,1.35f*um,m.side*.5f*um});
           for(int i=0;i<2;i++)g.puff84(Duel::Fight::Powder84,w+Duel::lift(out,0)*(.3f+.5f*i),Duel::lift(g.b[k].vel*.05f+out*(3.f+2.f*i),.5f),.7f+.5f*roll114(),.10f,.45f,.5f);g.flare84(w+Duel::lift(out,0)*.3f,.42f,22.f);}
         break;
       case Man114::Leap:{
         const float t=clamp((m.since-m.when)/Swing114,0.f,1.f);const auto r=rail114(m.on,m.to.x);const float top=max(r.z,m.to.y)+.55f*um;
         m.at=m.from+(m.to-m.from)*t;m.at.y=max(m.at.y,0.f)+(top-.5f*(m.from.y+m.to.y)+.5f*um)*4*t*(1-t);
         const auto d=m.to-m.from;m.yaw=atan2f(d.z,d.x);if(t>=1){m.at=m.to;m.when=0;go114(m,Man114::Fight);}break;}
       case Man114::Fight:{
         if(m.on==m.home){const float t=clamp(m.since/.3f,0.f,1.f);m.at=m.from+(m.to-m.from)*(t*t*(3-2*t));}
         auto &list=men114[m.home==k&&m.on!=m.home?m.on:g.held102[k]];Man114 *foe=m.foe>=0&&m.foe<int(list.size())?&list[m.foe]:nullptr;
         m.yaw=m.on==m.home?m.side*float(M_PI_2):atan2f(-float(m.to.z>0?1:-1),0.f);
         if(foe&&foe->st==Man114::Fight&&foe->on==m.on){const auto d=foe->at-m.at;if(simd_length(d)>.05f)m.yaw=atan2f(d.z,d.x);
           const float beat=.46f,a=fmodf(m.since+m.seed*beat,beat);if(m.on==m.home&&a<dt)g.flare84(g.place51(m.on,(m.at+foe->at)*.5f+Duel::P{0,1.3f*um,0}),.13f,30.f);}
         if(m.on!=m.home&&!close&&m.since>.5f+.7f*m.seed)go114(m,Man114::Down);      // 船分开了，落在人家甲板上的跑不掉
         if(m.on==m.home&&!close&&m.since>1.3f){m.from=m.at;m.to=spot114(m);go114(m,Man114::Climb);}
         break;}
       case Man114::Climb:{const float t=clamp(m.since/1.1f,0.f,1.f);m.at=m.from+(m.to-m.from)*t;if(t>=1){m.yaw=m.side*float(M_PI_2);go114(m,Man114::Watch);}break;}
       default:;
     }
   }
   if(static const bool audit=getenv("MEN_LOG");audit&&p.frame%30==0)for(auto &m:v)if(m.st!=Man114::Leap&&m.st!=Man114::Climb){const auto r=rail114(m.on,m.at.x);fprintf(stderr,"MAN114 %.2f %d on=%d st=%d x=%.2f y=%.2f z=%.2f deck=%.2f out=%.2f beam=%.2f\n",g.clock,k,m.on,m.st,m.at.x,m.at.y,m.at.z,r.x,r.y,g.beam54(m.on,m.at.x,r.x));}
   // 倒下的有人从舱口上来补，补到岗位为止；倒着的最多留八个
   int down=0,up=0;for(auto &m:v)m.st==Man114::Down?down++:up++;
   if(!g.lost[k]&&!close&&up<min(Hands114,g.men[k])&&int(v.size())<Crew114&&roll114()<dt*.8f)for(auto &m:v)if(m.st==Man114::Down&&m.since>3&&m.home==k&&m.when<50){
     Man114 q=m;q.seed=roll114();q.on=k;const auto r=rail114(k,q.x);q.from={q.x+(q.seed-.5f)*2.4f,r.x-1.9f*tall114(k),q.side*(.3f+1.1f*roll114())};q.to=spot114(q);q.at=q.from;go114(q,Man114::Climb);m.when=99;v.push_back(q);break;}
 }
}
// ---------- 摆骨头 ----------
// 都在“人的坐标”里算：x 朝前，y 朝上，z 朝右，单位米；骨头的约定和 crew.inc 一样
struct Pose114 {float crouch=0,lean=0,stride=0,twist=0,tip=0;simd_float3 right{.3f,.9f,.25f},left{.2f,.95f,-.25f},blade{.3f,1,0};};
static Bone114 limb114(simd_float3 a,simd_float3 b,simd_float3 along){const auto d=b-a;const auto z=simd_normalize(simd_cross(along,d)+simd_float3{1e-5f,0,0});return {simd_normalize(simd_cross(d,z)),d,z,a};}
static Bone114 face114(simd_float3 o,simd_float3 f,simd_float3 up){const auto y=simd_normalize(up),z=simd_normalize(simd_cross(f,y));return {simd_cross(y,z),y,z,o};}
static simd_float3 knee114(simd_float3 a,simd_float3 &b,simd_float3 pole,float l0,float l1){
 auto d=b-a;float n=max(.001f,simd_length(d));const float reach=(l0+l1)*.985f;if(n>reach){b=a+d*(reach/n);d=b-a;n=reach;}
 const auto u=d/n;const float along=clamp((n*n+l0*l0-l1*l1)/(2*n),.01f,n-.005f),bend=sqrtf(max(.0002f,l0*l0-along*along));return a+u*along+bend*simd_normalize(pole-u*simd_dot(u,pole)+simd_float3{1e-5f,0,0});
}
static void bones114(Bone114 *b,const Pose114 &q){
 const simd_float3 F{1,0,0},U{0,1,0},R{0,0,1};
 simd_float3 foot[2]={{-.10f-q.stride,.108f,-.15f},{.12f+q.stride,.108f,.15f}};if(q.stride<0)foot[0].x=-.10f-q.stride,foot[1].x=.12f+q.stride;
 const simd_float3 hip{-.10f*q.lean,.955f-.42f*q.crouch-.10f*fabsf(q.stride),0},spine=simd_normalize(U+F*q.lean);
 const simd_float3 fwd{cosf(q.twist),0,sinf(q.twist)};b[0]=face114(hip,fwd,spine);b[1]=face114(hip+spine*.556f,F,U+F*(.35f*q.lean));
 for(int j=0;j<2;j++){
   const float s=j?1:-1;b[12+j]=face114(foot[j],simd_normalize(F+R*(.12f*s)),U);
   auto ankle=foot[j];const auto thigh=hip+b[0].z*(.098f*s);const auto knee=knee114(thigh,ankle,F+R*(.24f*s),.442f,.439f);b[8+j]=limb114(thigh,knee,F);b[10+j]=limb114(knee,ankle,F);
   const auto shoulder=hip+spine*.438f+b[0].z*(.193f*s);auto hand=j?q.right:q.left;const auto elbow=knee114(shoulder,hand,-U+R*(.72f*s)-F*.37f,.332f,.341f);
   b[2+j]=limb114(shoulder,elbow,R);b[4+j]=limb114(elbow,hand,R);
   const auto y=simd_normalize(j?q.blade:U);auto along=hand-elbow+F*.12f;along-=y*simd_dot(along,y);if(simd_length_squared(along)<.0005f)along=simd_cross(y,simd_float3{.351f,.51f,.82f});const auto x=simd_normalize(along);b[6+j]={x,y,simd_cross(x,y),hand};
 }
 if(q.tip>0){const float c=cosf(q.tip),s=sinf(q.tip);auto fall=[&](simd_float3 v){return simd_float3{v.x*c-v.y*s,v.x*s+v.y*c,v.z};};for(int i=0;i<Bones114;i++)b[i]={fall(b[i].x),fall(b[i].y),fall(b[i].z),fall(b[i].o)+simd_float3{0,.16f*q.tip,0}};}
}
Pose114 pose114(const Man114 &m)const{
 Pose114 q;const float t=float(fight->clock)*1.f+m.seed*9.f;auto ease=[](float a,float b,float x){return Duel::ease51(a,b,x);};
 switch(m.st){
   case Man114::Watch:{const float c=.80f+.05f*sinf(t*1.1f);q.crouch=c;q.lean=.45f;q.right={.30f,.62f,.30f};q.left={.42f,.70f,-.12f};q.blade={.5f,.35f,.4f};break;}
   case Man114::Ready:if(fabsf(m.run)>1){const float w=sinf(t*12.f);q.lean=.24f;q.crouch=.12f;q.stride=.34f*w;q.right={.20f-.24f*w,1.15f,.30f};q.left={.20f+.24f*w,1.10f,-.28f};q.blade={.35f,.9f,.1f};break;}{const float u=ease(0,.35f,m.since),w=sinf(t*13.f);q.crouch=.80f-.70f*u;q.lean=.45f-.25f*u;q.twist=.25f*w*u;
     q.right=simd_float3{.30f,.62f,.30f}+(simd_float3{.12f,1.86f+.07f*w,.30f}-simd_float3{.30f,.62f,.30f})*u;q.left={.40f,1.15f+.10f*w,-.32f};q.blade=simd_float3{.5f,.35f,.4f}+(simd_float3{.25f+.25f*w,1.f,.1f}-simd_float3{.5f,.35f,.4f})*u;break;}
   case Man114::Leap:{const float u=clamp((m.since-m.when)/Swing114,0.f,1.f);if(m.since<m.when)return pose114(Man114{Man114::Ready,m.home,m.on,m.look,-1,m.seed,.4f});
     q.crouch=.25f*(1-sinf(float(M_PI)*u));q.lean=.35f;q.stride=.34f*sinf(float(M_PI)*u);q.right={.42f,1.30f,.42f};q.left={.10f,2.02f,-.10f};q.blade={.6f,.8f,.2f};break;}
   case Man114::Fight:{
     const float beat=.46f,a=fmodf(m.since+m.seed*beat+(m.on==m.home?0:.5f*beat),beat)/beat;      // 你砍我架，错开半拍
     const float cut=ease(.18f,.46f,a)*(1-ease(.62f,1.f,a));q.crouch=.16f+.12f*cut;q.lean=.12f+.30f*cut;q.stride=.13f+.13f*cut;q.twist=.45f-.85f*cut;
     q.right=simd_float3{.02f,1.72f,.34f}*(1-cut)+simd_float3{.62f,1.10f,-.02f}*cut;q.left={-.12f+.2f*cut,1.12f,-.45f};q.blade=simd_float3{-.45f,.9f,.25f}*(1-cut)+simd_float3{.95f,.12f,-.35f}*cut;break;}
   case Man114::Down:{const float u=ease(0,.5f,m.since);q.crouch=.35f*sinf(float(M_PI)*min(1.f,u));q.tip=1.45f*u;q.right={.05f,1.35f-.5f*u,.62f};q.left={.15f,1.25f-.4f*u,-.62f};q.blade={.2f,.2f,1};q.stride=.10f;break;}
   case Man114::Climb:{const float w=sinf(m.since*11.f);q.lean=.16f;q.stride=.26f*w;q.right={.18f-.18f*w,.95f,.27f};q.left={.18f+.18f*w,.95f,-.27f};q.blade={.8f,.4f,.1f};break;}
 }
 return q;
}
// 三套水手：西式、中式、日式，就用船上值班那几个人的网格（loadMesh 2、24、44），本来就在内存里
static constexpr int kits114[3]={2,24,44};
int kit114(int k){const int h=view97(k).hull;return Chart::jp(h)?2:(h>=7&&h<=9)||(h>=14&&h<=17)?1:0;}
void loadMen114(){
 for(int c=0;c<3;c++){
   if(!hullMesh[kits114[c]])loadMesh(kits114[c]);const auto *h=(const uint8_t*)hullMesh[kits114[c]].contents;const auto *id=(const uint32_t*)hullIndex[kits114[c]].contents;const int n=int(hullIndex[kits114[c]].length/4);
   auto who=[&](int i){float u;memcpy(&u,h+size_t(id[i])*24+16,4);return int(floorf(u));};for(auto &q:manPart114[c])q[0]=q[1]=0;
   for(int i=0;i<n;i+=3){auto &q=manPart114[c][who(i)&7];if(!q[1])q[0]=i;q[1]=i+3-q[0];}
 }
 for(auto &b:manBones114)b=[dev newBufferWithLength:seats97*Crew114*(Bones114*sizeof(Bone114)+16) options:MTLResourceStorageModeShared];
 manPS114=render(@"manV114",@"manF114");bladePS114=render(@"bladeV114",@"bladeF114");ropePS114=render(@"ropeV114",@"bladeF114");
}
void drawMen114(id<MTLRenderCommandEncoder> r){
 auto &g=*fight;if(g.beast||p.frame<46)return;if(!manBones114[0])loadMen114();
 static const int looks[6]={2,3,4,5,7,6};simd_float4 rope[48];int ropes=0;Buf hold=manBones114[manFlip114++%3];auto *bone=(Bone114*)hold.contents;auto *ink=(simd_float4*)((char*)hold.contents+seats97*Crew114*Bones114*sizeof(Bone114));int n=0,first[19]{};
 Deck114 D[seats97];bool seen[seats97];for(int k=0;k<g.n;k++){seen[k]=!men114[k].empty()&&!g.shipless(k);if(!seen[k])continue;D[k]=deck114(k);
   const float man=1.7f*tall114(k)*simd_length(D[k].y)/max(1.f,D[k].o.z)*1.015f*p.height*tall123;seen[k]=D[k].o.z>-40*p.scale&&man>2.2f;}      // 不到两个像素高就不画
 for(int c=0;c<18;c++){
   first[c]=n;for(int k=0;k<g.n;k++)if(seen[k]&&kit114(k)==c/6)for(auto &m:men114[k])if(m.look==c%6&&seen[m.on]&&!(m.st<=Man114::Ready&&m.on==k&&SHELL[fameOf(k?escorts[k-1].view:p)].covered)){      // 有顶盖的船，没打起来人都在里头
     const auto &d=D[m.on];const float u=tall114(m.on);const auto o=d.put(m.at);const simd_float3 f=(d.x*cosf(m.yaw)+d.z*sinf(m.yaw))*u,up=d.y*u,rt=(d.z*cosf(m.yaw)-d.x*sinf(m.yaw))*u;      // 右手边 = 朝向 × 上
     Bone114 b[Bones114];bones114(b,pose114(m));auto turn=[&](simd_float3 v){return f*v.x+up*v.y+rt*v.z;};
     for(int i=0;i<Bones114;i++)bone[n*Bones114+i]={turn(b[i].x),turn(b[i].y),turn(b[i].z),o+turn(b[i].o)};
     if(m.st==Man114::Leap&&m.since>m.when&&ropes<24){const auto h=bone[n*Bones114+6].o,k_=d.put(m.hook);rope[2*ropes]={h.x,h.y,h.z,.022f*u*simd_length(d.y)};rope[2*ropes+1]={k_.x,k_.y,k_.z,0};ropes++;}
     ink[n]=g.side[m.home]?simd_float4{.12f,.17f,.30f,.55f}:simd_float4{.55f,.13f,.08f,.55f};n++;
   }
 }
 first[18]=n;if(!n)return;
 [r setDepthStencilState:ztest];[r setRenderPipelineState:manPS114];[r setVertexBuffer:hold offset:0 atIndex:1];[r setVertexBytes:&p length:sizeof(p) atIndex:2];
 [r setVertexBuffer:hold offset:seats97*Crew114*Bones114*sizeof(Bone114) atIndex:3];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];
 for(int c=0;c<18;c++)if(first[c+1]>first[c]){const int *q=manPart114[c/6][looks[c%6]];[r setVertexBuffer:hullMesh[kits114[c/6]] offset:0 atIndex:0];[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:q[1] indexType:MTLIndexTypeUInt32 indexBuffer:hullIndex[kits114[c/6]] indexBufferOffset:q[0]*4 instanceCount:first[c+1]-first[c] baseVertex:0 baseInstance:first[c]];}
 [r setRenderPipelineState:bladePS114];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:60 instanceCount:n];
 if(ropes){[r setRenderPipelineState:ropePS114];[r setVertexBytes:rope length:ropes*32 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:18 instanceCount:ropes];}
}
