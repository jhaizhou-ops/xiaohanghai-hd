#include "sea.h"
#include "stage.h"
#import <MetalKit/MetalKit.h>
#import <ImageIO/ImageIO.h>
namespace forge {
struct Lens{float scale=1,distance=60,eye=10,horizon=.5f;simd_float2 focus{};} static glass;
static void lens(::Params &p){p.scale=glass.scale;p.distance=glass.distance;p.eye=glass.eye;p.horizon=glass.horizon;p.focus={glass.focus.x,glass.distance};}
// 船厂场地那张画，和船厂页同一张
static Tex ground_(id<MTLDevice> dev,id<MTLCommandQueue> queue){
  CGImageSourceRef f=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:shell_path(@"ui/logbook/art/scene/yard.jpg")],nullptr);CGImageRef m=f?CGImageSourceCreateImageAtIndex(f,0,nullptr):nullptr;if(f)CFRelease(f);if(!m)return nil;
  const size_t w=CGImageGetWidth(m),h=CGImageGetHeight(m);NSMutableData *px=[NSMutableData dataWithLength:w*h*4];CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(px.mutableBytes,w,h,8,w*4,cs,(CGBitmapInfo)kCGImageAlphaNoneSkipLast);CGContextDrawImage(c,CGRectMake(0,0,w,h),m);CGContextRelease(c);CGColorSpaceRelease(cs);CGImageRelease(m);
  auto *td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:YES];td.usage=MTLTextureUsageShaderRead;td.storageMode=MTLStorageModeShared;Tex t=[dev newTextureWithDescriptor:td];[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px.bytes bytesPerRow:w*4];auto b=[queue commandBuffer];auto e=[b blitCommandEncoder];[e generateMipmapsForTexture:t];[e endEncoding];[b commit];return t;}
struct Beam{simd_float4 a,b,wide;};
struct Stage::Guts{
  std::unique_ptr<Sea> sea;std::shared_ptr<const Built> near,far;PS yard,ground,beam;Tex art,bright;const int mesh=Sea::legendMesh(SHELL_EASEL);unsigned frame=0;double clock=0;bool afloat=false;float sails=1,way=0,zoom=1;simd_float2 shift{};int W,H;float turn=0;std::vector<Stud> knobs;std::vector<std::pair<float,float>> trace;PS dabs;
  // open：还要开到海上去（小船厂）；游戏里只在船台上捏，下水就是真的海
  Guts(int w,int h,bool open):W(w),H(h){
    setenv("SHIP_CODE","14",0);if(open)Sea::alone=true,sea.reset(new Sea(w,h));
#ifdef VOYAGE97
    else{Sea::Build105 one;sea.reset(new Sea(w,h,true));sea->slipRoom();sea->loadedFame=1u<<SHELL_EASEL;}
#endif
    Sea &s=*sea;
    yard=s.render(@"forgeYardV",@"forgeYardF",s.ownLibrary());beam=s.render(@"forgeBeamV",@"forgeBeamF",s.ownLibrary());ground=s.render(@"forgeGroundV",@"forgeGroundF",s.ownLibrary());
    art=ground_(s.dev,s.queue);if(!art){NSLog(@"没有船厂那张画");abort();}
    {auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:8 height:8 mipmapped:NO];td.storageMode=MTLStorageModeShared;td.usage=MTLTextureUsageShaderRead;bright=[s.dev newTextureWithDescriptor:td];unsigned char b[64];memset(b,255,64);[bright replaceRegion:MTLRegionMake2D(0,0,8,8) mipmapLevel:0 withBytes:b bytesPerRow:8];}      // 船厂头顶没有云
#ifdef VOYAGE97
    auto &f=s.fits103[0];f.gun=1;f.flags=shellBits(SHELL_EASEL);
#else
    s.ownSeat=SHELL_EASEL;s.ownLens=[](::Params &p){lens(p);};
#endif
  }
  static Sea::Part part(Range r,bool still,bool hard,int stuff){Sea::Part p{};p.start=r.start;p.n=r.count;p.id=-1;p.bits=31;p.armor=-1;p.battery=-1;p.still108=still;p.hard124=hard;p.stuff=stuff;return p;}
  void put(){auto o=std::make_shared<Own>();o->near=near;o->far=far;sea->putOwn(SHELL_EASEL,o);}            // 换船：网、遮挡图、船形表
  void pick(const Show &w){                                                // 这一张画哪几件
    Sea &s=*sea;for(int k=0;k<2;k++){const Built &b=k?*far:*near;auto &L=s.parts[mesh+k];L.clear();auto add=[&](Range r,bool still,bool hard){const int a=std::max(0,r.count-r.stuff-r.gem);if(a>0)L.push_back(part({r.start,a},still,hard,0));if(r.stuff>0)L.push_back(part({r.start+a,r.stuff},still,hard,1));if(r.gem>0)L.push_back(part({r.start+a+r.stuff,r.gem},still,hard,2));};
      if(w.bones)add(b.bones,true,true);Range q=b.shell;if(w.planks<1)q={q.start,int(q.count/3*std::clamp(w.planks,0.f,1.f))*3};add(q,true,true);if(w.rest){add(b.solid,true,true);add(b.live,false,true);add(b.cloth,false,false);if(L.size()&&b.form[198]>.01f)L.back().clip=true;}}}
  float whole(float turn,bool hull=false)const{const float tall=(hull?std::max(near->form[160]+3/near->metre,near->crown+.8f):near->height)-near->form[4],aspect=float(W)/H,focal=1.015f*std::min(1.f,aspect*.5625f);return std::max(tall/.70f,(2*(near->longest+2)*std::fabs(std::cos(turn))+2*near->widest*std::fabs(std::sin(turn)))/(aspect*.78f))*focal;}
  void aim(const Eye &e,bool sea_){                                        // 镜头：平视，靠抬高眼睛、移地平线俯看，和游戏同一种透视
    const float unit=.699f*near->metre/1.25f;glass.scale=unit;float d=std::max(4.f,e.far>0?e.far/near->metre:whole(e.turn)*std::max(.10f,e.reach)+9*std::fabs(std::sin(e.turn)));
    // 海面、船身的画法都把离镜头十个单位以内裁掉：再近就不往前走了，改成放大
    const float least=(11.f/unit)+19*std::fabs(std::sin(e.turn))+7;zoom=1;if(d<least){zoom=least/d;d=least;}if(sea_)zoom=1;
    const float c=cosf(e.turn),t=sinf(e.turn);const float side=c*e.x-t*e.z,deep=t*e.x+c*e.z;glass.distance=(d-deep)*unit;glass.focus={-side*unit,0};glass.eye=(e.y+d*tanf(e.lift))*unit;glass.horizon=.5f-1.015f*tanf(e.lift)-e.raise/std::min(1.f,float(W)/H*.5625f)/zoom;turn=e.turn;}
  void figures(const Show &w){auto &l=sea->ownLive;l.on=true;l.sail=sails;l.wing=w.sea?sails:1;l.oars=w.oars;l.lean=w.sea?w.lean:0;l.still=!w.sea;}      // 船台上翅膀总是张着
  Cmd dock(const Show &w,double dt,Tex out,id<CAMetalDrawable> show,Buf back){
    Sea &s=*sea;auto &p=s.p;const Tex clouds=s.light;s.light=bright;s.showLines=true;s.spin=false;s.hour=13.7f;clock+=dt;static_cast<void>(s.climateStep(0,float(clock),float(dt),45));p.t=.82f*float(clock);p.dt=.82f*float(dt);p.frame=45;p.scene=0;s.heading=s.yaw=turn;s.throttle=0;s.velocity=0;s.advance(float(clock),float(dt),45);
    const auto lamp=simd_normalize(simd_float3{-.50f,.66f,-.56f});p.orbit={lamp.x,lamp.y,lamp.z,p.orbit.w};p.yaw=turn;p.drydock=1;lens(p);p.duty=0;p.overcast=.10f;figures(w);
    p.width=W*zoom;p.height=H*zoom;Cmd cb=[s.queue commandBuffer];auto e=[cb computeCommandEncoder];[e setBytes:&p length:sizeof p atIndex:0];s.bindSample(e,cb,float(dt));[e setComputePipelineState:s.ownRun(s.pose,@"solvePose")];[e setTexture:s.dis atIndex:0];[e setTexture:s.seen86 atIndex:6];[e setBuffer:s.motion offset:0 atIndex:1];[e dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];[e endEncoding];
    auto layer=[MTLRenderPassDescriptor renderPassDescriptor];for(int i=0;i<2;i++){auto a=layer.colorAttachments[i];a.texture=i?s.solidDepth:s.clothDepth;a.loadAction=MTLLoadActionClear;a.storeAction=MTLStoreActionStore;a.clearColor=MTLClearColorMake(96,TARGET_OS_SIMULATOR,96,TARGET_OS_SIMULATOR);}s.layerPass(cb,layer);
    auto shade=[MTLRenderPassDescriptor renderPassDescriptor];shade.depthAttachment.texture=s.castMap;shade.depthAttachment.loadAction=MTLLoadActionClear;shade.depthAttachment.storeAction=MTLStoreActionStore;auto r=[cb renderCommandEncoderWithDescriptor:shade];s.boat(r,s.cast);[r endEncoding];
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];auto c=pass.colorAttachments[0];c.loadAction=MTLLoadActionDontCare;if(s.samples>1){c.texture=s.msColor;c.resolveTexture=out;c.storeAction=MTLStoreActionMultisampleResolve;}else{c.texture=out;c.storeAction=MTLStoreActionStore;}
    pass.depthAttachment.texture=s.depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;r=[cb renderCommandEncoderWithDescriptor:pass];
    // 场地：画里的地平线对着镜头的地平线，走近了跟着放大一点
    const float aspect=float(W)/H,ah=float(art.width)/art.height,sky=s.horizonLine();const float big=.86f/(1+.10f*(zoom-1));simd_float4 f={aspect/ah*big,big,0,0};if(f.x>1)f*=simd_float4{1/f.x,1/f.x,1,1};f.z=.02f*sinf(turn);f.w=.555f-.5f+(.5f-std::clamp(sky,.12f,.80f))*f.y;f.w=std::clamp(f.w,-.5f+f.y/2+.01f,.5f-f.y/2-.01f);const simd_float4 tone={.97f,.95f,.91f,1};
    [r setRenderPipelineState:yard];[r setDepthStencilState:s.zfree];[r setVertexBytes:&f length:16 atIndex:0];[r setFragmentTexture:art atIndex:0];[r setFragmentBytes:&tone length:16 atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    shift={(1-zoom)*W*.5f,(1-zoom)*H*.5f};[r setViewport:{shift.x,shift.y,W*zoom,H*zoom,0,1}];
    const float m=1/near->metre,keel=near->form[4]-.36f*m,gr=keel-1.15f*m;const float a0=near->form[8]+near->form[13]*.8f,a1=near->form[0]+(near->form[1]-near->form[0])*.86f;const simd_float4 hull={0,17.5f,near->form[124+18]+1.f*m,gr};
    [r setRenderPipelineState:ground];[r setDepthStencilState:s.zread];[r setVertexBytes:&p length:sizeof p atIndex:0];[r setVertexBytes:&hull length:16 atIndex:1];[r setVertexBuffer:s.motion offset:0 atIndex:2];[r setFragmentBytes:&hull length:16 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    Beam b[200];int n=0;auto put=[&](float ax,float ay,float az,float bx,float by,float bz,float h,float wide,float t){if(n<200){b[n].a={ax,ay,az,0};b[n].b={bx,by,bz,0};b[n].wide={h,wide,t*(.93f+.14f*float((n*37)%11)/11),0};n++;}};
    for(int z=-1;z<2;z+=2)put(a0-.5f,gr+.14f*m,z*1.7f*m,a1+.5f,gr+.14f*m,z*1.7f*m,.28f*m,.55f*m,1);const int k=std::max(5,int((a1-a0)/(2.2f*m)));const float apart=near->form[14];for(float g:{-apart,apart}){for(int i=0;i<=k;i++){const float x=a0+(a1-a0)*i/k;put(x,gr+.38f*m,g-2.4f*m,x,gr+.38f*m,g+2.4f*m,.24f*m,.66f*m,.92f);put(x,gr+.5f*m,g,x,keel,g,.62f*m,.95f*m,1.05f);}if(!apart)break;}
    // 撑木顶在船肚子上
    if(!apart)for(int i=0;i<=6;i++){const float x=-13.f+4.3f*i;const float *row=near->rows.data();const float y=std::max(near->form[4]*.42f,-3.9f);const int j=std::clamp(int((y+4)*4),0,36);const float *q=row+99*j;const float u=(x-q[0])/(q[1]-q[0]);if(u<.03f||u>.97f)continue;const float half=q[2+int(u*96)];for(int z=-1;z<2;z+=2){const float far_=z*(half+2.3f*m);put(x,gr,far_,x,y,z*(half-.02f),.26f*m,.26f*m,1);put(x-.6f*m,gr+.09f*m,far_,x+.6f*m,gr+.09f*m,far_,.18f*m,.6f*m,.95f);}}
    const simd_float3 sun=p.orbit.xyz;[r setRenderPipelineState:beam];[r setDepthStencilState:s.ztest];[r setVertexBytes:&p length:sizeof p atIndex:0];Buf bb=[s.dev newBufferWithBytes:b length:n*sizeof *b options:MTLResourceStorageModeShared];[r setVertexBuffer:bb offset:0 atIndex:1];[r setVertexBuffer:s.motion offset:0 atIndex:2];[r setFragmentBytes:&sun length:16 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36 instanceCount:n];
    s.boat(r,s.vessel);if(w.rest)s.ownFumes(r);dab(r);[r endEncoding];p.width=W;p.height=H;s.showLines=false;s.light=clouds;finish(cb,out,show,back);return cb;}
  void dab(id<MTLRenderCommandEncoder> r){                                 // x y 半径 样子；划的一道是一串小圆点
    std::vector<simd_float4> d;for(size_t i=1;i<trace.size();i++){const auto a=trace[i-1],b=trace[i];const int n=std::max(1,int(hypotf((b.first-a.first)*W,(b.second-a.second)*H)/(H*.006f)));for(int j=0;j<n&&d.size()<900;j++)d.push_back(simd_make_float4(a.first+(b.first-a.first)*j/n,a.second+(b.second-a.second)*j/n,.0075f,3));}
    for(auto &k:knobs)d.push_back(simd_make_float4(k.x,k.y,k.look==1?.034f:k.look==2?.0135f:.0215f,float(k.look)));if(d.empty())return;if(!dabs)dabs=sea->render(@"forgeDabV",@"forgeDabF",sea->ownLibrary());
    const float ratio=float(H)/W;[r setViewport:{0,0,double(W),double(H),0,1}];[r setRenderPipelineState:dabs];[r setDepthStencilState:sea->zfree];Buf b=[sea->dev newBufferWithBytes:d.data() length:d.size()*16 options:MTLResourceStorageModeShared];[r setVertexBuffer:b offset:0 atIndex:0];[r setVertexBytes:&ratio length:4 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:d.size()];}
  void finish(Cmd cb,Tex out,id<CAMetalDrawable> show,Buf back){if(back){auto b=[cb blitCommandEncoder];[b copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(W,H,1) toBuffer:back destinationOffset:0 destinationBytesPerRow:W*4 destinationBytesPerImage:size_t(W)*H*4];[b endEncoding];}if(show)[cb presentDrawable:show];[cb commit];}
  Cmd voyage(const Show &w,double dt,Tex out,id<CAMetalDrawable> show,Buf back){
    Sea &s=*sea;s.showLines=false;s.hour=w.hour;s.heading=s.yaw=turn;s.customWind=true;s.wind=turn-.62f;s.throttle=w.way;s.shot=3;
    if(!afloat){afloat=true;frame=0;for(int a=0;a<45;a++)@autoreleasepool{figures(w);s.draw(w.weather,(a-45)*.066667f,.066667f,a,out,nil,nil,a<40);}frame=45;clock=0;}
    figures(w);shift={};Cmd c=s.draw(w.weather,float(clock),float(dt),frame++,out,back,show);clock+=dt;return c;}
};
Stage::Stage(int w,int h,bool open):g(new Guts(w,h,open)){}
Stage::~Stage()=default;
void Stage::marks(const std::vector<Stud> &k,const std::vector<std::pair<float,float>> &t){g->knobs=k;g->trace=t;}
void Stage::resize(int w,int h){if(w==g->W&&h==g->H)return;g->W=w;g->H=h;g->sea->resize(w,h);}
void Stage::art(const Art &a){g->sea->ownAt(SHELL_EASEL).art=picture(g->sea->dev,g->sea->queue,a);}
int Stage::width()const{return g->W;}int Stage::height()const{return g->H;}id<MTLDevice> Stage::device()const{return g->sea->dev;}
void Stage::ship(std::shared_ptr<const Built> a,std::shared_ptr<const Built> b){g->near=a;g->far=b;g->put();}
Cmd Stage::draw(const Eye &e,const Show &w,double dt,Tex out,id<CAMetalDrawable> d,Buf back){
  const float k=1-expf(-float(dt)*2.2f);g->sails+=(w.sails-g->sails)*(dt>0&&!w.snap?k:1);g->aim(e,w.sea);g->pick(w);if(!w.sea)g->afloat=false;return w.sea?g->voyage(w,dt,out,d,back):g->dock(w,dt,out,d,back);}
float Stage::fit(float turn,bool hull)const{return (g->whole(turn,hull)+9*fabsf(sinf(turn)))*g->near->metre;}
void Stage::aim(const Eye &e){g->aim(e,false);}
bool Stage::place(float x,float y,float z,float at[2])const{const float c=cosf(g->turn),t=sinf(g->turn),k=glass.scale;const float X=glass.focus.x+k*(c*x-t*z),Y=k*y-glass.eye,Z=glass.distance+k*(t*x+c*z);if(Z<1)return false;const float w=g->W*g->zoom,h=g->H*g->zoom,s=std::min(1.f,w/h*.5625f),f=1.015f*s;at[0]=(1-g->zoom)*g->W*.5f+w*.5f+f*h*X/Z;at[1]=(1-g->zoom)*g->H*.5f+h*(.5f+(glass.horizon-.5f)*s)-f*h*Y/Z;return true;}
void Stage::ray(float px,float py,float from[3],float way[3])const{const float w=g->W*g->zoom,h=g->H*g->zoom,s=std::min(1.f,w/h*.5625f),f=1.015f*s;const float X=(px-(1-g->zoom)*g->W*.5f-w*.5f)/(f*h),Y=-(py-(1-g->zoom)*g->H*.5f-h*(.5f+(glass.horizon-.5f)*s))/(f*h);const float c=cosf(g->turn),t=sinf(g->turn),k=1/glass.scale;auto un=[&](float x,float y,float z,float *o){o[0]=k*(c*x+t*z);o[1]=k*y;o[2]=k*(-t*x+c*z);};un(-glass.focus.x,glass.eye,-glass.distance,from);un(X,Y,1,way);const float l=sqrtf(way[0]*way[0]+way[1]*way[1]+way[2]*way[2]);for(int i=0;i<3;i++)way[i]/=l;}
}
