    // 大本营的施工层（town.py 排城）。每栋房、每根杆、每块石都有自己动工的时刻，home.now 是走到第几秒。
    // 没有 <地名>.pack 或没设 HOMEPORT 就整个不存在，别处一律不受影响。
    struct Stick {float a[3],w,b[3],h,t0,dur,gone,kind;};
    struct HomeTree {float x,z,y,h;float tint[3],kind,width,a,cover,t0;};
    struct HomeLamp {float at[3],size,t0,gone,seed,kind;};       // kind 0 灯笼 1 篝火 2 灯塔：高处一团光，地上没有光圈
    struct HomeSoil {float at[3],fade,tread,t0,near,fade0,tread0,near0;};
    struct Homeport {
        int site=-1;          // 哪处停靠点，写在数据头里
        bool on=false,mine=false,building=false;double now=0,rate=0,until=1e9;float hour=8;      // mine 买下了；building 正在盖，盖到 until 停
        int level=0;float sun=0,film=0,title=0;      // sun：天色有几成听工程的；film：镜头有几成在工地上
        bool busy()const{return on&&(building||sun>0);}      // 真在施工。on 只是说这局有大本营，买下以后一直是真：拿它当施工用过，买了大本营的人海上钟点从此不走（内测 某位玩家）
        unsigned rows=0,sticks=0,soils=0,lamps=0;vector<Parcel> parcel;vector<simd_float4> when;vector<bool> own;
        struct Piece {unsigned at[3],n[3];};vector<Piece> piece;
        struct Group {unsigned at,n[3];float x,z,rx,rz,top;double ready;bool own,small,art,rich;vector<unsigned> all;};vector<Group> groups;      // 挨着的几栋，都盖好以后一次画完
        struct Run {unsigned at;vector<float> t0;float gone;};vector<Run> runs;unsigned soilAt[10]{};vector<HomeTree> trees;
        Tex manse=nil;vector<char> art;Buf rowBuf,whenBuf,cornerBuf[2],kitBuf,stickBuf,soilBuf,treeBuf,lampBuf;PS raise,raiseMirror,raiseCast,stick,stickMirror,soil,banner,glow;
        float pole[3]{},poleAt=0;int felled=-99;vector<unsigned char> lots;unsigned boats=0;vector<char> rigged;       // 占地图原样留一份
        float broad=57,deep=0;unsigned cards=18;float dry=0;vector<array<float,2>> holds;vector<array<float,5>> keys;
        vector<array<float,5>> doors;                           // 能进的几栋：城里 x、z，牌子高，哪一间，几时盖好
        float ashore=0;simd_float4 lens{};                                     // 离船去看岸：几点钟，往右、往前、往上挪多少，头低多少
    } home;
    PS glowing(NSString *vs,NSString *fs){                        // 只加不减的光
        auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:vs];d.fragmentFunction=[lib newFunctionWithName:fs];d.rasterSampleCount=samples;
        auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatBGRA8Unorm;a.blendingEnabled=YES;a.sourceRGBBlendFactor=a.destinationRGBBlendFactor=MTLBlendFactorOne;a.sourceAlphaBlendFactor=MTLBlendFactorZero;a.destinationAlphaBlendFactor=MTLBlendFactorOne;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        NSError *bad=nil;auto c=[dev newRenderPipelineStateWithDescriptor:d error:&bad];if(!c)throw runtime_error(bad.localizedDescription.UTF8String);return c;
    }
    static float ease(double a,double b,double x){return float(passage::smooth(a,b,x));}
    // 盖城时看哪儿：几点钟，往右、往前、往上挪多少，头低多少。六处各一条，作者 看片点过头的那几条（交接/试玩/大本营/镜头.json）
    static const vector<array<float,5>> &homePath(int k){static const vector<array<float,5>> path[6]={
        {{-8,0,0,0,0},{-4.4f,5,64,7,-0.16f},{-0.1f,7,65,8,-0.17f},{4,24,61,8,-0.18f},{11,18,62,9,-0.18f},{18,0,63,11,-0.19f},{19.4f,-1,63,11,-0.19f},{25,-16,62,12,-0.2f},{33,-10,60,13,-0.2f},{38,-6,59,14,-0.2f},{45,-47,56,14,-0.2f},{54,-45,56,15,-0.2f},{59.4f,-42,58,16,-0.2f},{66,-2,116,28,-0.2f},{72,0,120,25,-0.15f},{78.5f,2,64,20,-0.1f},{84.6f,-4,124,21,-0.11f},{86,-4,124,21,-0.11f}},      // narvik
        {{-8,0,0,0,0},{-4.4f,5,64,7,-0.16f},{-0.1f,7,65,8,-0.17f},{4,20,61,8,-0.18f},{11,8,62,9,-0.18f},{18,-6,62,11,-0.19f},{19.4f,-6,62,11,-0.19f},{25,-12,60,12,-0.2f},{33,-5,59,13,-0.2f},{38,-3,58,14,-0.2f},{45,-26,60,14,-0.2f},{54,-24,60,15,-0.2f},{59.4f,-21,61,16,-0.21f},{66,2,108,28,-0.2f},{72,4,114,24,-0.15f},{78.5f,2,70,17,-0.09f},{84.6f,4,122,20,-0.14f},{86,4,122,20,-0.14f}},      // karibib
        {{-8,0,0,0,0},{-4.4f,5,60,7,-0.15f},{-0.1f,5,61,8,-0.16f},{4,-14,62,8,-0.17f},{11,20,62,9,-0.18f},{18,4,62,10,-0.18f},{19.4f,2,62,10,-0.18f},{25,-14,64,10,-0.17f},{33,-6,62,12,-0.18f},{39.4f,0,60,13,-0.19f},{45,44,62,12,-0.17f},{54,48,64,12,-0.16f},{59.4f,48,64,12,-0.16f},{66,22,88,20,-0.14f},{72,22,92,16,-0.09f},{76.5f,-32,74,8,-0.07f},{79.5f,-32,73,8,-0.07f},{84.6f,8,96,14,-0.09f},{86,8,96,14,-0.09f}},      // cod
        {{-8,0,0,0,0},{-4.4f,5,64,7,-0.16f},{-0.1f,7,65,8,-0.17f},{4,16,62,8,-0.17f},{11,-4,66,8,-0.14f},{18,-10,70,7,-0.12f},{19.4f,-10,70,7,-0.12f},{25,-9,64,12,-0.19f},{33,0,62,13,-0.2f},{38,2,59,14,-0.2f},{45,-14,62,16,-0.21f},{54,-20,62,15,-0.19f},{59.4f,-22,62,14,-0.18f},{66,10,90,26,-0.18f},{72,4,86,24,-0.15f},{78.5f,2,82,22,-0.12f},{80.5f,2,82,22,-0.12f},{84.6f,4,86,24,-0.15f},{86,4,86,24,-0.15f}},      // montevideo
        {{-8,0,0,0,0},{-4.4f,5,64,7,-0.16f},{-0.1f,5,64,8,-0.17f},{4,6,62,9,-0.18f},{11,16,63,9,-0.18f},{18,3,64,11,-0.19f},{19.4f,2,64,11,-0.19f},{25,-3,67,15,-0.2f},{33,0,66,14,-0.2f},{38,-2,66,16,-0.2f},{45,-26,66,11,-0.18f},{54,-28,66,12,-0.18f},{59.4f,-22,64,14,-0.2f},{66,-2,94,26,-0.2f},{72,0,96,26,-0.19f},{84.6f,12,100,24,-0.17f},{86,12,100,24,-0.17f}},      // tahiti
        {{-8,0,0,0,0},{-4.4f,5,62,7,-0.16f},{-0.1f,5,63,8,-0.17f},{4,18,61,8,-0.18f},{11,0,62,9,-0.18f},{18,-6,63,11,-0.19f},{19.4f,-4,63,11,-0.19f},{25,20,66,12,-0.19f},{33,22,70,10,-0.15f},{38,10,66,14,-0.19f},{45,-24,62,14,-0.2f},{54,-20,64,15,-0.2f},{59.4f,-12,64,16,-0.2f},{66,0,96,22,-0.16f},{72,-6,100,18,-0.1f},{78.5f,6,84,8,-0.05f},{84.6f,2,112,12,-0.09f},{86,2,112,12,-0.09f}},      // hainan
    };return path[k];}
    void initHome(){
        if(getenv("HOMEPORT")){const char *which=getenv("HOMEPORT_AT");loadHome(which?which:"hainan");return;}      // 单看一座城：出图、录片、量耗时
        CoreBooks b;core_books(&b);if(b.seq&&b.home>0&&b.home<=6){home.mine=true;home.level=b.homeLevel;home.now=HDONE[home.level];loadHome(HSITE[b.home-1]);}
    }
    // 半路上换：驶近一处能买的岸、买下来、读了别的档。k 是 HSITE 里第几处
    void raiseHome(int k,int level,bool mine){
        const double began=CACurrentMediaTime();home=Homeport{};home.mine=mine;home.level=level;home.now=HDONE[level];loadHome(HSITE[k]);if(home.on)layTowns();
        if(streamLog||getenv("STREAM_LOG"))fprintf(stderr,"HOMEPORT %s at stage %d in %.0f ms\n",HSITE[k],level,1000*(CACurrentMediaTime()-began));
    }
    // 盖一级：从这一级的头一刻演到盖好，演完停住。title 是盖好以后再看几秒
    void buildHome(int level){home.level=level;home.now=HFROM[level];home.until=HDONE[level];home.rate=1;home.building=true;home.title=2.8f;home.felled=-99;settleHome();}
    void loadHome(const string &name){
        const char *want=getenv("HOMEPORT");const string pack="../../play/homeport/"+name;size_t all=0;const unique_ptr<char,void(*)(char*)> d(static_cast<char*>(pack_bytes((pack+".pack").c_str(),&all)),[](char *p){pack_drop(p);});if(!d)return;      // 整局只装这一处，别的五处不进内存
        home.rate=0;if(want)sscanf(want,"%lf,%lf",&home.now,&home.rate);home.on=true;
        unsigned h[16];memcpy(h,d.get(),64);const char *q=d.get()+64;home.site=int(h[9]);home.cards=h[10]?h[10]:18;home.dry=h[11]*.01f;home.rows=h[0];home.sticks=h[1];home.soils=h[3];home.lamps=h[7];
        home.parcel.resize(h[0]);memcpy(home.parcel.data(),q,h[0]*48);q+=h[0]*48;home.when.resize(h[0]);memcpy(home.when.data(),q,h[0]*16);q+=h[0]*16;
        for(auto &w:home.when){home.art.push_back(w.z>31.5f);if(w.z>31.5f)w.z-=32;home.own.push_back(w.z>15.5f);if(w.z>15.5f)w.z-=16;}      // art：贴手绘图集的，盖好了也走施工那条管线
        home.manse=pack_layers(dev,(pack+"_skin.pack").c_str());
        auto share=[&](const void *b,size_t n){return n?[dev newBufferWithBytes:b length:n options:MTLResourceStorageModeShared]:[dev newBufferWithLength:16 options:MTLResourceStorageModeShared];};
        home.rowBuf=share(home.parcel.data(),h[0]*48);home.whenBuf=share(home.when.data(),h[0]*16);
        {   // 杆板石：水边常在的、里头常在的、每段工程的脚手架各一溜，各按动工先后排，画到眼前这一刻为止
            vector<Stick> all(h[1]);memcpy(all.data(),q,h[1]*sizeof(Stick));auto lane=[](const Stick &a){return a.gone>1e5f?(min(a.a[2],a.b[2])<52?0:1):2+int(clamp(floorf((a.t0+4)/20),0.f,4.f));};
            std::stable_sort(all.begin(),all.end(),[&](auto &a,auto &b){const int x=lane(a),y=lane(b);return x!=y?x<y:a.t0<b.t0;});home.runs.resize(7);unsigned at=0;
            for(int k=0;k<7;k++){auto &run=home.runs[k];run.at=at;run.gone=-1e9;while(at<all.size()&&lane(all[at])==k){run.t0.push_back(all[at].t0);run.gone=max(run.gone,all[at].gone+max(.25f,all[at].dur));at++;}}
            home.stickBuf=share(all.data(),h[1]*sizeof(Stick));q+=h[1]*sizeof(Stick);
        }
        const char *rigged=q;q+=16*h[2]+512*16*h[2];home.soilBuf=share(q,h[3]*sizeof(HomeSoil));q+=h[3]*sizeof(HomeSoil);
        // 自己的一份构件（houses.py），格式同 kit.pack
        vector<simd_uint4> mine(h[4]);memcpy(mine.data(),q,h[4]*16);q+=h[4]*16;vector<uint32_t> turn(h[5]);memcpy(turn.data(),q,h[5]*4);q+=h[5]*4;home.kitBuf=share(q,h[6]*24);q+=h[6]*24;
        home.lampBuf=share(q,h[7]*sizeof(HomeLamp));q+=h[7]*sizeof(HomeLamp);home.trees.resize(h[8]);memcpy(home.trees.data(),q,h[8]*sizeof(HomeTree));q+=h[8]*sizeof(HomeTree);memcpy(home.pole,q,12);memcpy(&home.poleAt,q+12,4);
        home.treeBuf=[dev newBufferWithLength:max(1u,h[8])*32 options:MTLResourceStorageModeShared];
        memcpy(home.soilAt,q+16,40);home.doors.resize(h[12]);memcpy(home.doors.data(),q+56,h[12]*20);
        vector<uint32_t> list[2];home.piece.resize(h[0]);std::map<array<int,5>,vector<unsigned>> bundle;
        for(unsigned k=0;k<h[0];k++){                             // 常在的东西按哪一段工程、44 米一格归堆；会拆走的、船台上的船各算各的
            const auto w=home.when[k];const auto &b=home.parcel[k];const bool lasts=w.w>1e5f&&w.z<8.5f,small=w.z>2.5f&&w.z<4.5f;
            bundle[lasts?array<int,5>{int(floorf(w.x/20)),int(floorf(b.size.x/44)),int(floorf(b.size.y/44)),home.own[k],small|home.art[k]<<1}:array<int,5>{99,int(k),0,home.own[k],small|home.art[k]<<1}].push_back(k);
        }
        for(auto &[key,all]:bundle){
            Homeport::Group g{};g.own=key[3];g.small=key[4]&1;g.art=key[4]>>1;g.all=all;auto &to=list[g.own];g.at=unsigned(to.size());float l=1e9,r=-1e9,n=1e9,f=-1e9;
            for(int rank=0;rank<3;rank++){
                for(unsigned k:all){const auto m=g.own?mine[home.parcel[k].palette.z>>22]:modules[home.parcel[k].palette.z>>22];const unsigned a=rank?m[rank]:0;home.piece[k].at[rank]=unsigned(to.size());home.piece[k].n[rank]=m[rank+1]-a;for(unsigned c=a;c<m[rank+1];c++)to.push_back(k<<18|(g.own?turn:*corners)[m.x+c]);}
                g.n[rank]=unsigned(to.size())-g.at;
            }
            for(unsigned k:all){const auto &b=home.parcel[k];g.rich|=richRow(b);const auto w=home.when[k];const float half=.5f*hypotf(b.size.z,b.size.w)+4;l=min(l,b.size.x-half);r=max(r,b.size.x+half);n=min(n,b.size.y-half);f=max(f,b.size.y+half);g.top=max(g.top,b.body.x+b.body.y+b.body.z);g.ready=max(g.ready,double(w.x+w.y));}
            if(key[0]==99)g.ready=1e9;g.x=.5f*(l+r);g.z=.5f*(n+f);g.rx=.5f*(r-l);g.rz=.5f*(f-n);home.groups.push_back(std::move(g));
        }
        std::sort(home.groups.begin(),home.groups.end(),[](auto &a,auto &b){return a.z-a.rz<b.z-b.rz;});                                   // 前头的先画，后头被挡住的就不用算
        for(int o=0;o<2;o++)home.cornerBuf[o]=share(list[o].data(),list[o].size()*4);
        if(streamLog){size_t n=0;for(Buf b:{home.rowBuf,home.whenBuf,home.cornerBuf[0],home.cornerBuf[1],home.kitBuf,home.stickBuf,home.soilBuf,home.treeBuf,home.lampBuf})n+=b.length;fprintf(stderr,"HOMEPORT %zu groups %.1f MB\n",home.groups.size(),n/1048576.);}
        home.boats=h[2];home.rigged.assign(rigged,rigged+16*h[2]+512*16*h[2]);
        home.soil=render(@"soilV",@"soilF");home.banner=render(@"bannerV",@"bannerF");home.glow=glowing(@"lampV",@"lampF");if(want&&!getenv("HOUR"))home.sun=1;
        home.raise=render(@"raiseV",@"raiseF");home.raiseMirror=flatPipeline(@"raiseMirrorV",@"raiseMirrorF",MTLPixelFormatBGRA8Unorm,MTLPixelFormatDepth32Float,false);
        home.raiseCast=flatPipeline(@"raiseCastV",@"raiseCastF",MTLPixelFormatR8Unorm,MTLPixelFormatInvalid,true);
        home.stick=render(@"stickV",@"goodsF");home.stickMirror=flatPipeline(@"stickMirrorV",@"homeMirrorF",MTLPixelFormatBGRA8Unorm,MTLPixelFormatDepth32Float,false);
        if(getenv("HOMEPORT_SURVEY")){
            const auto axis=shoreAxis(home.site);const auto road=nav.sea.ports[home.site].road;
            for(int x=-160;x<=160;x+=10){double z=-60;while(z<160&&nav.sea.distance(road+passage::GiveWay::world({double(x),z},axis))>0)z+=1;fprintf(stderr,"SHORE %d %.0f\n",x,z);}
        }
        for(const char *c=getenv("HOMEPORT_HOLD");c&&*c;){array<float,2> k;int used=0;if(sscanf(c,"%f:%f%n",&k[0],&k[1],&used)<2)break;home.holds.push_back(k);c+=used;if(*c==';')c++;}   // 录片：走到几点停几秒
        for(const char *c=getenv("HOMEPORT_CAM");c&&*c;){array<float,5> k;int used=0;if(sscanf(c,"%f:%f,%f,%f,%f%n",&k[0],&k[1],&k[2],&k[3],&k[4],&used)<5)break;home.keys.push_back(k);c+=used;if(*c==';')c++;}
    }
    // 每铺一次城（剧情开港会半路重铺）都要重来：船排进航班表，平地重新推，占地图重新记
    void berthHome(){
        if(!home.on)return;
        const char *q=home.rigged.data();
        // 船：自己的航线真接进各港那张航班表（prepareTraffic 按编号直接取表），让路、兴波、尾迹都走现成的
        {
            const size_t old=callTracks.length,mine=512*16*home.boats;auto table=[dev newBufferWithLength:old+mine options:MTLResourceStorageModeShared];auto to=static_cast<char*>(table.contents);
            memcpy(to,callTracks.contents,old);memcpy(to+old,q+16*home.boats,mine);if(old/(512*16)+1!=giveWay.fleet.size())throw runtime_error("homeport timetable");
            const auto from=static_cast<const char*>(callTracks.contents);for(auto &v:giveWay.fleet)if(v.line.table)v.line.table=reinterpret_cast<const float*>(to+(reinterpret_cast<const char*>(v.line.table)-from));
            callTracks=table;
        }
        for(unsigned k=0;k<home.boats;k++){
            float b[4];memcpy(b,q+16*k,16);const unsigned id=unsigned(giveWay.fleet.size()),kind=unsigned(b[0]);giveWay.fleet.emplace_back();auto size=dimension(kind)*b[1]*.5f;const auto axis=shoreAxis(home.site);
            Berth s{};s.placement={0,0,0,b[1]};s.route={b[3],float(id),1/b[2],0};s.info={-1,float(home.site),float(kind),220};portBerths[home.site][kind].push_back(s);
            giveWay.fleet[id].line={reinterpret_cast<const float*>(static_cast<const simd_float4*>(callTracks.contents)+(id-1)*samplesPerCall),b[3],1/b[2],nav.sea.ports[home.site].road,axis,size.x,size.y};
            fleetReach2[home.site]=900*900;
        }
        home.lots.clear();home.felled=-99;home.broad=-1;settleHome();
    }
    // 平地一段段往外开：渔村守着原来那片，集镇起往两边和山上推
    void settleHome(){
        auto &plan=plans[home.site];const double t=home.now;
        const float broad=57+ 26*ease(.5,6,t)+ 0*ease(20.5,26,t)+34*ease(40.5,46,t),deep=max(34.f,34+16*ease(20.5,27,t)+26*ease(40.5,48,t)+52*ease(60.3,68,t));
        if(broad==home.broad&&deep==home.deep)return;
        home.broad=broad;home.deep=deep;plan.extent.x=broad;plan.extent.y=max(57.f,deep);
        const float landing=float(max(.30f*ease(0.,6.,t),ease(21.,31.,t)));
        for(auto &r:rims[home.site])r={(unsigned char)deep,(unsigned char)(255*landing)};
        if(const int j=homeSlot();j>=0)memcpy(p.rim+25*j,rims[home.site].data(),sizeof(Rim));
        stood={};sampledChart=-2;projectionValid=false;
    }
    int soilNow()const{const double t=home.now;return t<0?0:t<20?1:t<40?2:t<60?3:4;}         // 眼下是第几张地面
    // 野树让地方：踩实一格地，占地图上就记一格（2 米一格，同 grove.metal.inc），林子自己避开
    void fellHome(){
        const int step=int(floor(home.now*3));if(step==home.felled)return;home.felled=step;auto to=static_cast<unsigned char*>(occupiedLots.contents)+4096*home.site;if(home.lots.empty())home.lots.assign(to,to+4096);
        auto lots=home.lots;const auto s=static_cast<const HomeSoil*>(home.soilBuf.contents);
        const int g=soilNow();for(unsigned k=home.soilAt[2*g],n=k+home.soilAt[2*g+1];k<n;k++)if(s[k].fade0>.04f||(s[k].fade>.04f&&s[k].t0<=home.now)){const int x=int((s[k].at[0]+256)*.5f),z=int(s[k].at[2]*.5f);if(x>=0&&x<256&&z>=0&&z<128){const int i=z*256+x;lots[i>>3]|=1u<<(i&7);}}
        memcpy(to,lots.data(),4096);
    }
    // 每一段工程走完一次日升日落：上午十点动工，夜里赶工，第二天上午十点落成
    static float hourOf(double t){
        static const double day[4][2]={{-.1,19.4},{19.4,39.4},{39.4,59.4},{59.4,85}};
        for(auto &d:day)if(t>d[0]&&t<d[1]){
            static const float u[]={0,.10f,.42f,.55f,.63f,.75f,.92f,1},h[]={10,11.1f,16.9f,18.3f,20.3f,28.8f,31.2f,34};const float x=float((t-d[0])/(d[1]-d[0]));int i=0;while(i<6&&x>u[i+1])i++;
            auto slope=[&](int k){if(k<=0)return (h[1]-h[0])/(u[1]-u[0]);if(k>=7)return (h[7]-h[6])/(u[7]-u[6]);const float a=(h[k]-h[k-1])/(u[k]-u[k-1]),b=(h[k+1]-h[k])/(u[k+1]-u[k]);return 2*a*b/(a+b);};
            const float w=u[i+1]-u[i],s=(x-u[i])/w;return h[i]*(1+2*s)*(1-s)*(1-s)+h[i+1]*s*s*(3-2*s)+w*(slope(i)*s*(1-s)*(1-s)-slope(i+1)*s*s*(1-s));
        }
        return 10;
    }
    void tickHome(){
        if(!home.on)return;home.hour=hourOf(home.now);fellHome();
        const double was=home.now;if(home.rate>0&&p.frame>45){
            if(!home.holds.empty()&&home.now>=home.holds[0][0]){home.holds[0][1]-=float(p.dt/.82);if(home.holds[0][1]<=0)home.holds.erase(home.holds.begin());}
            else home.now+=home.rate*p.dt/.82;
        }
        const float beat=float(p.dt/.82);
        if(home.building){if(home.now>=home.until){home.now=home.until;home.rate=0;home.title-=beat;if(home.title<=0)home.building=false;}}
        if(!getenv("HOMEPORT")){auto go=[&](float &v,float secs){v=clamp(v+(home.building?beat:-beat)/secs,0.f,1.f);};go(home.film,2.f);go(home.sun,2.2f);}      // 进工地、回船上，镜头和天色都缓着来
        if(was!=home.now)settleHome();
        if(home.keys.empty()){                                 // 靠在自己的大本营：镜头抬一抬、往前凑一点，城落到画面当中，牌子不顶着工具条；起锚再缓回来
            const bool here=nav.berthed&&nav.last==home.site;home.ashore=p.frame<2?float(here):clamp(home.ashore+(here?1.f:-1.f)*float(p.dt/.82)/1.8f,0.f,1.f);
            const float s=home.ashore*home.ashore*(3-2*home.ashore);home.lens=simd_float4{1,6,2,.11}*s;
            if(home.film>0){const float f=home.film*home.film*(3-2*home.film);int k=0;while(k<5&&HPORT[k]!=home.site)k++;home.lens+=(onPath(homePath(k),home.now)-home.lens)*f;}
        }else home.lens=onPath(home.keys,home.now);
        if(static int shown=-1;was!=home.now&&shown!=int(home.now*12)){shown=int(home.now*12);projectionValid=false;}      // 影子图跟着工程重画
    }
    float homeHold()const{const float v=home.on?max(home.film,home.ashore):0;return v*v*(3-2*v);}      // 船队取景让出几成：带着船队回来，镜头照样上岸、进工地
    static simd_float4 onPath(const vector<array<float,5>> &k,double now){
        size_t i=0;while(i+1<k.size()&&k[i+1][0]<=now)i++;const auto a=k[i],b=k[min(i+1,k.size()-1)];
        float s=b[0]>a[0]?clamp(float((now-a[0])/(b[0]-a[0])),0.f,1.f):0;s=s*s*s*(s*(s*6-15)+10);return {a[1]+(b[1]-a[1])*s,a[2]+(b[2]-a[2])*s,a[3]+(b[3]-a[3])*s,a[4]+(b[4]-a[4])*s};
    }
    int homeSlot()const{if(home.on)for(unsigned j=0;j<p.numTowns;j++)if(coastSlots[j]==home.site)return int(j);return -1;}
    // 原来的草屋在集镇动工时拆走
    bool homeCleared(int site)const{return home.on&&site==home.site&&home.now>4.4;}
    float homeCut(int site)const{return home.on&&site==home.site&&home.now>.3?10.5f-9.f*float(clamp((home.now-.3)/4.1,0.,1.)):1e5f;}
    // what 同 drawTerraces
    void drawHome(id<MTLRenderCommandEncoder> r,int what,const Params& q){
        const int j=homeSlot();if(j<0)return;const Place at=townPlace(q,j);const simd_float4 clock={float(home.now),home.dry,0,0};
        const float unit=at.at.z,open=slope()+.012f,focal=.5f*p.width/slope();int bound=-1;
        [r setVertexBytes:&at length:sizeof(at) atIndex:3];[r setVertexBuffer:home.rowBuf offset:0 atIndex:1];int kit=-1;
        [r setVertexBuffer:home.whenBuf offset:0 atIndex:5];[r setVertexBytes:&clock length:16 atIndex:6];if(!what)[r setFragmentTexture:home.manse atIndex:26];
        auto state=[&](int done,int mine){                          // done：0 在建 1 盖好的 2 盖好的、里头有货和旗
            if(bound!=done){[r setRenderPipelineState:done?(what==2?homeCast:what?homeMirror:done>1?goodsPS:homePS):what==2?home.raiseCast:what?home.raiseMirror:home.raise];bound=done;}
            if(kit!=mine){[r setVertexBuffer:mine?home.kitBuf:kitPoints offset:0 atIndex:4];kit=mine;}
        };
        auto put=[&](unsigned at,unsigned n){[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32 indexBuffer:home.cornerBuf[kit] indexBufferOffset:at*4ul];};
        auto seen=[&](float x,float z,float round,float &gap){
            const float ahead=at.at.y+at.axes.y*x+at.axes.w*z,side=at.at.x+at.axes.x*x+at.axes.z*z;round*=unit;gap=max(1.f,(hypotf(side,ahead)-round)/unit);
            return what==2||(ahead+round>=0&&fabsf(side)-round*sqrtf(1+open*open)<=open*max(0.f,ahead));
        };
        // 画到哪一段看它在屏幕上有多大：一米不到 14 个像素，近看才有的细活比一个像素还细，画了只会闪
        auto level=[&](float gap,bool small){const float dots=focal/gap;return what==2?(small?2:0):what?(small?1:0):dots>14?2:dots>5?1:0;};
        for(auto &g:home.groups){
            float gap;if(!seen(g.x,g.z,hypotf(g.rx,g.rz),gap))continue;
            if(what==1&&g.z-g.rz>(g.small?56:80)&&g.top<16)continue;                                    // 后几条街的矮房子、街上的人照不进水里
            if(home.now>=g.ready){if(g.small&&what&&gap>160)continue;state(g.art?0:1+g.rich,g.own);if(const unsigned n=g.n[level(gap,g.small)])put(g.at,n);continue;}
            for(unsigned k:g.all){
                const auto w=home.when[k];if(home.now<=w.x||home.now>=w.w+.6)continue;const auto &b=home.parcel[k];
                if(!seen(b.size.x,b.size.y,.5f*hypotf(b.size.z,b.size.w)+4,gap))continue;
                if((g.small&&what&&gap>160)||(what==2&&b.size.w<.6f&&w.z>7.5f))continue;             // 吊架那几根细杆不投影，影子图上只会糊成一团
                state(!g.art&&home.now>=w.x+w.y&&home.now<w.w&&w.z<8.5f?1+g.rich:0,g.own);                             // 9：船台上的船永远没造完
                const auto &a=home.piece[k];for(int q=0,to=level(gap,g.small);q<=to;q++)if(a.n[q])put(a.at[q],a.n[q]);
            }
        }
        if(what==2)return;
        [r setRenderPipelineState:what?home.stickMirror:home.stick];
        for(int k=0;k<(what?1:7);k++){                                // 倒影里只有水边那一溜
            const auto &run=home.runs[k];if(run.t0.empty()||home.now<=run.t0[0]||home.now>=run.gone)continue;
            [r setVertexBuffer:home.stickBuf offset:run.at*sizeof(Stick) atIndex:1];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36 instanceCount:unsigned(std::upper_bound(run.t0.begin(),run.t0.end(),float(home.now))-run.t0.begin())];
        }
        if(what)return;
        if(const int g=soilNow();home.soilAt[2*g+1]){
            [r setRenderPipelineState:home.soil];[r setVertexBuffer:home.soilBuf offset:0 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:home.soilAt[2*g] vertexCount:home.soilAt[2*g+1]];
        }
        if(home.now>home.poleAt){const simd_float4 at={home.pole[0],home.pole[1],home.pole[2],float((home.now-home.poleAt)/4.6)};const simd_uint4 mark=crestFor(0);[r setRenderPipelineState:home.banner];[r setVertexBytes:&at length:16 atIndex:1];[r setFragmentBytes:&mark length:16 atIndex:2];[r setFragmentTexture:mark.x?crestInk:marco atIndex:27];[r setFragmentTexture:marco atIndex:28];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:32*12*6];}
    }
    // 牌子此刻在镜头前哪里：左右、前后、高低，单位同 projectHull 吃的那套
    struct Doorway {simd_float3 eye;int kind;};
    vector<Doorway> doorsNow()const{
        vector<Doorway> to;const int j=homeSlot();if(j<0)return to;const Place at=const_cast<Sea*>(this)->townPlace(p,j);
        auto hang=[&](float x,float z,float y,int kind){const simd_float2 loc=at.at.xy+at.axes.xy*x+at.axes.zw*z;to.push_back({{loc.x,loc.y,(y-at.at.w)*at.at.z},kind});};
        if(!home.mine&&!getenv("HOMEPORT")){hang(home.pole[0],home.pole[2],home.pole[1]+3,64);return to;}      // 还没买：立旗的地方挂一块“看看这片岸”
        static const int next[6]={0,4,16,2,32,0};           // 下一级要盖的那一栋跟前挂“动工”：酒馆、自己家、造船厂、地标
        for(auto &d:home.doors)if(home.now>=d[4]){if(int(d[3])!=32)hang(d[0],d[1],d[2],int(d[3]));}else if(home.mine&&int(d[3])==next[clamp(home.level,0,5)])hang(d[0],d[1],d[2]-2.5f,128);      // 32 是地标，盖好了不挂牌
        return to;
    }
    // 院里和街边的树，和野外的林子同一批画法
    void plantHome(id<MTLRenderCommandEncoder> r){
        if(homeSlot()<0||home.trees.empty())return;const auto road=nav.sea.ports[home.site].road,axis=shoreAxis(home.site);auto to=static_cast<char*>(home.treeBuf.contents);unsigned n=0;
        for(auto &t:home.trees){const float grown=ease(t.t0,t.t0+1.4,home.now);if(grown<=0)continue;const auto w=road+passage::GiveWay::world({t.x,t.z},axis);
            simd_float4 base={float(w.x),float(w.y),t.y,t.h*grown};const float more[8]={t.tint[0],t.tint[1],t.tint[2],t.kind,t.width,t.a,1,t.cover};__fp16 rest[8];for(int k=0;k<8;k++)rest[k]=__fp16(more[k]);memcpy(to+32*n,&base,16);memcpy(to+32*n+16,rest,16);n++;}
        if(!n)return;[r setVertexBuffer:home.treeBuf offset:0 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:home.cards instanceCount:n];
    }
    // 夜里工地上的篝火和灯笼
    void lightHome(id<MTLRenderCommandEncoder> r){
        const int j=homeSlot();if(j<0||!home.lamps||p.skyTime.y>.98f)return;const Place at=townPlace(p,j);const simd_float4 clock={float(home.now),0,0,0};
        [r setRenderPipelineState:home.glow];[r setDepthStencilState:zread];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:home.lampBuf offset:0 atIndex:1];[r setVertexBytes:&at length:sizeof(at) atIndex:3];[r setVertexBytes:&clock length:16 atIndex:6];[r setFragmentTexture:noise atIndex:1];
        [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:18 instanceCount:home.lamps];
    }
