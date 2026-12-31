    // One active set is bound by the legacy drawing routines. The spare
    // set may be resident or being built, never both. Only the render
    // thread changes bindings. Metal retains submitted resources in flight.
    using Device=id<MTLDevice>;
    using Upload=id<MTLCommandQueue>;
    Upload uploads;
    Tex stoneAtlas;
    bool streamLog=getenv("STREAM_LOG")!=nullptr;
    struct Bundle {
        Buf people=nil,garments=nil,stitches=nil,postures=nil;
        Buf leafIndices=nil,movingIndex=nil,landMesh=nil,landIndices=nil,mirrorIndices=nil;
        Tex paving=nil,relief=nil,localLight=nil,depths=nil;
        unsigned population=0;
        float maxCaster=1;
        vector<Patch> patches,commonPatches,sunPatches,treePatches,mirrorPatches;
        size_t bytes()const{
            size_t n=0;
            for(id<MTLResource> x : {people,garments,stitches,postures,leafIndices,movingIndex,landMesh,landIndices,mirrorIndices})n+=x.allocatedSize;
            for(auto t:{paving,relief,localLight,depths})n+=t.allocatedSize;
            return n;
        }
    };
    struct Import {
        Device gpu;
        Upload channel;
        NSString* base;
        vector<pair<NSString*,Tex>> raw;                    // 刚读进来、还没缩小的图；缩好了才放上架。mip 只缩这里登记过的：谁自己建贴图再叫 mip，都要先 push 进 raw
        NSData* read(NSString* name,size_t stride,size_t count=0){
            NSString *path=[base stringByAppendingPathComponent:name];NSData* a;
            if([name hasSuffix:@".pack"]){size_t n=0;void *p=pack_bytes(path.UTF8String,&n);a=pack_data(p,n);}
            else a=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
            if(!a.length||a.length%stride||(count&&a.length!=stride*count))throw runtime_error(name.UTF8String);
            return a;
        }
        // 一座港的网格箱（pack/mesh.py）里按标签取一样
        Buf part(const Pack& box,uint32_t tag,size_t stride){
            size_t n=0;unique_ptr<void,decltype(&pack_drop)> p(pack_take(&box,tag,&n),&pack_drop);if(!p||!n||n%stride)throw runtime_error("cape.pack");
            Buf b=shelf_bytes(gpu,p.get(),n);if(!b)throw runtime_error("buffer allocation");
            return b;
        }
        Buf buffer(NSString* name,size_t stride){
            auto a=read(name,stride);
            Buf b=shelf_bytes(gpu,a.bytes,a.length);
            if(!b)throw runtime_error("buffer allocation");
            return b;
        }
        Tex image(NSString* name,int w,int h,int layers=1,bool tide=false){
            NSString *key=[base stringByAppendingString:name];if(Tex had=shelf_find(key))return had;
            size_t plane=size_t(w)*h*4;
            auto a=read(name,plane,layers);
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:tide?MTLPixelFormatRG16Float:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:!tide];
            desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageShaderRead;
            if(layers>1){desc.textureType=MTLTextureType2DArray;desc.arrayLength=layers;}
            Tex t=[gpu newTextureWithDescriptor:desc];
            if(!t)throw runtime_error("texture allocation");
            for(int j=0;j<layers;j++)[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 slice:j withBytes:(const char*)a.bytes+j*plane bytesPerRow:w*4 bytesPerImage:plane];
            if(tide)shelf_put(key,t);else raw.push_back({key,t});
            return t;
        }
        // 几座港共用的贴图：压缩好的，小图也在箱子里，读进来就能用（pack/mesh.py 的 skin）
        Tex skin(NSString* name,int layers=1){    // layers 填 0：几层看箱子（房屋的立面款式一直在加）
            NSString *file=[base stringByAppendingString:name];if(Tex had=shelf_find(file))return had;
            Tex t=pack_layers(gpu,file.UTF8String);if(!t||(layers&&int(t.arrayLength)!=layers))throw runtime_error(name.UTF8String);
            shelf_put(file,t);return t;
        }
        void mip(initializer_list<Tex> textures){
            if(none_of(raw.begin(),raw.end(),[&](auto &r){return find(textures.begin(),textures.end(),r.second)!=textures.end();}))return;
            auto cb=[channel commandBuffer];auto blit=[cb blitCommandEncoder];
            for(auto &r:raw)[blit generateMipmapsForTexture:r.second];
            [blit endEncoding];[cb commit];[cb waitUntilCompleted];
            if(cb.status!=MTLCommandBufferStatusCompleted)throw runtime_error("mip upload");
            for(auto &r:raw)shelf_put(r.first,r.second);raw.clear();
        }
        void tiles(NSString* name,vector<Patch>& dst,Buf idx){
            auto a=read(name,sizeof(Patch));
            auto t=static_cast<const Patch*>(a.bytes);
            dst.assign(t,t+a.length/sizeof(Patch));
            for(auto& v:dst)if(!(v.offset>=0&&v.n>=0&&v.offset+v.n<=idx.length/4))throw runtime_error("tile range");
        }
        // 地面的三角：每块里头把常见的料排到前面，记下有多少（portMaterial 的 plain 认这几种）
        Buf commonStuff(Bundle& b,const Pack& held){
            size_t n=0;unique_ptr<void,decltype(&pack_drop)> raw(pack_take(&held,2,&n),&pack_drop);if(!raw||!n||n%12)throw runtime_error("cape.pack");
            auto index=static_cast<array<uint32_t,3>*>(raw.get());auto mesh=static_cast<const char*>(b.landMesh.contents);const size_t points=b.landMesh.length/32;
            auto a=read(@"tiles.bin",sizeof(Patch));auto t=static_cast<const Patch*>(a.bytes);b.patches.assign(t,t+a.length/sizeof(Patch));b.commonPatches=b.patches;
            for(size_t i=0;i<b.patches.size();i++){auto &v=b.patches[i];
                if(!(v.offset>=0&&v.n>=0&&v.offset+v.n<=n/4)||unsigned(v.offset)%3||unsigned(v.n)%3)throw runtime_error("tile range");
                auto from=index+unsigned(v.offset)/3,to=from+unsigned(v.n)/3;
                auto cut=stable_partition(from,to,[&](auto &q){if(q[0]>=points)throw runtime_error("tile range");const int k=int(*reinterpret_cast<const __fp16*>(mesh+32*size_t(q[0])+30));return k==21||(k>=23&&k<=25)||k==27||k==32||k==34||k==37||k==39;});
                b.commonPatches[i].n=float(3*(cut-from));
            }
            Buf out=shelf_bytes(gpu,raw.get(),n);if(!out)throw runtime_error("buffer allocation");return out;
        }
        unique_ptr<Bundle> load(){
            auto obj=make_unique<Bundle>();auto& b=*obj;
            b.people=buffer(@"people.bin",sizeof(TownPerson));b.population=unsigned(b.people.length/sizeof(TownPerson));
            b.garments=buffer(@"people.p32",32);b.stitches=buffer(@"people.tri",2);
            if(b.population>256)throw runtime_error("harbour capacity");
            b.postures=[gpu newBufferWithLength:b.population*48 options:MTLResourceStorageModePrivate];
            if(!b.postures)throw runtime_error("pose allocation");
            // 网格和四张三角表都用收尾过的（cityfront.py），地形、海深、贴图仍取原稿
            NSString *sourceBase=base;
            base=[@"assets/fronts" stringByAppendingPathComponent:sourceBase.lastPathComponent];
            Pack held;if(!pack_open(&held,[base stringByAppendingPathComponent:@"cape.pack"].UTF8String))throw runtime_error("cape.pack");
            unique_ptr<Pack,decltype(&pack_close)> cape(&held,&pack_close);
            b.landMesh=part(held,1,32);b.landIndices=commonStuff(b,held);b.movingIndex=part(held,3,4);

            tiles(@"casters.tiles",b.sunPatches,b.movingIndex);
            b.leafIndices=part(held,4,4);b.mirrorIndices=part(held,5,4);
            tiles(@"trees.tiles",b.treePatches,b.leafIndices);tiles(@"mirror.tiles",b.mirrorPatches,b.mirrorIndices);
            b.localLight=image(@"harbour.pack",1024,512);     // 灯光和栈桥底下的暗处；旧小船的影子已去掉
            base=sourceBase;
            for(auto tiles:{&b.sunPatches,&b.treePatches})for(auto& v:*tiles)b.maxCaster=max(b.maxCaster,max(fabsf(v.y0),fabsf(v.y1)));
            b.depths=image(@"tide.pack",2048,1024,1,true);
            b.paving=image(@"streets.pack",1024,512);b.relief=image(@"bays.pack",1024,512);
            mip({b.paving,b.relief,b.localLight});
            return obj;
        }
    };
    void sharedCoast(){
        uploads=[dev newCommandQueue];
        animateTown=compute(@"poseTown");crowd=render(@"townV",@"townF");feet=render(@"townShadeV",@"townShadeF");
        gulls=render(@"gullV",@"gullF");
        grove=render(@"portV",@"treeF");grovePlain=render(@"portV",@"treePlainF");
        groundCast=render(@"portSunV",@"sunMapF");foliageCast=render(@"portSunV",@"needlesF");
        land=render(@"portV",@"landF");landPlain=render(@"portV",@"landPlainF");landMirror=render(@"portMirrorV",@"landMirrorF");
        Import loader{dev,uploads,@"shore/"};
        needles=loader.skin(@"needles.pack");
        loader.base=@"assets/ports/P11/";
        strata=loader.skin(@"finish.pack",4);
        loader.base=@"assets/";
        stoneAtlas=loader.skin(@"relief.pack",5);
        groveCrowns=loader.skin(@"crowns.pack");
        wetPlants=loader.skin(@"wetland.pack");
        handwork=loader.skin(@"handwork.pack",6);
        laneAtlas=loader.skin(@"district-lanes.pack",0);
    }
    int standby=-1,fetching=-1;
    size_t liveBytes=0;
    unique_ptr<Bundle> spare;
    future<unique_ptr<Bundle>> request;
    double started=0,retryAt[CHART_SITES]{};
    void exchangeBundle(Bundle& b){
        #define EXCHANGE(f) std::swap(b.f,f)
        EXCHANGE(people);EXCHANGE(garments);EXCHANGE(stitches);EXCHANGE(postures);
        EXCHANGE(leafIndices);EXCHANGE(movingIndex);
        EXCHANGE(landMesh);EXCHANGE(landIndices);EXCHANGE(mirrorIndices);
        EXCHANGE(paving);EXCHANGE(relief);EXCHANGE(localLight);EXCHANGE(depths);
        EXCHANGE(population);EXCHANGE(maxCaster);EXCHANGE(patches);EXCHANGE(commonPatches);EXCHANGE(sunPatches);
        EXCHANGE(treePatches);EXCHANGE(mirrorPatches);
        #undef EXCHANGE
        inView=0;cachedSun=0;
    }
    int slot(int id){for(int i=0;i<int(nav.sea.pilot.size());i++)if(nav.sea.pilot[i]==id)return i;return -1;}
    static unique_ptr<Bundle> fetch(Device gpu,Upload channel,int city){
        @autoreleasepool {
            try{
                Import worker{gpu,channel,[NSString stringWithFormat:@"assets/ports/P%02d/",city]};
                return worker.load();
            }catch(const exception& ex){
                fprintf(stderr,"UNAVAILABLE P%02d %s\n",city,ex.what());return {};
            }
        }
    }
    void tracePort(const char* event,int index,double ms=0){
        if(streamLog)fprintf(stderr,"CACHE %u %s P%02d active=%d standby=%d loading=%d bytes=%zu ms=%.3f\n",p.frame,event,nav.sea.pilot[index],chartSlot,standby,fetching,liveBytes+(spare?spare->bytes():0),ms);
    }
    void activate(){
        swap(chartSlot,standby);settled=0;liveBytes=spare->bytes();exchangeBundle(*spare);
        if(standby<0)spare.reset();
        tracePort("bind",chartSlot);
    }
    void evict(){
        int old=standby;standby=-1;spare.reset();tracePort("drop",old);
    }
    // Release beyond the longest prefetch distance, even after a spare
    // becomes active. Otherwise an incoming port can be reloaded each frame.
    // At 32 times the pace she covers 200 of these a second: everything is asked
    // for that many seconds of sailing earlier. What still comes late stays in
    // the haze and rises out of it (`risen`), never all at once.
    static constexpr double prefetchGoal=1190., releaseRange=1300., foresight=4.5;
    double runs=0;passage::V ranFrom{-1,-1};array<float,CHART_SITES> risen{};float settled=1;bool yielding=false;bool fogged122=false;      // settled：当家那座城的影子显出来几分
    double lead()const{return min(1600.,runs*foresight);}
    void paceAhead(){
        if(ranFrom.x>=0&&p.dt>0){const double v=passage::rel(nav.pos,ranFrom).len()/p.dt;runs=v>1200?0:max(v,runs-(runs-v)*min(1.,p.dt/1.5));}
        ranFrom=nav.pos;const bool opening=p.frame<=45||fogged122;settled=opening?1:clamp(settled+(yielding?-p.dt/.6f:p.dt/1.2f),0.f,1.f);
        for(int i=0;i<int(nav.sea.pilot.size());i++)risen[i]=i!=chartSlot&&i!=standby?0:opening?1:min(1.f,risen[i]+p.dt/1.4f);
    }
    static_assert(releaseRange>prefetchGoal);
    // 眼前该看见的岸景都装好了没有：最近那座港的整套、炮台、跟前的名胜。瞬间移动的雾等它（play/cheat/leap.inc）
    bool ashore122()const{
        int near=-1;double least=prefetchGoal*.83;for(int i=0;i<int(nav.sea.pilot.size());i++)if(const double d=passage::rel(nav.sea.ports[nav.sea.pilot[i]].road,nav.pos).len();d<least)least=d,near=i;
        for(auto &h:fortHeld)if(h->state==1)return false;
        if(near>=0&&near!=chartSlot&&near!=standby&&!retryAt[near])return false;for(auto &m:sights)if(m.busy)if(const int k=m.busy->load();k==1||k==2)return false;return true;
    }
    void streamPort(){
        using namespace passage;paceAhead();
        if(fetching>=0&&request.wait_for(chrono::seconds(0))==future_status::ready){
            int done=fetching;fetching=-1;spare=request.get();
            if(spare){standby=done;tracePort("ready",done,1000*(CACurrentMediaTime()-started));}
            else retryAt[done]=CACurrentMediaTime()+4.;
        }
        int wanted=-1;
        double rank=1e9,range[CHART_SITES];
        for(int i=0;i<int(nav.sea.pilot.size());i++){
            int id=nav.sea.pilot[i];
            V delta=rel(nav.sea.ports[id].road,nav.pos);
            double d=range[i]=delta.len();
            if(i==chartSlot||i==standby||i==fetching)continue;
            bool ahead=delta.dot(passage::unit(nav.course))>.42*d;
            bool next=nav.automatic&&nav.via==id;
            if(d>(next?prefetchGoal:ahead?1100.:990.)+(next||ahead?lead():0.)|| (retryAt[i]&&CACurrentMediaTime()<retryAt[i]))continue;
            double score=d-(next?110.:ahead?55.:0.);
            if(score<rank){rank=score;wanted=i;}
        }
        // 前头这座眼看就要望得见了还没装好：倍率先压回快进，装好再升，不让城从雾里冒出来
        nav.loading=false;for(int i:{fetching,standby<0?wanted:-1})if(i>=0&&range[i]<1000+.9*runs&&rel(nav.sea.ports[nav.sea.pilot[i]].road,nav.pos).dot(passage::unit(nav.course))>0)nav.loading=true;
        if(standby>=0&&range[standby]>releaseRange+lead())evict();
        if(chartSlot>=0&&range[chartSlot]>releaseRange+lead()){
            int old=chartSlot;Bundle retired;exchangeBundle(retired);chartSlot=-1;liveBytes=0;tracePort("drop",old);
        }
        // Only one city has a sun map. The one in sight lets its shadows go first.
        const bool due=standby>=0&&(chartSlot<0||nav.sea.pilot[standby]==nav.active);
        yielding=due&&chartSlot>=0&&p.chart.w>0&&settled>0&&p.frame>45;
        if(due&&!yielding)activate();
        if(fetching<0&&wanted>=0){
            if(standby>=0&&range[standby]>rank+130.&&range[standby]>452.)evict();
            if(standby>=0)return;
            fetching=wanted;started=CACurrentMediaTime();tracePort("ask",wanted);
            request=async(launch::async,&Sea::fetch,dev,uploads,nav.sea.pilot[wanted]);
        }
    }
