// ---------- 海上的异象 ----------
// 白鲸、海豚、美人鱼、怪气泡、龙卷风、大漩涡、暗礁。什么时候来、来几处、在哪里、碰上了怎样，都是原程序定的（watch.inc 收回条）；
// 这里只管它们在这片海上的样子。位置记在海图上，画的时候换成离旗舰多远（船的单位，一单位约一米）。
// 漩涡、气泡、礁边的浪是水面本身在动（omen.metal.inc 上半）；活物和礁石是 omenforms.py 做的网格；白鲸就是海战里那一头。
struct Omen104 {
    struct Spot {passage::V at,to;int id=0,kind=0;float grow=0,turn=0;bool gone=false;};
    int state=0x1b;std::vector<Spot> spots;double clock=0;float since=0;
    bool whale=false,hunt=false,ask=false;passage::V whaleAt,whaleTo;double whaleWay=0;float whaleUp=0,whaleTurn=0;double whaleRun=0;                // 白鲸：在哪、朝哪、浮上来多少
    float pod=0,maid=0,close=0,gaze=0;simd_float2 maidAt{};                                                                                // 海豚、美人鱼来了几分
} omen104;
struct OmenSea104 {simd_float4 head,at[24],how[24];} omenSea{};
struct OmenBody104 {simd_float4 form,at[13],up[13];};struct OmenJet104 {simd_float4 at,how;};
std::vector<OmenBody104> omenBodies[5];std::vector<OmenJet104> omenJets;std::vector<std::array<simd_float4,2>> omenSpout;Buf omenPoints,omenFaces;unsigned omenForm[5][4]{};PS omenBodyPS,omenMistPS,omenSpoutPS;double omenLast=-1;
simd_float2 omenAt(passage::V at)const{auto e=passage::seaEye(passage::rel(at,nav.pos),nav.view);return simd_float2{float(e.x),float(e.y)}/.699f;}
simd_float2 omenWay(double a)const{auto e=passage::seaEye(passage::unit(a),nav.view);return {float(e.x),float(e.y)};}
void prepareOmen(){
    omenBodyPS=render(@"omenBodyV",@"omenBodyF");omenMistPS=render(@"omenMistV",@"omenMistF");omenSpoutPS=render(@"omenSpoutV",@"omenSpoutF");beastPS=render(@"beastV",@"beastF");
    NSData *d=plain34("assets/omen.bin",96);
    if(d.length<96){goods_lost("assets/omen.bin");return;}
    auto *w=(const unsigned*)d.bytes;if(!w||w[0]!=5)abort();memcpy(omenForm,w+4,sizeof omenForm);unsigned n=0,m=0;for(auto &f:omenForm)n+=f[1],m+=f[3];
    const char *b=(const char*)(w+24);omenPoints=[dev newBufferWithBytes:b length:n*28ul options:MTLResourceStorageModeShared];omenFaces=[dev newBufferWithBytes:b+n*28ul length:m*4ul options:MTLResourceStorageModeShared];
}
// 一班的回条：正有什么事，那几处在哪里（离交条子时的船，海图单位）
void omenNews(int state,passage::V from,const std::vector<std::pair<int,passage::V>> &seen,const passage::V *whale){
    auto &o=omen104;const bool fresh=state!=o.state;if(fresh){for(auto &s:o.spots)s.gone=true;o.state=state;o.since=0;}
    for(auto &s:o.spots)if(!s.gone){bool still=false;for(auto &q:seen)still|=q.first==s.id;if(!still)s.gone=true;}
    for(auto &q:seen){auto at=from+q.second;Omen104::Spot *old=nullptr;for(auto &s:o.spots)if(!s.gone&&s.id==q.first)old=&s;
        if(old)old->to=at;else{Omen104::Spot s;s.at=s.to=at;s.id=q.first;s.kind=state;s.turn=float(1.7*q.first+.37*o.spots.size());o.spots.push_back(s);}}
    // 原版是俯视的海，喊什么就看得见什么；这里把视线转过去，让它落在船的一侧。视线锁住了就不动
    const passage::V *look=whale;for(auto &q:seen)if(!look||q.second.len()<look->len())look=&q.second;
    if(fresh&&look&&state!=0xe&&!nav.cameraRig.still()&&look->len()>1){const double to=passage::delta(look->angle()+M_PI_2,nav.view);nav.cameraRig.glance(nav.view+to+(to<0?.42:-.42));}
    if(whale){o.whaleTo=from+*whale;if(!o.whale){o.whaleAt=o.whaleTo;o.whaleWay=nav.course+.6;}o.whale=true;}else{o.whale=false;o.hunt=false;}
}
bool whaling()const{return omen104.whale&&!strangers97;}
const char *callWhale(){auto &o=omen104;o.hunt=!o.hunt;if(o.hunt&&nav.riding())nav.manual();return o.hunt?"":"停止追击";}
// 礁石是实的：擦着边过去，不从里面穿
void omenFend(passage::V was){
    for(auto &s:omen104.spots)if(s.kind==0x12&&s.grow>.3f){auto d=passage::rel(nav.pos,s.at),e=passage::rel(was,s.at);const double r=36*.699;if(d.len()<r&&d.len()<=e.len()+1e-9){auto n=d*(1/max(1e-6,d.len()));nav.pos=nav.pos+n*min(r-d.len(),4.);nav.speed*=.985;}}
}
bool stormHeld=false;
// 海豚、美人鱼是小东西，难得一见：来的时候镜头低下去、凑近些，看一会儿再退回来
void lensOmen(float dt){
    auto &o=omen104;const bool free=!strangers97&&!nav.berthed,near=(o.state==0xe?o.since<17:o.state==0xc&&o.since<15)&&free;
    // 龙卷风在的时候眼睛放低、往上看：从云底到海面整根都在画面里。它没走，就一直这么看着
    bool spout=false;for(auto &s:o.spots)spout|=s.kind==0x10&&!s.gone;
    stormHeld=spout;                                       // 它从乌云里垂下来，它在，云就不散
    o.close=clamp(o.close+(near?dt:-dt)/3.4f,0.f,1.f);o.gaze=clamp(o.gaze+(spout&&free?dt:-dt)/4.f,0.f,1.f);
    auto ease=[](float k){return k*k*(3-2*k);};
    if(o.close>0)lensTo97(simd_float4{-1.5f,58,13.5f,.30f},ease(o.close));
    if(o.gaze>0)lensTo97(simd_float4{-1.5f,70,21.f,.40f},ease(o.gaze));
}
// 走一步，摆好这一帧
void stepOmen(){
    if(duel)return;auto &o=omen104;const double now=p.t;float dt=omenLast<0?0:clamp(float(now-omenLast),0.f,.1f);omenLast=now;o.clock+=dt;o.since+=dt;
    omenSea=OmenSea104{};for(auto &b:omenBodies)b.clear();omenJets.clear();omenSpout.clear();int n=0;const float t=float(fmod(o.clock,3600.));
    const auto ax=omenWay(0);const simd_float2 drift=dt>1e-5f&&p.dt>1e-5f?-p.move/p.dt:simd_float2{};
    auto water=[&](simd_float2 at,float R,int kind,float power,float clock,simd_float2 way){if(n>=24||power<=.004f)return;omenSea.at[n]={at.x,at.y,R,float(kind)};omenSea.how[n++]={power,clock,way.x,way.y};};
    auto jet=[&](simd_float2 at,float up,int kind,float power,float age,simd_float2 back){if(omenJets.size()<16&&power>.01f)omenJets.push_back({{at.x,at.y,up,float(kind)},{power,age,back.x,back.y}});};
    auto ease=[](float a,float b,float x){x=clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);};
    for(auto &s:o.spots){
        auto d=passage::rel(s.to,s.at);const double go=min(d.len(),6.*dt);if(d.len()>1e-6)s.at=s.at+d*(go/d.len());
        const auto at=omenAt(s.at);const float far=simd_length(at);
        const bool stays=s.kind==0x12;                                  // 礁石不会自己没了：船走远了才收
        if(!s.gone)s.grow=min(1.f,s.grow+dt/4);else if(!stays)s.grow-=dt/(s.kind==0x10?6.f:4.5f);else if(far>900)s.grow=0;
        const float g=ease(0,1,s.grow);if(far>1500||nav.sea.distance(s.at,true)<20)continue;
        if(s.kind==0x11)water(at,62,1,g,t+s.turn,ax);
        else if(s.kind==0xf||s.kind==0x13){water(at,44,2,g,t+s.turn,ax);jet(at,float(n-1),5,g,t+s.turn,ax);}
        else if(s.kind==0x12){water(at,33,3,g,t+s.turn,ax);jet(at,0,1,g,t+s.turn,{});const float a=s.turn+float(atan2(ax.y,ax.x));OmenBody104 b{};b.form={1,1,1,1};b.at[0]={at.x,-14.f*(1-g),at.y,0};b.up[0]={cosf(a),sinf(a),.95f+.12f*sinf(s.turn*9),0};omenBodies[2+(s.id+1)%3].push_back(b);}
        else if(s.kind==0x10){water(at,64,5,g,t,ax);jet(at,0,4,g,t,{});omenSpout.push_back({simd_float4{at.x,at.y,.55f+.45f*g,g},simd_float4{t+37*s.turn,ax.x,ax.y,0}});}
    }
    std::sort(omenSpout.begin(),omenSpout.end(),[](auto &a,auto &b){return a[0].y>b[0].y;});       // 远的先画
    o.spots.erase(std::remove_if(o.spots.begin(),o.spots.end(),[](const Omen104::Spot &s){return s.gone&&s.grow<=0;}),o.spots.end());
    // ---- 海豚：一群绕着船，一起一伏地跟，走时潜下去 ----
    const bool podOn=o.state==0xc,maidOn=o.state==0xe;o.pod=clamp(o.pod+(podOn?dt:-dt)/6,0.f,1.f);
    const auto fore=bearing(p.yaw),beam=simd_float2{-fore.y,fore.x};const float run=11;
    if(o.pod>0)for(int k=0;k<16;k++){
        const int g=k/4,m=k%4;const float h=float(fmod(g*.618034+.13,1.)),h2=float(fmod(k*.7548776+.41,1.)),side=g==2?-1.f:1.f,near=beam.y<0?1.f:-1.f;       // 四头一伙，三伙在朝着镜头的那一舷；一伙里前后脚跃起
        const float lane=side*near*(10+5.5f*(g%3)+2.3f*m)+1.4f*sinf(.31f*t+7*h),ahead=-12+9.5f*g+(g==2?8:0)-1.9f*m+3.5f*sinf(.23f*t+11*h)+1.2f*h2,period=2.7f+.5f*h,phase=6.2832f*(t/period+h*3)-.42f*m-.5f*h2,leap=h2>.35f?3.4f:2.2f,deep=-1.0f-5*(1-ease(.1f+.5f*h,.45f+.55f*h,o.pod)),L=3.5f+.6f*h2;
        const auto head=fore*ahead+beam*lane;OmenBody104 b{};b.form={L,0,1,1};auto high=[&](float s){return deep+leap*sinf(phase-6.2832f*s/(run*period))+.10f*sinf(phase*2-4*s)*(s/L);};
        for(int j=0;j<13;j++){const float s=L*j/12;const auto q=head-fore*s+beam*(.10f*sinf(.31f*t+7*h2-.5f*s));const float y=high(s),slope=(high(s-.05f)-high(s+.05f))/.1f;b.at[j]={q.x,y,q.y,0};const auto u=simd_normalize(simd_float3{-fore.x*slope,1,-fore.y*slope}+simd_float3{beam.x,0,beam.y}*(.20f*sinf(.7f*t+9*h)));b.up[j]={u.x,u.y,u.z,0};}
        omenBodies[0].push_back(b);
        // 头扎进水里的那一下
        const float in=asinf(clamp(-(deep+.25f)/leap,-1.f,1.f)),since=fmodf(phase-(3.14159f-in)+62.832f,6.2832f)/6.2832f*period,out=fmodf(phase-in+62.832f,6.2832f)/6.2832f*period;
        jet(head-fore*(.4f)+drift*0,0,3,ease(-2.2f,-1.2f,deep),since,drift*.9f);
        const float still=ease(-2.2f,-1.2f,deep);if(k<12)water(head+drift*since-fore*.6f,1.1f+1.1f*since,4,still*.95f*exp(-1.5f*since),0,fore);if(m<1)water(head+drift*out-fore*.6f,.9f+.9f*out,4,still*.6f*exp(-2.f*out),0,fore);
    }
    // ---- 美人鱼：在看得清的地方游，抬头望一望，翻个身潜下去，尾巴扬起来 ----
    o.maid=clamp(o.maid+(maidOn?dt:-dt)/4,0.f,1.f);
    if(o.maid>0){
        const simd_float2 want{7,-31};             // 船的这一侧、面板挡不着的地方
        if(!simd_length(o.maidAt))o.maidAt=want;o.maidAt+=(want-o.maidAt)*min(1.f,dt*.3f);
        const float c=fmodf(t,15.f),L=3.1f,deep=-3.2f*(1-ease(.2f,1,o.maid));const float dive=ease(10.2f,12.4f,c),back=ease(13.2f,15.f,c);
        const auto way=simd_normalize(simd_float2{-1.f,-.62f+.22f*sinf(.21f*t)});/* 半侧着脸朝我们 */const auto at=o.maidAt+way*(3.4f*sinf(.17f*t));const auto over=simd_float2{-way.y,way.x};
        const float rise=ease(3.f,4.8f,c)*(1-ease(8.4f,9.9f,c));                 // 停下来，把身子立出水面望着船
        // 水面上的游姿：头肩出水，身子斜着沉下去，尾巴在后面一下一下地打；潜：一条弧线翻下去
        auto swim=[&](float s){const float beat=.10f*s*sinf(3.1f*t-2.6f*s);const float bob=.06f*sinf(1.7f*t);return simd_float2{-s*(.93f-.70f*rise)-.16f*s*s*rise,.34f+.92f*rise-s*(.62f+.52f*rise)+.13f*s*s*(1-rise)+beat+bob};};
        auto turn=[&](float s){const float u=(c-10.2f)*1.55f-s;return simd_float2{u+.1f,.62f*sinf(clamp(u*1.25f+.35f,-1.2f,4.2f))-.25f-(u>2.2f?(u-2.2f)*.9f:0.f)};};
        OmenBody104 b{};b.form={L,0,1,1};simd_float2 q[13];for(int j=0;j<13;j++){const float s=L*j/12;q[j]=swim(s)*(1-dive)+turn(s)*dive;q[j]=q[j]*(1-back)+swim(s)*back;if(back>0)q[j].y-=1.9f*(1-back)*back*4*.55f;q[j].y+=deep;}
        for(int j=0;j<13;j++){const auto d=simd_normalize(q[max(0,j-1)]-q[min(12,j+1)]+simd_float2{1e-5f,0});const auto x=at+way*q[j].x;b.at[j]={x.x,q[j].y,x.y,0};const auto u=simd_normalize(simd_float3{-way.x*d.y,d.x,-way.y*d.y}+simd_float3{over.x,0,over.y}*(.22f*sinf(.6f*t)));b.up[j]={u.x,u.y,u.z,0};}
        omenBodies[1].push_back(b);const float seen=ease(-1.6f,-.3f,deep);water(at+way*q[3].x,1.15f,4,.42f*seen*(1-dive),0,way);const float in=c-11.3f;if(in>0){water(at+way*1.1f,.9f+.6f*in,4,.9f*seen*exp(-.8f*in),0,way);jet(at+way*1.1f,0,3,.8f*seen,in,{});}
    }
    // ---- 白鲸：慢慢游，一浮一沉，隔一会儿喷一口气；追近了它游得快些 ----
    o.whaleUp=clamp(o.whaleUp+(o.whale?dt:-dt)/5,0.f,1.f);
    if(o.whaleUp>0){
        auto d=passage::rel(o.whaleTo,o.whaleAt);const double far=d.len()/.699;const float pace=float(far>60?min(14.,4.+far*.06):4.2);
        const double want=far>60?d.angle():o.whaleWay+.35*sin(.05*o.clock);o.whaleWay+=clamp(passage::delta(want,o.whaleWay),-.22*dt,.22*dt);o.whaleAt=o.whaleAt+passage::unit(o.whaleWay)*(pace*.699*dt);o.whaleRun+=pace*dt;
        // 浮沉走一圈 190 米：先露背喷气三四回，再拱起来沉一沉。身长 66 米，拱和沉都得有半个身长那么缓，短了脖子会塌
        const auto way=omenWay(o.whaleWay),over=simd_float2{-way.y,way.x},head=omenAt(o.whaleAt);const float L=66,down=-16*(1-ease(0,1,o.whaleUp));
        auto high=[&](double run){const float u=float(fmod(run/190.,1.)),deep=ease(.60f,.80f,u)*(1-ease(.82f,1.f,u));return -4.5f+.45f*sinf(6.2832f*float(fmod(run/31.7,1.)))+.8f*sinf(6.2832f*u)-6.f*deep+1.6f*ease(.46f,.60f,u)*(1-ease(.60f,.76f,u))+down;};
        auto &b=beastPose;memset(&b,0,sizeof b);const auto H=Shark::hinged(0xcd);const float s=p.scale;shapeBeast(0xcd);
        for(int j=0;j<Shark::joints;j++){const float at=L*j/24;const float beat=1.5f*(at/L)*(at/L)*sinf(float(fmod(o.whaleRun/26.,1.))*6.2832f*1.0f-1.8f*at/L);const float y=high(o.whaleRun-at)+beat,sl=(high(o.whaleRun-at+1)-high(o.whaleRun-at-1))/2;const auto q=head-way*at;const auto w=p.focus+q*s;const auto u=simd_normalize(simd_float3{-way.x*sl,1,-way.y*sl});
            b.at[j]={w.x,y*s-p.eye,w.y,y>-3.5f?.30f:0.f};b.up[j]={u.x,u.y,u.z,0};}
        b.form={L*s,.02f,0,0};b.mood={H.band,3,.030f,L/31};b.gape={H.s,H.y,H.raise,H.wide};b.limbs={.35f+.1f*sinf(.5f*t),.4f*sinf(float(o.whaleRun/26*6.2832)),0,0};b.life={0,0,0,t};beastNow=[dev newBufferWithBytes:&b length:sizeof b options:MTLResourceStorageModeShared];
        for(int k=0;k<4;k++){const float a=L*(.06f+.27f*k);const float up=ease(-1.5f,1.2f,high(o.whaleRun-a)+5.f);water(head-way*a,12.5f-1.5f*k,4,(k==3?.8f:1.05f)*up,0,way);}(void)over;
        const double beat=o.whaleRun/31.7-.10;const float u=float(fmod(o.whaleRun/190.,1.)),since=float((beat-floor(beat))*31.7/max(1.f,pace));if(u<.66f||u>.97f)jet(head-way*(.09f*L),high(o.whaleRun-.09*L)+5.2f,2,o.whaleUp,since,-way*pace*.55f);
    }
    omenSea.head={float(n),t,0,0};
}
// 眼前有白鲸：提示条照船队那样出，J 去追。追是照直开过去，够近了交给原程序开战
void huntWhale(){
    auto &o=omen104;if(!whaling()){o.hunt=false;return;}
    auto d=passage::rel(o.whaleAt,nav.pos);nav.foes=-1;nav.hunting=o.hunt;nav.sight=d.len();nav.foeAt[0]=o.whaleAt;if(!o.hunt)return;
    if(nav.riding())nav.manual();nav.sail=1;nav.order=nav.course+passage::delta(d.angle(),nav.course);
    if(nav.sea.distance(nav.pos+passage::unit(nav.course)*34,true)<passage::keel+5){o.hunt=false;nav.notice="前方近岸 · 停止追击";}
    if(d.len()<100*.699){o.ask=true;o.hunt=false;}
}
void drawOmen(id<MTLRenderCommandEncoder> r){
    if(duel)return;bool any=omen104.whaleUp>0;for(auto &b:omenBodies)any|=!b.empty();if(!any)return;
    [r setDepthStencilState:ztest];[r setCullMode:MTLCullModeNone];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];
    [r setRenderPipelineState:omenBodyPS];[r setVertexBuffer:omenPoints offset:0 atIndex:1];[r setVertexTexture:dis atIndex:0];[r setVertexTexture:seen86 atIndex:1];
    [r setFragmentTexture:noise atIndex:0];[r setFragmentTexture:light atIndex:1];[r setFragmentTexture:dis atIndex:2];[r setFragmentTexture:seen86 atIndex:3];
    for(int k=0;k<5;k++)if(auto &b=omenBodies[k];b.size()){auto &f=omenForm[k];auto buf=[dev newBufferWithBytes:b.data() length:b.size()*sizeof(b[0]) options:MTLResourceStorageModeShared];[r setVertexBuffer:buf offset:0 atIndex:2];
        [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:f[3] indexType:MTLIndexTypeUInt32 indexBuffer:omenFaces indexBufferOffset:f[2]*4ul instanceCount:b.size() baseVertex:f[0] baseInstance:0];}
    if(omen104.whaleUp>0){
        [r setRenderPipelineState:beastPS];[r setVertexBuffer:beastNow offset:0 atIndex:1];[r setVertexBuffer:beastMesh offset:0 atIndex:2];[r setFragmentBuffer:beastNow offset:0 atIndex:1];[r setFragmentBuffer:motion offset:0 atIndex:2];
        [r setFragmentTexture:craft atIndex:4];[r setFragmentTexture:castMap atIndex:5];[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:beastCount indexType:MTLIndexTypeUInt32 indexBuffer:beastFaces indexBufferOffset:0];}
}
void drawOmenAir(id<MTLRenderCommandEncoder> r){
    if(duel||(omenJets.empty()&&omenSpout.empty()))return;[r setDepthStencilState:zread];[r setCullMode:MTLCullModeNone];[r setVertexBytes:&p length:sizeof(p) atIndex:0];
    for(auto &g:omenSpout){[r setRenderPipelineState:omenSpoutPS];[r setVertexBytes:g.data() length:32 atIndex:1];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:g.data() length:32 atIndex:1];[r setFragmentTexture:noise atIndex:0];[r setFragmentTexture:light atIndex:1];[r setFragmentTexture:skytex atIndex:2];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:2];}
    if(omenJets.size()){[r setRenderPipelineState:omenMistPS];[r setVertexBytes:omenJets.data() length:omenJets.size()*32 atIndex:1];[r setVertexTexture:light atIndex:0];[r setVertexTexture:dis atIndex:1];[r setVertexTexture:seen86 atIndex:2];[r setFragmentTexture:noise atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:omenJets.size()*220];}
}
