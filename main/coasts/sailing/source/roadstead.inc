    // Immutable mesh per vessel family. Upload just the rigid transforms
    // of visible craft. Share poses between the normal and reflected view.
    static constexpr unsigned rigCount=20;
    struct Berth {simd_float4 placement,route,info;};
    struct CraftPose {simd_float4 anchor,axis,anim,shape,track,close;};   // close：影子图第几张（-1 没有）、港里第几条
    struct TrafficRange {unsigned offset,count;};
    struct HarbourView {
        unsigned frame=~0u,n=0;
        array<CraftPose,40> poses;
        // Contact line only. Moving wakes live on the water grid.
        array<unsigned,41> wash{},lap{};
        unsigned trails=0;
        // Drawn by family and, within it, by how much of each vessel is worth drawing.
        array<unsigned,rigCount*3+1> prefix;
        array<bool,rigCount*3> far;
    };
    array<HarbourView,4> fleets;
    array<array<vector<Berth>,rigCount>,CHART_SITES> portBerths;
    array<float,CHART_SITES> fleetReach2{};
    static constexpr unsigned samplesPerCall=512;
    // 一种船：网格在哪、三段各多少，船长、连外架的总宽，借哪种船身算兴波，是不是靠桨走
    struct RigMesh {unsigned index,base,count[3];float length,beam,wake,oars;};
    array<RigMesh,rigCount> rigs;
    float craftLimit(unsigned k,bool outer)const{bool small=rigs[k].length<11.f;return outer?(small?368.f:692.f):small?298.f:444.f;}
    simd_float2 dimension(unsigned k)const{return {rigs[k].length,rigs[k].beam};}
    Tex craftFinish;
    Buf craftHull,craftElements,waterPoses,callTracks,rockRoom;
    bool callLog=getenv("CALL_LOG")!=nullptr;
    passage::GiveWay giveWay;
    unsigned gaveWay=~0u;
    CS floatCraft;
    PS tradeFoamPS;
    PS trafficPS,trafficFar,trafficMirror;
    // 近处的船和炮台各有一张自己的影子图，在船自己的坐标里从太阳那边看。停着的船画一次就留着，
    // 太阳挪了、船头转了、帆收放了才重画
    PS nearCraft,craftShadePS;Tex craftShade;
    struct ShadeFrame {simd_float4 right,up,sun,more;};
    struct Shaded {int who=-1;unsigned drawn=0;simd_float3 sun{};float sail=-9;bool fresh=false;unsigned kind=0;CraftPose pose{};};
    static constexpr int shadeRoom=4;
    array<ShadeFrame,shadeRoom+1> shadeFrames{};array<Shaded,shadeRoom> shaded;
    // 水线一圈的形状：二十种船在前，炮台在后。近处的船和炮台沿着它拍浪
    static constexpr unsigned rimPoints=64,lapRings=4;
    vector<simd_float2> craftRims;Buf lapRims;PS lapPS;
    array<simd_float4,rigCount> craftBounds;                // 每种船连桅在内的中心和半径
    float outerReflection=0,roadGlass=0;                  // 外锚地的船近到几分；水上的倒影跟着浓淡，不许一下有一下无
    bool trafficLog=getenv("TRADE_LOG")!=nullptr;
    #include "merchant.inc"
    void initTraffic(){
        initMerchantWater();
        static_assert(sizeof(Berth)==48 && sizeof(CraftPose)==96 && 40*sizeof(CraftPose)<=4096);
        floatCraft=compute(@"floatHarbour");
        tradeFoamPS=render(@"tenderWashV",@"tenderWashF");
        waterPoses=[dev newBufferWithLength:4*40*sizeof(CraftPose) options:MTLResourceStorageModePrivate];
        const auto geo=unpacked("craft.pack");
        auto bytes=static_cast<const unsigned char*>(geo.bytes);
        unsigned head[2];memcpy(head,bytes,8);
        const size_t round=rigCount*rimPoints*8,first=8+sizeof(rigs)+round,start=first+2*(size_t(head[1])+(head[1]&1));
        if(head[0]!=rigCount||start>=geo.length||(geo.length-start)%32)throw runtime_error("traffic craft layout");
        memcpy(rigs.data(),bytes+8,sizeof(rigs));
        craftRims.resize(rigCount*rimPoints);memcpy(craftRims.data(),bytes+8+sizeof(rigs),round);
        auto indices=reinterpret_cast<const uint16_t*>(bytes+first);
        size_t elements=0;
        for(unsigned k=0;k<rigCount;k++){
            auto m=rigs[k];auto n=m.count;
            if(m.index!=elements || !n[0] || n[0]>n[1] || n[1]>n[2] || n[0]%3 || n[1]%3 || n[2]%3)throw runtime_error("traffic craft tiers");
            elements+=n[2];
            size_t limit=k+1<rigCount?rigs[k+1].base:(geo.length-start)/32;
            if(m.base>=limit || size_t(m.base)+*max_element(indices+m.index,indices+m.index+m.count[2])>=limit)
                throw runtime_error("traffic vertex range");
        }
        for(unsigned k=0;k<rigCount;k++){
            simd_float3 lo=simd_float3{1,1,1}*1e9f,hi=-lo;const size_t end=k+1<rigCount?rigs[k+1].base:(geo.length-start)/32;
            for(size_t v=rigs[k].base;v<end;v++){float q[3];memcpy(q,bytes+start+32*v,12);simd_float3 a={q[0],q[1],q[2]};lo=simd_min(lo,a);hi=simd_max(hi,a);}
            craftBounds[k]=simd_make_float4((lo+hi)*.5f,.5f*simd_length(hi-lo)+.1f);
        }
        craftElements=shelf_bytes(dev,indices,elements*2);
        craftHull=shelf_bytes(dev,bytes+start,geo.length-start);
        Import file{dev,uploads,@"assets/"};craftFinish=layers(file,@"craftskin.pack",256,256);file.mip({craftFinish});
        trafficPS=render(@"coasterV",@"coasterF");trafficFar=render(@"coasterV",@"coasterFarF");
        trafficMirror=render(@"coasterMirrorV",@"coasterMirrorF");
        nearCraft=render(@"nearCraftV",@"nearCraftF");lapPS=lapping();
        auto s=[MTLRenderPipelineDescriptor new];s.vertexFunction=[lib newFunctionWithName:@"craftShadeV"];
        s.depthAttachmentPixelFormat=MTLPixelFormatDepth16Unorm;s.inputPrimitiveTopology=MTLPrimitiveTopologyClassTriangle;
        NSError *bad=nil;craftShadePS=[dev newRenderPipelineStateWithDescriptor:s error:&bad];if(!craftShadePS)throw runtime_error(bad.localizedDescription.UTF8String);
        shadeAfresh();
    }
    void berthTraffic(){                                   // 哪座港停哪些船、走哪几班
        for(auto &port:portBerths)for(auto &kind:port)kind.clear();
        fleetReach2.fill(0);for(auto &v:giveWay.fleet)v.line={};giveWay.shoves.clear();giveWay.moored.clear();gaveWay=~0u;                // 只换航线，让路耽搁的时间留着，不然走着的船会跳。眼前有哪些船那张单子要一起清：旧档的船没了航线，还挂在上头，下一拍量它在哪儿就停机（2026-12-29，淡水升了档从码头出海）
        const auto fleet=unpacked("traffic.pack");auto book=static_cast<const char*>(fleet.bytes);
        unsigned most[3];memcpy(most,book,12);const unsigned tracks=most[2];
        const size_t reef=97*96*96,berths=12+8*rigCount,cells=berths+48*size_t(most[1]),lines=cells+reef;
        if(most[0]!=rigCount||fleet.length!=lines+size_t(tracks)*samplesPerCall*16)throw runtime_error("traffic timetable");
        vector<TrafficRange> craftIndex(rigCount);memcpy(craftIndex.data(),book+12,8*rigCount);
        vector<Berth> records(most[1]);memcpy(records.data(),book+berths,48*size_t(most[1]));
        rockRoom=shelf_bytes(dev,book+cells,reef);
        callTracks=shelf_bytes(dev,book+lines,fleet.length-lines);
        if(!craftHull||!craftElements||!rockRoom||!callTracks)throw runtime_error("traffic allocation");
        giveWay.fleet.resize(tracks+1);
        array<unsigned,97> count{};
        for(unsigned k=0;k<rigCount;k++){
            auto rule=craftIndex[k];
            for(unsigned b=0;b<rule.count;b++){
                auto boat=records.at(rule.offset+b);
                auto id=unsigned(boat.info.y);
                // 会长大的城：各档有各档的船，只收眼前这一档的
                if(id>=CHART_SITES&&id<entries()){const auto &g=grown[id-CHART_SITES];if(g.stage!=stageOf(g.city))continue;id=unsigned(g.city);boat.info.y=float(id);}
                else if(id<97&&stageOf(int(id))<3&&look(int(id))!=int(id))continue;
                if(id>=97 || boat.info.z!=float(k)||++count[id]>40)throw runtime_error("traffic index");
                auto track=boat.route.y;
                if(!(track>=0 && track<=tracks && floorf(track)==track) || (track && !(boat.route.z>0)))
                    throw runtime_error("traffic track index");
                portBerths[id][k].push_back(boat);
                if(track){
                    auto size=dimension(k)*boat.placement.w*.5f;auto axis=shoreAxis(id);
                    if(track>=giveWay.fleet.size())throw runtime_error("traffic service index");
                    giveWay.fleet[unsigned(track)].line={reinterpret_cast<const float*>(static_cast<const simd_float4*>(callTracks.contents)+(unsigned(track)-1)*samplesPerCall),
                        boat.route.x,boat.route.z,nav.sea.ports[id].road,axis,size.x,size.y};
                }
                // The outermost sail can be hundreds of units closer
                // than its chart anchor. Keep both ends of the voyage eligible.
                float r=hypotf(boat.placement.x,boat.placement.y)+boat.info.w+craftLimit(k,boat.info.x<0)+.5f;
                fleetReach2[id]=max(fleetReach2[id],r*r);
            }
        }
        if(getenv("PROFILE_LOG"))for(unsigned i=0;i<97;i++)if(count[i])
            fprintf(stderr,"CRAFT_REACH %u %.4f\n",i,sqrtf(fleetReach2[i]));
    }
    double trafficClock()const{return (p.t+phase97)/.82f;}      // 航行和打仗是两片海，港里的钟是同一只
    // The harbours whose craft can be seen: where the road lies from here, and which way
    // the shore runs. The four cities with scenes of their own have no district, but craft
    // like anyone else, set out along their own axis.
    struct Harbour {int site=-1;simd_float4 at{};};
    array<Harbour,4> harbours;unsigned harbourCount=0;
    passage::V shoreAxis(int site)const{auto b=plans[site].bank;if(b.x||b.y)return {b.x,b.y};return passage::unit(nav.sea.ports[site].phi);}
    // Every vessel in the harbours in sight looks out for the flagship once a frame.
    void lookOut(){
        if(gaveWay==p.frame)return;
        gaveWay=p.frame;giveWay.moored.clear();vector<int> under;harbourCount=0;
        array<double,4> away;
        for(int site=0;site<CHART_SITES;site++){
            if(!fleetReach2[site]||(site<97&&absent(site)))continue;
            const passage::V d=passage::rel(nav.sea.ports[site].road,nav.pos);const double far=d.dot(d);if(far>fleetReach2[site])continue;
            unsigned at=harbourCount;while(at&&away[at-1]>far)--at;if(at>=4)continue;
            harbourCount=min(harbourCount+1,4u);for(unsigned k=harbourCount-1;k>at;k--){harbours[k]=harbours[k-1];away[k]=away[k-1];}
            const passage::V a=shoreAxis(site);harbours[at]={site,{float(d.x),float(d.y),float(a.x),float(a.y)}};away[at]=far;
        }
        for(unsigned j=0;j<harbourCount;j++){
            const int site=harbours[j].site;
            passage::V road=nav.sea.ports[site].road,axis=shoreAxis(site);int order=0;
            for(unsigned k=0;k<rigCount;k++)for(const auto& boat:portBerths[site][k]){
                ++order;
                if(int id=int(boat.route.y)){under.push_back(id);giveWay.moored.push_back({{},id});continue;}
                auto size=dimension(k)*boat.placement.w*.5f;
                giveWay.lie(site*64+order,{road+passage::GiveWay::world({boat.placement.x,boat.placement.y},axis),
                    passage::GiveWay::world(passage::unit(boat.placement.z),axis),size.x,size.y});
            }
        }
        if(const double since=trafficClock()-giveWay.now;!duel||since<0||since>.012||giveWay.recalled)giveWay.update(trafficClock(),nav,under,guests112());      // 海战一秒 120 拍，隔一拍重排一次就够
    }
    // Where a vessel lay `age` seconds ago, having given way to whom she met.
    simd_float4 sailedPoint(unsigned id,float age)const{
        double x,y,a,b;giveWay.sailed(id,trafficClock()-age,x,y,a,b);
        return {float(x),float(y),float(a),float(b)};
    }
    // 太阳在这条船自己的坐标里的方向。船身随浪的那点摇晃不算，影子才能留着用
    simd_float3 sunAboard(simd_float2 axis,simd_float4 d)const{
        auto eye=[&](simd_float2 q){const simd_float2 e={q.x*d.z+q.y*d.w,q.x*d.w-q.y*d.z};return simd_float2{e.x*p.world.z+e.y*p.world.w,e.x*p.world.w-e.y*p.world.z};};
        const simd_float2 L={p.orbit.x,p.orbit.z};return {simd_dot(eye(axis),L),p.orbit.y,simd_dot(eye(simd_float2{-axis.y,axis.x}),L)};
    }
    static ShadeFrame shadeView(simd_float3 L,simd_float4 ball){
        const simd_float3 c={ball.x,ball.y,ball.z},r=simd_normalize(simd_cross(fabsf(L.y)<.98f?simd_float3{0,1,0}:simd_float3{1,0,0},L)),u=simd_cross(L,r);const float s=1/ball.w;
        return {simd_make_float4(r*s,-simd_dot(r,c)*s),simd_make_float4(u*s,-simd_dot(u,c)*s),simd_make_float4(L*(-.5f*s),.5f+.5f*s*simd_dot(L,c)),{1/s,0,0,0}};
    }
    // 近处的船先来后到占四张影子图，已经有图的接着用自己那张
    void shareShade(){
        struct Near{float pixels;int who;unsigned k;CraftPose *pose;simd_float4 at;};array<Near,16> list;int n=0;
        for(unsigned j=0;j<harbourCount;j++)for(unsigned k=0;k<rigCount;k++)for(unsigned i=fleets[j].prefix[3*k+2];i<fleets[j].prefix[3*k+3]&&n<16;i++){
            auto &q=fleets[j].poses[i];list[n++]={q.anim.w,int(harbours[j].site*64+q.close.y),k,&q,harbours[j].at};q.close.x=-1;}
        sort(list.begin(),list.begin()+n,[](auto &a,auto &b){return a.pixels>b.pixels;});n=min(n,shadeRoom);
        array<int,shadeRoom> room;room.fill(-1);array<bool,shadeRoom> used{};
        for(int i=0;i<n;i++)for(int s=0;s<shadeRoom;s++)if(!used[s]&&shaded[s].who==list[i].who){room[i]=s;used[s]=true;break;}
        for(int i=0;i<n;i++){
            auto &a=list[i];
            if(room[i]<0){for(int s=0;s<shadeRoom;s++)if(!used[s]){room[i]=s;used[s]=true;shaded[s]={};shaded[s].who=a.who;break;}}
            auto &s=shaded[room[i]];const auto L=sunAboard({a.pose->axis.x,a.pose->axis.y},a.at);const float sail=max(0.f,a.pose->shape.w);
            // 开动的船一路在转、在升帆：影子边挪不到一个像素不重画，要重画也隔几帧一次
            const float turned=1.f-simd_dot(L,s.sun);
            if((turned>max(3e-5f,2.f/(a.pixels*a.pixels))||fabsf(sail-s.sail)>.02f)&&(p.frame-s.drawn>=6||turned>5e-4f)){s.drawn=p.frame;s.sun=L;s.sail=sail;s.fresh=true;s.kind=a.k;shadeFrames[room[i]]=shadeView(L,craftBounds[a.k]);}
            s.pose=*a.pose;s.pose.shape.w=sail;a.pose->close.x=float(room[i]);
        }
    }
    // 单独交给显卡：排在这一帧里它会抢在上一帧画完前开工，两帧重叠的时间算到这一帧头上，画质调节就看错了
    void castHarbour(){
        aimFort();bool any=false;for(auto &s:shaded)any|=s.fresh;any|=fortCast;
        if(!any||p.orbit.y<.02f)return;
        Cmd cb=[queue commandBuffer];
        for(int k=0;k<=shadeRoom;k++){
            if(k<shadeRoom?!shaded[k].fresh:!fortCast)continue;
            auto pass=[MTLRenderPassDescriptor renderPassDescriptor];pass.depthAttachment.texture=craftShade;pass.depthAttachment.slice=k;pass.renderTargetArrayLength=1;      // 着色器写了层号（总是 0），这里得说有几层
            pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.clearDepth=1;pass.depthAttachment.storeAction=MTLStoreActionStore;
            auto r=[cb renderCommandEncoderWithDescriptor:pass];[r setRenderPipelineState:craftShadePS];[r setDepthStencilState:ztest];[r setDepthBias:1.5 slopeScale:1.8 clamp:.01];
            const unsigned zero=0;[r setVertexBytes:&shadeFrames[k] length:sizeof(ShadeFrame) atIndex:5];[r setVertexBytes:&zero length:4 atIndex:6];
            if(k<shadeRoom){
                auto &s=shaded[k];auto &m=rigs[s.kind];s.fresh=false;
                [r setVertexBuffer:craftHull offset:0 atIndex:1];[r setVertexBytes:&s.pose length:sizeof(CraftPose) atIndex:4];
                [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:m.count[2] indexType:MTLIndexTypeUInt16 indexBuffer:craftElements indexBufferOffset:m.index*2 instanceCount:1 baseVertex:m.base baseInstance:0];
            }else castFort(r);
            [r endEncoding];
        }
        [cb commit];
    }
    void shadeAfresh(){craftShade=make(1024,1024,MTLPixelFormatDepth16Unorm,shadeRoom+1);shaded={};fortShown=-1;}      // 新开一张，每条船、炮台的影子都从头画
    void bindNear(id<MTLRenderCommandEncoder> r){
        [r setRenderPipelineState:nearCraft];[r setFragmentTexture:craft atIndex:22];[r setFragmentTexture:noise atIndex:23];[r setFragmentTexture:craftShade atIndex:24];
        [r setVertexBytes:shadeFrames.data() length:sizeof(shadeFrames) atIndex:5];
    }
    void prepareTraffic(unsigned j){
        auto& set=fleets[j];
        if(set.frame==p.frame)return;
        lookOut();
        set.n=0;set.frame=p.frame;set.wash[0]=set.lap[0]=set.trails=0;
        if(j>=harbourCount)return;
        const int site=harbours[j].site;const auto d=harbours[j].at;
        float c=d.z*p.world.z+d.w*p.world.w,s=d.w*p.world.z-d.z*p.world.w;
        float x=d.x*p.world.z+d.y*p.world.w+p.focus.x/p.chart.z;
        float z=d.x*p.world.w-d.y*p.world.z+p.focus.y/p.chart.z;
        float slope=this->slope();
        unsigned vertices=0;int order=0;const passage::V shore=shoreAxis(site);
        auto timetable=static_cast<const simd_float4*>(callTracks.contents);
        for(unsigned k=0;k<rigCount;k++){
            unsigned held[3]{};array<CraftPose,40> tiers[3];array<bool,40> washed[3];bool far[3]{};
            for(const auto& boat:portBerths[site][k]){
                ++order;float u=boat.placement.x,v=boat.placement.y,yaw=boat.placement.z;
                float a=cosf(yaw),b=sinf(yaw),phase=boat.route.x;
                bool moving=boat.route.y>0;
                bool outer=boat.info.x<0;
                float speed=0,heel=0;                   // 被我们顶开的：挪了多少、转了多少、正在怎么晃，和挡路用的是同一份
                if(moving)heel=float(giveWay.fleet[unsigned(boat.route.y)].heel);
                else if(auto *s=giveWay.shoved(site*64+order)){const auto q=passage::GiveWay::world(s->off,shore);u+=float(q.x);v+=float(q.y);yaw-=float(s->turn);a=cosf(yaw);b=sinf(yaw);heel=float(s->heel);}
                bool oars=rigs[k].oars>0;
                float rigState=oars?-1.f:1.f;

                // Nobody aboard a boat laid up at the quay.
                simd_float4 track={moving||boat.route.z>0?0.f:-1.f,0,0,0};
                if(moving){
                    // A common clock for both ends of a service. No state to
                    // reset at a stream boundary or while off camera. She only
                    // stands off it, or falls behind, to let the flagship by.
                    float time=phase+float(trafficClock()-giveWay.late(int(boat.route.y),trafficClock()))*boat.route.z;
                    float tick=(time-floorf(time))*samplesPerCall;
                    unsigned base=(unsigned(boat.route.y)-1)*samplesPerCall;

                    auto table=timetable+base;
                    auto point=sailedPoint(unsigned(boat.route.y),0);
                    u=point.x;v=point.y;
                    float len=hypotf(point.z,point.w);
                    a=point.z/len;b=point.w/len;
                    speed=max(0.f,len-1.f);
                    track={float(base),tick,boat.route.z*samplesPerCall,1.f};
                    if(!oars){
                        // Read ahead on the same closed timetable: hands make
                        // sail before the hull moves and shorten it on approach.
                        float lead=tick+1.18f*track.z;
                        auto future=servicePoint(table,lead);
                        float run=max(.89f*speed,.78f*(hypotf(future.z,future.w)-1.f));
                        rigState=1.f-float(passage::smooth(.04,3.17,run));
                    }
                    if(callLog)fprintf(stderr,"CALL %u %d %u %.4f %.5f %.5f %.5f %.5f %.5f\n",
                        p.frame,site,unsigned(boat.route.y),p.t/.82f,u,v,a,b,speed);
                }
                float X=x+c*u+s*v,Z=z-s*u+c*v;
                float radius=moving?dimension(k).x*boat.placement.w*.68f+6.f:boat.info.w+boat.route.w+6;
                // Debug submission of offscreen hulls cannot change the
                // mirror mode seen by visible boats or waterfront buildings.
                bool outside=Z< -radius || fabsf(X)>Z*slope+(1.f+slope)*radius;
                if(outside && !moving)continue;
                float dist=hypotf(d.x+u*d.z+v*d.w,d.y+u*d.w-v*d.z);
                float limit=craftLimit(k,outer);
                float vis=1.f-float(passage::smooth(limit*(outer?.68f:.66f),limit,dist));
                if(vis<=0)continue;
                // A city with a scene of its own looks its whole foreshore up in the mirror anyway.
                if(outer&&!outside&&!(p.worldWeight>.5f&&p.chart.w))outerReflection=max(outerReflection,1.f-float(passage::smooth(255.,335.,dist)));
                // A ship far off comes and goes in the haze at her full size.
                float scale=boat.placement.w;
                track.y=vis;
                // Stable reference height avoids detail churn when the render
                // scale changes. One draw per family even in mixed-depth groups.
                float pixels=730.8f*dimension(k).x*scale/max(10.f,Z);
                const float seen=pixels*Thrift::craft();const unsigned tier=seen>128.f?2u:seen>55.f?1u:0u;bool foam=false;
                float range2=X*X+Z*Z;
                if(range2<274.f*274.f){
                    track.w=vis*float(1.-passage::smooth(161.,274.,sqrtf(range2)));
                    foam=pixels>38.f;                      // too small to show a line of froth
                    if(moving && speed>.045f)++set.trails;
                }
                auto dim=dimension(k)*scale*.5f;
                far[tier]|=vis<1;washed[tier][held[tier]]=foam;
                tiers[tier][held[tier]++]={{u,v,scale,0},{a,b,heel,0},
                    {boat.info.x,phase,0,pixels},
                    {dim.x,dim.y,speed,rigState},track,{-1,float(order),0,float(k)}};
            }
            for(unsigned t=0;t<3;t++){
                set.prefix[3*k+t]=set.n;set.far[3*k+t]=far[t];vertices+=held[t]*rigs[k].count[t];
                for(unsigned b=0;b<held[t];b++){if(washed[t][b]){set.wash[++set.wash[0]]=set.n;if(tiers[t][b].anim.w>80)set.lap[++set.lap[0]]=set.n;}set.poses[set.n++]=tiers[t][b];}
            }
        }
        set.prefix[3*rigCount]=set.n;
        if(trafficLog && set.n)fprintf(stderr,"TRAFFIC %u %d %u %u\n",p.frame,site,set.n,vertices);
    }
    // Existing compute encoder, one thread per visible craft. No CPU reads
    // of the ocean texture. Hull and reflected rig read the same transform.
    void solveHarbour(id<MTLComputeCommandEncoder> e){
        lookOut();
        for(unsigned j=0;j<harbourCount;j++)prepareTraffic(j);
        shareShade();
        for(unsigned j=0;j<harbourCount;j++){
            auto& a=fleets[j];
            if(!a.n)continue;
            [e setBuffer:merchantBodies offset:0 atIndex:4];
            [e setComputePipelineState:floatCraft];
            [e setBytes:&p length:sizeof(p) atIndex:0];
            [e setBytes:a.poses.data() length:sizeof(CraftPose)*a.n atIndex:1];
            [e setBuffer:waterPoses offset:j*40*sizeof(CraftPose) atIndex:2];
            [e setBytes:&harbours[j].at length:16 atIndex:3];
            [e setTexture:dis atIndex:0];[e setTexture:(depths?:planet) atIndex:1];
            [e dispatchThreads:MTLSizeMake(a.n,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
        }
        // The low part is the waterfront weight. Above it, in steps of two, how
        // strongly the open anchorage takes one more filtered mirror lookup.
        const float glass=max(outerReflection,townNear);roadGlass=p.frame<=45?glass:roadGlass+clamp(glass-roadGlass,-p.dt/.8f,p.dt/.8f);
        p.quayMirror=fmodf(p.quayMirror,2.f)+2.f*ceilf(200.f*roadGlass);      // 换掉高位，不是往上加：时间停住只推镜头时，同一拍要重画几十张，加着加着水面就爆白
    }
    PS lapping(){                                         // 半透明，叠在画好的水上
        auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@"harbourLapV"];d.fragmentFunction=[lib newFunctionWithName:@"harbourLapF"];d.rasterSampleCount=samples;
        auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatBGRA8Unorm;a.blendingEnabled=YES;a.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
        a.sourceAlphaBlendFactor=MTLBlendFactorOne;a.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        NSError *bad=nil;auto c=[dev newRenderPipelineStateWithDescriptor:d error:&bad];if(!c)throw runtime_error(bad.localizedDescription.UTF8String);return c;
    }
    // 船边的水：走着的和远处的船只有一条沫线，近处停着的船和炮台有浪一下一下拍上来
    void drawTenderWash(id<MTLRenderCommandEncoder> r){
        lightHome(r);lightMarks(r);
        [r setDepthStencilState:zread];[r setVertexTexture:dis atIndex:0];[r setVertexTexture:seen86 atIndex:1];[r setVertexTexture:(depths?:planet) atIndex:2];
        [r setVertexTexture:noise atIndex:3];[r setVertexTexture:light atIndex:4];[r setFragmentTexture:noise atIndex:1];
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:lapRims offset:0 atIndex:5];
        for(unsigned j=0;j<harbourCount;j++){
            auto& set=fleets[j];if(!set.wash[0])continue;
            [r setVertexBytes:&harbours[j].at length:16 atIndex:3];[r setVertexBuffer:waterPoses offset:j*40*sizeof(CraftPose) atIndex:4];
            [r setRenderPipelineState:tradeFoamPS];[r setVertexBytes:set.wash.data() length:sizeof(set.wash) atIndex:6];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:96*set.wash[0]];
            if(set.lap[0]){[r setRenderPipelineState:lapPS];[r setVertexBytes:set.lap.data() length:sizeof(set.lap) atIndex:6];
                [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6*rimPoints*lapRings instanceCount:set.lap[0]];}
            if(trafficLog)fprintf(stderr,"WASH %u %d %u %u %u %u\n",p.frame,harbours[j].site,set.n,set.wash[0],set.trails,96*set.wash[0]);
        }
        lapForts(r);
    }
    void drawTraffic(id<MTLRenderCommandEncoder> r,bool mirror){
        if(bare114)return;
        bool started=false;
        for(unsigned j=0;j<harbourCount;j++){
            const auto& set=fleets[j];
            if(!set.n)continue;
            if(!started){
                started=true;
                if(mirror)[r setRenderPipelineState:trafficMirror];
                [r setDepthStencilState:ztest];
                [r setVertexBytes:&p length:sizeof(p) atIndex:0];
                [r setVertexBuffer:craftHull offset:0 atIndex:1];[r setVertexTexture:light atIndex:0];
                if(!mirror){bindNear(r);
                    [r setFragmentBytes:&p length:sizeof(p) atIndex:0];
                    [r setFragmentTexture:skytex atIndex:2];
                    [r setFragmentTexture:craftFinish atIndex:17];
                }
            }
            [r setVertexBytes:&harbours[j].at length:16 atIndex:3];
            [r setVertexBuffer:waterPoses offset:j*40*sizeof(CraftPose) atIndex:4];
            for(unsigned g=0;g<3*rigCount;g++){
                // Every tier begins with the coarser ones, so the image in the water takes a family in one go.
                const unsigned span=mirror?3:1;if(mirror&&g%3)continue;
                const unsigned skip=mirror&&Thrift::on()?1:0;      // 省顶点时，最小那档的倒影不画，浪里本来就看不清
                auto first=set.prefix[g+skip],n=set.prefix[g+span]-first;
                if(!n)continue;
                auto mesh=rigs[g/3];
                auto ne=mesh.count[mirror?0:g%3];
                if(!mirror)[r setRenderPipelineState:set.far[g]?trafficFar:g%3==2?nearCraft:trafficPS];
                [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:ne indexType:MTLIndexTypeUInt16
                    indexBuffer:craftElements indexBufferOffset:mesh.index*2 instanceCount:n
                    baseVertex:mesh.base baseInstance:first];
            }
        }
    }
