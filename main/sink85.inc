// Host side of the sinking sea. Starts at the moment of defeat, ends once the
// water has forgotten her. Runs every tick, so it is the same on any machine.
CS runPS85,pressPS85;PS groundPS85;
static constexpr int poolX85=256,poolZ85=192;
void prepareSink85(){
 runPS85=compute(@"run85");pressPS85=compute(@"press85");
 auto d=[MTLRenderPipelineDescriptor new];
 d.vertexFunction=made108(lib,@"groundV85");d.fragmentFunction=made108(lib,@"groundF85");
 auto c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatR32Float;c.blendingEnabled=YES;
 c.rgbBlendOperation=c.alphaBlendOperation=MTLBlendOperationMax;
 c.sourceRGBBlendFactor=c.destinationRGBBlendFactor=c.sourceAlphaBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOne;
 NSError *err=nil;groundPS85=[dev newRenderPipelineStateWithDescriptor:d error:&err];if(!groundPS85){NSLog(@"%@",err);abort();}
}
// The water round one ship, from the moment she goes down until the sea has
// closed over her. Whatever a picture under way still reads outlives this.
Tex spill85;                                        // 一步里的草稿，全场共用；没有船在沉就放掉
void water109(Wreck97 &w){
 w.pool=make(poolX85,poolZ85,MTLPixelFormatRGBA32Float);
 w.skin=make(poolX85,poolZ85,MTLPixelFormatRGBA16Float);
 auto g=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR32Float width:poolX85 height:poolZ85 mipmapped:NO];
 g.storageMode=MTLStorageModePrivate;g.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
 w.ground=[dev newTextureWithDescriptor:g];
}
// Before the tick's compute work: find the box and draw the hull into it.
void ground85Pass(Cmd cb,float dt){
 bool any=false;for(int k=0;k<fight->n;k++)ground85Pass(k,cb,dt),any|=wrecks97[k].sinking;
 if(!any)back120(spill85);else if(!spill85)spill85=make(poolX85,poolZ85,MTLPixelFormatRGBA32Float);
}
void ground85Pass(int k,Cmd cb,float dt){
 auto &g=*fight;auto &w=wrecks97[k];const float finish=g.went(k);
 bool now=finish>0&&finish<44.f;
 if(view97(k).damage51.x>49.f&&(w.cut[0].points||w.cut[1].points)){      // 沉到不画了：断开时切出来的船模一条 3 到 27 MB，不留到打完
   if(duelTrace)fprintf(stderr,"CUTFREE k=%d %.1f 秒 %.1f MB\n",k,g.clock,(w.cut[0].points.length+w.cut[0].triangles.length+w.cut[1].points.length+w.cut[1].triangles.length)/1048576.);
   for(auto &c:w.cut){back120(c.points,c.triangles);c.ranges.clear();}
 }
 if(!now){w.sinking=false;w.sink.fate.z=0;back120(w.pool,w.ground,w.skin);return;}
 if(dt<=0){w.sink.shift={0,0,0,g.clock};return;}
 const float size=g.b[k].scale,dx=.30f*size;
 const auto lie=base116(g.b[k].at),mine=base116(track);simd_int2 cell={int(floorf(lie.x/dx))-poolX85/2,int(floorf(lie.y/dx))-poolZ85/2};
 bool fresh=!w.sinking;w.sinking=true;if(!w.skin)water109(w);
 auto moved=fresh?simd_int2{}:cell-w.cell;w.cell=cell;
 auto &s=w.sink;
 s.corner={cell.x*dx-mine.x,cell.y*dx-mine.y,dx,fresh?1.f:0.f};s.lay={cosf(lean116),sinf(lean116),0,0};
 s.shift={float(moved.x),float(moved.y),dt,g.clock};
 s.fate={finish,size,Duel::ease51(0.f,.35f,finish)*(1.f-Duel::ease51(36.f,44.f,finish)),0};
 auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
 pass.colorAttachments[0].texture=w.ground;pass.colorAttachments[0].loadAction=MTLLoadActionClear;
 pass.colorAttachments[0].clearColor=MTLClearColorMake(-99,-99,-99,-99);pass.colorAttachments[0].storeAction=MTLStoreActionStore;
 auto r=[cb renderCommandEncoderWithDescriptor:pass];
 auto &v=view97(k);
 [r setRenderPipelineState:groundPS85];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBytes:&v length:sizeof(v) atIndex:1];
 [r setVertexBuffer:body97(k) offset:0 atIndex:2];[r setVertexBytes:&s length:sizeof(s) atIndex:3];
 [r setVertexTexture:dis atIndex:0];
 [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:68*8];
 [r endEncoding];
}
// Right before the wave grid steps. Leaves the new level bound for it.
void stepSink85(id<MTLComputeCommandEncoder> e,unsigned frame){
 auto &feed=page();fated97=0;bool any=false;
 for(int k=0;k<fight->n;k++){
   auto &w=wrecks97[k];
   if(w.sinking&&w.sink.shift.z>0){
     any=true;
     auto size=MTLSizeMake(poolX85,poolZ85,1),group=MTLSizeMake(16,16,1);
     for(int i=0;i<6;i++){
       auto &u=w.gulps[i];
       const auto lie=swing116(u.at-track,-lean116);w.sink.gulp[i]={lie.x,lie.y,fight->gone[k]-u.born,u.power};
     }
     // 浪一步最多跨过不到一格：格子 0.30×船大小、水深 9×船大小，一步最长 0.0226×√船大小 秒，再长就炸成一格高一格低的竖刺。
     // 实测要留一半余量：大船 1/60 秒两步、1/30 秒三步，小船多分。船和海挪过去多少只算在头一步
     auto part=w.sink;static const float fine=getenv("SINK_FINE")?atof(getenv("SINK_FINE")):1;const int parts=max(1,int(ceilf(fine*part.shift.z/(.012f*sqrtf(max(.1f,fight->b[k].scale)))-.01f)));part.shift.z/=parts;
     for(int j=0;j<parts;j++){
       [e setBytes:&part length:sizeof(part) atIndex:0];[e setBytes:&p length:sizeof(p) atIndex:1];
       [e setComputePipelineState:runPS85];
       [e setTexture:w.pool atIndex:0];[e setTexture:w.ground atIndex:1];[e setTexture:spill85 atIndex:2];[e setTexture:seen86 atIndex:3];[e setTexture:stir88(k) atIndex:4];
       [e dispatchThreads:size threadsPerThreadgroup:group];
       [e setComputePipelineState:pressPS85];
       [e setTexture:spill85 atIndex:0];[e setTexture:w.pool atIndex:1];[e setTexture:w.skin atIndex:2];[e setTexture:stir88(k) atIndex:4];
       [e dispatchThreads:size threadsPerThreadgroup:group];
       part.shift.x=part.shift.y=0;part.corner.w=0;
     }
   }
   const float finish=fight->went(k);
   if(finish<=0||finish>44.f)continue;
   [e setTexture:w.skin atIndex:10+fated97];
   auto &f=feed.fates[fated97++];auto &b=fight->b[k];
   f.wake=p.wake51[k];f.ship={b.at.x-track.x,b.at.y-track.y,cosf(b.yaw),sinf(b.yaw)};f.size={b.scale,float(k),0,0};
   for(int i=0;i<3;i++)f.ends[i]=w.ends[i];
   f.pool=w.sink;
 }
 if(any){[e setBytes:&p length:sizeof(p) atIndex:0];[e setBuffer:motion offset:0 atIndex:1];}
 for(int i=fated97;i<seats97;i++)[e setTexture:noise atIndex:10+i];
 if(!fated97)feed.fates[0]=Fate97{};
 feed.fates[0].size.w=fated97;
 [e setTexture:noise atIndex:3];
 [e setBuffer:feed97[page97%16] offset:offsetof(Feed97,fates) atIndex:8];
 [e setBuffer:feed97[page97%16] offset:offsetof(Feed97,guns) atIndex:12];
}
