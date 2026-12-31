    // 点哪儿去哪儿，海里抛下的那只浮标：旧木桶，铜箍，插一根短杆，挂三角旗和一盏小灯。和船画在同一趟里，船、岸、浪挡得住它。
    // 浪高从眼前画的那张水面网格上取（buoy.metal.inc 的 floatBuoy），近岸的浅水、船尾浪、异象都算在里头，桶脚和画出来的水对得上。
    // 尺寸：一格约一米，吃水线是 0，漂着时再沉四成格，浪头才没得过桶脚。两只位子：眼下这只，和正收走的上一只
    struct BuoyDot {float p[3],n[3],uv[2],mat;};      // 料：0 木 1 铜箍 2 桶盖 3 杆 4 灯架 5 灯 6 旗 7 绳
    struct BuoyPose {simd_float4 at,lean,flag,more;};                    // at：海面上哪儿、一格多大、离水多高；lean：前后左右歪多少、认不认浪、旗杆放大几倍；flag：风往哪边、多大、转了多少；more：落水几秒、沫多浓、是不是新的
    struct Buoy {passage::V at;double age=0,gone=-1;int how=0;bool on=false,fresh=true;float turn=0;} buoys[2];      // how：怎么没的，1 捞上船 2 沉下去；age 负的是从水里冒上来
    static constexpr double buoyToss=.62;
    Buf buoyMesh,buoyIndex,buoyWater;unsigned buoyCount[2]{};BuoyPose buoyPose[2]{};PS buoyPS,buoyMirrorPS,buoyWashPS,buoyDropPS,buoyGlassPS,buoyGlowPS;CS buoyFloatPS;
    PS overWater(NSString *vs,NSString *fs){                             // 半透明，叠在画好的水上
        auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:vs];d.fragmentFunction=[lib newFunctionWithName:fs];d.rasterSampleCount=samples;
        auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatBGRA8Unorm;a.blendingEnabled=YES;a.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
        a.sourceAlphaBlendFactor=MTLBlendFactorOne;a.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        NSError *bad=nil;auto c=[dev newRenderPipelineStateWithDescriptor:d error:&bad];if(!c)throw runtime_error(bad.localizedDescription.UTF8String);return c;
    }
    void initBuoy(){
        vector<BuoyDot> v;vector<uint16_t> ix;
        auto dot=[&](float x,float y,float z,float a,float b,float c,float s,float t,int m){v.push_back({{x,y,z},{a,b,c},{s,t},float(m)});return uint16_t(v.size()-1);};
        // 车出来的一件：一串半径和高，每一节自己的料，棱角分明所以每节两圈点；ox、oz 是中轴挪开多少
        struct Turn{float r,y;int m;};
        auto lathe=[&](const vector<Turn> &q,int n,float ox=0,float oz=0){
            for(size_t j=0;j+1<q.size();j++){
                const auto a=q[j],b=q[j+1];float nx=b.y-a.y,ny=a.r-b.r;const float l=max(1e-4f,hypotf(nx,ny));nx/=l;ny/=l;const auto base=uint16_t(v.size());
                for(int i=0;i<=n;i++){const float w=2*M_PI*i/n,c=cosf(w),s=sinf(w);dot(ox+a.r*c,a.y,oz+a.r*s,nx*c,ny,nx*s,float(i)/n,a.y,a.m);dot(ox+b.r*c,b.y,oz+b.r*s,nx*c,ny,nx*s,float(i)/n,b.y,a.m);}
                for(int i=0;i<n;i++){const uint16_t k=base+2*i;for(int e:{0,1,2,2,1,3})ix.push_back(k+e);}
            }
        };
        auto rod=[&](simd_float3 a,simd_float3 b,float ra,float rb,int n,int m){      // 两点之间一根
            const auto d=simd_normalize(b-a),s=simd_normalize(simd_cross(d,fabsf(d.y)>.9f?simd_float3{1,0,0}:simd_float3{0,1,0})),t=simd_cross(d,s);const auto base=uint16_t(v.size());const float l=simd_length(b-a);
            for(int i=0;i<=n;i++){const float w=2*M_PI*i/n;const auto o=s*cosf(w)+t*sinf(w),p=a+o*ra,q=b+o*rb;dot(p.x,p.y,p.z,o.x,o.y,o.z,float(i)/n,0,m);dot(q.x,q.y,q.z,o.x,o.y,o.z,float(i)/n,l,m);}
            for(int i=0;i<n;i++){const uint16_t k=base+2*i;for(int e:{0,1,2,2,1,3})ix.push_back(k+e);}
        };
        auto belly=[](float y){return .74f+.26f*(1-y*y/(1.32f*1.32f));};      // 桶肚子
        auto build=[&](int n,int rings,bool fine){
            vector<Turn> q{{.0f,-1.32f,2}};
            const float hoops[4]={-1.08f,-.46f,.46f,1.08f};float y=-1.32f;
            q.push_back({belly(y),y,0});
            for(int h=0;h<4;h++){const float lo=hoops[h]-.085f,hi=hoops[h]+.085f;
                if(h&&fine)for(int k=1;k<=rings;k++){const float z=y+(lo-y)*k/(rings+1);q.push_back({belly(z),z,0});}
                q.push_back({belly(lo),lo,1});q.push_back({belly(lo)+.045f,lo+.012f,1});q.push_back({belly(hi)+.045f,hi-.012f,1});q.push_back({belly(hi),hi,0});y=hi;}
            q.push_back({belly(1.32f),1.32f,0});q.push_back({belly(1.32f)-.075f,1.32f,0});q.push_back({belly(1.32f)-.085f,1.20f,2});q.push_back({.0f,1.20f,2});lathe(q,n);
            // 杆，根上一只铜套，顶上一颗铜球
            lathe({{.21f,1.20f,1},{.17f,1.52f,1},{.095f,1.55f,3},{.085f,3.9f,3},{.062f,6.30f,1},{.115f,6.36f,1},{.15f,6.47f,1},{.115f,6.58f,1},{.0f,6.64f,1}},fine?10:5);
            if(!fine)return;
            for(int k=0;k<3;k++){const float w=2*M_PI*k/3+.5f,c=cosf(w),s=sinf(w);rod(simd_float3{.70f*c,1.30f,.70f*s},simd_float3{.09f*c,3.62f,.09f*s},.026f,.026f,4,7);}      // 三根拉索
            lathe({{.10f,3.56f,7},{.14f,3.60f,7},{.14f,3.70f,7},{.09f,3.74f,7}},8);
            // 桶腰上绕一道缆，挂着的那半圈松松垂下去
            for(int i=0;i<28;i++){auto at=[&](int j){const float w=2*M_PI*j/28,y=.17f+.07f*sinf(w*4)*sinf(w*4),r=belly(y)+.045f;return simd_float3{r*cosf(w),y,r*sinf(w)};};rod(at(i),at(i+1),.045f,.045f,5,7);}
            // 灯：横伸一根铁臂，吊一盏六角风灯
            constexpr float x=-.52f;rod(simd_float3{0,4.18f,0},simd_float3{x,4.24f,0},.035f,.03f,5,4);rod(simd_float3{x,4.24f,0},simd_float3{x,4.08f,0},.018f,.018f,4,4);
            lathe({{.0f,4.10f,4},{.09f,4.06f,4},{.235f,3.93f,4},{.245f,3.90f,4},{.18f,3.89f,4}},6,x);lathe({{.17f,3.89f,5},{.17f,3.50f,5}},6,x);lathe({{.21f,3.50f,4},{.21f,3.44f,4},{.0f,3.42f,4}},6,x);
            for(int k=0;k<6;k++){const float w=2*M_PI*k/6;rod(simd_float3{x+.185f*cosf(w),3.46f,.185f*sinf(w)},simd_float3{x+.185f*cosf(w),3.91f,.185f*sinf(w)},.017f,.017f,3,4);}
        };
        auto pennant=[&](int a,int b){                                   // 三角旗的布：只记几成远、几成高，形状在着色器里
            const auto base=uint16_t(v.size());for(int j=0;j<=b;j++)for(int i=0;i<=a;i++)dot(0,0,0,0,0,1,float(i)/a,float(j)/b,6);
            for(int j=0;j<b;j++)for(int i=0;i<a;i++){const uint16_t k=base+j*(a+1)+i;for(int e:{0,1,a+1,a+1,1,a+2})ix.push_back(uint16_t(k+e));}
        };
        build(28,3,true);pennant(18,6);buoyCount[0]=unsigned(ix.size());build(10,0,false);pennant(8,2);buoyCount[1]=unsigned(ix.size())-buoyCount[0];
        buoyMesh=shelf_bytes(dev,v.data(),v.size()*sizeof(BuoyDot));buoyIndex=shelf_bytes(dev,ix.data(),ix.size()*2);
        buoyWater=[dev newBufferWithLength:2*sizeof(simd_float4) options:MTLResourceStorageModeShared];memset(buoyWater.contents,0,buoyWater.length);
        ropePS104=render(@"tugV",@"tugF");buoyPS=render(@"buoyV",@"buoyF");buoyMirrorPS=flatPipeline(@"buoyMirrorV",@"buoyMirrorF",MTLPixelFormatBGRA8Unorm,MTLPixelFormatDepth32Float,false);
        buoyWashPS=overWater(@"buoyWashV",@"buoyWashF");buoyDropPS=overWater(@"buoyDropV",@"buoyDropF");buoyGlassPS=overWater(@"buoyGlassV",@"buoyGlassF");buoyGlowPS=glowing(@"buoyGlowV",@"buoyGlowF");buoyFloatPS=compute(@"floatBuoy");
    }
    // 船头到浮标还剩多远就收：最大的船从船心到船头二十格出头，按船型算，快的时候多留一点，不从它身上碾过去
    double buoyClear()const{return 21*.699*unit(caravel)+6+.35*nav.speed;}
    void tickBuoy(){
        auto &n=nav;auto &b=buoys[0];const double left=n.bound||n.faring?passage::rel(n.mark,n.pos).len():0;bool want=!duel&&(n.bound||n.faring)&&n.harbour<0&&left>buoyClear()&&(n.landmark<0||left<700);
        // 单看：BUOY=往前几格,往右几格,几秒，海图格，从船算起，一开画就在
        if(static const char *see=getenv("BUOY");see){if(p.frame<45)return;if(!b.on){float y=60,x=0,s=0;sscanf(see,"%f,%f,%f",&y,&x,&s);const double c=cos(n.view),k=sin(n.view);b={};b.on=true;b.age=s;b.at=n.pos+passage::V{c*x+k*y,k*x-c*y};b.turn=1;}want=true;}
        else if(b.on&&(!want||passage::rel(n.mark,b.at).len()>2)){            // 收走：到跟前了捞上船，改了主意就沉下去
            if(b.age>0){buoys[1]=b;buoys[1].gone=0;buoys[1].how=passage::rel(b.at,n.pos).len()<buoyClear()+12?1:2;simd_float4 *w=(simd_float4*)buoyWater.contents;w[1]=w[0];buoys[1].fresh=false;}b.on=false;if(getenv("STREAM_LOG"))fprintf(stderr,"BUOY %s 船心还差 %.1f，船头还差 %.1f，船速 %.1f×%.1f\n",buoys[1].how==1?"捞":"沉",passage::rel(b.at,n.pos).len(),passage::rel(b.at,n.pos).len()-21*.699*unit(caravel),n.speed,n.haste);}
        if(want&&!b.on){b={};b.at=n.mark;b.on=true;b.age=n.landmark<0?0:-1.2;b.turn=float(fmod(fabs(n.mark.x*.37+n.mark.y*.61),6.28));}
        if(b.on)b.age+=p.dt;if(auto &o=buoys[1];o.on){o.gone+=p.dt;o.age+=p.dt;if(o.gone>(o.how==1?.75:1.3))o.on=false;}
        const float z=p.chart.z;
        for(int i=0;i<2;i++){
            auto &o=buoys[i];auto &q=buoyPose[i];q={};if(!o.on)continue;
            const auto d=passage::seaEye(passage::rel(o.at,n.pos),n.view);const simd_float2 at={float(p.focus.x+d.x*z),float(p.focus.y+d.y*z)},ship=p.focus-at;const float away=simd_length(ship);const simd_float2 home=ship/max(1.f,away);
            float lift=0,wet=1,pitch=0,roll=0;simd_float2 off{};const double hit=o.age-buoyToss;
            if(o.age<0){const float s=float(-o.age/1.2);lift=-5.5f*s*s;}
            else if(hit<0){                                              // 从船那边抛过来，翻半个身
                const float s=float(o.age/buoyToss);off=home*min(away-12*p.scale,30*z)*(1-s);lift=5.5f*(1-s)+13*s*(1-s);wet=0;pitch=1.7f*(1-s);roll=.7f*(1-s);
            }else{const float h=float(hit);lift=-1.75f*expf(-1.9f*h)*sinf(4.4f*h);pitch=.40f*expf(-1.3f*h)*sinf(5.1f*h);roll=.26f*expf(-1.2f*h)*sinf(4.2f*h+.6f);}      // 扎下去再浮起来，晃几下
            if(o.gone>=0){
                if(o.how==1){const float s=float(o.gone/.75);off=home*max(0.f,away-4*p.scale)*s*s;lift+=7.5f*s+4*s*(1-s);wet*=1-s;pitch+=.9f*s;}      // 水手把它钩上船
                else{const float s=float(o.gone/1.3);lift-=9*s*s;roll+=1.0f*s;}
            }
            const float deep=max(1.f,at.y+off.y),near=1080*focal()*1.6f*p.scale/deep,unit=1.6f*p.scale*clamp(8.5f/near,1.f,1.5f),px=1080*focal()*unit/deep,far=clamp(9.f/px,1.f,2.4f);      // px：一格在 1080 高的画面里占几点。远了整只略大一点，杆和旗再放大一点，不然是个看不清的黑点
            const simd_float2 air=p.windSea.xy;const float blows=simd_length(air),gust=clamp(.42f+.55f*blows,.45f,1.f);const simd_float2 blow=blows>.01f?air/blows:simd_float2{1,0};
            q={{at.x+off.x,at.y+off.y,unit,lift-.42f*wet},{pitch,roll,wet,far},{blow.x,blow.y,gust,o.turn},{o.age<0||o.gone>=0&&o.how==1?-1.f:float(hit),o.gone>=0?max(0.f,1-float(o.gone)*1.6f):o.age<0?0.f:clamp(float(hit)*1.6f,0.f,1.f),o.fresh?1.f:0.f,px}};
            o.fresh=false;
        }
    }
    bool buoyOut()const{return !duel&&(buoys[0].on||buoys[1].on);}
    void floatBuoys(id<MTLComputeCommandEncoder> e,Tex mesh){
        if(!buoyOut())return;[e setComputePipelineState:buoyFloatPS];[e setBytes:&p length:sizeof(p) atIndex:0];[e setBytes:buoyPose length:sizeof buoyPose atIndex:1];[e setBuffer:buoyWater offset:0 atIndex:2];[e setTexture:mesh atIndex:0];
        [e dispatchThreads:MTLSizeMake(2,1,1) threadsPerThreadgroup:MTLSizeMake(2,1,1)];
    }
    void drawBuoys(id<MTLRenderCommandEncoder> r,bool mirror){
        if(!buoyOut())return;[r setRenderPipelineState:mirror?buoyMirrorPS:buoyPS];[r setDepthStencilState:ztest];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:buoyMesh offset:0 atIndex:1];[r setVertexBuffer:buoyWater offset:0 atIndex:2];
        [r setVertexTexture:light atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];const simd_uint4 mark=crestFor(0);[r setFragmentBytes:&mark length:16 atIndex:4];[r setFragmentTexture:mark.x?crestInk:marco atIndex:27];[r setFragmentTexture:marco atIndex:28];
        for(int i=0;i<2;i++)if(buoys[i].on&&buoyPose[i].at.y>12){const int far=mirror||buoyPose[i].more.w<7;const unsigned k=i;[r setVertexBytes:&buoyPose[i] length:sizeof(BuoyPose) atIndex:3];[r setFragmentBytes:&buoyPose[i] length:sizeof(BuoyPose) atIndex:3];[r setVertexBytes:&k length:4 atIndex:5];
            [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:buoyCount[far] indexType:MTLIndexTypeUInt16 indexBuffer:buoyIndex indexBufferOffset:far?2*buoyCount[0]:0];}
    }
    // 水画好以后：倒影、桶脚一圈细沫、落水那一下的水珠、夜里灯周围的光
    void washBuoys(id<MTLRenderCommandEncoder> r,Tex mesh){
        if(!buoyOut())return;[r setDepthStencilState:zread];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:buoyWater offset:0 atIndex:2];[r setVertexTexture:light atIndex:0];[r setVertexTexture:mesh atIndex:1];[r setFragmentTexture:noise atIndex:1];
        for(int i=0;i<2;i++)if(const auto &q=buoyPose[i];buoys[i].on&&q.at.y>12){const unsigned k=i;[r setVertexBytes:&q length:sizeof q atIndex:3];[r setFragmentBytes:&q length:sizeof q atIndex:3];[r setVertexBytes:&k length:4 atIndex:5];
            if(q.more.y>0&&q.more.w>2.f){[r setRenderPipelineState:buoyGlassPS];[r setFragmentTexture:reflection atIndex:4];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6*6*14];}
            if(q.more.y>0&&q.more.w>1.2f){[r setRenderPipelineState:buoyWashPS];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6*40*3];}
            if(q.more.x>=0&&q.more.x<1.1f){[r setRenderPipelineState:buoyDropPS];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:70];}
            if(p.skyTime.y<.85f||p.climate.z>.3f){[r setRenderPipelineState:buoyGlowPS];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:12];}}
    }
