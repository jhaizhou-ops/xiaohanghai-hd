    // Shared primitive mesh, compact per-site instances. Detailed cities are
    // excluded when baking. Everything outside the visible coast stays idle.
    struct Plan {simd_float4 bank,extent,span;};
    struct Parcel {simd_float4 size,body;simd_uint4 palette;};
    static_assert(sizeof(Plan)==48&&sizeof(Parcel)==48);
    vector<Plan> plans;
    vector<simd_float4> contours,extensions;
    #include "rim.inc"
    #include "growth.inc"

    #include "sectors.inc"
    #include "strand.inc"
    #include "roadstead.inc"
    #include "../../../play/homeport/home.inc"
    #include "period.inc"
    #include "occlusion.inc"
    #include "harbour_profiles.inc"
    #include "batteries.inc"
    #include "siege.inc"
    #include "terrace.inc"
    #include "../../../play/landmark/mark.inc"
    #include "buoy.inc"
    Buf frontage,occupiedLots,courtyardTrees;
    PS skyline,blockCast,blockMirror;
    Tex streetLight;
    bool shadowBlank=false;
    // 街上的影子图：每处最高的东西有多高，顺着太阳铺到地上。图钉在世界里，记着图心、太阳斜多少、哪几座城露出多少，
    // 这几样没变就一直用。别把水、船、颜色画进来
    struct ShadowKey {array<int,4> sites,shape;simd_float2 ray{9,9};passage::V centre{-1e9,0};};
    ShadowKey shadowKey{};
    // 量真机：COAST_AB=几样相加，同一趟里每十格照旧画法、每十格照新的，配 STREAM_LOG=1，日志交给 play/landmark/qa/对半.py。
    // 1 近岸的水不分场面 2 街上的影子格格画 4 岸的倒影格格画 8 陆地都用全的 16 房子都用全的 32 专属四城都用全的 64 码头货物都用近看的。COAST_ALL=1：一直用旧的，电脑上对图用
    bool oldWay(int which)const{static const int ab=getenv("COAST_AB")?atoi(getenv("COAST_AB")):0;static const bool all=getenv("COAST_ALL");return ab&which&&(all||p.frame/10%2);}
    bool projectionValid=false;
    array<int,4> coastSlots={-1,-1,-1,-1};
    int coastCount=0;
    unsigned lotCount=0;                                    // districts.bin 一共几件，各档的都算
    // 岸上随档位变的都在这里：地形、房子、街面、船、炮台。造海时铺一次，档位变了再铺一次
    void layTowns(){
        const double began=CACurrentMediaTime();const bool seen=!giveWay.moored.empty();
        plans=passage::readTable<Plan>("districts.idx",entries());
        for(int c=0;c<CHART_SITES;c++)if(const int k=look(c);k!=c)plans[c]=plans[k];
        plans.resize(CHART_SITES);
        roofs122.clear();contours=grownTable<simd_float4>("district-ground.bin");
        extensions=grownTable<simd_float4>("district-wings.bin");
        auto pockets=grownTable<simd_float4>("district-gardens.bin",128);
        courtyardTrees=[dev newBufferWithBytes:pockets.data() length:pockets.size()*sizeof(simd_float4) options:MTLResourceStorageModeShared];
        auto lots=grownTable<unsigned char>("district-lots.bin",4096);
        occupiedLots=[dev newBufferWithBytes:lots.data() length:lots.size() options:MTLResourceStorageModeShared];
        auto packed=passage::readTable<Parcel>("districts.bin",lotCount);
        surveyRims(packed);
        auto replaced=loadStrand(lotCount);for(int c=0;c<CHART_SITES;c++)if(look(c)!=c&&stageOf(c)<3)strandRanges[c].yzw=0;
        yieldMarks(packed,replaced);takeHomes(packed,replaced);dressPorts(packed,replaced);layStreets();layLanes();berthTraffic();berthHome();raiseBatteries104();
        groupFrontage(packed);
        frontage=[dev newBufferWithBytes:packed.data() length:packed.size()*sizeof(Parcel) options:MTLResourceStorageModeShared];
        coastSlots.fill(-2);projectionValid=false;stood.at={-1e6f,0};                     // 上一格留着的地形、影子、草木都作废
        if(seen)lookOut();                                   // 半路重铺的：港里停着、走着哪些船当场重认，接着就要照它们摆船队、让路
        if(streamLog)fprintf(stderr,"TOWNS laid in %.1f ms\n",1000*(CACurrentMediaTime()-began));
    }
    void initFrontage(){
        if(nav.sea.ports.size()!=CHART_SITES)throw runtime_error("port count");
        auto all=passage::readTable<Plan>("districts.idx",entries());
        for(size_t k=0;k<all.size();k++){
            auto& site=all[k];
            if(site.span.x!=float(lotCount) && (k>=CHART_SITES||site.span.y))throw runtime_error("waterfront index mismatch");
            lotCount+=unsigned(site.span.y);
            if(k>=CHART_SITES)continue;
            if(!site.span.y){
                if(slot(int(k))<0)throw runtime_error("unregistered port");
                continue;
            }
            if(site.span.y<1||site.span.y>4096||slot(int(k))>=0)throw runtime_error("waterfront index mismatch");
            // Keep the site in the middle third of the normal ship view
            // even when the map coordinate is several cells up a river.
            auto& port=nav.sea.ports[k];
            double bearing=atan2(site.bank.y,site.bank.x);
            double turn=passage::delta(bearing,port.phi);
            port.phi+=turn*.84;
        }
        nav.reset(nav.last);
        initTerraces();initTraffic();initHome();initMarks();initBuoy();initForts();layTowns();
        auto texture=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:1024 height:1024 mipmapped:NO];
        texture.storageMode=MTLStorageModePrivate;
        texture.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        streetLight=[dev newTextureWithDescriptor:texture];
        auto d=[MTLRenderPipelineDescriptor new];
        d.vertexFunction=[lib newFunctionWithName:@"massCastV"];d.fragmentFunction=[lib newFunctionWithName:@"massCastF"];
        auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatR8Unorm;
        a.blendingEnabled=YES;a.rgbBlendOperation=MTLBlendOperationMax;
        a.sourceRGBBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=MTLBlendFactorOne;
        NSError *error=nil;blockCast=[dev newRenderPipelineStateWithDescriptor:d error:&error];
        if(!blockCast)throw runtime_error(error.localizedDescription.UTF8String);
        blockMirror=render(@"blockMirrorV",@"blockMirrorF");
        skyline=render(@"skylineV",@"skylineF");batteryFlagPS=render(@"batteryFlagV",@"batteryFlagF");beaconPS=render(@"beaconV",@"beaconF");
    }
    bool townGlass=false;float townNear=0;                // 城近得能在锚地的水里照出来；近到几分
    void nearbyFrontage(){
        using namespace passage;tickHome();tickMarks();digCanals();
        array<int,4> slots={-1,-1,-1,-1};
        coastCount=0;p.quayMirror=0;townGlass=false;townNear=0;
        for(int i=0;i<(int)plans.size();i++){
            auto& plan=plans[i];if(absent(i)||(!plan.span.y && !strandRanges[i].w && !(homeSpan[i].count&&plan.extent.x)))continue;
            V delta=rel(nav.sea.ports[i].road,nav.pos);
            if(delta.dot(delta)>1030.*1030.)continue;
            if(coastCount>=4)throw runtime_error("too many nearby harbour plans");
            p.quayMirror=max(p.quayMirror,float(1.-smooth(166.,318.,delta.len())));townGlass|=delta.len()<480;townNear=max(townNear,1.f-float(smooth(300.,440.,delta.len())));
            int j=coastCount++;
            slots[j]=i;p.landform[j]=contours[i];p.wings[j]=extensions[i];
            p.district[j]={float(delta.x),float(delta.y),plan.bank.x,plan.bank.y};
            p.apron[j]={plan.bank.z,plan.bank.w,plan.extent.x,plan.extent.y};
            p.reliefTown[j]={plan.extent.z,plan.extent.w,plan.span.z,plan.span.w};
        }
        if(slots!=coastSlots){
            sampledChart=-2;coastSlots=slots;
            for(int j=0;j<coastCount;j++)
                memcpy(p.rim+25*j,rims[slots[j]].data(),sizeof(Rim));
        }
        p.numTowns=coastCount;
    }
    void projectBlocks(Cmd cb){
        castHarbour();
        if(!coastCount){projectionValid=false;return;}
        // Far silhouettes cannot project into the local shadow map. Clear
        // the last nearby town once, then skip empty 1024² passes.
        unsigned casters=0;
        for(unsigned j=0;j<p.numTowns;j++){
            auto q=p.district[j];
            if(q.x*q.x+q.y*q.y<=690.f*690.f)casters|=1u<<j;
        }
        if(!casters && shadowBlank)return;
        shadowBlank=!casters;
        // 太阳挪到影子差不到半格、船离图心不到 12 步，用旧的
        const auto &sun=sunChart97;const simd_float2 ray=simd_float2{sun.x,-sun.z}/max(.36f,sun.y);
        passage::V off=passage::rel(nav.pos,shadowKey.centre);
        ShadowKey key{coastSlots,{},ray,shadowKey.centre};
        for(int j=0;j<4;j++){
            const float d=j<coastCount?hypotf(p.district[j].x,p.district[j].y):0;                  // 远近在改变城的样子：零件淡出、整座城往地平线下沉
            key.shape[j]=j<coastCount&&casters>>j&1?int(visibleParts(j))|int(32*clamp((d-247)/147,0.f,1.f))<<14|int(max(0.f,d-526)/2)<<20:-1;
        }
        const bool moved=max(fabs(off.x),fabs(off.y))>12;
        if(moved){key.centre={round(nav.pos.x/16)*16,round(nav.pos.y/16)*16};off=passage::rel(nav.pos,key.centre);}
        const bool reuse=!oldWay(2)&&casters&&projectionValid&&p.frame>45&&!moved&&key.sites==shadowKey.sites&&key.shape==shadowKey.shape&&simd_length(ray-shadowKey.ray)<(dayLength>0?.014f:.003f);
        if(!reuse)shadowKey=key;
        p.castFrom={shadowKey.ray.x,shadowKey.ray.y,float(off.x),float(off.y)};
        if(reuse)return;
        projectionValid=casters!=0;
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        auto c=pass.colorAttachments[0];c.texture=streetLight;
        c.loadAction=MTLLoadActionClear;c.clearColor=MTLClearColorMake(0,0,0,0);
        c.storeAction=MTLStoreActionStore;
        auto r=[cb renderCommandEncoderWithDescriptor:pass];
        // cityProjection undoes the lens transform. Cast in a unit view
        // so bobbing, zoom and camera lead cannot invalidate the height map.
        auto cast=p;
        cast.focus={0,0};cast.eye=0;cast.chart.z=1;
        [r setRenderPipelineState:blockCast];[r setVertexBytes:&cast length:sizeof(cast) atIndex:0];
        for(unsigned j=0;j<p.numTowns;j++){
            auto &plan=plans[coastSlots[j]];
            if(!(casters&(1u<<j)) || !visibleParts(j) || homeCleared(coastSlots[j]))continue;
            [r setVertexBytes:&j length:4 atIndex:3];
            [r setVertexBuffer:frontage offset:unsigned(plan.span.x)*sizeof(Parcel) atIndex:1];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:54 instanceCount:visibleParts(j)];
        }
        [r setVertexBytes:&cast length:sizeof(cast) atIndex:0];drawTerraces(r,2,cast);drawHome(r,2,cast);
        shadeBatteries104(r,cast);
        [r setVertexBytes:&cast length:sizeof(cast) atIndex:0];drawStrand(r,true,false);
        [r endEncoding];
    }
    void drawFrontage(id<MTLRenderCommandEncoder> r,bool mirror=false){
        [r setDepthStencilState:ztest];if(still9!=2)drawBatteries104(r,mirror);if(!mirror&&still9!=1)flyBatteries104(r);
        [r setRenderPipelineState:(mirror?blockMirror:skyline)];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];
        [r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];if(!mirror)bindHomes(r);
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];if(!coastCount)return;
        if(still9==2){drawTerraces(r,0,p);drawStrand(r,false,false);return;}
        for(unsigned j=0;j<p.numTowns;j++){
            auto &plan=plans[coastSlots[j]];
            auto d=p.district[j];float x=d.x*p.world.z+d.y*p.world.w;
            float z=d.x*p.world.w-d.y*p.world.z+p.focus.y/p.chart.z;
            float reach=plan.bank.z+plan.extent.y+plan.extent.x+28;
            if(z+reach<0||fabsf(x)>(slope()+.084f)*z+1.5f*reach||homeCleared(coastSlots[j]))continue;
            [r setVertexBytes:&j length:4 atIndex:3];
            auto site=coastSlots[j];
            drawSections(r,j,blockSectors[site],frontage,unsigned(plan.span.x),visibleParts(j),54);
        }
        drawTerraces(r,mirror?1:0,p);if(!mirror)drawPaving(r);drawHome(r,mirror?1:0,p);
        if(still9!=1)drawStrand(r,false,mirror);
    }
