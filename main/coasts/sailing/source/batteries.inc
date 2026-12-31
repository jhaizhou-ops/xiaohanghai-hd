    // Every harbour has its shore battery, standing in the shallows at the edge
    // of the town, in sight of the road. The original gives each harbour an
    // armament and lets a hostile one open fire; this is what does the firing.
    // It is there whether or not anyone means harm. Units are the chart's.
    struct Battery104 {passage::V at{},out{};bool stands=false;};
    array<Battery104,97> batteries104{};
    static constexpr float batteryDeck104=6.4f,batteryHalf104=16.f,batteryFace104=-11.f;
    static constexpr int batteryGuns104=6;
    // Muzzles along the sea wall, in the battery's own axes: along the shore, up, inland.
    static simd_float3 batteryMuzzle104(int i){return {(i-2.5f)*4.9f,batteryDeck104+.72f,batteryFace104-2.1f};}
    // Where each stands is settled once and for all in batteries.tsv: shallow water
    // at the edge of the town, clear of the houses, the road within reach of its guns.
    // Harbour craft are laid out round it (roadstead.py), never the other way about.
    void raiseBatteries104(){
        vector<passage::Ocean::Wall> keep;
        for(int i=0;i<97;i++){
            auto &b=batteries104[i];const auto &q=sites104[i];
            b.at=nav.sea.ports[i].road+passage::V{q[0],q[1]};b.out={q[2],q[3]};b.stands=!nav.shut[i]&&(stageOf(i)>1||!grows(i));      // 没开港、没成镇的地方还没有炮台
            keep.push_back({b.at,b.out,b.stands});
            if(getenv("FORT_LOG"))fprintf(stderr,"FORT %d stands=%d %.1f,%.1f out=%.2f,%.2f\n",i,int(b.stands),b.at.x,b.at.y,b.out.x,b.out.y);
        }
        nav.sea.wall(std::move(keep));                         // 97 座都立进领航的那片海，谁也别从墙里过
    }
    // Draws those within `reach` with whatever pipeline is set. `view` is the
    // picture's parameters; its first district slot is lent to each in turn.
    PS batteryFlagPS=nil;int struckAt104=-1;              // a harbour whose colours are down, till she has left it
    float strike104(int i)const{                          // how far up they still are
        if(fight&&fight->shore104.on&&i==fortMet)return fight->lost[fight->shore104.seat]?1-smoothstep104(fight->finish/2.6f):1;
        return i==struckAt104?0:1;
    }
    static float smoothstep104(float x){x=clamp(x,0.f,1.f);return x*x*(3-2*x);}
    void flyBatteries104(id<MTLRenderCommandEncoder> r){  // the colours over each watchtower

        [r setRenderPipelineState:batteryFlagPS];[r setDepthStencilState:ztest];[r setCullMode:MTLCullModeNone];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:light atIndex:0];
        for(int i=0;i<97;i++){auto &b=batteries104[i];if(!b.stands)continue;const auto d=passage::rel(b.at,nav.pos);if(d.dot(d)>620*620)continue;
            const auto &q=forts[fortOf[i].model].mast;const simd_float3 m={q[0],q[1],q[2]};const auto e=passage::seaEye(d+passage::V{b.out.y,-b.out.x}*m.x-b.out*m.z,nav.view);
            simd_float4 g[2]={{float(e.x/.699),m.y/.699f,float(e.y/.699),strike104(i)},{p.windSea.x,p.windSea.y,float(p.t),fortOf[i].flag}};if(fortHeld[fortOf[i].model]->state!=2)continue;g[0].w*=fortHeld[fortOf[i].model]->risen;
            [r setVertexBytes:g length:32 atIndex:1];[r setFragmentBytes:g length:32 atIndex:1];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:144 instanceCount:1 baseInstance:1];}
    }
    // 十七种外形，出自 batteries.py；哪座港用哪种、石头偏什么色、挂什么旗也在那儿定。和港里的船同一种网格、
    // 同一套近处着色，影子图用最后一张。网格快开到的时候才装，走远了就放掉
    struct FortMesh {unsigned count[3];float mast[3];unsigned casts;float cast[4][6];float rim[rimPoints][2];};
    struct FortSite {float index,tint[3],flag;int model;};
    struct FortHold {Buf points,elements;atomic<int> state{0};float risen=0;};     // 0 没装，1 正在装，2 能画，3 箱子坏了，不画
    vector<FortMesh> forts;array<FortSite,97> fortOf;vector<shared_ptr<FortHold>> fortHeld;Buf fortShades;
    bool fortCast=false;int fortShown=-1;simd_float3 fortSun{};
    void initForts(){
        const auto d=unpacked("forts.pack");auto q=static_cast<const char*>(d.bytes);unsigned n;memcpy(&n,q,4);if(d.length!=4+97*20+n*sizeof(FortMesh))throw runtime_error("fort table");
        for(int i=0;i<97;i++){memcpy(&fortOf[i],q+4+20*i,20);fortOf[i].model=int(fortOf[i].index);if(unsigned(fortOf[i].model)>=n)throw runtime_error("fort kind");}
        forts.resize(n);memcpy(static_cast<void*>(forts.data()),q+4+97*20,n*sizeof(FortMesh));vector<simd_float2> round(craftRims);for(auto &m:forts)for(auto &q:m.rim)round.push_back(simd_float2{q[0],q[1]});lapRims=[dev newBufferWithBytes:round.data() length:round.size()*8 options:MTLResourceStorageModeShared];fortHeld.clear();for(unsigned i=0;i<n;i++)fortHeld.push_back(make_shared<FortHold>());
        // 投到地上和水上的影子只要大形：墙、四角、上头的房子
        vector<Parcel> all;unsigned seed=0x35a1u;
        for(auto &m:forts){
            auto put=[&](float x,float z,float w,float d,float foot,float h,float turn=0){seed=seed*1664525u+1013904223u;all.push_back({{x,z,w,d},{foot,h,.09f,turn},{0x808080,0x808080,(seed>>8)&0xffffffu,0x40000u|12|4u<<25}});};
            put(0,0,2*batteryHalf104,-2*batteryFace104,-1.2f,batteryDeck104+2.4f);
            for(float s:{-1.f,1.f})for(float t:{-1.f,1.f})put(s*(batteryHalf104-.6f),t*(-batteryFace104-.6f),9.6f,9.6f,-1.2f,batteryDeck104+2.4f,float(M_PI_4));
            for(int k=0;k<4;k++){auto *c=m.cast[k];if(k<int(m.casts))put(c[0],c[1],c[2],c[3],c[4],c[5]);else put(0,0,1,1,0,1);}
        }
        fortShades=[dev newBufferWithBytes:all.data() length:all.size()*sizeof(Parcel) options:MTLResourceStorageModeShared];
    }
    static constexpr unsigned fortSlice=shadeRoom,fortBlocks=9;
    // 后台装的时候这片海可能正好拆了：只带着自己那一份走，不碰海
    static void loadFort(shared_ptr<FortHold> h,Device dev,int k,unsigned faces){
        try{
            const auto d=unpacked(("fort-"+to_string(k)+".pack").c_str(),false);auto q=static_cast<const char*>(d.bytes);unsigned n[2];memcpy(n,q,8);const size_t start=8+2*(size_t(n[0])+(n[0]&1));
            if(d.length!=start+32*size_t(n[1])||n[0]!=faces)throw runtime_error("fort layout");
            h->elements=[dev newBufferWithBytes:q+8 length:start-8 options:MTLResourceStorageModeShared];h->points=[dev newBufferWithBytes:q+start length:d.length-start options:MTLResourceStorageModeShared];h->state=2;
        }catch(const exception &e){fprintf(stderr,"RED 炮台 %d 装不上：%s\n",k,e.what());h->state=3;}
    }
    bool fortReady(int k){
        auto h=fortHeld[k];if(h->state)return h->state==2;h->state=1;const unsigned faces=forts[k].count[2];Device gpu=dev;
        // 一开局就在跟前的当场装好，路上碰见的在后台装，那时它还在雾里
        if(p.frame<45||fogged122){loadFort(h,gpu,k,faces);h->risen=1;return h->state==2;}
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{loadFort(h,gpu,k,faces);}});return false;
    }
    simd_float4 fortAt(int i)const{auto &b=batteries104[i];const auto d=passage::rel(b.at,nav.pos);return {float(d.x),float(d.y),float(b.out.y),float(-b.out.x)};}
    void aimFort(){                                       // 最近那座炮台的影子图：太阳挪了才重画
        fortCast=false;double least=1e18;int who=-1;array<bool,64> near{};
        for(int i=0;i<97;i++)if(batteries104[i].stands){const auto d=passage::rel(batteries104[i].at,nav.pos);const double far=d.dot(d);const double wide=1500+lead(),from=1350+lead();if(far<wide*wide)near[fortOf[i].model]=true;if(far<from*from)fortReady(fortOf[i].model);if(far<least){least=far;who=i;}}
        for(size_t k=0;k<forts.size();k++)if(!near[k]&&fortHeld[k]->state==2){fortHeld[k]->points=fortHeld[k]->elements=nil;fortHeld[k]->state=0;fortHeld[k]->risen=0;}
            else if(fortHeld[k]->state==2)fortHeld[k]->risen=fogged122?1.f:min(1.f,fortHeld[k]->risen+p.dt/1.4f);          // 晚到的从雾里化出来，不一下子冒出来
        if(least>330*330||!fortReady(fortOf[who].model)){fortShown=-1;return;}
        const auto L=sunAboard({1,0},fortAt(who));if(who==fortShown&&simd_dot(L,fortSun)>.99997f)return;
        fortShown=who;fortSun=L;fortCast=true;shadeFrames[fortSlice]=shadeView(L,{0,5.5f,0,27.f});
    }
    CraftPose fortPose(int i,float pixels,bool shaded)const{const auto *t=fortOf[i].tint;return {{0,0,1,0},{1,0,0,0},{1,0,0,pixels},{t[0],t[1],t[2],0},{0,1,0,1},{shaded?float(fortSlice):-1.f,0,1,0}};}
    void castFort(id<MTLRenderCommandEncoder> r){
        const int k=fortOf[fortShown].model;const auto pose=fortPose(fortShown,1e3f,false);
        [r setVertexBuffer:fortHeld[k]->points offset:0 atIndex:1];[r setVertexBytes:&pose length:sizeof(pose) atIndex:4];
        [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:forts[k].count[1] indexType:MTLIndexTypeUInt16 indexBuffer:fortHeld[k]->elements indexBufferOffset:0];
    }
    void drawFort(id<MTLRenderCommandEncoder> r,int i,float z,bool mirror){
        const int k=fortOf[i].model;if(!fortReady(k))return;
        const auto at=fortAt(i);const float pixels=730.8f*22/max(10.f,z);auto pose=fortPose(i,pixels,i==fortShown);const float shown=fortHeld[k]->risen;if(shown<=0)return;pose.track.y=shown;
        const int tier=mirror?0:pixels>128?2:pixels>55?1:0;
        if(mirror){[r setRenderPipelineState:trafficMirror];}else{if(shown<1)[r setRenderPipelineState:trafficFar];else bindNear(r);[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:skytex atIndex:2];}
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexTexture:light atIndex:0];[r setVertexBuffer:fortHeld[k]->points offset:0 atIndex:1];
        [r setVertexBytes:&at length:16 atIndex:3];[r setVertexBytes:&pose length:sizeof(pose) atIndex:4];
        [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:forts[k].count[tier] indexType:MTLIndexTypeUInt16 indexBuffer:fortHeld[k]->elements indexBufferOffset:0];
    }
    // 远近的炮台都画。cast 给的是街道影子图的参数：那一遍只投大形
    void drawBatteries104(id<MTLRenderCommandEncoder> r,bool mirror){
        for(int i=0;i<97;i++)if(auto &b=batteries104[i];b.stands){
            const auto d=passage::rel(b.at,nav.pos);if(d.dot(d)>1030*1030)continue;
            const float x=float(d.x)*p.world.z+float(d.y)*p.world.w,z=float(d.x)*p.world.w-float(d.y)*p.world.z+p.focus.y/p.chart.z;
            if(z<-40||fabsf(x)>(slope()+.084f)*z+60)continue;
            if(streamLog&&!mirror)if(auto &h=*fortHeld[fortOf[i].model];h.state!=2||h.risen<1)fprintf(stderr,"LATE fort P%02d %.0f away, %s %.2f\n",i,sqrt(d.dot(d)),h.state==2?"rising":"loading",h.risen);      // 该看得见了还没装好
            drawFort(r,i,z,mirror);
        }
    }
    void lapForts(id<MTLRenderCommandEncoder> r){          // 浪拍墙脚
        const unsigned one[2]={1,0};
        for(int i=0;i<97;i++)if(batteries104[i].stands){
            const auto at=fortAt(i);const float x=at.x*p.world.z+at.y*p.world.w,z=at.x*p.world.w-at.y*p.world.z+p.focus.y/p.chart.z,pixels=730.8f*22/max(10.f,z);
            if(at.x*at.x+at.y*at.y>300*300||z<-40||fabsf(x)>(slope()+.084f)*z+60||pixels<80)continue;
            auto pose=fortPose(i,pixels,false);pose.close.w=float(rigCount+fortOf[i].model);
            [r setRenderPipelineState:lapPS];[r setVertexBytes:&at length:16 atIndex:3];[r setVertexBytes:&pose length:sizeof(pose) atIndex:4];[r setVertexBytes:one length:8 atIndex:6];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6*rimPoints*lapRings instanceCount:1];
        }
    }
    void shadeBatteries104(id<MTLRenderCommandEncoder> r,Params view){
        [r setRenderPipelineState:blockCast];                                          // 前头画民居影子换过画法
        for(int i=0;i<97;i++)if(batteries104[i].stands){
            const auto at=fortAt(i);if(at.x*at.x+at.y*at.y>690*690)continue;view.district[0]=at;const unsigned slot=0;
            [r setVertexBytes:&view length:sizeof(view) atIndex:0];[r setVertexBytes:&slot length:4 atIndex:3];
            [r setVertexBuffer:fortShades offset:fortOf[i].model*fortBlocks*sizeof(Parcel) atIndex:1];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:54 instanceCount:fortBlocks];
        }
    }
