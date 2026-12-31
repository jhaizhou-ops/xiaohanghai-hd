// Optional headless acceptance probe. No allocation in normal gameplay.
CS leverPS34;Buf leverIndex34,leverResult34;
void levers34(id<MTLComputeCommandEncoder> e,unsigned frame){
 if(!getenv("LEVER_34")||!Chart::oared(p.hull))return;
 int lod=shipMesh(p.hull);
 if(!leverPS34){
   leverPS34=compute(@"clearance34");
   auto src=(uint32_t*)hullIndex[lod].contents;
   vector<unsigned> list;
   int fitted=(p.batteries<<8)|battleEnds(p,false);
   for(auto &part:parts[lod]){
      if(part.battery<0||part.battery==2||!(fitted&(1<<part.battery)))continue;
      if(part.armor>plateFor(p.hull,0,rig))continue;
      list.insert(list.end(),src+part.start,src+part.start+part.n);
   }
   leverIndex34=[dev newBufferWithBytes:list.data() length:list.size()*4 options:MTLResourceStorageModeShared];
   leverResult34=[dev newBufferWithLength:16384*4 options:MTLResourceStorageModeShared];
   std::fill_n((int*)leverResult34.contents,16384,100000);
 }
 if(frame>=16384)abort();
 [e setComputePipelineState:leverPS34];
 [e setBytes:&p length:sizeof(p) atIndex:0];
 [e setBuffer:hullMesh[lod] offset:0 atIndex:1];
 [e setBuffer:motion offset:0 atIndex:2];[e setBuffer:marks offset:0 atIndex:3];
 [e setBuffer:rowers offset:0 atIndex:4];[e setBuffer:leverIndex34 offset:0 atIndex:5];
 [e setBuffer:leverResult34 offset:frame*4 atIndex:6];
 [e dispatchThreads:MTLSizeMake(leverIndex34.length/12,1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
}
