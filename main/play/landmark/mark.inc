    // 名胜和奇观：一处一份网格，顶点自带颜色、料子、几时有几时没。近到一千五百米才装，走远了放掉；装载在别的线上，画面不等它
    struct MarkMesh {Buf v[3],i[3],lamp,rows,corners;unsigned homes=0,turns[3]{};float part=1;unsigned n[3]{},lamps=0;bool full=false;float scale=1,wide=0,tall=0;simd_float4 pole{},smoke{};};
    struct MarkSlot {shared_ptr<MarkMesh> mesh;shared_ptr<atomic<int>> busy=make_shared<atomic<int>>(0);shared_ptr<shared_ptr<MarkMesh>> made=make_shared<shared_ptr<MarkMesh>>();float done=1,shown=1,hoist=1,span=0;};      // done 盖到几成，shown 眼前画到几成，hoist 旗升到哪儿
    array<MarkSlot,MARKN> sights;static inline float keptMark[MARKN];static inline bool keptMarks=false;      // 进城出城海整个重造，眼前画到几成要记着，回来才看得见它长
    int chief=-1;bool booked=false;PS markPS,markMirrorPS,plumePS,surfPS,markBanner,markGlow;
    // 三档：近一万九千三角、中四千五、远七百。full：三档都装；不然最重的近档不装
    static shared_ptr<MarkMesh> readMark(id<MTLDevice> dev,const string &path,bool full){
        size_t all=0;const unique_ptr<char,void(*)(char*)> d(static_cast<char*>(pack_bytes(path.c_str(),&all)),[](char *p){pack_drop(p);});if(!d||all<96||memcmp(d.get(),"MARK",4)){fprintf(stderr,"[RED] 缺地标 %s\n",path.c_str());return nullptr;}
        auto m=make_shared<MarkMesh>();unsigned h[6];memcpy(&m->scale,d.get()+4,4);memcpy(h,d.get()+8,16);memcpy(h+4,d.get()+60,8);m->full=full;memcpy(&m->lamps,d.get()+24,4);memcpy(&m->pole,d.get()+28,16);memcpy(&m->smoke,d.get()+44,16);const char *q=d.get()+96;
        for(int k=0;k<3;k++)if(h[2*k]){if(!k)for(unsigned j=0;j<h[0];j+=7){short s[3];memcpy(s,q+16*j,6);m->wide=max(m->wide,hypotf(s[0],s[2])*m->scale);m->tall=max(m->tall,s[1]*m->scale);}if(!full&&!k){q+=h[2*k]*16+h[2*k+1]*4;continue;}m->v[k]=[dev newBufferWithBytes:q length:h[2*k]*16 options:MTLResourceStorageModeShared];q+=h[2*k]*16;m->i[k]=[dev newBufferWithBytes:q length:h[2*k+1]*4 options:MTLResourceStorageModeShared];m->n[k]=h[2*k+1];q+=h[2*k+1]*4;}
        if(m->lamps){m->lamp=[dev newBufferWithBytes:q length:m->lamps*sizeof(HomeLamp) options:MTLResourceStorageModeShared];auto l=static_cast<HomeLamp*>(m->lamp.contents);for(unsigned j=0;j<m->lamps;j++)l[j].t0*=100,l[j].gone*=100;}q+=m->lamps*sizeof(HomeLamp);memcpy(&m->homes,d.get()+68,4);memcpy(&m->part,d.get()+72,4);if(m->homes)m->rows=[dev newBufferWithBytes:q length:m->homes*sizeof(Parcel) options:MTLResourceStorageModeShared];return m;      // 灯的时刻按百分数算：lampV 的渐亮是 .8，拿 0–1 去比永远亮不足
    }
    // 伦敦给圣保罗让地：教堂占着的那块，民房不要了。做法同 takeHomes
    void yieldMarks(vector<Parcel>& all,vector<unsigned char>& replaced){
        constexpr int port=0;constexpr float X0=-52,X1=46,Z0=-27,Z1=27;const MarkAt *a=MARKS;while(strcmp(a->name,"stpauls"))a++;
        const auto &face=plans[port].bank;const float t=a->turn*M_PI/180,c=cosf(t),s=sinf(t);const auto off=passage::rel(nav.sea.ports[port].road,{a->x*passage::cell,a->y*passage::cell});
        unsigned gone=0;vector<Parcel> rest;vector<unsigned char> kept;rest.reserve(all.size());kept.reserve(all.size());
        for(size_t id=0;id<plans.size();id++){
            auto &site=plans[id];const unsigned from=site.span.x,n=site.span.y;site.span.x=float(rest.size());
            for(unsigned k=from;k<from+n;k++){
                if(id==port){const auto &q=all[k].size;const float x=off.x+face.x*q.x+face.y*q.y,y=off.y+face.y*q.x-face.x*q.y,u=x*c+y*s,w=x*s-y*c,h=.45f*max(q.z,q.w);if(u>X0-h&&u<X1+h&&w>Z0-h&&w<Z1+h){gone++;continue;}}
                rest.push_back(all[k]);kept.push_back(replaced[k]);
            }
            if(n)site.span.y=float(rest.size()-size_t(site.span.x));
        }
        if(streamLog)fprintf(stderr,"YIELD %u lots\n",gone);all.swap(rest);replaced.swap(kept);
    }
    void initMarks(){
        for(int k=0;k<MARKN;k++){auto &m=sights[k];if(MARKS[k].wonder>=0)m.done=WONDER[MARKS[k].wonder].start;if(endMark(0)==k||endMark(1)==k)m.done=.3f;if(!strcmp(MARKS[k].name,"cadiz"))m.done=.34f;if(!strcmp(MARKS[k].name,"mafra"))m.done=.5f;m.shown=m.done;}      // 账还没来的时候：都还没动工
        markPS=render(@"markV",@"markF");markMirrorPS=flatPipeline(@"markMirrorV",@"markMirrorF",MTLPixelFormatBGRA8Unorm,MTLPixelFormatDepth32Float,false);markBanner=render(@"bannerV",@"bannerF");markGlow=glowing(@"lampV",@"lampF");
        auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@"plumeV"];d.fragmentFunction=[lib newFunctionWithName:@"plumeF"];d.rasterSampleCount=samples;auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatBGRA8Unorm;a.blendingEnabled=YES;
        a.sourceRGBBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;a.sourceAlphaBlendFactor=MTLBlendFactorZero;a.destinationAlphaBlendFactor=MTLBlendFactorOne;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;NSError *bad=nil;plumePS=[dev newRenderPipelineStateWithDescriptor:d error:&bad];if(!plumePS)throw runtime_error(bad.localizedDescription.UTF8String);d.vertexFunction=[lib newFunctionWithName:@"surfV"];d.fragmentFunction=[lib newFunctionWithName:@"surfF"];surfPS=[dev newRenderPipelineStateWithDescriptor:d error:&bad];if(!surfPS)throw runtime_error(bad.localizedDescription.UTF8String);
        // 单看一处：MARK_SEE=名字,往东几米,往南几米,朝向（度，0 是朝北，999 正对着它）[,盖到几成]
        if(const char *see=getenv("MARK_SEE")){char n[40]="";float x=0,y=600,v=0,k=1;sscanf(see,"%39[^,],%f,%f,%f,%f",n,&x,&y,&v,&k);for(int j=0;j<MARKN;j++)if(!strcmp(n,MARKS[j].name)){nav.pos={MARKS[j].x*passage::cell+x,MARKS[j].y*passage::cell+y};nav.view=nav.course=nav.order=v>900?atan2(-x,y):v*M_PI/180;nav.cameraRig.reset(nav.view);nav.cameraRig.fixed=true;nav.berthed=false;nav.sail=nav.speed=0;nav.lastGap=nav.sea.distance(nav.pos);sights[j].done=sights[j].shown=k;for(int i=0;i<CANALS;i++)if(canalMark(i,1)==j)sights[canalMark(i)].done=sights[canalMark(i)].shown=k;if(k>=2)for(int i=0;i<CANALS;i++)if(canalMark(i)==j||canalMark(i,1)==j)nav.sea.dig(1<<i);sights[j].mesh=readMark(dev,string("../../play/landmark/")+n+".pack",true);}}
    }
    // 照账本：七座奇观盖到几成；加的斯和马夫拉两处工地随年头自己往上长
    static int endMark(int i){static const auto at=[]{array<int,2> v{};for(int k=0;k<MARKN;k++){if(!strcmp(MARKS[k].name,"icebound"))v[0]=k;if(!strcmp(MARKS[k].name,"reef"))v[1]=k;}return v;}();return at[i];}      // 两处终点：冰里的船、无名礁
    static int canalMark(int i,int end=0){static const auto at=[]{array<int,CANALS*2> v{-1,-1,-1,-1};static constexpr const char *N[]={"suez","suez_e","panama","panama_e"};for(int k=0;k<MARKN;k++)for(int j=0;j<CANALS*2;j++)if(!strcmp(MARKS[k].name,N[j]))v[j]=k;return v;}();return at[i*2+end];}      // 两条运河，一头一处：眼前挖到几成，两头一样，地形跟着切
    void digCanals(){const simd_float2 was=p.canal;for(int i=0;i<CANALS;i++)if(const int k=canalMark(i),far=canalMark(i,1);k>=0){p.canal[i]=sights[k].shown;if(far>=0)sights[far].done=sights[k].done,sights[far].shown=sights[k].shown;}if(simd_length(was-p.canal)>.002f)sampledChart=-2;}
    int wonderMark(int w,bool close=false)const{for(int k=0;k<MARKN;k++)if(MARKS[k].wonder==w){const int far=close&&isCanal(w)?canalMark(w-GRANDS,1):-1;return far>=0&&markGap(far)<markGap(k)?far:k;}return -1;}      // close：运河挑离船近的那一头
    double markGap(int k)const{return passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},nav.pos).len();}
    static bool ours(int k){return MARKS[k].wonder>=0||k==canalMark(0,1)||k==canalMark(1,1);}      // 玩家出钱盖的
    // 抬眼：山顶、塔顶要露在画面里，离上边留一成多。平时地平线贴着画面上沿，近处的高山会被裁掉大半
    float gaze=0,gazeTo=0;
    float gazeFor(int k)const{const auto &m=sights[k].mesh;if(!m)return 0;const float far=max(60.f,float(passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},nav.pos).len()))*p.chart.z+p.distance,top=(m->tall*MARKS[k].big+MARKS[k].lift)*p.chart.z-p.eye;return clamp(top/far*focal()+.13f-(p.horizon-gaze),0.f,.40f);}
    int sightMark(int s)const{static const auto at=[]{array<int,SIGHTS> v{};for(int s=0;s<SIGHTS;s++){const string key=s==SIGHT_GRAND?"mafra":SIGHT[s].key;for(int k=0;k<MARKN;k++)if(key==MARKS[k].name)v[s]=k;}return v;}();return at[s];}
    static int canalsOpen(const CoreBooks &b){int open=0;for(int i=0;i<CANALS;i++)if(b.wonder[GRANDS+i].state==WS_SEEN)open|=1<<i;return open;}
    void bookMarks(const CoreBooks &b){
        static const int cadiz=[]{int k=0;while(strcmp(MARKS[k].name,"cadiz"))k++;return k;}(),mafra=[]{int k=0;while(strcmp(MARKS[k].name,"mafra"))k++;return k;}();const float years=b.date/48/365.f;
        for(int s=0;s<SIGHTS;s++)nav.charted[sightMark(s)]=false;for(int s=0;s<SIGHTS;s++)if(b.stars||b.sights>>s&1)nav.charted[sightMark(s)]=true;for(int w=0;w<WONDERS;w++)if(const int k=wonderMark(w);k>=0)nav.charted[k]=b.wonder[w].state>=WS_BUILDING;{const int ice=endMark(0),reef=endMark(1);nav.charted[ice]=b.far==FAR_TOLD;nav.charted[reef]=b.deep>=DEEP_TOLD;sights[ice].done=b.far==FAR_TOLD?1.f:.3f;sights[reef].done=b.deep==DEEP_TOLD?1.f:.3f;if(b.far==FAR_DONE)sights[ice].shown=keptMark[ice]=.3f;if(b.deep==DEEP_DONE)sights[reef].shown=keptMark[reef]=.3f;}for(int i=0;i<97;i++)nav.ruin[i]=b.town[i].ruin+1;      // 海图上的记号
        sights[cadiz].done=min(1.f,.34f+years/90);sights[mafra].done=min(1.f,.50f+years/10);for(int w=0;w<WONDERS;w++)if(const int k=wonderMark(w);k>=0)sights[k].done=b.wonder[w].part;
        nav.sea.dig(canalsOpen(b));      // 坝掘开、那一屏看过了，才当水走
    }
    void tickMarks(){
        static const bool own=getenv("MARK_SEE")!=nullptr;if(static unsigned seq=0;!own){CoreBooks b;core_books(&b);if(b.seq&&(b.seq!=seq||!booked)){booked=true;seq=b.seq;bookMarks(b);const bool first=!keptMarks;if(!keptMarks){keptMarks=true;for(int k=0;k<MARKN;k++)keptMark[k]=sights[k].done;}
            for(int i=0;i<CANALS;i++)if(const int k=canalMark(i);k>=0&&b.wonder[GRANDS+i].state==WS_BUILT&&(first||min(markGap(k),markGap(canalMark(i,1)))>400))keptMark[k]=min(keptMark[k],WONDER_DUG);      // 挖通了还没看过开坝：读档、换档进来，坝都还拦着
            for(int k=0;k<MARKN;k++){auto &m=sights[k];m.shown=min(keptMark[k],m.done);}}}
        // 拍片：MARK_SAIL=航向度,每秒几米，船沿着它走，镜头一直盯着那处；MARK_GROW=几秒，从 MARK_SEE 给的几成长到落成
        if(static const char *sail=getenv("MARK_SAIL"),*grow=getenv("MARK_GROW");own&&p.dt<.05f&&(sail||grow))for(int k=0;k<MARKN;k++){auto &m=sights[k];if(!m.mesh||strncmp(getenv("MARK_SEE"),MARKS[k].name,strlen(MARKS[k].name)))continue;
            if(grow){static const float from=m.done;m.done=m.shown=min(1.f,m.shown+(1-from)*p.dt/max(.1f,float(atof(grow))));}
            if(sail){float c=0,v=0;sscanf(sail,"%f,%f",&c,&v);c*=M_PI/180;nav.pos.x+=sinf(c)*v*p.dt;nav.pos.y-=cosf(c)*v*p.dt;nav.course=nav.order=c;nav.sail=.85;const auto d=passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},nav.pos);nav.view=atan2(d.x,-d.y);nav.cameraRig.reset(nav.view);nav.cameraRig.fixed=true;}}
        // 最近的一处装全档，同时看得见的别处（那不勒斯外海三座火山）不装近档。换主次要近出一成，免得来回倒
        double best=1900;int next=-1;for(int k=0;k<MARKN;k++){const double far=passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},nav.pos).len()*(k==chief?.9:1);if(far<best)best=far,next=k;}chief=next;
        for(int k=0;k<MARKN;k++){
            auto &m=sights[k];const auto d=passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},nav.pos);const double far=d.len();if(m.busy->load()==2){m.mesh=*m.made;m.made->reset();m.busy->store(m.mesh?0:3);}
            const bool full=k==chief;if(far<1900&&(!m.mesh||(!own&&m.mesh->full!=full))&&!m.busy->load()&&m.done>0){m.busy->store(1);auto busy=m.busy;auto made=m.made;id<MTLDevice> dv=dev;const string path=string("../../play/landmark/")+MARKS[k].name+".pack";dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{*made=readMark(dv,path,full);busy->store(2);}});}
            if(far>2400&&m.mesh&&!own)m.mesh.reset();
            m.hoist=min(1.f,m.hoist+p.dt/5);const bool dam=m.shown>=WONDER_DUG-.001f&&MARKS[k].wonder>=GRANDS;const double close=MARKS[k].wonder>=GRANDS?min(far,markGap(canalMark(MARKS[k].wonder-GRANDS,1))):far;if(m.shown<m.done&&close<(dam?DAM_NEAR:760))m.shown=min(m.done,m.shown+p.dt*(dam?m.shown<1?.012f:.18f:max(.035f,m.span)));      // 运河开坝：先四秒把坝挖低，再五六秒水从两头灌进来
            else if(m.shown>=m.done)m.span=0;else m.span=(m.done-m.shown)/7;if(!own)keptMark[k]=m.shown;      // 走近了才开始长：上回看见的样子，几秒里长到今天的样子
        }
    }
    Place markPlace(const Params& q,int k){
        const auto &a=MARKS[k];const auto d=passage::rel({a.x*passage::cell,a.y*passage::cell},nav.pos);const float z=q.chart.z,c=q.world.z,s=q.world.w,cs=cosf(a.turn*M_PI/180),sn=sinf(a.turn*M_PI/180);
        auto eye=[&](float x,float y){return simd_float2{x*c+y*s,x*s-y*c}*z;};const auto o=eye(d.x,d.y)+q.focus,x=eye(cs,sn)*a.big,y=eye(sn,-cs)*a.big;const auto &m=sights[k].mesh;const float e=m?clamp((float(d.len())-m->wide*a.big-1150)/350,0.f,1.f):0,sink=m?(m->tall+a.lift/a.big+3)*e*e:0;      // 最远三百五十米：像真山那样从海平线底下升上来，不会忽然冒出一座
        return {{o.x,o.y,z*a.big,-a.lift/a.big+sink},{x.x,x.y,y.x,y.y},{float(d.len()),float(k),sights[k].shown,1-e}};
    }
    bool markSeen(int k,const Place &at,const Params &q)const{
        const auto &m=sights[k];if(!m.mesh||m.shown<=0||at.more.x-m.mesh->wide*MARKS[k].big>1500)return false;const float r=(m.mesh->wide*MARKS[k].big+12)*q.chart.z,open=slope()+.03f;return at.at.y+r>0&&fabsf(at.at.x)-r*sqrtf(1+open*open)<=open*max(0.f,at.at.y);
    }
    // 脚下的民居：港城那套构件房，按近、中、远三档各排一串角点。头一次画到才排
    void markHomes(id<MTLRenderCommandEncoder> r,int k,Place at,bool mirror){
        auto &m=*sights[k].mesh;if(!m.homes)return;
        if(!m.corners){
            vector<uint32_t> list;auto rows=static_cast<const Parcel*>(m.rows.contents);
            for(int rank=0;rank<3;rank++){for(unsigned h=0;h<m.homes;h++){const auto u=modules[rows[h].palette.z>>22];for(unsigned c=rank?u[rank]:0;c<u[rank+1];c++)list.push_back(h<<18|(*corners)[u.x+c]);}m.turns[rank]=unsigned(list.size());}
            m.corners=[dev newBufferWithBytes:list.data() length:list.size()*4 options:MTLResourceStorageModeShared];
        }
        const float gap=max(0.f,at.more.x-m.wide*MARKS[k].big)/(m.part*MARKS[k].big);const unsigned n=m.turns[mirror?0:gap<130?2:gap<300?1:0];
        at.at.z*=m.part;at.at.w/=m.part;at.axes*=m.part;at.more={at.more.x,0,0,0};
        [r setRenderPipelineState:mirror?homeMirror:homePS];if(!mirror)bindHomes(r);[r setVertexBytes:&at length:sizeof(at) atIndex:3];[r setVertexBuffer:m.rows offset:0 atIndex:1];[r setVertexBuffer:kitPoints offset:0 atIndex:4];
        [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32 indexBuffer:m.corners indexBufferOffset:0];[r setRenderPipelineState:mirror?markMirrorPS:markPS];
    }
    // 量真机：MARK_AB=1，同一局里每十格画、每十格不画，配 STREAM_LOG=1，日志交给 qa/对半.py
    bool skipMarks()const{static const bool ab=getenv("MARK_AB")!=nullptr;return ab&&p.frame/10%2;}
    void drawMarks(id<MTLRenderCommandEncoder> r,bool mirror){
        if(skipMarks())return;
        bool bound=false;[r setDepthStencilState:ztest];
        for(int k=0;k<MARKN;k++){
            const auto at=markPlace(p,k);if(!markSeen(k,at,p)||(mirror&&at.more.x-sights[k].mesh->wide*MARKS[k].big>420))continue;const auto &m=*sights[k].mesh;
            if(!bound){[r setRenderPipelineState:mirror?markMirrorPS:markPS];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];[r setFragmentTexture:streetLight atIndex:13];bound=true;}
            const float dots=.5f*p.width/slope()/max(1.f,at.more.x-m.wide*MARKS[k].big);const float fine=dots*MARKS[k].big;static const char *const lod=getenv("MARK_LOD");const int far=lod?max(atoi(lod),m.full?0:1):mirror?(fine<3?2:1):fine<.8f?2:fine<2.4f||!m.full?1:0;const float scale=m.scale;
            [r setVertexBytes:&at length:sizeof(at) atIndex:3];[r setFragmentBytes:&at length:sizeof(at) atIndex:3];[r setVertexBytes:&scale length:4 atIndex:4];[r setVertexBuffer:m.v[far] offset:0 atIndex:1];[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:m.n[far] indexType:MTLIndexTypeUInt32 indexBuffer:m.i[far] indexBufferOffset:0];markHomes(r,k,at,mirror);
        }
        if(mirror)return;
        for(int k=0;k<MARKN;k++)if(sights[k].mesh&&sights[k].mesh->pole.w>0&&ours(k)&&sights[k].shown>=1){      // 落成了：顶上挂玩家的旗
            auto at=markPlace(p,k);if(!markSeen(k,at,p))continue;constexpr float large=2.6f;/* 旗按大本营那面放大，远远看得清 */at.at.z*=large;at.at.w/=large;at.axes*=large;const auto &q=sights[k].mesh->pole;const simd_float4 pole={q.x/large,q.y/large-12.9f,q.z/large,.5f+.5f*sights[k].hoist};const simd_uint4 mark=crestFor(0);
            [r setRenderPipelineState:markBanner];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];[r setVertexBytes:&at length:sizeof(at) atIndex:3];[r setVertexBytes:&pole length:16 atIndex:1];[r setFragmentBytes:&mark length:16 atIndex:2];[r setFragmentTexture:mark.x?crestInk:marco atIndex:27];[r setFragmentTexture:marco atIndex:28];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:32*12*6];
        }
    }
    // 火山的烟、夜里的灯火：半透明，水和岸都画完以后
    void lightMarks(id<MTLRenderCommandEncoder> r){
        if(skipMarks())return;
        for(int k=0;k<MARKN;k++){
            const auto at=markPlace(p,k);if(!markSeen(k,at,p))continue;const auto &m=*sights[k].mesh;[r setDepthStencilState:zread];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBytes:&at length:sizeof(at) atIndex:3];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];
            if(const float ring=MARKS[k].surf/MARKS[k].big;ring>0&&at.more.x<900){[r setRenderPipelineState:surfPS];[r setVertexBytes:&ring length:4 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:72*4*6];}
            if(simd_float4 smoke=m.smoke;smoke.w>0&&at.more.w>0&&!(ours(k)&&sights[k].shown>=1)){smoke.w*=at.more.w;[r setRenderPipelineState:plumePS];[r setVertexBytes:&smoke length:16 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:64];}
            if(m.lamps&&p.skyTime.y<.98f){const simd_float4 clock={sights[k].shown*100,0,0,0};[r setRenderPipelineState:markGlow];[r setVertexBuffer:m.lamp offset:0 atIndex:1];[r setVertexBytes:&clock length:16 atIndex:6];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:18 instanceCount:m.lamps];}
        }
    }
