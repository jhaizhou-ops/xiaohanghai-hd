// Navigation crowd. A single shared rig is posed only for the visible strip.
struct TownPerson {float x,y,z,h,heading,slope,job,phase,r,g,b,style,tail[16];};
static_assert(sizeof(TownPerson)==112);
Buf people,garments,stitches,postures;
CS animateTown;
PS crowd,feet;
unsigned population=0,inView=0;
void loadCrowd(){
   auto open=[&](NSString *file){
      NSData *bytes=[NSData dataWithContentsOfFile:[@"lisboa/" stringByAppendingString:file]];
      if(!bytes.length)abort();
      return [dev newBufferWithBytes:bytes.bytes length:bytes.length options:MTLResourceStorageModeShared];
   };
   people=open(@"people.bin");garments=open(@"people.p32");stitches=open(@"people.tri");
   population=unsigned(people.length/sizeof(TownPerson));
   if(!population||population>256||people.length!=population*sizeof(TownPerson))abort();
   postures=[dev newBufferWithLength:population*3*16 options:MTLResourceStorageModePrivate];
   animateTown=compute(@"poseTown");crowd=render(@"townV",@"townF");feet=render(@"townShadeV",@"townShadeF");
}
void prepareCrowd(id<MTLComputeCommandEncoder> e){
   auto rows=static_cast<const TownPerson*>(people.contents);
   uint32_t ids[256]; inView=0;
   for(uint32_t j=0;j<population;j++){
       const auto &v=rows[j];
       float d=v.z-p.chart.y,side=fabsf(v.x-p.chart.x);
       // Include the entire swept walking path, contact and limb envelope.
       if((d+1.f)*p.chart.z<10.f||side>.879f*d+(v.job==2?4.9f:2.4f))continue;
       ids[inView++]=j;
   }
   if(!inView)return;
   [e setComputePipelineState:animateTown];[e setBuffer:people offset:0 atIndex:1];
   [e setBuffer:postures offset:0 atIndex:2];[e setBytes:ids length:inView*4 atIndex:3];
   [e dispatchThreads:MTLSizeMake(inView,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
}
void drawCrowd(id<MTLRenderCommandEncoder> r){
   if(!p.chart.w||!lisbon||!inView)return;
   [r setDepthStencilState:zread];[r setRenderPipelineState:feet];
   [r setVertexBuffer:people offset:0 atIndex:2];[r setVertexBuffer:postures offset:0 atIndex:3];
   [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:inView];
   [r setDepthStencilState:ztest];[r setRenderPipelineState:crowd];[r setVertexBuffer:garments offset:0 atIndex:1];
   [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:stitches.length/2 indexType:MTLIndexTypeUInt16 indexBuffer:stitches indexBufferOffset:0 instanceCount:inView];
}
