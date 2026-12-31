    // 连排民居。每户一条 48 字节的记录，长相在共用的 kit.pack 里；靠近一座港时
    // 把这座港要画的角列成一张表，按街区分段，每段先大形、后檐脊、再零件。
    struct Homes {unsigned first=0,count=0;};
    struct Street {unsigned at,n[3];float x,z,rx,rz;bool rich;unsigned low,m[3];};         // rich：货、旗、城防，用全的那份着色；low、m：远看的一份角点，见 kitFar
    struct Terrace {Buf corners;vector<Street> parts;};
    struct Ways {unsigned first,count;};
    // 一座城摆在镜头前的哪里：原点和两根轴（构件房坐标的 x、z 各走一米在画面里走多远），外加比例、下沉、
    // 到船的距离；专属场景另有自己的坐标（world），日影和淡出要用。
    struct Place {simd_float4 at,axes;simd_float4 more;};
    static_assert(sizeof(Place)==48);
    struct Ward {float scale=0,z0=0;};
    array<Ward,CHART_SITES> wardOf{};
    array<Homes,CHART_SITES> homeSpan{};array<Ways,CHART_SITES> ways{};
    unordered_map<int,Terrace> terraces;
    vector<Parcel> homes;vector<simd_uint4> modules;vector<unsigned> kitFar;shared_ptr<const vector<uint32_t>> corners;      // homes 只在铺城时用，铺好就清，以后看 homeRows
    Buf homeRows,kitPoints,wayPoints,wardWays,wayQuads;      // wayQuads：一片四个点、画两个三角的次序，各城共用
    Tex homeFronts,homeDeep,homeSkins;
    PS homePS,goodsPS,homeCast,homeMirror,pavingPS,wardPS,wardHomePS,wardGoodsPS,wardPavingPS;
    static bool richRow(const Parcel& b){return (b.palette.w&0x340000u)==0x340000u||(b.palette.w>>8&255u)>=40u;}
    static bool isHome(const Parcel& b){return (b.palette.w&0x140000u)==0x140000u;}
    // districts.bin 里民居和公共建筑写在一起（量地形、留空地要用），上路前分开
    void takeHomes(vector<Parcel>& all,vector<unsigned char>& replaced){
        homes.clear();
        vector<Parcel> rest;vector<unsigned char> kept;
        for(size_t id=0;id<plans.size();id++){
            auto& site=plans[id];unsigned a=site.span.x,n=site.span.y;
            homeSpan[id].first=unsigned(homes.size());site.span.x=float(rest.size());
            for(unsigned k=a;k<a+n;k++)if(isHome(all[k]))homes.push_back(all[k]);else{rest.push_back(all[k]);kept.push_back(replaced[k]);}
            homeSpan[id].count=unsigned(homes.size())-homeSpan[id].first;
            if(homeSpan[id].count>4095)throw runtime_error("too many houses");
            if(n)site.span.y=float(rest.size()-size_t(site.span.x));
        }
        all.swap(rest);replaced.swap(kept);
    }
    PS flatPipeline(NSString *vs,NSString *fs,MTLPixelFormat colour,MTLPixelFormat depth,bool tallest){
        auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:vs];d.fragmentFunction=[lib newFunctionWithName:fs];
        auto a=d.colorAttachments[0];a.pixelFormat=colour;d.depthAttachmentPixelFormat=depth;
        if(tallest){a.blendingEnabled=YES;a.rgbBlendOperation=MTLBlendOperationMax;a.sourceRGBBlendFactor=a.destinationRGBBlendFactor=MTLBlendFactorOne;}
        NSError *err=nil;auto ps=[dev newRenderPipelineStateWithDescriptor:d error:&err];
        if(!ps)throw runtime_error(err.localizedDescription.UTF8String);return ps;
    }
    // 素材箱里的一段数据，解开成一整块。出了花括号当场放：交给系统的对象管，要攒到整片海造完才放，几个箱子一起压着四十兆
    struct Unpacked{
        void *bytes=nullptr;size_t length=0;Unpacked(void *p,size_t n):bytes(p),length(n){}~Unpacked(){if(bytes)pack_drop(bytes);}
        Unpacked(const Unpacked&)=delete;Unpacked &operator=(const Unpacked&)=delete;
    };
    static Unpacked unpacked(const char *name,bool must=true){
        size_t n=0;void *raw=pack_bytes((string("assets/")+name).c_str(),&n);if(!raw||!n){if(must)goods_halt(name);throw runtime_error(name);}
        return Unpacked(raw,n);
    }
    // 素材箱里的一摞图，几层看数据有多长（风格由备料脚本定）
    Tex layers(Import& file,NSString *name,int w,int h){
        NSString *path=[file.base stringByAppendingString:name];if(Tex had=shelf_find(path))return had;
        size_t n=0;const size_t plane=size_t(w)*h*4;unique_ptr<void,decltype(&pack_drop)> raw(pack_bytes(path.UTF8String,&n),&pack_drop);
        if(!raw||!n||n%plane)throw runtime_error(path.UTF8String);
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:YES];
        d.textureType=MTLTextureType2DArray;d.arrayLength=n/plane;d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
        Tex t=[dev newTextureWithDescriptor:d];if(!t)throw runtime_error("texture allocation");
        for(size_t k=0;k<n/plane;k++)[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 slice:k withBytes:(char*)raw.get()+k*plane bytesPerRow:w*4 bytesPerImage:plane];
        file.raw.push_back({path,t});return t;
    }
    void initTerraces(){
        Import file{dev,uploads,@"assets/"};
        homeFronts=file.skin(@"fronts.pack",0);homeDeep=file.skin(@"frontdeep.pack",0);homeSkins=file.skin(@"skins.pack",0);
        const auto kit=unpacked("kit.pack");auto head=(const uint32_t*)kit.bytes;const unsigned n=head[0],m=head[1];
        modules.assign((const simd_uint4*)0,(const simd_uint4*)0);modules.resize(n);memcpy(modules.data(),head+2,n*16);kitFar.clear();for(auto &m:modules){kitFar.push_back(m.w>>16);m.w&=0xffff;}      // 人、货摊、货堆另有一份棱少的
        {   // 几片海读的是同一份，都不用了自动放掉
            static auto &gate=*new mutex;static auto &same=*new weak_ptr<const vector<uint32_t>>;lock_guard<mutex> l(gate);
            corners=same.lock();if(!corners||corners->size()!=m)same=corners=make_shared<const vector<uint32_t>>(head+2+4*n,head+2+4*n+m);
        }
        const size_t at=(2+4*size_t(n)+m)*4;kitPoints=shelf_bytes(dev,(const char*)kit.bytes+at,kit.length-at);
        if((kit.length-at)/24>(1u<<18))throw runtime_error("kit too large");
        homePS=render(@"homeV",@"homeF");goodsPS=render(@"homeV",@"goodsF");wardHomePS=render(@"homeV",@"wardHomeF");wardGoodsPS=render(@"homeV",@"wardGoodsF");pavingPS=render(@"pavingV",@"pavingF");wardPS=render(@"homeV",@"wardF");wardPavingPS=render(@"pavingV",@"wardPavingF");
        homeCast=flatPipeline(@"homeCastV",@"massCastF",MTLPixelFormatR8Unorm,MTLPixelFormatInvalid,true);
        homeMirror=flatPipeline(@"homeMirrorV",@"homeMirrorF",MTLPixelFormatBGRA8Unorm,MTLPixelFormatDepth32Float,false);
    }
    void layStreets(){                                      // 各城的房子和街面，接在 takeHomes 后面
        terraces.clear();
        const auto road=unpacked("streets.pack");const size_t table=entries()*sizeof(Ways);for(int c=0;c<CHART_SITES;c++)ways[c]=static_cast<const Ways*>(road.bytes)[look(c)];
        wayPoints=shelf_bytes(dev,(const char*)road.bytes+table,road.length-table);
        {   // 四座专属场景的民居和街面接在通用港后面
            const auto more=unpacked("wards.pack");auto h=(const uint32_t*)more.bytes;struct Head{uint32_t id,home,homes,way,ways;float scale,z0;};
            auto list=(const Head*)(h+2);auto rows=(const Parcel*)(list+h[0]);const unsigned base=unsigned(homes.size());
            for(unsigned k=0;k<h[0];k++){auto& a=list[k];homeSpan[a.id]={base+a.home,a.homes};ways[a.id]={a.way,a.ways};wardOf[a.id]={a.scale,a.z0};if(a.homes>16383)throw runtime_error("too many houses");}
            homes.resize(base+h[1]);memcpy(homes.data()+base,rows,h[1]*sizeof(Parcel));
            auto road=(const char*)(rows+h[1]);wardWays=shelf_bytes(dev,road,(const char*)more.bytes+more.length-road);
        }
        unsigned most=0;for(auto& w:ways)most=max(most,w.count/4);vector<uint32_t> quads;quads.reserve(most*6);for(unsigned k=0;k<most*4;k+=4)for(unsigned c:{0u,1u,2u,0u,2u,3u})quads.push_back(k+c);
        wayQuads=shelf_bytes(dev,quads.data(),max<size_t>(24,quads.size()*4));
        homeRows=shelf_bytes(dev,homes.data(),homes.size()*sizeof(Parcel));
        vector<Parcel>().swap(homes);
    }
    Terrace& terrace(int id){
        auto found=terraces.find(id);if(found!=terraces.end())return found->second;
        for(auto i=terraces.begin();i!=terraces.end();)if(find(coastSlots.begin(),coastSlots.end(),i->first)==coastSlots.end()&&!(wardOf[i->first].scale>0&&(chartSlot>=0&&nav.sea.pilot[chartSlot]==i->first||standby>=0&&nav.sea.pilot[standby]==i->first)))i=terraces.erase(i);else ++i;
        auto& t=terraces[id];auto span=homeSpan[id];
        vector<unsigned> order(span.count);for(unsigned k=0;k<span.count;k++)order[k]=k;
        auto row=[&](unsigned k)->const Parcel&{return static_cast<const Parcel*>(homeRows.contents)[span.first+k];};
        // 一格街区拆成两堆画：房子，和要用全的那份着色的货、旗、城防。远近按整格的外框算，两堆换零件的距离才一致
        auto cell=[&](unsigned k){auto& b=row(k);return (int(floorf(b.size.y/36))+64)*64+int(floorf((b.size.x+320)/40));};
        auto key=[&](unsigned k){return int(richRow(row(k)))<<16|cell(k);};
        stable_sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return key(a)<key(b);});
        map<int,simd_float4> frame;                             // 左、右、近、远
        for(unsigned k=0;k<span.count;k++){auto& p=row(k);const float q=.5f*hypotf(p.size.z,p.size.w)+2;auto &f=frame.try_emplace(cell(k),simd_float4{1e5f,-1e5f,1e5f,-1e5f}).first->second;
            f={min(f.x,p.size.x-q),max(f.y,p.size.x+q),min(f.z,p.size.y-q),max(f.w,p.size.y+q)};}
        vector<uint32_t> list;
        for(unsigned i=0;i<span.count;){
            unsigned j=i;const int mine=key(order[i]);Street s{unsigned(list.size()),{},0,0,0,0,richRow(row(order[i]))};
            while(j<span.count&&key(order[j])==mine)j++;
            const auto f=frame[cell(order[i])];
            auto lay=[&](bool low,unsigned at,unsigned *n){
                for(int k=0;k<3;k++){
                    for(unsigned a=i;a<j;a++){
                        const unsigned id=row(order[a]).palette.z>>22;const auto m=modules[low&&kitFar[id]?kitFar[id]:id];
                        for(unsigned c=k?m[k]:0;c<m[k+1];c++)list.push_back(order[a]<<18|(*corners)[m.x+c]);
                    }
                    n[k]=unsigned(list.size())-at;
                }
            };
            lay(false,s.at,s.n);if(s.rich){s.low=unsigned(list.size());lay(true,s.low,s.m);}
            s.x=.5f*(f.x+f.y);s.z=.5f*(f.z+f.w);s.rx=.5f*(f.y-f.x);s.rz=.5f*(f.w-f.z);t.parts.push_back(s);i=j;
        }
        if(!list.empty())t.corners=shelf_bytes(dev,list.data(),list.size()*4);
        return t;
    }
    Place townPlace(const Params& q,unsigned j){
        const auto d=q.district[j];const float z=q.chart.z,c=q.world.z,s=q.world.w,far=hypotf(d.x,d.y);
        auto eye=[&](float x,float y){return simd_float2{x*c+y*s,x*s-y*c}*z;};
        const auto o=eye(d.x,d.y)+q.focus,x=eye(d.z,d.w),y=eye(d.w,-d.z);
        const float sink=9.f*float(passage::smooth(526,862,far))+27.f*float(passage::smooth(801,978,far))+73.f*float(passage::smooth(927,1029,far));
        return {{o.x,o.y,z,sink},{x.x,x.y,y.x,y.y},{far,0,0,0}};
    }
    // 专属场景：借它自己的 p.chart、p.portTurn。对岸那座也走这里
    Place wardPlace(const Params& q,const Ward& w){
        const float u=q.portTurn.x,v=q.portTurn.y,z=q.chart.z;
        auto eye=[&](float x,float y){return simd_float2{x*u-y*v,x*v+y*u}*z;};
        const auto o=eye(-q.chart.x,w.z0-q.chart.y),x=eye(w.scale,0),y=eye(0,w.scale);
        return {{o.x,o.y,z*w.scale,0},{x.x,x.y,y.x,y.y},{hypotf(o.x,o.y)/z,w.scale,w.z0,1}};
    }
    // tier 3：按远近挑到第几段；1：只画大形。plain 画房子，rich 画货和城防；edge：专属场景的边上，要一点点淡进雾里的
    void drawRows(id<MTLRenderCommandEncoder> r,int site,const Place& at,int tier,bool all,PS plain,PS rich,PS edge=nil){
        PS now=nil;const bool shown=edge&&p.cityVisible>=1;
        const auto span=homeSpan[site];auto& t=terrace(site);
        [r setVertexBytes:&at length:sizeof(at) atIndex:3];
        [r setVertexBuffer:homeRows offset:span.first*sizeof(Parcel) atIndex:1];
        const float unit=at.at.z,open=slope()+.012f;static constexpr float spare=13;
        for(auto& a:t.parts){
            if(still9&&(a.rich?2:1)!=still9)continue;                 // 岸分两半画时：房子进底，摊子、旗子和街上的人每张现画
            const float side=at.at.x+at.axes.x*a.x+at.axes.z*a.z,ahead=at.at.y+at.axes.y*a.x+at.axes.w*a.z,round=hypotf(a.rx,a.rz)*unit;
            if(!all&&(ahead+round<0||fabsf(side)-round*sqrtf(1+open*open)>open*max(0.f,ahead)))continue;
            const float gap=(hypotf(side,ahead)-round)/unit;       // 按这座城自己的比例算远近：房子画得小，零件就早收
            const int fine=tier<3?0:gap<130?2:gap<300?1:0;
            const bool low=a.rich&&fine&&p.width<spare*2*open*(gap+hypotf(a.rx,a.rz)*.5f)&&!oldWay(64);const unsigned n=low?a.m[fine]:a.n[fine];      // 一米占不到 spare 个像素
            if(!n)continue;
            const PS want=edge&&!(shown&&withinCity((a.x-a.rx)*at.more.y,(a.x+a.rx)*at.more.y,(a.z-a.rz)*at.more.y+at.more.z,(a.z+a.rz)*at.more.y+at.more.z))?edge:a.rich||oldWay(16)?rich:plain;
            if(want!=now){[r setRenderPipelineState:want];now=want;}
            [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32 indexBuffer:t.corners indexBufferOffset:(low?a.low:a.at)*4ul];
        }
    }
    void bindHomes(id<MTLRenderCommandEncoder> r){[r setFragmentTexture:homeFronts atIndex:19];[r setFragmentTexture:homeDeep atIndex:20];[r setFragmentTexture:homeSkins atIndex:21];[r setFragmentTexture:craft atIndex:22];}
    // what: 0 画面 1 倒影 2 日影的高度图（q 是那一遍自己的镜头）
    void drawTerraces(id<MTLRenderCommandEncoder> r,int what,const Params& q){
        bool bound=false;
        for(unsigned j=0;j<p.numTowns;j++){
            const int site=coastSlots[j];if(!homeSpan[site].count)continue;
            const auto d=p.district[j];if(what==2&&hypotf(d.x,d.y)>690.f)continue;
            if(!bound){[r setVertexBuffer:kitPoints offset:0 atIndex:4];bound=true;}
            drawRows(r,site,townPlace(q,j),what?1:3,what==2,what==2?homeCast:what?homeMirror:homePS,what==2?homeCast:what?homeMirror:goodsPS);
        }
    }
    void drawPaving(id<MTLRenderCommandEncoder> r){
        bool bound=false;
        for(unsigned j=0;j<p.numTowns;j++){
            const int site=coastSlots[j];if(!ways[site].count)continue;           // 有房就有街，一起淡进远处的雾里
            if(!bound){[r setRenderPipelineState:pavingPS];[r setVertexBuffer:wayPoints offset:0 atIndex:1];bound=true;}
            drawWays(r,site,townPlace(p,j));
        }
    }
    void drawWays(id<MTLRenderCommandEncoder> r,int site,Place at){
        const auto w=ways[site];at.at.w=homeSpan[site].count?static_cast<const Parcel*>(homeRows.contents)[homeSpan[site].first].palette.w>>8&255u:0u;
        [r setVertexBytes:&at length:sizeof(at) atIndex:3];
        [r setVertexBufferOffset:w.first*8ul atIndex:1];[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:w.count/4*6 indexType:MTLIndexTypeUInt32 indexBuffer:wayQuads indexBufferOffset:0];
    }
    // districtFootprint 在这一块里是不是处处为 1（land.metal.inc），是就用不着遮罩
    static bool withinCity(float x0,float x1,float z0,float z1){return max(-x0,x1)<=139+max(0.f,z0-205)*.49f&&z1<=425;}
    // 专属场景的民居和街面。调用处已经绑好 p 和日影图（7 号）
    void drawWard(id<MTLRenderCommandEncoder> r,int slot){
        const int site=slot<0?-1:nav.sea.pilot[slot];if(site<0||!p.chart.w||!homeSpan[site].count||wardOf[site].scale<=0)return;
        const auto at=wardPlace(p,wardOf[site]);bindHomes(r);
        [r setVertexBuffer:kitPoints offset:0 atIndex:4];drawRows(r,site,at,3,false,wardHomePS,wardGoodsPS,wardPS);
        if(still9!=2&&ways[site].count){[r setRenderPipelineState:wardPavingPS];[r setVertexBuffer:wardWays offset:0 atIndex:1];drawWays(r,site,at);}
    }
