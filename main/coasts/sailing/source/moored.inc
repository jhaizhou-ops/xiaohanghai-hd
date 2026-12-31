// 停着的船、港里走动的船都是实的：我们、敌船、友军都提前绕开，真挤上了就被挡住滑开，航行和打仗一个走法。
// 外框照 giveway.hpp 的 Hull 量，单位是海图的；旗舰那么大的船半长 13、半宽 4，别的船按大小缩放。
struct Moored112 {passage::Hull hull;passage::V way;int id;};
vector<Moored112> moored112;                                // 旗舰附近的，每拍重排一次
passage::V stood112{1e9,0};                                 // 上一拍在哪，挪得太远就是换了地方
// 玩家捏的船照图纸量，不照底船。每一条对旗舰是几倍长；最大当 3.2 倍算，和旧船里最大对最小的一样，再大窄海峡过不去
double long112(int k)const{const Params &v=k?escorts[k-1].view:p;return min(3.2,double(metresOf(k?hullAt97(k-1):unsigned(caravel),fameOf(v)))/metresOf(unsigned(caravel),fameOf(p)));}
bool made112(int k)const{return ownShell(int(fameOf(k?escorts[k-1].view:p)))||ownShell(int(fameOf(p)));}
// 半宽，旗舰那么长的船算。最宽到桨帆船连桨那么宽
double wide112(int k,unsigned h)const{const unsigned f=fameOf(k?escorts[k-1].view:p);return ownShell(int(f))?clamp(double(ownBroad(int(f)))*passage::GiveWay::flagHalf/17.5,3.,1.9*passage::GiveWay::flagBeam):passage::GiveWay::flagBeam*(Chart::oared(h)?1.9:1.);}
passage::Hull hull112(int k,simd_float2 at,float yaw)const{        // k 0 是旗舰；桨帆船连桨一起算，桨从两舷各伸出将近一个船身宽
    const unsigned h=k?hullAt97(k-1):unsigned(caravel);if(made112(k)){const double size=long112(k);return {chart97(at),passage::unit(nav.view-yaw),passage::GiveWay::flagHalf*size,wide112(k,h)*size};}
    const float size=unit(h)/unit(caravel);
    return {chart97(at),passage::unit(nav.view-yaw),passage::GiveWay::flagHalf*size,passage::GiveWay::flagBeam*size*(Chart::oared(h)?1.9:1.)};
}
passage::Hull flag112()const{auto h=hull112(0,track,0);h.at=nav.pos;h.axis=passage::unit(nav.course);return h;}
void berths112(){
    moored112.clear();walls114.clear();for(int i=0;i<97;i++)if(batteries104[i].stands&&passage::rel(batteries104[i].at,nav.pos).len()<3000)walls114.push_back(i);      // 僚舰会散开很远
    if(nav.lastGap>1200&&!giveWay.moored.size())return;
    const double t=trafficClock();
    for(const auto &b:giveWay.moored){
        Moored112 o{b.hull,{},b.id};
        if(b.id){o.hull=giveWay.hull(b.id,t);}
        if(passage::rel(o.hull.at,nav.pos).len()>=900)continue;
        if(b.id)o.way=passage::rel(o.hull.at,giveWay.hull(b.id,t-.25).at)*4;
        moored112.push_back(o);
    }
}
static constexpr double Clear112=1.6;                        // 贴得最近也留这么宽：斜桅、舵、橹伸在外框之外
// 挤上了：退到船舷外头，at 是该挪多少。返回顶着的那一面有多正，0 是没碰上
double shove112(passage::Hull me,passage::V &at)const{
    const auto was=me.at;const auto bow=me.axis;double square=0;at={};
    for(int i=0;i<4;i++){
        bool touched=false;
        for(const auto &o:moored112){
            if(passage::rel(o.hull.at,me.at).len()>me.half+o.hull.half+4)continue;      // 粗筛要比 Clear112 宽：从前只宽 1，船头对着船尾时一拍算挤上、一拍算没挤上，来回弹
            passage::V n;const double g=passage::hullGap(me,o.hull,&n);if(g>=Clear112)continue;
            if(n.dot(n)<.5){const passage::V side{-o.hull.axis.y,o.hull.axis.x};n=side*(passage::rel(o.hull.at,me.at).dot(side)<0?-1:1);}
            me.at=me.at-n*(Clear112-g);square=max(square,n.dot(bow));touched=true;
        }
        if(!touched)break;
    }
    at=passage::rel(me.at,was);return square;
}
bool clear112(const passage::Hull &me,double room)const{
    for(const auto &o:moored112)for(double ahead=0;ahead<=(o.id?6:0);ahead+=1.5){                   // 走着的船连它前头几秒也留出来
        auto h=o.hull;h.at=h.at+o.way*ahead;if(passage::rel(h.at,me.at).len()<me.half+h.half+room&&passage::hullGap(me,h)<room)return false;
    }
    return true;
}
double tight112(const passage::Hull &me)const{double g=1e9;for(const auto &o:moored112)if(passage::rel(o.hull.at,me.at).len()<me.half+o.hull.half+4)g=min(g,passage::hullGap(me,o.hull));return g;}
// 这一片海里的位置是不是新摆的：开战摆船算，从航行接过来的不算
bool placed112()const{return !met97;}
// 露面的地方正压着别人：就近找一处空的，离岸也要够
passage::V vacant112(passage::Hull me,int k=0)const{
    const bool dry=duel&&(placed112()||sound114(me.at)<passage::keel);      // 开战摆船连岸一起让；从航行接过来的不挪，照着画面慢慢让开，见 strand114。中心都在岸里、炮台里的除外
    // 前头摆好的几条船也别压着
    const auto open=[&](const passage::Hull &h){if(!dry)return k||duel||nav.sea.distance(h.at,true)>=passage::keel;if(beach114(h)<Shore114)return false;for(int j=0;j<k;j++)if(passage::hullGap(h,j?hull112(j,escorts[j-1].at,escorts[j-1].yaw):flag112())<2)return false;return true;};
    if(clear112(me,2)&&open(me))return me.at;
    const auto from=me.at;
    for(const bool roomy:{true,false})for(double deep:{10.,4.})for(double r=3;r<(dry?420:240);r+=3)for(int i=0,n=max(8,int(r/2));i<n;i++){       // 狭水道里六条船摆不开，就先保证不压岸、不压停船
        me.at=from+passage::unit(i*2*M_PI/n)*r;if(nav.sea.distance(me.at,true)>passage::keel+deep&&clear112(me,3)&&(roomy?open(me):!dry||beach114(me)>=Shore114))return me.at;}
    return from;
}
// 玩家亲手掌着舵：谁也不替 TA 改航向。前头有停船、有岸，挡住了就贴着滑，正顶着就停在那儿，往哪边走由玩家推舵（内测 某位玩家“港口经常自动掉头冲出去脱战”：
// 从前绕停船、碰岸都会替旗舰另挑一个去向，湾里走得通的往往朝外，五十局里十二局自己转过九十度）。点了敌船由程序带着打的、自动打的、僚舰、敌船照旧
bool byHand112()const{return duel&&!showDemo&&!fight->assist&&fight->prey129<0;}
// 前头几秒会不会挤上：照她掉头的快慢把几个去向各走一遍，挑最省事又走得通的。
struct Detour112 {float turn=0;int wait=0;} detour112[crowd97];
// coast：连岸一起绕（自己走的船）；玩家亲自掌舵时不走这儿，见 byHand112
simd_float2 skirt112(int k,simd_float2 at,simd_float2 go,float yaw,float way,bool coast=false){
    auto &d=detour112[k];const float pace=simd_length(go);
    coast=coast&&sound114(chart97(at))<max(way,4.f)*sea97*7.2+140;
    if((moored112.empty()&&!coast)||pace<.05f){d={};return go;}
    if(--d.wait<=0){
        d.wait=hurry112>2?2:6;const auto me=hull112(k,at,yaw);const double run=max(way,4.f)*sea97;
        const Moored112 *near[24];int n=0;for(const auto &o:moored112)if(n<24&&passage::rel(o.hull.at,me.at).len()<me.half+o.hull.half+4+7.2*(run+o.way.len()/hurry112))near[n++]=&o;
        const float want=atan2f(go.y,go.x),swing=duel?min(1.f,fight->swing112(k)*.6f):.2f;
        auto cost=[&](float turn,float limit){
            float sum=.5f*fabsf(turn)+.3f*fabsf(turn-d.turn),a=yaw;auto q=me;
            for(int i=1;i<=12&&sum<limit;i++){
                a+=clamp(remainderf(want+turn-a,2*float(M_PI)),-swing,swing);q.axis=passage::unit(nav.view-a);q.at=q.at+q.axis*(run*.6);
                double tight=1e9;for(int j=0;j<n;j++){auto h=near[j]->hull;h.at=h.at+near[j]->way*(.6*i/hurry112);if(passage::rel(h.at,q.at).len()<q.half+h.half+3.5)tight=min(tight,passage::hullGap(q,h));}
                if(tight<3.5)sum+=float(3.5-tight)*(1.6f-.1f*i);
                if(coast){if(const double room=beach114(q)-Shore114;room<4)sum+=float(min(4-room,14.))*(1.2f-.07f*i);}
                else if(i%3==0)if(const double shore=nav.sea.distance(q.at,true);shore<passage::keel+6)sum+=float(passage::keel+6-shore)*.4f;
            }
            return sum;
        };
        if(!n&&!coast)d.turn=0;
        else{
            float best=cost(0,1e9f),pick=0;
            if(best>.001f+.3f*fabsf(d.turn))for(int i=1;i<=10;i++)for(float s:{-.24f,.24f})if(const float c=cost(i*s,best);c<best)best=c,pick=i*s;
            d.turn=pick;
        }
    }
    if(!d.turn)return go;
    const float c=cosf(d.turn),s=sinf(d.turn);return {go.x*c-go.y*s,go.x*s+go.y*c};
}
// 一条船这一拍要到 at：先让开停船。snag 记下顶住了，好让她原地把船头掉开；每拍先由走船的地方清掉
bool snag112[crowd97]{};
bool part112(int k,simd_float2 &at,float yaw,float &headway){
    if(moored112.empty())return false;
    passage::V by;const double square=shove112(hull112(k,at,yaw),by);if(by.dot(by)<=0)return false;
    auto e=passage::seaEye(by*(1/sea97),nav.view);at+=simd_float2{float(e.x),float(e.y)};
    if(square>.25){headway*=expf(-3.f*float(square)*p.dt/.82f*hurry112);snag112[k]=true;}
    return true;
}
// 别的船也要港里的船让路：僚舰、敌船、友军，都是眼下的位置和速度
vector<passage::GiveWay::Guest> guests112()const{
    vector<passage::GiveWay::Guest> v;
    for(int k=1;k<=count;k++){
        if(duel&&(beast97(k)||fight->walled(k)||(fight->lost[k]&&fight->wreck[k].sink>4)))continue;
        const auto &s=escorts[k-1];const auto w=passage::seaEye(passage::V{s.velocity.x,s.velocity.y}*(sea97*hurry112),nav.view);
        v.push_back({hull112(k,s.at,s.yaw),w});
    }
    return v;
}
void settle112(int k){
    auto &s=escorts[k-1];if((moored112.empty()&&nav.lastGap>1200)||beast97(k)||(duel&&fight->walled(k)))return;
    auto me=hull112(k,s.at,s.yaw);const auto e=passage::seaEye(passage::rel(vacant112(me,k),me.at)*(1/sea97),nav.view);s.at+=simd_float2{float(e.x),float(e.y)};
}
// 走这一拍之前：看清周围。换了地方（开局、打完仗、出城）先看脚下，压着别人就挪开
void lookRound112(bool fresh){
    if(fresh||passage::rel(nav.pos,stood112).len()>60){
        gaveWay=~0u;lookOut();berths112();for(auto &d:detour112)d={};
        static const bool sweeping=getenv("LAND_SWEEP");                // 量地（main/qa/空气墙）：钉在哪儿就在哪儿量
        if(!nav.berthed&&!sweeping){nav.pos=vacant112(flag112());nav.lastGap=nav.sea.distance(nav.pos,true);}
    }
    stood112=nav.pos;
}
// 港里的船在两片海里走的是同一趟：让到一半的，换了海接着让
struct Hand112 {std::mutex lock;passage::GiveWay::Memory memory;};
static Hand112& hand112(){static Hand112 h;return h;}
void hush112()const{auto &h=hand112();std::lock_guard<std::mutex> g(h.lock);h.memory=giveWay.remember();}
void recall112(){auto &h=hand112();std::lock_guard<std::mutex> g(h.lock);giveWay.recall(h.memory);}
bool moorLog=getenv("MOOR_LOG")!=nullptr;
// 把导航岸线和船身轮廓落到画面上，好叠在截图上看尺子对不对。GLASS_LOG=文件:时刻
void glass114(float t)const{
    static const char *const at=getenv("GLASS_LOG");static bool done=false;if(!at||done||t<atof(strrchr(at,':')+1))return;done=true;
    FILE *f=fopen(string(at,strrchr(at,':')-at).c_str(),"w");if(!f)return;
    const auto put=[&](char kind,passage::V q,double v){const auto d=passage::rel(q,nav.pos)*(1/sea97);const auto e=passage::seaEye(d,nav.view);const auto xz=p.focus+simd_float2{float(e.x),float(e.y)}*p.scale;if(xz.y<8)return;const auto g=onGlass(xz,-p.eye);if(g.x<-.1||g.x>1.1||g.y<-.1||g.y>1.1)return;fprintf(f,"%c %.4f %.4f %.2f %.2f %.2f\n",kind,g.x,g.y,v,q.x,q.y);};
    for(int y=-260;y<=260;y++)for(int x=-260;x<=260;x++){const passage::V q=nav.pos+passage::V{x*1.5,y*1.5};put('d',q,nav.sea.distance(q,true));}
    for(int k=0;k<=count;k++){if(k&&beast97(k))continue;const auto h=k?hull112(k,escorts[k-1].at,escorts[k-1].yaw):flag112();for(int i=0;i<80;i++){const double a=i*M_PI/40,c=cos(a),s=sin(a);put('0'+k,h.at+h.axis*(h.half*c)+passage::V{-h.axis.y,h.axis.x}*(h.beam*(s<0?-1:1)*sqrt(max(0.,1-pow(fabs(c),5)))),beach114(h));}}
    fclose(f);
}
// 查船有没有上岸：不看岸线数据，看画出来的。岸、码头、房子、炮台单画一遍取深度，水面单画一遍取深度，岸比水近的像素就是看得见的陆地。
// MASK114=目录:隔几秒，每次存一份两张深度和各船水线轮廓在画面上的位置。要配 NO_MSAA=1。玩的时候不跑
bool bare114=false;
template<class F> void dry114(id<MTLCommandBuffer> cb,MTLRenderPassDescriptor *like,F &&flood){
    static const char *const at=getenv("MASK114");static int took=0;if(!at||samples>1||p.frame<46||fight->clock<took*atof(strrchr(at,':')+1))return;
    const string name=string(at,strrchr(at,':')-at)+"/"+to_string(took++);
    static Tex paint,z;if(!paint||int(paint.width)!=W){paint=make(W,H,MTLPixelFormatBGRA8Unorm);z=make(W,H,MTLPixelFormatDepth32Float);}
    const size_t row=size_t(W)*4;Buf keep=[dev newBufferWithLength:row*H*2 options:MTLResourceStorageModeShared];
    for(int k=0;k<2;k++){
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];pass.colorAttachments[0].texture=paint;pass.colorAttachments[0].loadAction=MTLLoadActionClear;pass.colorAttachments[0].storeAction=MTLStoreActionDontCare;
        pass.depthAttachment.texture=z;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.clearDepth=like.depthAttachment.clearDepth;pass.depthAttachment.storeAction=MTLStoreActionStore;
        auto r=[cb renderCommandEncoderWithDescriptor:pass];
        if(k)flood(r);else{
            [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBytes:&omenSea length:sizeof(omenSea) atIndex:13];[r setFragmentBytes:&omenSea length:sizeof(omenSea) atIndex:13];[r setFragmentTexture:skytex atIndex:0];
            bare114=true;shoreline(r);drawOpposite(r);drawCape(r,land);bare114=false;
        }
        [r endEncoding];
        auto b=[cb blitCommandEncoder];[b copyFromTexture:z sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(W,H,1) toBuffer:keep destinationOffset:row*H*k destinationBytesPerRow:row destinationBytesPerImage:row*H];[b endEncoding];
    }
    if(FILE *f=fopen((name+".txt").c_str(),"w")){
        fprintf(f,"%d %d %.4f %.6f %.6f %.4f %u\n",W,H,fight->clock,focal(),horizonLine(),p.eye,p.frame);
        for(int k=0;k<=count;k++){
            if(k&&(beast97(k)||fight->walled(k)||(fight->lost[k]&&fight->wreck[k].sink>4)))continue;
            const auto h=k?hull112(k,escorts[k-1].at,escorts[k-1].yaw):flag112();
            for(int i=0;i<80;i++){
                const double a=i*M_PI/40,c=cos(a),s=sin(a);const auto q=h.at+h.axis*(h.half*c)+passage::V{-h.axis.y,h.axis.x}*(h.beam*(s<0?-1:1)*sqrt(max(0.,1-pow(fabs(c),5))));
                const auto e=passage::seaEye(passage::rel(q,nav.pos)*(1/sea97),nav.view);const auto xz=p.focus+simd_float2{float(e.x),float(e.y)}*p.scale;if(xz.y<8)continue;
                const auto g=onGlass(xz,-p.eye);fprintf(f,"%d %.5f %.5f %.3f %.2f %.2f %.2f\n",k,g.x,g.y,xz.y,q.x,q.y,sound114(q));
            }
        }
        fclose(f);
    }
    [cb addCompletedHandler:^(id<MTLCommandBuffer>){if(FILE *f=fopen((name+".z").c_str(),"wb")){fwrite(keep.contents,1,keep.length,f);fclose(f);}}];
}
// 岸和海绑没绑牢：把每帧的镜头记下来，拿画面还原成海图上看。CAM_LOG=文件，用法见 qa/岸/漂移.py
void cam114()const{
    static FILE *const f=getenv("CAM_LOG")?fopen(getenv("CAM_LOG"),"w"):nullptr;if(!f)return;static passage::V from=nav.pos;static int n=0;
    if(!n++)for(int y=-300;y<300;y++){for(int x=-300;x<300;x++)fprintf(f,"%.0f ",min(999.,sound114(from+passage::V{x*2.,y*2.})));fputc('\n',f);}
    const auto at=passage::rel(nav.pos,from),ex=passage::seaEye({1,0},nav.view),ey=passage::seaEye({0,1},nav.view);
    fprintf(f,"C %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.4f %.4f %.4f %.5f %.5f %.5f %.4f",p.t,at.x,at.y,ex.x,ex.y,ey.x,ey.y,p.focus.x,p.focus.y,p.eye,p.scale/float(sea97),focal(),horizonLine(),velocity);
    for(int k=0;k<=count;k++){const auto q=passage::rel((k?hull112(k,escorts[k-1].at,escorts[k-1].yaw):flag112()).at,from);fprintf(f," %.1f %.1f",q.x,q.y);}fputc('\n',f);fflush(f);
}
// 画面里每条船到停船、走动船的间隙，负数是叠上了
void tell112(float t)const{
    if(getenv("BUILT_LOG")){static bool once=false;if(!once)once=true,surveyFooting114();}
    if(moorLog&&t>=0&&floorf(t)!=floorf(t-p.dt/.82f))for(auto &o:moored112)fprintf(stderr,"LIES112 %.1f,%.1f %.3f %.1f %d %.0f %d %.3f\n",o.hull.at.x,o.hull.at.y,o.hull.axis.angle(),o.hull.half,o.id,nav.sea.distance(o.hull.at,true),int(duel),trafficClock());
    if(!moorLog||t<0)return;
    static double told=1e9;if(t<told)for(int id:walls114){            // 每仗开头报一次附近炮台的石脚，检查时当陆地
        const auto &b=batteries104[id];const auto &m=forts[fortOf[id].model];fprintf(stderr,"FORT114 %d",id);for(int i=0;i<rimPoints;i++){const auto q=b.at+passage::V{b.out.y,-b.out.x}*m.rim[i][0]-b.out*m.rim[i][1];fprintf(stderr," %.2f,%.2f",q.x,q.y);}fputc('\n',stderr);}
    told=t;
    if(duel&&beast97(1)){                                      // 海怪：脊骨上十三点在海图哪里、离导航岸线多远，下面是身子多粗、露出水多高
        const auto &q=fight->fish.q;const int n=Shark::joints;for(int i=0;i<13;i++){const auto &c=q[i*(n-1)/12];const auto at=chart97({c.x,c.z});fprintf(stderr,"BEAST114 %.3f %d at=%.2f,%.2f thick=%.2f y=%.2f shore=%.1f\n",t,i,at.x,at.y,fight->fish.stoutness(i/12.f)*sea97,c.y,nav.sea.distance(at,true));}
    }
    for(int k=0;k<=count;k++){
        if(k&&duel&&(beast97(k)||fight->walled(k)||(fight->lost[k]&&fight->wreck[k].sink>4)))continue;
        const auto me=k?hull112(k,escorts[k-1].at,escorts[k-1].yaw):flag112();
        double least=1e9;int id=-1,moves=0;for(size_t i=0;i<moored112.size();i++){auto &o=moored112[i];if(passage::rel(o.hull.at,me.at).len()<me.half+o.hull.half+20)if(const double g=passage::hullGap(me,o.hull);g<least)least=g,id=int(i),moves=o.id;}
        fprintf(stderr,"MOOR112 %.3f %d gap=%.2f with=%d,%d way=%.2f shore=%.0f at=%.2f,%.2f lie=%.4f,%.2f,%.2f beach=%.2f hold=%.1f idle=%d\n",t,k,least>99?99.:least,id,moves,k?escorts[k-1].headway:velocity,nav.sea.distance(me.at,true),me.at.x,me.at.y,me.axis.angle(),me.half,me.beam,beach114(me),aground114[k].hold,duel&&(fight->result||fight->lost[k]||fight->grappled102(k)||(k&&fight->idle102(k))));
    }
}
