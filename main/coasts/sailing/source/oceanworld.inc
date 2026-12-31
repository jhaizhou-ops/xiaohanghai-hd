    passage::Pilot nav{getenv("ORIGIN")?atoi(getenv("ORIGIN")):11};
    int chartSlot=-1;
    Buf worldGrid,elevations;
    CS terrain,makeTypes,makeShoals;
    Tex types,shoals,plumes;                                   // shoals：近岸的水要的三样，见 shoalMap
    simd_float2 tileCentre={-10000,-10000};
    unsigned bankUpdates=0;
    static float chartCell(float coord,unsigned span){
        return float((unsigned(coord)+span/2)/span);
    }
    void coastTypes(id<MTLComputeCommandEncoder> e){
        [e setTexture:types atIndex:12];
        if(nav.lastGap>1810.)return;
        simd_float2 key={chartCell(p.world.x,96),chartCell(p.world.y,96)};
        if(simd_length_squared(tileCentre-key)==0)return;
        tileCentre=key;bankUpdates++;
        [e setTexture:plumes atIndex:14];
        [e setComputePipelineState:makeTypes];
        [e dispatchThreads:MTLSizeMake(384,384,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
        [e setComputePipelineState:makeShoals];[e setTexture:shoals atIndex:13];
        [e dispatchThreads:MTLSizeMake(384,384,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
    }
    struct Block { float x,y,r; };
    vector<Block> shoreBlocks;
    // 每块地用得着什么（shoreUse 打的标）。显卡写、过两三格才读得到：没到之前整块照全的画，画面一样，只是贵些
    struct GroundUse {Buf use;atomic<unsigned> ready{0};};
    shared_ptr<array<GroundUse,4>> groundUse=make_shared<array<GroundUse,4>>();Buf blockCells;CS markShore;array<PS,20> ground;
    unsigned marked=0,markedFrom=1,markedAt=0;                      // 打过几遍；这片网格是从第几遍算起的；上一遍在哪一格
    void useShore(id<MTLComputeCommandEncoder> e,Cmd cb,bool moved){
        if(moved)markedFrom=marked+1;else if(p.frame-markedAt<15)return;
        const unsigned mine=++marked;markedAt=p.frame;auto &m=(*groundUse)[mine%4];m.ready=0;memset(m.use.contents,0xff,shoreBlocks.size());      // 先填成没打过：有的手机编不动这一道，整道跳过，照样会报做完，读到零就当哪块都没地，陆地一闪一闪（内测 某位玩家）
        [e setComputePipelineState:markShore];[e setBuffer:elevations offset:0 atIndex:1];[e setBuffer:m.use offset:0 atIndex:2];[e setBuffer:blockCells offset:0 atIndex:3];
        [e setBytes:coastSlots.data() length:sizeof(coastSlots) atIndex:4];[e setTexture:types atIndex:12];
        [e dispatchThreads:MTLSizeMake(shoreBlocks.size(),1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
        auto keep=groundUse;[cb addCompletedHandler:^(Cmd){(*keep)[mine%4].ready=mine;}];
    }
    const unsigned char *shoreMarks()const{
        for(unsigned k=marked;k>=markedFrom&&k+3>marked&&k;k--)if((*groundUse)[k%4].ready==k){const auto use=static_cast<const unsigned char*>((*groundUse)[k%4].use.contents);return *use==0xff?nullptr:use;}      // 标最多到 63
        return nullptr;
    }
    // Keep the sample halo for normals but submit only blocks intersecting
    // the camera's horizontal wedge. Adjacent visible blocks are coalesced.
    void submitShore(id<MTLRenderCommandEncoder> r){
        constexpr unsigned span=10*10*6;
        float c=p.world.z,s=p.world.w;
        const unsigned lift=unsigned(p.loft.y),step=24u<<lift;const float grow=float(1u<<lift),sea=1660/p.loft.x;float x0=chartCell(p.world.x,step)*step-p.world.x,y0=chartCell(p.world.y,step)*step-p.world.y;
        float ex=x0*c+y0*s+p.focus.x/p.chart.z,ez=x0*s-y0*c+p.focus.y/p.chart.z;
        const float open=slope()+.024f;
        unsigned count=0,base=0;
        auto emit=[&](){
            if(!count)return;
            [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt32 indexBuffer:worldGrid indexBufferOffset:base*sizeof(unsigned)];
            count=0;
        };
        const float high=aloft97();static const bool FARLAND=getenv("FARLAND");      // 不分远近，出对照用
        const auto use=shoreMarks();
        // 一种用处一笔：0 到 7 是沙滩、农田、城区的组合，8 是远山，9、10 跟前有挖开的运河，9 别的都用不着、10 全带着、11 整块都是挖出来的坡，12 到 19 同 0 到 7、整块都在四百以内（groundColour 的 need）
        array<vector<unsigned>,20> piles;const unsigned all=p.canal.x>0||p.canal.y>0?10:7;
        for(unsigned j=0;j<shoreBlocks.size();j++){
            if(use&&!(use[j]&8))continue;
            auto b=shoreBlocks[j];b.x*=grow;b.y*=grow;b.r*=grow;
            float x=ex+c*b.x+s*b.y,z=ez+s*b.x-c*b.y;
            float radius=(fabsf(c)+fabsf(s))*b.r;
            if(z+radius<0 || fabsf(x)-radius>open*(z+radius) || z-radius>sea)continue;
            // Avoid submitting inner blocks well offshore. The margin
            // includes local port carving and the full normal halo.
            if(nav.lastGap>590 && (x*x+z*z)<(nav.lastGap-370.f)*(nav.lastGap-370.f))continue;
            const float gap=hypotf(x,z)+560*high,wide=1.4143f*b.r;      // 镜头升高，近处的地也慢慢换成远山那种画法，见 groundColour
            piles[oldWay(8)?all:gap-wide>=522?8:!use?all:use[j]&16?(use[j]&32&&gap+wide<395?11:use[j]&7?10:9):(use[j]&7)+(gap+wide<395&&!FARLAND?12:0)].push_back(j);
        }
        for(unsigned k=0;k<piles.size();k++)if(!piles[k].empty()){
            [r setRenderPipelineState:ground[k]];
            for(unsigned j:piles[k]){if(base+count!=j*span){emit();base=j*span;}count+=span;}
            emit();
        }
    }
    static constexpr unsigned terrainPitch=163,planeSize=terrainPitch*terrainPitch;
    // Reuse the view's height samples inside the guard band. Wave energy,
    // moving shadows, tree billboards and foam stay live every frame.
    simd_float2 sampledCentre{},sampledAxis{},sampledFocus{};
    float sampledMask=-1,sampledLift=-1,sampledThin=1;
    int sampledChart=-2;
    array<float,4> sampledPages{};
    bool disableReuse=getenv("RESAMPLE_LAND")!=nullptr;
    unsigned gridRefreshes=0,gridHits=0;
    void sampleLand(id<MTLComputeCommandEncoder> e,Cmd cb){
        if(nav.lastGap>1810/p.loft.x){sampledChart=-2;return;}
        const unsigned step=24u<<unsigned(p.loft.y);
        simd_float2 centre={chartCell(p.world.x,step),chartCell(p.world.y,step)};
        simd_float2 axis={p.world.z,p.world.w};
        simd_float2 focus=p.focus/p.chart.z;
        // reliefAt modifies ground only beyond smoothstep(.76,.995,...).
        // A completed asynchronous upload by itself cannot change the height
        // field. Keep the explicit invalidations for pages and rural districts.
        float mask=max(.76f,p.worldWeight);
        int terrainSlot=p.worldWeight>.76f?chartSlot:-1;
        array<float,4> pages;
        for(int i=0;i<4;i++)pages[i]=p.sites[i].z+4096.f*p.sites[i].w;
        if(!disableReuse && p.frame>45 && sampledChart==terrainSlot && sampledMask==mask && sampledLift==ceilf(p.loft.y)+4*floorf(p.loft.y) && fabsf(sampledThin/p.loft.x-1)<.06f &&
           simd_length_squared(centre-sampledCentre)==0 && pages==sampledPages &&
           simd_length_squared(axis-sampledAxis)<.0016f &&
           simd_length_squared(focus-sampledFocus)<16.f*(1u<<2*unsigned(p.loft.y))){
            gridHits++;bool plain=false;                      // 有座城正在进出视野，它背后的山跟着让（givingWay）
            for(unsigned j=0;j<p.numTowns;j++){const float r=simd_length(p.district[j].xy);plain|=r>755&&r<1032;}
            if(nav.lastGap>1018&&!plain)return;
            const unsigned from=plain?planeSize:3*planeSize;[e setBytes:&from length:4 atIndex:3];
            [e setComputePipelineState:terrain];[e setBuffer:elevations offset:0 atIndex:1];
            [e setTexture:planet atIndex:0];[e setTexture:approaches atIndex:1];[e setTexture:noise atIndex:2];
            [e dispatchThreads:MTLSizeMake(5*planeSize-from,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];useShore(e,cb,false);return;
        }
        sampledCentre=centre;sampledAxis=axis;sampledFocus=focus;
        sampledMask=mask;sampledChart=terrainSlot;sampledPages=pages;sampledLift=ceilf(p.loft.y)+4*floorf(p.loft.y);sampledThin=p.loft.x;
        gridRefreshes++;
        const unsigned from=0;[e setBytes:&from length:4 atIndex:3];
        [e setComputePipelineState:terrain];[e setBuffer:elevations offset:0 atIndex:1];
        [e setTexture:planet atIndex:0];[e setTexture:approaches atIndex:1];[e setTexture:noise atIndex:2];
        [e dispatchThreads:MTLSizeMake(5*planeSize,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];useShore(e,cb,true);
    }
    Tex planet,approaches;
    int acrossAtlas=1;
    PS woods,shingle,rockMist;
    Tex groveCrowns,wetPlants;
    void drawRockMist(id<MTLRenderCommandEncoder> r){
        if(nav.lastGap>=225.|| (p.rough<.28f && p.breeze.z<1.17f))return;
        [r setRenderPipelineState:rockMist];[r setDepthStencilState:zread];
        [r setVertexBuffer:stones offset:0 atIndex:1];[r setVertexTexture:planet atIndex:0];
        [r setFragmentTexture:noise atIndex:0];
        [r drawPrimitives:MTLPrimitiveTypeTriangle indirectBuffer:stoneArgs indirectBufferOffset:32];
    }
    CS findReefs,emptyBeach;
    Buf stones,stoneArgs,stoneCorners,treeCards;
    #include "footprints.inc"

    // What stands on the shore is chosen again only when the view has moved a
    // step, less than its culling margin and far less than its fades can show.
    struct Stand {simd_float2 at={-1e6f,0},axis={0,0},focus={0,0};float weight=0,veil=0;unsigned ground=0,towns=0;array<int,4> slots{};} stood;
    bool shoreMoved=true;
    bool bald97()const{return p.loft.x<=.55f&&grain97()<=.75f;}      // 树片都缩没了，见 ocean.metal 的 leafy97
    void placeReefs(id<MTLComputeCommandEncoder> e){
        shoreMoved=true;
        if(nav.lastGap>=1010.||bald97()){stood.at={-1e6f,0};return;}
        Stand now{{p.world.x,p.world.y},{p.world.z,p.world.w},p.focus/p.chart.z,p.worldWeight,.84f*p.climate.z+.09f*p.overcast+.1f*min(grain97(),4.f)*(p.loft.x<1),gridRefreshes,unsigned(p.numTowns),coastSlots};
        shoreMoved=disableReuse || p.frame<=45 || now.ground!=stood.ground || now.towns!=stood.towns || now.slots!=stood.slots ||
            simd_length_squared(now.at-stood.at)>.09f || simd_length_squared(now.axis-stood.axis)>9e-6f ||
            simd_length_squared(now.focus-stood.focus)>.09f || fabsf(now.weight-stood.weight)>.004f || fabsf(now.veil-stood.veil)>.004f;
        if(!shoreMoved)return;
        stood=now;
        [e setComputePipelineState:emptyBeach];[e setBuffer:stoneArgs offset:0 atIndex:1];
        [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
        [e setTexture:planet atIndex:0];[e setTexture:approaches atIndex:1];[e setTexture:noise atIndex:2];
        [e setBuffer:elevations offset:0 atIndex:5];
        struct{array<int,4> slots;simd_float4 keep[4],marks[4],ports[3];} ground{coastSlots,{},{},{}};      // the harbours in sight, and the batteries' own ground; then the landmarks' and the nearest ports, for the farms
        for(int n=0;auto &b:batteries104)if(auto d=passage::rel(b.at,nav.pos);b.stands&&n<4&&d.dot(d)<520*520)ground.keep[n++]={float(d.x),float(d.y),30,0};
        scoutFarms(e,ground.marks,ground.ports);[e setBytes:&ground length:sizeof(ground) atIndex:4];
        if(nav.lastGap<282.){
            [e setBuffer:rockRoom offset:0 atIndex:3];
            [e setComputePipelineState:findReefs];[e setBuffer:stones offset:0 atIndex:2];
            [e dispatchThreads:MTLSizeMake(160*160,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];
        }
        [e setBuffer:courtyardTrees offset:0 atIndex:6];
        [e setBuffer:occupiedLots offset:0 atIndex:3];
        [e setBuffer:farmyard offset:0 atIndex:7];[e setComputePipelineState:groveList];[e setBuffer:treeInstances offset:0 atIndex:2];
        [e dispatchThreads:MTLSizeMake(160*160+4*128+240*240,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];
    }
    // 量岸：LAND_DUMP=文件，把周围 1536 个单位见方、每 1.5 一点的岸线存下来。查船身进没进陆地用，玩的时候不跑
    CS drawnShore;Buf shoreOut;passage::V shoreAt{-1e9,0};
    void dumpShore(id<MTLComputeCommandEncoder> e,Cmd cb){
        // LAND_SWEEP=点名单（一行一处：海图坐标、停几帧再量（等城装上）、船头朝哪，LAND_OUT=写到哪：一帧搬一处，每处 512 见方、3 一点，每点四个半精度数，见 seenLand
        if(static const char *const list=getenv("LAND_SWEEP");list){
            struct Stop{passage::V at;int wait;double yaw;};static vector<Stop> stops=[&]{vector<Stop> v;ifstream f(list);for(Stop q;f>>q.at.x>>q.at.y>>q.wait>>q.yaw;)v.push_back(q);return v;}();static size_t k=0;static int left=0;static FILE *out=fopen(getenv("LAND_OUT"),"wb");
            if(p.frame<45||k>stops.size())return;if(left>0){left--;return;}
            if(static int again=0;k&&passage::rel({p.world.x,p.world.y},stops[k-1].at).len()>1){      // 港里来往的船路过，会把她顶开：钉回去，等它过去再量
                if(++again>400){fprintf(stderr,"LAND_SWEEP 第 %zu 处 %.0f,%.0f 船老给挪到 %.0f,%.0f，量歪了\n",k,stops[k-1].at.x,stops[k-1].at.y,p.world.x,p.world.y);abort();}nav.face(stops[k-1].at,stops[k-1].yaw);nav.sail=nav.speed=0;return;}else again=0;
            // LAND_ROCKS=1：改存礁石。船跟前 270 以内的一块不漏（视野那道筛子拿 focus 放过去），每处：坐标两个双精度、几块、每块 x y 半径 顶多高
            if(static const bool rocks=getenv("LAND_ROCKS");k&&rocks){
                Buf o=[dev newBufferWithLength:160*160*32 options:MTLResourceStorageModeShared],c=[dev newBufferWithLength:160 options:MTLResourceStorageModeShared];auto q=p;q.focus.y=1e5f;
                [e setComputePipelineState:findReefs];[e setBytes:&q length:sizeof q atIndex:0];[e setBuffer:c offset:0 atIndex:1];[e setBuffer:o offset:0 atIndex:2];[e setBuffer:rockRoom offset:0 atIndex:3];[e setBuffer:elevations offset:0 atIndex:5];
                struct{array<int,4> slots;simd_float4 keep[4];} g{coastSlots,{}};[e setBytes:&g length:sizeof g atIndex:4];
                [e setTexture:planet atIndex:0];[e setTexture:approaches atIndex:1];[e setTexture:noise atIndex:2];[e setTexture:types atIndex:12];
                [e dispatchThreads:MTLSizeMake(160*160,1,1) threadsPerThreadgroup:MTLSizeMake(128,1,1)];const std::array<double,2> from{p.world.x,p.world.y};
                [cb addCompletedHandler:^(Cmd){const int m=((const int*)c.contents)[25];fwrite(from.data(),8,2,out);fwrite(&m,4,1,out);const auto *t=(const float*)o.contents;const auto *h=(const _Float16*)o.contents;
                    for(int i=0;i<m;i++){const float r[4]={t[8*i],t[8*i+1],float(h[16*i+8]),t[8*i+2]+float(h[16*i+9])};fwrite(r,4,4,out);}fflush(out);}];
            }else if(k){if(!drawnShore)drawnShore=compute(@"seenLand");const int n=512;Buf o=[dev newBufferWithLength:n*n*8 options:MTLResourceStorageModeShared];const simd_float4 grid={3,float(n),0,0};
                [e setComputePipelineState:drawnShore];[e setBytes:&p length:sizeof p atIndex:0];[e setBuffer:o offset:0 atIndex:1];[e setBytes:&grid length:16 atIndex:2];
                [e setTexture:planet atIndex:0];[e setTexture:approaches atIndex:1];[e setTexture:noise atIndex:2];[e setTexture:types atIndex:12];
                [e dispatchThreads:MTLSizeMake(n,n,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];const std::array<double,2> from{p.world.x,p.world.y};
                [cb addCompletedHandler:^(Cmd){fwrite(from.data(),8,2,out);fwrite(o.contents,8,n*n,out);fflush(out);}];}
            if(k<stops.size()){nav.face(stops[k].at,stops[k].yaw);nav.berthed=false;nav.sail=nav.speed=0;nav.view=stops[k].yaw;nav.cameraRig.reset(nav.view);left=stops[k].wait;}k++;return;
        }
        static FILE *to=getenv("LAND_DUMP")?fopen(getenv("LAND_DUMP"),"wb"):nullptr;if(!to||p.frame<45||passage::rel(nav.pos,shoreAt).len()<300)return;
        shoreAt=nav.pos;if(!drawnShore)drawnShore=compute(@"drawnShore");
        const int n=1024;Buf out=[dev newBufferWithLength:n*n*8 options:MTLResourceStorageModeShared];const simd_float4 grid={1.5f,float(n),0,0};
        [e setComputePipelineState:drawnShore];[e setBytes:&p length:sizeof p atIndex:0];[e setBuffer:out offset:0 atIndex:1];[e setBytes:&grid length:16 atIndex:2];
        [e setTexture:planet atIndex:0];[e setTexture:approaches atIndex:1];[e setTexture:noise atIndex:2];[e setTexture:types atIndex:12];
        [e dispatchThreads:MTLSizeMake(n,n,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        const double at[2]={p.world.x,p.world.y};const std::array<double,2> from{at[0],at[1]};
        [cb addCompletedHandler:^(Cmd){fwrite(from.data(),8,2,to);fwrite(out.contents,8,n*n,to);fflush(to);}];
    }
    #include "stream.inc"
    #include "frontage.inc"

    void initWorld(){
        p.frame=0;
        sharedCoast();readGrown();foresee103();initFrontage();open103();
        int origin=slot(nav.last);
        if(origin>=0){
            spare=fetch(dev,uploads,nav.last);
            if(spare){standby=origin;activate();}
        }
        auto upload=[&](int w,int h,const void* data){
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Float width:w height:h mipmapped:NO];
            desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageShaderRead;
            auto tex=[dev newTextureWithDescriptor:desc];
            [tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:data bytesPerRow:w*4];return tex;
        };
        if(!(planet=shelf_find(@"planet"))){
            const auto& world=nav.sea.field;
            // Only the rendering copy uses the island envelope.
            // 地势表按陆地格一个挨一个排，是照没开峡的海图排的：先换回原样对上号，再开峡
            vector<passage::Pair> display(world.begin(),world.end());size_t j=0;const auto cuts=passage::cuts();
            for(auto &c:cuts)display[c.cell].d=c.was;
            for(int k=0;k<passage::Canals;k++)if(passage::Ocean::dug>>k&1)for(auto &c:passage::canal(k))display[c.cell].d=c.was;      // 运河在画面上由 canalCut 挖，这份一直是没挖的样子：先通了再进出城也一样
            size_t count=count_if(display.begin(),display.end(),[](const auto& cell){return cell.d<0;});
            auto relief=passage::readTable<unsigned char>("district-relief.u8",count);
            for(auto &cell:display)if(cell.d<0)cell.h=relief[j++];
            for(auto &c:cuts)display[c.cell].d=c.d;
            struct Mouth {uint32_t cell;float gap;};
            auto land=[&](uint32_t cell){float d=world[cell].d;for(int k=0;k<passage::Canals;k++)if(passage::Ocean::dug>>k&1)for(auto &c:passage::canal(k))if(c.cell==cell)d=c.was;return d;};
            std::ifstream file("assets/inlets.bin",std::ios::binary);
            Mouth mouth;vector<Mouth> mouths;
            auto strait=[&](uint32_t cell){auto i=std::lower_bound(cuts.begin(),cuts.end(),cell,[](const passage::Cut &a,uint32_t b){return a.cell<b;});return i!=cuts.end()&&i->cell==cell&&i->d>0;};      // 开峡开到了这条河的口上：已经是海，不用再挖
            while(file.read((char*)&mouth,sizeof mouth)){
                if(strait(mouth.cell))continue;
                if(mouth.cell>=display.size()||land(mouth.cell)>=0||!std::isfinite(mouth.gap))
                    throw std::runtime_error("bad inlet");
                display[mouth.cell].d=mouth.gap;mouths.push_back(mouth);
            }
            // No land lies further from water than its river does plus the way
            // to the river. Without this the hills beside a mouth keep their
            // old depth and it cuts them like a trench. Cells within 1.5 of the
            // shore stay as they are, so the waterline does too.
            for(auto& m:mouths)for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++){
                int column=int(m.cell%2500),row=int(m.cell/2500)+y;
                if(row<0||row>=1250)continue;
                auto& cell=display[size_t(row)*2500+size_t((column+x+2500)%2500)];
                cell.d=max(float(cell.d),min(-1.5f,m.gap-hypotf(x,y)));
            }
            planet=upload(2500,1250,display.data());shelf_put(@"planet",planet);
        }
        int count=int(nav.sea.pilot.size());
        acrossAtlas=int(ceil(sqrt(double(count))));
        int w=acrossAtlas*256,h=256*((count+acrossAtlas-1)/acrossAtlas);
        if(!(approaches=shelf_find(@"approaches"))){
        vector<passage::Pair> sheet(w*h);
        // The shader needs chart distance in R. Reuse G in this *render
        // copy* to bound the complete rock cluster by the navigable set.
        // Two linear passes give Chebyshev distance to a water corner or
        // patch boundary. Never alter the navigator's original paired fields.
        vector<int> reach(256*256);
        for(int i=0;i<count;i++){
            auto src=nav.sea.detail.data()+i*65536;
            for(int row=0;row<256;row++)for(int x=0;x<256;x++){
                int j=row*256+x;
                if(!x||!row||x==255||row==255||src[j].h>=passage::keel)reach[j]=0;
                else reach[j]=1+min(min(reach[j-1],reach[j-256]),min(reach[j-257],reach[j-255]));
            }
            for(int row=254;row>=1;--row)for(int x=254;x>=1;--x){
                int j=row*256+x;
                reach[j]=min(reach[j],1+min(min(reach[j+1],reach[j+256]),min(reach[j+257],reach[j+255])));
            }
            for(int row=0;row<256;row++){
                auto dst=sheet.data()+((i/acrossAtlas)*256+row)*w+(i%acrossAtlas)*256;
                for(int x=0;x<256;x++){
                    int j=row*256+x;
                    dst[x]={src[j].d,(_Float16)(2*reach[j])};
                }
            }
        }
        approaches=upload(w,h,sheet.data());shelf_put(@"approaches",approaches);
        }
        vector<unsigned> indices;vector<int> cells;
        for(int layer=0;layer<5;layer++)for(int j=-80;j<80;j+=10)for(int i=-80;i<80;i+=10){
            if(layer&&i>=-40&&i<40&&j>=-40&&j<40)continue;
            float pitch=1.5f*float(1<<layer);
            shoreBlocks.push_back({(i+5)*pitch,(j+5)*pitch,6.f*pitch});cells.insert(cells.end(),{i,j,layer});
            for(int y=j;y<j+10;y++)for(int x=i;x<i+10;x++){
                unsigned k=layer*planeSize+(y+81)*terrainPitch+(x+81);
                for(unsigned offset:{0u,terrainPitch,1u,1u,terrainPitch,terrainPitch+1})indices.push_back(k+offset);
            }
        }
        if(!(plumes=shelf_find(@"plumes"))){
            // Expand the sparse drainage field only at load. The moving
            // sediment cache consults it on a chart-cell crossing.
            vector<unsigned char> suspended(2500*1250);
            std::ifstream file("assets/plumes.bin",std::ios::binary);
            if(!file)throw runtime_error("missing sediment data");
            uint32_t pixel;
            while(file.read((char*)&pixel,sizeof pixel))suspended.at(pixel&0xffffffu)=pixel>>24;
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:2500 height:1250 mipmapped:NO];
            desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageShaderRead;
            plumes=[dev newTextureWithDescriptor:desc];
            [plumes replaceRegion:MTLRegionMake2D(0,0,2500,1250) mipmapLevel:0 withBytes:suspended.data() bytesPerRow:2500];shelf_put(@"plumes",plumes);
        }
        types=make(384,384,MTLPixelFormatRGBA8Unorm);
        makeTypes=compute(@"deposits");makeShoals=compute(@"shoalMap");shoals=make(384,384,MTLPixelFormatRGBA8Unorm,3);
        terrain=compute(@"terrainSamples");markShore=compute(@"shoreUse");
        blockCells=shelf_bytes(dev,cells.data(),cells.size()*4);for(auto &m:*groundUse)m.use=[dev newBufferWithLength:shoreBlocks.size() options:MTLResourceStorageModeShared];
        elevations=[dev newBufferWithLength:5*planeSize*4 options:MTLResourceStorageModePrivate];
        worldGrid=shelf_bytes(dev,indices.data(),indices.size()*4);
        stones=[dev newBufferWithLength:160*160*32 options:MTLResourceStorageModePrivate];
        initImprint();
        stoneArgs=[dev newBufferWithLength:160 options:MTLResourceStorageModePrivate];
        const uint16_t cards[18]={0,1,2,2,1,5,6,7,8,8,7,11,12,13,14,14,13,17};treeCards=[dev newBufferWithBytes:cards length:sizeof cards options:MTLResourceStorageModeShared];     // 一张片四个角，见 cardCorner
        vector<uint16_t> corners;
        for(int k=0;k<3;k++)for(int j=0;j<4;j++)for(int i=0;i<8;i++){
            auto at=[&](int ring,int side){return uint16_t(k*40+ring*8+side%8);};
            corners.insert(corners.end(),{at(j,i),at(j,i+1),at(j+1,i)});
            if(j<3)corners.insert(corners.end(),{at(j,i+1),at(j+1,i+1),at(j+1,i)});
        }
        stoneCorners=[dev newBufferWithBytes:corners.data() length:corners.size()*2 options:MTLResourceStorageModeShared];
        rockMist=render(@"rockPuffV",@"rockPuffF");
        shingle=render(@"shingleV",@"stoneF");
        emptyBeach=compute(@"emptyBeach");findReefs=compute(@"findReefs");
        woods=render(@"woodsV",@"woodsF");
        initFarms();
        for(int k=0;k<20;k++)ground[k]=render(@"worldV",[NSString stringWithFormat:@"worldF%d",k<9?k:k<10?16:k<11?23:k<12?48:52+k]);
        nav.surveyor=!getenv("NO_SURVEYOR");nav.skipper=!getenv("NO_CAPTAIN");
        if(getenv("DEST")){
            nav.select(atoi(getenv("DEST")));
        }
        else if(getenv("OFFING_WATCH") && (nav.last==18||nav.last==22||nav.last==54)){
            // Optional playable start. Only the initial position and helm are
            // set; all movement thereafter uses the ordinary manual pilot.
            auto a=plans[nav.last].bank;
            passage::V x={a.x,a.y},z={a.y,-a.x};
            double phi=atan2(a.y,a.x);
            bool east=nav.last==54,horn=nav.last==22;
            auto start=nav.pos+x*(east?-264.:horn?84.:-9.)+z*(east?-145.:horn?-262.:-268.);
            if(nav.sea.distance(start)<passage::keel)throw runtime_error("invalid offshore viewpoint");
            nav.pos=start;nav.lastGap=nav.sea.distance(start);nav.minimum=nav.lastGap;
            nav.nearby=-1;nav.view=phi+(east?1.29:horn?-.23:.21);
            nav.course=nav.order=phi+(east?-M_PI_2:horn?M_PI:0.);
            nav.cameraRig.reset(nav.view);nav.cameraRig.lock(nav.view);nav.sail=.61;
        }
        else if(getenv("AT_ANCHOR"))nav.sail=0;
        // Films and tests may open anywhere on the chart: AT97=x,y,view,course.
        if(auto at=getenv("AT97")){
            double x,y,v,c=0;int n=sscanf(at,"%lf,%lf,%lf,%lf",&x,&y,&v,&c);
            if(n<3)throw runtime_error("AT97=x,y,view[,course]");
            nav.pos={x,y};nav.lastGap=nav.minimum=nav.sea.distance(nav.pos);nav.nearby=-1;
            nav.view=v;nav.course=nav.order=n>3?c:v;nav.cameraRig.reset(v);
        }
        nav.ask=getenv("RATE")&&atof(getenv("RATE"))>1?clamp(lround(atof(getenv("RATE"))/nav.pace),1l,60l)*nav.pace:0;if(getenv("GEAR"))nav.gear=atoi(getenv("GEAR")),nav.ask=0;      // 出片、量尺子用：RATE 直接给总倍数，GEAR 给档位。手机版和启动脚本平时就带着 RATE=1，那不算数，不然档位全被它盖住
    }
    #include "headland.inc"

    float reveal=0;
    void plotWorld(){
        using namespace passage;
        streamPort();nearbyFrontage();
        // Four nearest shoreline masks are enough for this view. The
        // mesh cache operates independently, even on an unmodelled leg.
        array<pair<double,int>,CHART_SITES> order;
        int total=int(nav.sea.pilot.size());
        for(int i=0;i<total;i++){
            auto v=rel(nav.sea.ports[nav.sea.pilot[i]].road,nav.pos);
            order[i]={v.dot(v),i};
        }
        if(total>4)partial_sort(order.begin(),order.begin()+4,order.begin()+total);
        sort(order.begin(),order.begin()+min(total,4),[](auto a,auto b){return a.second<b.second;});
        for(int i=0;i<4;i++){
            if(i>=total){p.sites[i]={1e7f,1e7f,0,0};p.coastAxes[i]={1,0};continue;}
            int k=order[i].second;
            auto& port=nav.sea.ports[nav.sea.pilot[k]];
            auto v=rel(port.road,nav.pos);
            p.sites[i]={float(v.x),float(v.y),128.5f+256*(k%acrossAtlas),128.5f+256*(k/acrossAtlas)};
            auto axis=passage::unit(port.phi);
            p.coastAxes[i]={float(axis.x),float(axis.y)};
        }
        float c=cos(nav.view),s=sin(nav.view);
        p.world={float(nav.pos.x),float(nav.pos.y),c,s};
        const auto L=seenSun97();p.orbit.x=L.x;p.orbit.y=L.y;p.orbit.z=L.z;      // 头转到哪儿，日月就在画面的哪儿
        p.pivot=p.cam+p.focus;
        float k=0;
        p.chart={0,9000,p.scale/.699f,0};p.portTurn={1,0};p.cityVisible=0;
        if(chartSlot>=0 && cityTransform(chartSlot,false)){
            auto& port=nav.sea.ports[nav.sea.pilot[chartSlot]];
            double d=rel(port.road,nav.pos).len(),angle=delta(nav.view,port.phi);
            if(d<303.)k=float((1.-smooth(174,303,d))*(1.-smooth(.0,.19,abs(angle))));
        }
        // Fade the regional water into the approved local estuary.
        auto water=waterTone(nav.pos,nav.lastGap);
        p.waterTone={float(water.red),float(water.green),float(water.blue),1.f};
        reveal=p.frame<=45?k:min(k,reveal+1.18f*p.dt);
        p.worldWeight=reveal;p.shoreRange=nav.lastGap;p.rasterCount=samples;
    }
    #include "stillshore.inc"
    void shoreline(id<MTLRenderCommandEncoder> r){
        if(nav.lastGap>1810/p.loft.x)return;
        [r setFragmentTexture:laneAtlas atIndex:15];
        [r setFragmentBytes:coastSlots.data() length:sizeof(coastSlots) atIndex:7];
        [r setFragmentTexture:streetLight atIndex:13];[r setVertexTexture:types atIndex:12];[r setDepthStencilState:ztest];
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];
        [r setVertexTexture:planet atIndex:0];[r setVertexTexture:approaches atIndex:1];
        [r setVertexTexture:noise atIndex:2];
        [r setFragmentTexture:imprint atIndex:11];[r setFragmentTexture:stoneAtlas atIndex:3];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];
        [r setFragmentBytes:&p length:sizeof(p) atIndex:0];
        // The woods go first, near ones ahead of far: whatever stands behind a
        // crown is then never shaded.
        const bool leafy=nav.lastGap<1010&&!bald97();        // 高处树片早已缩没（findGrove），田舍也只剩一两个点
        if(leafy&&still9!=2){
            [r setRenderPipelineState:woods];[r setFragmentTexture:groveCrowns atIndex:4];[r setFragmentTexture:wetPlants atIndex:5];
            [r setVertexTexture:skytex atIndex:5];[r setVertexBuffer:treeInstances offset:0 atIndex:1];
            [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexType:MTLIndexTypeUInt16 indexBuffer:treeCards indexBufferOffset:0 indirectBuffer:stoneArgs indirectBufferOffset:140];
            [r setVertexBufferOffset:(160*160+4*128)*32 atIndex:1];
            [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexType:MTLIndexTypeUInt16 indexBuffer:treeCards indexBufferOffset:0 indirectBuffer:stoneArgs indirectBufferOffset:120];plantHome(r);
        }
        // 房子先画：被房子盖住的地面就不用再算
        drawFrontage(r);if(still9!=1)drawTraffic(r,false);
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexTexture:planet atIndex:0];[r setVertexTexture:approaches atIndex:1];[r setVertexTexture:noise atIndex:2];[r setVertexTexture:types atIndex:12];
        [r setFragmentTexture:laneAtlas atIndex:15];[r setFragmentTexture:streetLight atIndex:13];[r setFragmentTexture:imprint atIndex:11];[r setFragmentTexture:stoneAtlas atIndex:3];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];
        [r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:coastSlots.data() length:sizeof(coastSlots) atIndex:7];
        [r setVertexBuffer:elevations offset:0 atIndex:1];
        if(still9!=2)submitShore(r);
        if(still9!=2&&nav.lastGap<282.&&!bald97()){
            [r setRenderPipelineState:shingle];[r setVertexBuffer:stones offset:0 atIndex:1];
            [r setVertexBuffer:stoneCorners offset:0 atIndex:2];[r drawPrimitives:MTLPrimitiveTypeTriangle indirectBuffer:stoneArgs indirectBufferOffset:96];
        }
        if(leafy&&still9!=2)drawFarms(r,false);
    }
