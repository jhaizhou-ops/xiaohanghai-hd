// 俘来的船拖回家（交接/交付/拖船.md）：海面上跟在船队最后头，帆收着、没有人，让前一条拿缆绳拖着。
// 规矩全是原程序的，海面只照账本画：账本说拖着几条（CoreBooks.tow）就跟几条，进了船坞、丢了，账上没了海面也就没了。不进船队，不开炮，不算水手，也不拖慢谁。
// 座位在 trail97 往后的专座：不占僚舰、敌船的座。走位见 tow.hpp：最后一条走到哪，缆拽到哪；不进僚舰那套队形，谁也不等她。
vector<RulesShip> tow104;int towAll104=0;                    // 账本说的；画得下的前几条，和一共几条
// 海面上最多画几条，只在这儿改。战报那句“跟在船队后头”也看它（encounter.inc 带过去）
#if TARGET_OS_IPHONE || defined(__ANDROID__)
static constexpr int TowShown104=1;                         // 手机画一条。省着画以后，一条小旗舰拖 15 型，测试手机 上 2.43 瓦，不拖 2.36（2026-12-28）
#else
static constexpr int TowShown104=Tows104;
#endif
void owe104(const CoreBooks &b){towAll104=b.nTows;tow104.assign(b.tow,b.tow+min(TowShown104,min(b.nTows,int(size(b.tow)))));}
// 账上只有剩下的耐久，没有伤在哪：缺多少就在两舷留几处弹孔，照船号挑地方，回回都一样
static Duel::Scars98 worn104(const RulesShip &s){
    Duel::Scars98 w;const float lost=clamp(1-float(s.hp)/max(1,s.hpMax),0.f,1.f);w.any=true;w.hp.hull=100*(1-lost);unsigned dice=unsigned(s.id)*2654435761u+977u;auto cast=[&]{dice=dice*1664525u+1013904223u;return float(dice>>16)/65536;};
    for(int i=0,n=int(lroundf(15*lost));i<n;i++){const float side=i&1?-1.f:1.f;w.wreck.open54({-9.5f+18*cast(),1.5f+1.9f*cast(),side*4},side,cast()<.3f?2:1,.55f+.55f*cast());}
    return w;
}
// 座位照账本坐满。船伤：刚打完的认战场上那身伤（parted97 先摆好了），别的只有账上的耐久
void haul104(){
    if(static const char *const drill=getenv("TOW104");drill&&tow104.empty())for(const char *c=drill;*c&&int(tow104.size())<Tows104;){      // 出图用：TOW104=船型:耐久几成:船壳[,…]
        int code=0,hp=60,shell=0;sscanf(c,"%d:%d:%d",&code,&hp,&shell);RulesShip s{};s.id=900+int(tow104.size());s.type=code;s.hpMax=100;s.hp=hp;s.gun=-1;s.figure=13;s.flags=shellBits(shell);if(shell)s.gun=1;tow104.push_back(s);towAll104++;while(*c&&*c++!=',');}
    const int want=int(tow104.size());
    for(int i=0;i<want;i++){
        const auto &s=tow104[i];const int j=trail97+i,k=j+1;const unsigned h=Chart::slot[s.type];
        auto &f=fits103[k];f={};f.gun=s.gun;f.banks=s.banks;f.flags=s.flags;f.figure=s.figure;copy_n(s.mast,3,f.mast);f.need=s.need;f.cap=s.cap;f.stout=s.hpMax;      // refit103 会整排抹掉，每回都填
        if(i<tows104&&towId104[i]==s.id&&roll97[j]==unsigned(s.type))continue;
        const bool known=towId104[i]==-1&&i<tows104&&roll97[j]==unsigned(s.type);                       // 刚打完摆上的，账上才来号
        if(!known){roll97[j]=s.type;wounds98[k]=Duel::Scars98{};if(s.hp<s.hpMax)wounds98[k]=worn104(s);joined97|=1u<<j;tugs104[i].laid=false;}
        dress98(k,s.type,false);muster.sailors[k][h]=0;towId104[i]=s.id;
    }
    tows104=want;
}
int towId104[Tows104]={-1,-1};
// 一仗打完：旗舰没了或者脱离，拖着的全丢；打赢了，战报上写“拖走”的那几条带着战场上那身伤跟上来。from：她在战场上是第几条，-1 是原先就拖着的
int from104[Tows104]={-1,-1};
void prizes104(const Parting97 &q,int mine,int all){
    if(q.result!=1){tow104.clear();tows104=towAll104=0;return;}
    for(int i=0;i<Tows104;i++)from104[i]=-1;
    for(int k=1,n=0;k<all;k++)if(k==1||k>=2+mine){if(!(towed>>n++&1))continue;towAll104++;if(tows104>=TowShown104)continue;
        const int i=tows104++,j=trail97+i;const auto &s=q.ship[k];from104[i]=k;towId104[i]=-1;roll97[j]=k==1?roll97[mine]:roll97[k-1];joined97|=1u<<j;
        RulesShip r{};r.id=-1;r.type=int(roll97[j]);r.hpMax=max(1,s.full);r.hp=max(1,s.left);const auto &f=kit111[k==1?mine+1:k].fit;r.gun=f.gun;r.banks=f.banks;r.flags=f.flags;r.figure=f.figure;copy_n(f.mast,3,r.mast);r.need=f.need;r.cap=f.cap;tow104.push_back(r);
        wounds98[j+1]=s.scars;wounds98[j+1].men=0;dress98(j+1,roll97[j],false);muster.sailors[j+1][Chart::slot[roll97[j]]]=0;}
}
// 她打完躺在哪儿，缆从那儿收回来；原先就拖着的没进战场，重新摆在队尾
void cast104(const Parting97 &q,simd_float2 track,simd_float2 f,simd_float2 r){
    for(int i=0;i<tows104;i++){auto &g=tugs104[i];g.laid=g.loose=false;if(const int k=from104[i];k>0){const auto &s=q.ship[k];g.h.at=chart97(track+f*s.ahead+r*s.abeam);g.h.yaw=nav.course-s.turn;g.loose=nav.sea.distance(g.h.at)>=9;}}
}
// 每一拍：前头那条走到哪，拽到哪
void tug104(float dt){
    if(!tows104)return;vector<passage::Hull> all{passage::Column::hull(nav.pos,nav.course,passage::GiveWay::flagHalf)};for(auto &h:line97.line)all.push_back(passage::Column::hull(h.at,h.yaw,h.half));
    for(auto &o:giveWay.moored)if(!o.id&&passage::rel(o.hull.at,nav.pos).len()<400)all.push_back(o.hull);
    const passage::Column::Hand *lead=line97.line.empty()?nullptr:&line97.line.back();
    for(int i=0;i<tows104;i++){
        auto &g=tugs104[i];g.h.half=half97(trail97+i);const passage::V at=lead?lead->at:nav.pos;const double yaw=lead?lead->yaw:nav.course,half=lead?lead->half:passage::GiveWay::flagHalf;
        if(static const bool tell=getenv("NAV_LOG");tell&&g.loose&&!i){      // 刚打完各船躺在哪儿：qa/拖船/归队.cpp 拿它重演这一局
            fprintf(stderr,"LIES104 %.2f %.2f %.4f %.3f %.4f %d %.3f | %.2f %.2f %.4f %.2f",nav.pos.x,nav.pos.y,nav.course,nav.speed,nav.order,nav.gear,nav.sail,g.h.at.x,g.h.at.y,g.h.yaw,g.h.half);for(auto &h:line97.line)fprintf(stderr," | %.2f %.2f %.4f %.2f %d",h.at.x,h.at.y,h.yaw,h.half,h.seat);fputc('\n',stderr);}
        if(g.loose){g.loose=false;g.pick(nav.sea,g.h.at,g.h.yaw,at,yaw,half,all);}
        double x=line97.s;bool on=line97.laid()&&!line97.pivot;for(auto &h:line97.line)on&=!h.cast&&h.x>=h.join;const bool ready=on;if(on){if(!line97.line.empty())x=line97.line.back().x;double last=line97.line.empty()?passage::GiveWay::flagHalf:line97.line.back().half;for(int k=0;k<=i;k++)x-=passage::Column::room(last,tugs104[k].h.half),last=tugs104[k].h.half;on=x>line97.trail.front().s;}
        passage::Column::Mark m;if(on)m=line97.read(x);g.yield(nav.sea,all,line97.fairway(),dt*nav.haste);g.drag(nav.sea,at,yaw,half,all,on?&m:nullptr,dt,nav.haste,i?100+i:line97.line.empty()?-1:line97.line.back().seat,ready);
        all.push_back(passage::Column::hull(g.h.at,g.h.yaw,g.h.half));lead=&g.h;
        if(nav.berthed||nav.swing)nav.lies.push_back({g.h.at,g.h.yaw,g.h.half});
        static const bool told=getenv("LINE_LOG")||getenv("NAV_LOG");if(told&&p.frame%60==0)fprintf(stderr,"TUG104 %d 型 %u 离前船 %.0f 该 %.0f 离岸 %.1f 离别的船 %.1f 倍率 %.0f 靠港 %d\n",i,roll97[trail97+i],passage::rel(g.h.at,at).len(),passage::Column::room(half,g.h.half),passage::Tow::dry(nav.sea,g.h.at,g.h.yaw,g.h.half),passage::Tow::beside(all.back(),{all.begin(),all.end()-1}),nav.haste,int(nav.berthed));
        if(told&&!i&&p.frame%60==0){fprintf(stderr,"TEAM104 归队 %d 躺 %d 缆 %.0f",int(line97.muster.on),int(g.adrift),g.rope);for(auto &h:line97.line)fprintf(stderr," | %d 型%d 远 %.0f 快 %.1f 歇 %.0f",h.seat,h.cast,passage::rel(h.at,nav.pos).len(),h.way,h.idle);fputc('\n',stderr);}      // 僚舰各在哪一步：型 0 在走、4 原地等
    }
}
// 缆绳：前一条的船尾到她的船头
PS ropePS104=nil;                                            // 和浮标一起建（buoy.inc），准备页才备得到
void drawRopes104(id<MTLRenderCommandEncoder> r){
    if(duel||!tows104)return;const Params *ahead=&p;Buf stern=motion;double half=passage::GiveWay::flagHalf;if(!line97.line.empty()){const auto &h=line97.line.back();ahead=&escorts[h.seat].view;stern=escorts[h.seat].body;half=h.half;}
    for(int i=0;i<tows104;i++){
        const int j=trail97+i;const auto &v=escorts[j].view;const double mine=tugs104[i].h.half;const float nominal=float(passage::Column::room(half,mine)/sea97)*p.scale;
        if(v.frame>2&&escorts[j].body&&stern&&min(v.focus.y,ahead->focus.y)>12){
            struct{simd_float2 size;simd_uint2 hull;float rest,wide;simd_float2 spare;}q={{ahead->scale,v.scale},{unsigned(ahead->hull),unsigned(v.hull)},1.03f*(nominal-13.4f*(ahead->scale+v.scale)),.11f*p.scale,{}};
            [r setRenderPipelineState:ropePS104];[r setDepthStencilState:ztest];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:stern offset:0 atIndex:1];[r setVertexBuffer:escorts[j].body offset:0 atIndex:2];
            [r setVertexBytes:&q length:sizeof q atIndex:3];[r setVertexTexture:light atIndex:0];[r setFragmentTexture:skytex atIndex:2];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:82];
        }
        ahead=&v;stern=escorts[j].body;half=mine;
    }
}
