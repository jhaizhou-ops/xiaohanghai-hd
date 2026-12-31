// Host side of the cut that timber, spars and cloth make in the surface: all of
// a sinking ship, and whatever has come down over the side of a fighting one.
PS touchPS88;CS stirPS88;
// 每条船只留要带到下一拍的那张；正在画的用全场共用的一套（spare），画完两张对调
struct Cut88 {Pool85 at{};Tex touch,stir;simd_int2 cell{},slid{};float owed=0,under=0;bool on=false,cold=true;} cuts88[seats97];
Tex spareTouch88,spareStir88;
Tex still88;                                          // 收掉以后没东西搅水：一个格子的零
Tex stir88(int k)const{return cuts88[k].stir?:still88;}
// at.fate: 1 when she is lost, her size, 1 while anything of her cuts the sea
void bindCuts88(id<MTLComputeCommandEncoder> e,int buffer,int texture){
 Pool85 at[seats97]{};int n=0;
 for(int k=0;k<fight->n;k++)if(cuts88[k].at.fate.z>0){at[n]=cuts88[k].at;[e setTexture:stir88(k) atIndex:texture+n++];}
 at[0].fate.w=n;
 for(int k=n;k<seats97;k++)[e setTexture:noise atIndex:texture+k];
 [e setBytes:at length:sizeof(at) atIndex:buffer];
}
PS touchPass88(NSString *vs,id<MTLLibrary> from){
 auto d=[MTLRenderPipelineDescriptor new];
 d.vertexFunction=made108(from,vs);d.fragmentFunction=made108(from,@"touchF88");
 auto c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRG16Float;c.blendingEnabled=YES;
 c.rgbBlendOperation=c.alphaBlendOperation=MTLBlendOperationMax;
 c.sourceRGBBlendFactor=c.destinationRGBBlendFactor=c.sourceAlphaBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOne;
 NSError *err=nil;PS made=[dev newRenderPipelineStateWithDescriptor:d error:&err];if(!made){NSLog(@"%@",err);abort();}return made;
}
void prepareTouch88(){
 {auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:1 height:1 mipmapped:NO];d.usage=MTLTextureUsageShaderRead;still88=[dev newTextureWithDescriptor:d];const uint16_t none[4]{};[still88 replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:none bytesPerRow:8];}
 stirPS88=compute(@"stir88");
 touchPS88=touchPass88(@"touchV88",lib);
 }
void cloth109(Tex __strong &touch,Tex __strong &stir){
 if(stir)return;
 auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Float width:512 height:384 mipmapped:NO];
 d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
 touch=[dev newTextureWithDescriptor:d];stir=make(512,384,MTLPixelFormatRGBA16Float);
}
// 沉船在屏上占多大、在不在画面里：远得看不清水花的、画面外头的，水当平的。松一点再进来，免得在边上来回
bool shown120(int k,bool was){
 const auto &v=view97(k);const float room=42*v.scale*fight->b[k].scale*(was?1.3f:1),z=v.focus.y+room,wide=.5f*p.width/p.height/1.015f;
 return v.scale*focal()*p.height*tall123/max(v.focus.y,1.f)>(was?1.2f:1.5f)&&z>1&&fabsf(v.focus.x)-room<z*wide;
}
// 一秒三十次够了：切口一次只挪一两格，算的时候按真过了多久折。
void touchPass88(Cmd cb,float dt){
 auto &g=*fight;bool any=false;
 for(int k=0;k<g.n;k++){
   auto &c=cuts88[k];
   const bool lost=wrecks97[k].sinking;
   if(!lost&&(!g.wreck[k].broken||g.sinking(k))){back120(c.touch,c.stir);c={};continue;}
   if(dt<=0)continue;
   // 桅顶也没入了，水面再没东西切着：留一秒让水花落完，整套收掉，只剩水自己平复
   const float under=lost&&g.wreck[k].sink>1.05f*(ownShell(int(fameOf(view97(k))))?ownPeak(int(fameOf(view97(k)))):view97(k).hull>=18?Chart::ship(view97(k).hull).top:46.f)?c.under+dt:0.f;      // 桅高的表只有 18 号以后的船型，前头的按最高的算
   if(under>1.2f||!shown120(k,c.on)){const float kept=under;back120(c.touch,c.stir);c={};c.under=kept;continue;}
   c.under=under;
   any=true;cloth109(c.touch,c.stir);cloth109(spareTouch88,spareStir88);
   const float size=g.b[k].scale,own88=ownShell(int(fameOf(view97(k))))?ownPeak(int(fameOf(view97(k)))):0,dx=.30f*size*max(1.f,(own88+4)/28.8f);      // 玩家捏的船帆尖可以高得多，倒下去别伸到图外头
   const auto lie=base116(g.b[k].at),mine=base116(track);simd_int2 cell={int(floorf(lie.x/dx))-poolX85/2,int(floorf(lie.y/dx))-poolZ85/2};
   auto moved=c.on?cell-c.cell:simd_int2{};c.cell=cell;
   c.at.corner={cell.x*dx-mine.x,cell.y*dx-mine.y,dx,c.on?0.f:1.f};c.at.lay={cosf(lean116),sinf(lean116),0,0};
   c.at.shift={float(moved.x),float(moved.y),dt,g.clock};
   c.at.fate={lost?1.f:0.f,size,1,0};c.on=true;
   c.owed+=dt;c.slid+=moved;
   if(c.owed<1.f/35&&!c.cold)continue;
   auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
   pass.colorAttachments[0].texture=spareTouch88;pass.colorAttachments[0].loadAction=MTLLoadActionClear;
   pass.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);pass.colorAttachments[0].storeAction=MTLStoreActionStore;
   auto r=[cb renderCommandEncoderWithDescriptor:pass];
   [r setVertexBytes:&p length:sizeof(p) atIndex:10];[r setVertexBytes:&c.at length:sizeof(c.at) atIndex:11];[r setVertexTexture:dis atIndex:0];
   boat(r,touchPS88,k?&escorts[k-1]:nullptr);
   [r endEncoding];
   auto e=[cb computeCommandEncoder];
   simd_float4 step={2.f*c.slid.x,2.f*c.slid.y,c.owed,c.cold?1.f:0.f};
   [e setComputePipelineState:stirPS88];[e setBytes:&c.at length:sizeof(c.at) atIndex:0];[e setBytes:&step length:sizeof(step) atIndex:1];
   [e setTexture:spareTouch88 atIndex:0];[e setTexture:c.touch atIndex:1];
   [e setTexture:c.stir atIndex:2];[e setTexture:spareStir88 atIndex:3];
   [e dispatchThreads:MTLSizeMake(512,384,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[e endEncoding];
   swap(c.touch,spareTouch88);swap(c.stir,spareStir88);
   c.owed=0;c.slid={};c.cold=false;
 }
 if(!any&&dt>0)back120(spareTouch88,spareStir88);
}
