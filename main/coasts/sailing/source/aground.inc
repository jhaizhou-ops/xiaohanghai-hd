// 船碰岸，照原版（d1fd0、dd060 问 be800）：先算这一步走到哪，压着岸就不走，舵令改到左右最近一个走得通的方向；玩家、僚舰、敌船一样。
// 原版拿船那一格问，陆地外头再留 5/16 格；我们的船有长短，就拿整条船身问。画出来的岸比导航用的岸线往海里鼓，
// 97 座港量过，鼓得最远的 9.5（港 2 和 88 之间那一角），别处都不到 7（qa/岸/量.py），船身每一点都离导航岸线 11 以外，就进不了画面上的陆地。
// 近岸放开的那圈水（leeway.hpp）量的就是离画出来的岸、礁石多远，同样留 11。
// 岸线数据或城镇贴岸的画法改了，要重新量一遍。
static constexpr double Shore114=11;
// 离岸多远，连炮台一起算。炮台立在水里，伸出岸线二三十个单位。导航拿外接方框挡它（Ocean::wall），打起来要贴得更准，
// 照石脚的轮廓量，离墙 2.5 就等于离岸 Shore114
vector<int> walls114;                                       // 旗舰附近的炮台，每拍由 berths112 挑一遍
double wall114(passage::V q)const{
    double best=1e9;
    for(int id:walls114){
        const auto &b=batteries104[id];const auto d=passage::rel(q,b.at);if(d.dot(d)>90*90)continue;
        const auto &m=forts[fortOf[id].model];const double x=d.x*b.out.y-d.y*b.out.x,z=-d.dot(b.out);double near=1e18;bool in=false;
        for(int i=0,j=rimPoints-1;i<rimPoints;j=i++){
            const double ax=m.rim[j][0],az=m.rim[j][1],ex=m.rim[i][0]-ax,ez=m.rim[i][1]-az,px=x-ax,pz=z-az,t=clamp((px*ex+pz*ez)/max(1e-9,ex*ex+ez*ez),0.,1.),dx=px-ex*t,dz=pz-ez*t;near=min(near,dx*dx+dz*dz);
            if((az>z)!=(m.rim[i][1]>z)&&x<ex*(z-az)/(ez?ez:1e-9)+ax)in=!in;
        }
        best=min(best,(in?-1:1)*sqrt(near));
    }
    return best;
}
double sound114(passage::V q)const{const double d=nav.sea.coast(q,true);return walls114.empty()?d:min(d,wall114(q)+Shore114-2.5);}
struct Aground114 {passage::Hull lie;bool set=false;float order=0,hold=0,ease=0,still=0,pin=0;passage::V stood{1e9,0},nook{1e9,0},trap;double had=0,snug=0;vector<passage::Hull> path;} aground114[crowd97];      // 上一步停在哪；搁住以后改走的方向，还要照着走几秒；夹住以后还要退几秒
// 船身轮廓离岸最近的一点有多远。out 是从那一点往外的方向。两舷和中线逐点问：岸线数据在港口拼图边上很陡，不能拿中线减半宽来估
double beach114(const passage::Hull &h,passage::V *out=nullptr)const{
    const double mid=sound114(h.at),round=h.half+h.beam;if(!out&&mid>8*round+Shore114)return mid-round;      // 岸线数据最陡的地方一步降七倍，这么远才能不细问
    const int n=max(3,int(ceil(h.half/2.5)));double least=1e9;passage::V at;const passage::V side{-h.axis.y,h.axis.x};
    for(int i=-n;i<=n;i++){
        const double t=double(i)/n,w=h.beam*sqrt(max(0.,1-pow(fabs(t),5)));const auto mast=h.at+h.axis*(h.half*t);
        for(double s:{-1.,0.,1.}){if(s&&w<1e-6)continue;const auto q=mast+side*(w*s);const double d=sound114(q);if(d<least)least=d,at=q;}
    }
    if(out){const passage::V g{sound114(at+passage::V{2,0})-sound114(at-passage::V{2,0}),sound114(at+passage::V{0,2})-sound114(at-passage::V{0,2})};const double l=g.len();*out=l>1e-6?g*(1/l):passage::V{0,0};}
    return least;
}
// 左右各偏一点地找，第一个走得通的方向。返回画面里的朝向
float open114(const passage::Hull &lie,float yaw)const{
    for(double reach:{1.,.4})for(int i=1;i<=64;i++){
        const float a=yaw+(i&1?1:-1)*((i+1)/2)*float(M_PI)/32;auto q=lie;q.axis=passage::unit(nav.view-a);q.at=lie.at+q.axis*(lie.half*reach);
        if(beach114(q)>=Shore114+1)return a;
    }
    return yaw;
}
// 一条船这一步要从 was 到 to。转头扫到岸就顶开一点，顶不开就不转；再往前走，停在压上以前，斜着蹭上的顺着岸滑。
// keep 是还剩几成船速。返回 1 前头走不通，2 转不动，0 照走
int strand114(const passage::Hull &was,passage::Hull &to,float &keep)const{
    keep=1;
    if(beach114(to)>=Shore114)return 0;
    const double had=beach114(was),need=min(Shore114,had+1e-6);      // 开战时已经贴得更近的，只许往外走
    const auto fits=[&](const passage::Hull &h){return beach114(h)>=need;};
    auto now=to;now.at=was.at;const auto run=passage::rel(to.at,was.at);int stuck=0;
    for(int i=0;i<8&&!fits(now);i++){passage::V out;const double d=beach114(now,&out);now.at=now.at+out*(need-d+.05);}
    if(!fits(now)||passage::rel(now.at,was.at).len()>4)now=was,stuck=2;
    auto end=now;end.at=now.at+run;
    if(!fits(end)){
        double lo=0,hi=1;for(int i=0;i<5;i++){const double f=.5*(lo+hi);end.at=now.at+run*f;(fits(end)?lo:hi)=f;}
        now.at=now.at+run*lo;stuck|=1;keep=0;
        passage::V out;auto probe=now;probe.at=now.at+run*min(1.,hi-lo+.05);beach114(probe,&out);const double in=run.dot(out),far=run.len();
        if(far>1e-9&&in<0&&-in<.77*far){                               // 偏得不到五十度
            const auto along=run-out*in;double a=0,b=1;for(int i=0;i<5;i++){auto h=now;const double f=i?.5*(a+b):1;h.at=now.at+along*((1-lo)*f);if(fits(h)){a=f;if(!i)break;}else b=f;}
            now.at=now.at+along*((1-lo)*a);if(a>.1)keep=float(along.len()/far);
        }
    }else now=end;
    if(had<Shore114){passage::V out;beach114(now,&out);auto h=now;h.at=h.at+out*min(Shore114-had,24.*p.dt);const double here=beach114(now);if(beach114(h)>here)now=h;
        else{double best=here;auto to_=now;for(int i=0;i<16;i++){auto q=now;q.at=q.at+passage::unit(i*M_PI/8)*(24.*p.dt);if(const double r=beach114(q);r>best)best=r,to_=q;}now=to_;}}      // 陷在炮台角里，最近的墙不一定是出路      // 贴得太近的，慢慢让出来
    to=now;return stuck;
}
// 离得最近的停船和别的参战船还有多宽
double crowd114(int k,const passage::Hull &h)const{
    double g=tight112(h)-Clear112;
    for(int j=0;j<=count;j++)if(j!=k&&!(j&&(beast97(j)||fight->walled(j)))&&!(fight->lost[j]&&fight->wreck[j].sink>4)){const auto o=j?hull112(j,escorts[j-1].at,escorts[j-1].yaw):flag112();if(passage::rel(o.at,h.at).len()<h.half+o.half+6)g=min(g,passage::hullGap(h,o)-.5);}
    return g;
}
// 夹住了，前走不通、转也转不开：慢慢往更宽的地方挪；哪边都不更宽，就是扎进了死角，倒着退（退不了就往前蹭）。返回这一步该挪多少
passage::V ease114(int k,const passage::Hull &lie)const{
    const double had=min(Shore114,beach114(lie)),pace=14*p.dt/.82;
    const double berth=min(Clear112,tight112(lie));      // 眼下离停船、小船多近。被别的参战船贴着时最挤的是它，只看最挤的那头，会一路压到另一边的小船身上
    const auto room=[&](const passage::Hull &h){const double b=beach114(h);return b<had-.01||tight112(h)<berth-.01?-99.:min({b-Shore114,crowd114(k,h),5.});};      // 往岸里退、往停船身上挤，都不算
    const double now=room(lie);double best=now+.01;passage::V to{};
    for(int i=0;i<16;i++){auto h=lie;const auto u=passage::unit(i*M_PI/8);h.at=h.at+u*.6;if(const double r=room(h);r>best)best=r,to=u;}
    if(to.dot(to)>0)return to*pace;
    for(double way:{-1.,1.}){auto h=lie;h.at=h.at+h.axis*(way*.6);if(room(h)>=now-.05)return h.axis*(way*pace);}
    return {};
}
// 困在窄缝里，直着进退都不通：找一串挪法（顺船身一步、横一点、转一点），每一步都不碰岸不碰船，直到挪出十六个单位或者四面宽了。倒着存，末尾是第一步
vector<passage::Hull> wayout114(int k,const passage::Hull &lie)const{
    const double had=min(Shore114-.8,beach114(lie))-.01,snug=min(-.9,crowd114(k,lie))-.01;      // 挪的时候可以挤一点：岸上伸出来最远的房角 10.1，船和船还留着 0.7
    struct Step{passage::Hull h;int from;};vector<Step> all{{lie,-1}};set<array<int,3>> seen{{0,0,0}};vector<array<int,3>> cell{{0,0,0}};
    const passage::V side{-lie.axis.y,lie.axis.x};const double facing=lie.axis.angle();
    using Turn=pair<double,int>;priority_queue<Turn,vector<Turn>,greater<Turn>> next;next.push({0,0});
    for(int tried=0;!next.empty()&&tried<4000;){
        const int i=next.top().second;next.pop();
        for(int d=0;d<6;d++){
            auto c=cell[i];c[d/2]+=d&1?1:-1;if(abs(c[2])>26||!seen.insert(c).second)continue;
            auto h=lie;h.at=lie.at+lie.axis*c[0]+side*(.5*c[1]);h.axis=passage::unit(facing+.06*c[2]);tried++;
            const double b=beach114(h);if(b<had)continue;const double g=crowd114(k,h);if(g<snug)continue;
            all.push_back({h,i});cell.push_back(c);const double gone=hypot(c[0],.5*c[1]);
            if(gone>16||(gone>3&&b>Shore114+3&&g>3)){vector<passage::Hull> out;for(int j=int(all.size())-1;j>0;j=all[j].from)out.push_back(all[j].h);return out;}
            next.push({-gone-min(g,2.),int(all.size())-1});
        }
    }
    return {};
}
// 夹住了就先别往前顶，退开一会儿再说。lies 是这一步要去的地方，was 是上一步；way 是船速。返回还在不在退
bool wedge114(int k,const passage::Hull &was,passage::Hull &lies,bool touched,float way){
    auto &g=aground114[k];const float dt=p.dt/.82f;g.ease=max(0.f,g.ease-dt);
    if(fight->result||fight->lost[k]||fight->grappled102(k)||(k&&fight->idle102(k))){g.still=g.ease=g.pin=0;g.path.clear();return false;}      // 本来就该停着的
    // 想走却半秒没挪动，也算夹住：多半是被别的船顶着。挪没挪动，跟她照眼下船速该走多远比：拼刀时全场放慢、刚起步、笨船，本来就走得少，不能拿死数量，
    // 不然一判夹住船速就清零，再起步又判夹住，整场趴着不动
    const double run=touched?6:way*sea97*hurry112;      // 一秒该走多远。碰着岸、碰着停船的照旧拿死数量
    if(passage::rel(lies.at,g.stood).len()>min(1.2,.2*run)||(!touched&&way<.5f)){g.stood=lies.at;g.still=0;}else g.still+=dt;
    if(passage::rel(lies.at,g.nook).len()>min(6.,1.2*run)||(!touched&&way<.5f&&g.ease<=0)){g.nook=lies.at;g.pin=0;}else g.pin+=dt;
    if(g.pin>3&&g.path.empty()){g.path=wayout114(k,was);g.trap=was.at;g.pin=0;g.had=min(Shore114-.8,beach114(was))-.05;g.snug=min(-.9,crowd114(k,was))-.05;}      // 挪的时候最多挤到多紧，从出发时算，不能一步比一步紧
    if(!g.path.empty()){
        const auto &to=g.path.back();auto h=was;const auto run=passage::rel(to.at,was.at);const double far=run.len(),turn=remainder(to.axis.angle()-was.axis.angle(),2*M_PI);
        const double f=min(1.,dt/max(1e-6,max(far/14,fabs(turn)/.8)));h.at=was.at+run*f;h.axis=passage::unit(was.axis.angle()+turn*f);
        if(beach114(h)>=g.had&&crowd114(k,h)>=g.snug){lies=h;if(f>=1)g.path.pop_back();
            if(g.path.empty()){const auto off=passage::rel(h.at,g.trap);g.order=open114(h,float(nav.view-off.angle()));g.hold=6;}      // 出来了，先往外开一段，别照直又钻回去
            return true;}
        g.path.clear();                                                // 别的船挪过来挡了，重新找
    }
    if(g.ease<=0&&((touched&&beach114(lies)<Shore114+.5&&tight112(lies)<Clear112+.4)||g.still>.5f)){if(moorLog)fprintf(stderr,"WEDGE114 %.4f %d way=%.2f hurry=%.3f touched=%d still=%.2f beach=%.1f crowd=%.1f\n",fight->clock,k,way,hurry112,int(touched),g.still,beach114(lies),crowd114(k,lies));g.ease=g.still>.5f?.7f:.35f;g.still=0;}
    if(g.ease<=0)return false;
    auto to=lies;to.at=was.at;const auto by=ease114(k,to);if(by.dot(by)<=0){g.ease=0;return false;}
    to.at=to.at+by;if(beach114(to)<min(Shore114,beach114(was))-.01)return false;
    lies=to;return true;
}
// 僚舰和敌船：at、yaw 是这一拍算出来的，不行就改
bool ground114(int k,simd_float2 &at,float &yaw,float &headway){
    auto &g=aground114[k];auto to=hull112(k,at,yaw);
    if(!g.set||passage::rel(to.at,g.lie.at).len()>200){
        // 头一拍：开局摆好以后又被别的船挤过，再核一次
        if(placed112()&&beach114(to)<Shore114){const auto e=passage::seaEye(passage::rel(vacant112(to,k),to.at)*(1/sea97),nav.view);at+=simd_float2{float(e.x),float(e.y)};to=hull112(k,at,yaw);}
        g.lie=to;g.set=true;g.hold=0;}
    g.lie.half=to.half;g.lie.beam=to.beam;const auto wish=to;float keep;const int hit=strand114(g.lie,to,keep);
    if(!clear112(to,0)&&clear112(g.lie,0)&&beach114(g.lie)>=min(Shore114,beach114(to)))to=g.lie;      // 躲岸不能躲到停船身上，那就原地不动。走不通的（hit）、转头时船尾扫到岸被顶开一点的，都算
    const bool eased=wedge114(k,g.lie,to,hit||snag112[k],headway);if(eased)headway=0,snag112[k]=true;
    {
        const auto e=passage::seaEye(passage::rel(to.at,wish.at)*(1/sea97),nav.view);at+=simd_float2{float(e.x),float(e.y)};
        const float swung=float(remainder(to.axis.angle()-wish.axis.angle(),2*M_PI));yaw-=swung;
    }
    if(hit){
        headway*=keep;snag112[k]=true;
        if(g.hold<=0){g.order=open114(to,yaw);g.hold=2.5f;}
    }
    g.lie=to;return hit;
}
// 一座港里立着的东西（房块、民居、栈桥木作、炮台）的脚印和顶高（连屋顶），按海图坐标逐点给出来。kind：0 房块 1 民居 2 木作 3 炮台
// high：山上的房子也要（贴岸的只看低处）。货摊那类的墙高在表里一律写 60，是占位，实际一人来高
static float tall122(const Parcel &b){return (b.palette.w&0x340000u)==0x340000u?2.5f:b.body.y+max(0.f,b.body.z);}
template<class F> void footing114(int id,F &&put,bool high=false)const{
    const auto &site=plans[id];const passage::V road=nav.sea.ports[id].road;const double bx=site.bank.x,by=site.bank.y;
    const auto lay=[&](double x,double z){return road+passage::V{x*bx+z*by,x*by-z*bx};};
    const auto block=[&](const Parcel &b,int kind){
        const float foot=b.body.x,top=foot+b.body.y;if(top<.2f||(foot>9&&!high))return;
        const float c=cosf(b.body.w),s=sinf(b.body.w),w=.5f*fabsf(b.size.z),d=.5f*fabsf(b.size.w);const int n=max(1,int(ceilf(w/.8f))),m=max(1,int(ceilf(d/.8f)));
        for(int i=-n;i<=n;i++)for(int j=-m;j<=m;j++){if(abs(i)!=n&&abs(j)!=m&&((i+j)&1))continue;const float x=w*i/n,z=d*j/m;put(lay(b.size.x+c*x-s*z,b.size.y+s*x+c*z),kind,foot+tall122(b));}
    };
    if(frontage){auto *all=static_cast<const Parcel*>(frontage.contents);for(unsigned k=0;k<unsigned(site.span.y);k++)block(all[unsigned(site.span.x)+k],0);}
    if(homeRows){auto *all=static_cast<const Parcel*>(homeRows.contents);for(unsigned k=0;k<homeSpan[id].count;k++)block(all[homeSpan[id].first+k],1);}
    if(strandVertices&&strandRanges[id].w){
        struct Point {float at[3];unsigned char rest[20];};static_assert(sizeof(Point)==32);
        auto *v=static_cast<const Point*>(strandVertices.contents)+strandBases[id];auto *t=static_cast<const uint16_t*>(strandIndices.contents)+strandRanges[id].x;
        const unsigned a=strandRanges[id].z,b=strandRanges[id].w;      // 最细那一档
        for(unsigned k=a;k+2<b;k+=3){
            const float *q[3]={v[t[k]].at,v[t[k+1]].at,v[t[k+2]].at};const float top=max({q[0][1],q[1][1],q[2][1]});if(top<.2f||min({q[0][1],q[1][1],q[2][1]})>9)continue;
            const float far=max({hypotf(q[0][0]-q[1][0],q[0][2]-q[1][2]),hypotf(q[1][0]-q[2][0],q[1][2]-q[2][2]),hypotf(q[2][0]-q[0][0],q[2][2]-q[0][2])});const int n=max(1,int(ceilf(far/1.2f)));
            for(int i=0;i<=n;i++)for(int j=0;j<=n-i;j++){const float u=float(i)/n,w=float(j)/n,r=1-u-w;put(lay(q[0][0]*u+q[1][0]*w+q[2][0]*r,q[0][2]*u+q[1][2]*w+q[2][2]*r),2,top);}
        }
    }
    if(id<97&&batteries104[id].stands){
        const auto &b=batteries104[id];const auto &m=forts[fortOf[id].model];const passage::V along{b.out.y,-b.out.x};
        for(int i=0;i<rimPoints;i++){const auto &p0=m.rim[i],&p1=m.rim[(i+1)%rimPoints];for(int j=0;j<6;j++)for(double k:{1.,.6,.2}){const double x=(p0[0]+(p1[0]-p0[0])*j/6)*k,z=(p0[1]+(p1[1]-p0[1])*j/6)*k;put(b.at+along*x-b.out*z,3,6.f);}}
    }
}
void surveyFooting114()const{                                          // BUILT_LOG：97 港各量一遍，立着的东西离导航岸线往外多远
    static const char *const kinds[]={"房块","民居","木作","炮台"};
    for(int id=0;id<97;id++){double most[4]={-99,-99,-99,-99};int out[4]{},all[4]{};footing114(id,[&](passage::V q,int k,float){const double d=nav.sea.shore(q);most[k]=max(most[k],d);out[k]+=d>6;all[k]++;});
        for(int k=0;k<4;k++)if(all[k])fprintf(stderr,"BUILT114 %d %s 共%d 离岸最远 %.1f 超过6的 %d\n",id,kinds[k],all[k],most[k],out[k]);}
}
