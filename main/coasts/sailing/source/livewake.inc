    // The battle's living water on a voyage. The sheets are laid in ocean axes
    // and the camera turns above them. The sea always keeps real time. Under a
    // faster route clock she passes over it faster than a hull can push water,
    // so the wake is solved at a limited way, `show86` times her own, and then
    // paid out astern: once clear of the hull, water stays where it is.
    float show86=1;
    bool dry120=false; // 正在备战：画的这两张不上屏，水也不留
    bool back98=false; // out of a battle: whatever was on the water before it has gone
    simd_double2 voyageRun86{};
    // How the nearest traffic has sailed, for `traffic87` to lay a wake along.
    struct Track87 {simd_float4 box,node[12];} tracks87[4]{};
    CS printPS87,lanesPS87;Tex print87,lanes87;bool bare87=false;
    void prepareTraffic87(){
        lanesPS87=compute(@"lanes87At");
        printPS87=compute(@"print87At");}
    // Way the print is made at, and way at which a vessel leaves it in full.
    static constexpr float printed87At=12.5f,cruise87=8.5f;
    static constexpr int wide87=512,tall87=341,levels87=4;
    // 尾流底图照什么推出来的。箱子里也记着这几个数，对不上就不用它；推法本身改没改由 pack/wake.py 在编译时真推一遍来比
    static constexpr float recipe87[]={wide87,tall87,levels87,printed87At,10.f,300,11};
    static bool& cook87(){static bool v=getenv("WAKE_NOW")!=nullptr;return v;}      // 不读箱子，当场推：烘底图和新旧对照用。用到才读：安卓上环境比程序晚到
    // 出包前算好的那张。缺了、坏了、对不上都回 nil，叫的人照旧现推
    Tex storedPrint87(){
        Pack k;if(cook87()||!pack_open(&k,"assets/wake.pack"))return nil;
        const auto level=[](int i){return simd_int2{wide87>>i,tall87>>i};};
        bool ok=k.head->format==PACK_BYTES&&k.head->parts==levels87+2&&k.part[levels87].raw==sizeof(recipe87)+8;uint8_t was[sizeof(recipe87)+8];uint64_t owed=0;
        ok=ok&&pack_read(&k,levels87,was)&&!memcmp(was,recipe87,sizeof recipe87);if(ok)memcpy(&owed,was+sizeof recipe87,8);for(int i=0;ok&&i<levels87;i++)ok=k.part[i].raw==unsigned(level(i).x*level(i).y*8);
        Tex t=nil;
        if(ok){auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:wide87 height:tall87 mipmapped:YES];d.mipmapLevelCount=levels87;d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;t=[dev newTextureWithDescriptor:d];ok=t!=nil;}
        vector<uint8_t> room(ok?k.part[0].raw:0);
        for(int i=0;ok&&i<levels87;i++)if((ok=pack_read(&k,i,room.data()))){for(size_t at=0;at<k.part[i].raw;at+=8){uint64_t v;memcpy(&v,&room[at],8);owed-=v;}[t replaceRegion:MTLRegionMake2D(0,0,level(i).x,level(i).y) mipmapLevel:i withBytes:room.data() bytesPerRow:level(i).x*8];}
        pack_close(&k);return ok&&!owed?t:nil;              // 各级加起来和箱子里记的总数对得上，才算没坏
    }
    void printTraffic87(id<MTLComputeCommandEncoder> e,simd_float2 ahead,simd_float2 view){
        Craft86 one[1]={{{0,0},ahead,ahead*printed87At,1.f,1.f,unsigned(recipe87[6])}};
        // No traffic yet: the kernel is told so, and is given the sheet it fills.
        [e setBytes:tracks87 length:sizeof(tracks87) atIndex:5];[e setTexture:print87 atIndex:6];
        flowSurf86(e,one,1,merchantBodies,{},view,recipe87[4],int(recipe87[5]),p.t,0,{},true);
        [e setComputePipelineState:printPS87];[e setBytes:surf86 length:sizeof(surf86) atIndex:0];
        [e setTexture:skin86 atIndex:0];[e setTexture:froth86[turn86] atIndex:1];
        for(unsigned i=0;i<levels87;i++){
            [e setTexture:[print87 newTextureViewWithPixelFormat:MTLPixelFormatRGBA16Float textureType:MTLTextureType2D levels:NSMakeRange(i,1) slices:NSMakeRange(0,1)] atIndex:2];
            [e dispatchThreads:MTLSizeMake(wide87>>i,tall87>>i,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        }
        [e setBytes:&p length:sizeof(p) atIndex:0];
    }
    simd_float2 transom86()const{return simd_float2{cosf(p.yaw),sinf(p.yaw)}*sternWaterX[caravel];}
    // Each mark is one bit of water that passed the stern: where the solver has
    // it, and where it lies on the sea. It is dragged along at first and let go
    // within half a ship's length.
    float clear86[64]{};
    void payOut86(simd_float2 stern,simd_float2 step,simd_float2 ground,bool fresh){
        auto &t=trail86;unsigned n=fresh?0:unsigned(t.head.x);
        const float went=simd_length(step);bool apart=false;
        for(unsigned i=1;i<n;i++){
            float free=simd_smoothstep(0.f,14.f,clear86[i]+=went);
            auto slip=step+(ground-step)*free;
            t.node[i]-=simd_float4{slip.x,slip.y,step.x,step.y};
        }
        if(n<2||clear86[1]>1.5f){
            n=min(n+1,64u);
            for(unsigned i=n-1;i>1;i--){t.node[i]=t.node[i-1];clear86[i]=clear86[i-1];}
            if(n<2)n=2;
            t.node[1]={stern.x,stern.y,stern.x,stern.y};clear86[1]=0;
        }
        t.node[0]={stern.x,stern.y,stern.x,stern.y};
        for(unsigned i=1;i<n;i++)apart|=simd_length(t.node[i].xy-t.node[i].zw)>.05f;
        t.head={float(n),apart?1.f:0.f,0,0};
    }
    void stepVoyage86(id<MTLComputeCommandEncoder> e,float dt){
        auto laid=[&](simd_float2 v){return simd_float2{v.x*p.world.z+v.y*p.world.w,v.y*p.world.z-v.x*p.world.w};};
        auto step=laid(p.move);
        const float brisk=churn120;auto way=step/max(dt*brisk,.00001f);      // 船边的水按战钟演，见 surf86.inc
        voyageRun86+=simd_double2{step.x,step.y};
        simd_float2 ahead=laid(simd_float2{cosf(p.yaw),sinf(p.yaw)}),view={p.world.z,p.world.w};
        // 过路船的尾流底图要把水推三百步，慢手机要定住几秒到十几秒，所以出包前就推好了（pack/wake.py），这儿只读。全程序一张，一直留着（1.9 MB）：备战、开打、单挑回来、再出海都直接拿
        if(!print87){static std::mutex gate;static Tex kept;std::lock_guard<std::mutex> l(gate);if((print87=kept)==nil){
            if((print87=storedPrint87())==nil){if(!cook87())fprintf(stderr,"[尾流] 算好的底图读不到或对不上，这一回当场推\n");print87=make(wide87,tall87,MTLPixelFormatRGBA16Float,1,1,true);printTraffic87(e,ahead,view);}
            kept=print87;}}
        // Company and enemies raise the same water, each at her own way. A
        // beaten ship still runs on: her waves last as long as her way does.
        const float pushed=(duel?hurry112:show86)/churn120;      // 别家的船也和我们一个钟
        auto left=[&](int k,simd_float2 v,float size){return beast97(k)?0.f:duel&&fight->went(k)>0?Duel::ease51(1.2f,3.6f,simd_length(v)/size):1.f;};
        Craft86 ships[craft86];ships[0]={{0,0},ahead,way,1.f,left(0,way,1.f),unsigned(p.hull)};
        const int many=wets104();for(int k=0;k<many;k++){
            const auto &s=escorts[wet104(k)];const auto &v=s.view;float size=p.vesselSize[k];
            ships[k+1]={laid(s.at-track),laid(simd_float2{cosf(v.yaw),sinf(v.yaw)}),laid(s.velocity)*pushed,size,left(wet104(k)+1,s.velocity,size),unsigned(v.hull)};
            [e setComputePipelineState:gatherPS86];[e setBuffer:s.body offset:0 atIndex:0];[e setBuffer:mates86 offset:k*256 atIndex:1];
            [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
        }
        owed86+=dt;foam86+=dt*churn120;
        // 航行：六十帧时隔张画才推一回，和碎浪错开着来，免得挤在同一张里；画面慢、船快得一步跨不过去、在快进，就张张都推
        static const bool each120=getenv("EACH120");
        const bool rest120=!duel&&!each120&&!oldWay120(8)&&live86&&dt>0&&(lean(1)?dt<.045f&&owed86<.045f:dt<.02f&&(owed86<.025f||(foamy120&&owed86<.045f)))&&!far86()&&parts86(way,(owed86+dt)*brisk)==1;
        // 海战也隔张推，办法一样；画面掉到每秒三十几张以下就张张推。打海怪的水变得太快，照旧每拍都推
        const bool ready126=beast97(1)?owed86>1.f/70:owed86>(lean(1)&&dt<.045f?1.f/22:1.f/35)&&!(foamy120&&dt<.02f&&owed86<.045f);
        float due=duel?ready126?owed86:0.f:rest120?0.f:owed86;owed86-=due;due*=brisk;
        [e setBytes:tracks87 length:sizeof(tracks87) atIndex:5];[e setTexture:print87 atIndex:6];
        bool fresh=!live86;live86=true;
        payOut86(laid(transom86()),step,laid(simd_float2{p.travelStep.x,p.travelStep.y}),fresh);
        // Into a battle and out of it the ships come into the picture under way:
        // first give the water the last seconds of their run.
        bool ran=fresh&&(duel||back98);if(fresh)back98=false;
        const int parts=ran?dry120?1:31:parts86(way,due);      // 补六秒的历史，走三十一步就够：浪一步走多长都准，紧跟着的预跑再把船边补细。原来一百八十一步，开战要定住小半秒，一多半在这儿。备战那两张不补：水造完就放掉，开打时重来
        if(beast97(1)&&parts)wadeBeast(ran?181/30.f:due,fresh,view);
        flowSurf86(e,ships,many+1,mates86,voyageRun86,view,ran?181/30.f:due,parts,p.t,dt,step,fresh);
        if(duel&&unseen120)return;               // 远处的航迹只给画面看，补拍不画
        // Inside 52 units the near sheet has it all.
        bool none=true;const float near=52.f*p.link45.z;
        for(auto &t:tracks87)none&=t.node[0].z<=0||(simd_reduce_max(simd_abs(t.box))<near);
        if(!none||!bare87){
            [e setComputePipelineState:lanesPS87];[e setBytes:tracks87 length:sizeof(tracks87) atIndex:5];
            [e setTexture:print87 atIndex:6];[e setTexture:lanes87 atIndex:0];
            [e dispatchThreads:MTLSizeMake(512,512,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        }
        bare87=none;
    }
