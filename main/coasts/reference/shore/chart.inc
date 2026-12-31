// Static chart. Chart units are 0.699 per ship unit, independent of lens changes.
bool lisbon=getenv("LISBOA")!=nullptr;
bool coast=!getenv("OFFSHORE");
float chartX=getenv("CHART_X")?atof(getenv("CHART_X")):0;
float chartZ=getenv("CHART_Z")?atof(getenv("CHART_Z")):0;
struct Patch {float offset,n,x0,y0,z0,x1,y1,z1;};
vector<Patch> rockTiles,lowTiles,patches,sunPatches,treePatches,mirrorPatches;
Tex sunDepth,tideLine[2];
CS runoff;
bool wetSeed=true;
PS groundCast,foliageCast;
float cachedX=0;
simd_float3 cachedSun={0,0,0};
PS land,landMirror,surf,grove,gulls;
Buf rocks,lowRocks,leafIndices,movingIndex;
Buf surfSites;
Buf landMesh,landIndices,mirrorIndices;
Tex paving,relief,localLight,depths,strata,needles,shoreMirror,shoreZ;
#include "citizens.inc"
Buf riverSeats,berthPoses;
CS settle;
void settleBoats(id<MTLComputeCommandEncoder> e){
    [e setComputePipelineState:settle];[e setBuffer:riverSeats offset:0 atIndex:1];
    [e setBuffer:berthPoses offset:0 atIndex:2];
    [e setTexture:dis atIndex:0];[e setTexture:depths atIndex:1];
    [e dispatchThreads:MTLSizeMake(riverSeats.length/16,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
}
void loadCape(){
    if(lisbon)loadCrowd();
    // The urban chart uses wharf lights and no natural-shore mineral layers.
    // Share the array slot across two charts. Only one material set is resident.
    if(!lisbon){
        runoff=compute(@"tideMemory");
        for(auto &field:tideLine)field=make(1024,256,MTLPixelFormatRG16Float);
    }
    gulls=render(@"gullV",@"gullF");
    surf=render(@"surfV",@"sprayF");
    NSString *landVS=lisbon?@"portV":@"landV";
    NSString *shadowVS=lisbon?@"portSunV":@"sunMapV";
    grove=render(landVS,@"treeF");
    sunDepth=make(dayLength>0&&!lisbon?1024:2048,dayLength>0&&!lisbon?640:1280,MTLPixelFormatDepth16Unorm);
    groundCast=render(shadowVS,@"sunMapF");
    foliageCast=render(shadowVS,@"needlesF");
    land=render(landVS,@"landF");
    landMirror=render(lisbon?@"portMirrorV":@"landMirrorV",@"landMirrorF");
    auto data=[&](NSString *name){
        if(lisbon && (![name hasSuffix:@".rgba"]||[name isEqualToString:@"bays.rgba"]||[name isEqualToString:@"harbour.rgba"]||[name isEqualToString:@"finish.rgba"]||[name isEqualToString:@"streets.rgba"])){
            NSData *city=[NSData dataWithContentsOfFile:[@"lisboa/" stringByAppendingString:name]];
            if(!city.length){NSLog(@"Missing lisboa/%@",name);exit(1);}
            return city;
        }
        NSData *d=[NSData dataWithContentsOfFile:[@"shore/" stringByAppendingString:name]];
        if(!d.length){NSLog(@"Missing shore/%@",name);exit(1);}
        return d;
    };
    auto buffer=[&](NSString *name){
        NSData *d=data(name);
        return [dev newBufferWithBytes:d.bytes length:d.length options:MTLResourceStorageModeShared];
    };
    if(lisbon){
        riverSeats=buffer(@"berths.bin");
        if(riverSeats.length!=24*16)abort();
        berthPoses=[dev newBufferWithLength:riverSeats.length*4 options:MTLResourceStorageModePrivate];
        settle=compute(@"settleHarbour");
    }
    auto cb=[queue commandBuffer];
    auto mips=[cb blitCommandEncoder];
    auto material=[&](NSString *name,int w=1024,int h=1024){
        NSData *bytes=data(name);
        if(bytes.length!=w*h*4)abort();
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:YES];
        d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
        auto tex=[dev newTextureWithDescriptor:d];
        [tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:bytes.bytes bytesPerRow:w*4];
        [mips generateMipmapsForTexture:tex];
        return tex;
    };
    {
        NSData *bytes=data(lisbon?@"finish.rgba":@"lithology.rgba");
        const NSUInteger size=lisbon?512:768;
        const NSUInteger plane=size*size*4;
        if(bytes.length!=plane*4)abort();
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:size height:size mipmapped:YES];
        d.textureType=MTLTextureType2DArray;d.arrayLength=4;
        d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
        strata=[dev newTextureWithDescriptor:d];
        for(NSUInteger i=0;i<4;i++){
            [strata replaceRegion:MTLRegionMake2D(0,0,size,size) mipmapLevel:0 slice:i
                     withBytes:(const char*)bytes.bytes+i*plane bytesPerRow:strata.width*4 bytesPerImage:plane];
        }
        [mips generateMipmapsForTexture:strata];
    }
    if(lisbon)paving=material(@"streets.rgba",1024,512);
    needles=material(@"needles.rgba");
    relief=(lisbon?material(@"bays.rgba",1024,512):material(@"ridge.rgba",2048));localLight=material(lisbon?@"harbour.rgba":@"light.rgba",1024,512);
    [mips endEncoding];[cb commit];
    auto tiles=[&](NSString *source,vector<Patch>& dst){
        NSData *b=data(source);
        auto v=static_cast<const Patch*>(b.bytes);
        dst.assign(v,v+b.length/sizeof(Patch));
    };
    tiles(@"tiles.bin",patches);
    if(!lisbon){
    tiles(@"rocks.tiles",rockTiles);tiles(@"talus.tiles",lowTiles);
    rocks=buffer(@"rocks.idx");lowRocks=buffer(@"talus.idx");
    if(rockTiles.size()!=lowTiles.size())abort();


    surfSites=buffer(@"surf.bin");
    }
    tiles(@"casters.tiles",sunPatches);movingIndex=buffer(@"casters.idx");
    tiles(@"trees.tiles",treePatches);leafIndices=buffer(@"trees.idx");
    tiles(@"mirror.tiles",mirrorPatches);
    mirrorIndices=buffer(@"mirror.idx");
    landMesh=buffer(lisbon?@"cape.p32":@"cape.vtx");landIndices=buffer(@"cape.idx");
    auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Float width:2048 height:1024 mipmapped:NO];
    desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageShaderRead;
    depths=[dev newTextureWithDescriptor:desc];
    NSData *d=data(@"tide.bin");
    if(d.length!=2048*1024*4)abort();
    [depths replaceRegion:MTLRegionMake2D(0,0,2048,1024) mipmapLevel:0 withBytes:d.bytes bytesPerRow:8192];
}
// Merge contiguous visible patches. Cull shadow geometry in light space,
// keeping out-of-frame trees that can cast onto visible surfaces.
void chartDraw(id<MTLRenderCommandEncoder> r,const vector<Patch>& tiles,Buf idx,bool sun=false){
    unsigned start=0,n=0;
    auto flush=[&](){
        if(n)[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32
                      indexBuffer:idx indexBufferOffset:start*4];
        n=0;
    };
    float sx=-p.orbit.x/max(.102f,p.orbit.y),sz=-p.orbit.z/max(.102f,p.orbit.y);
    for(const auto& t:tiles){
        if(sun){
            if(t.z0>512.f || t.x0+min(sx*t.y0,sx*t.y1)>cachedX+256.1f ||
                t.x1+max(sx*t.y0,sx*t.y1)<cachedX-256.1f ||
                t.z0+min(sz*t.y0,sz*t.y1)>366.1f ||
                t.z1+max(sz*t.y0,sz*t.y1)<45.9f)continue;
        }else{
            float z=t.z1-p.chart.y+.41f;
            float width=z*.877f+.53f;
            if(z*p.chart.z<(p.chart.w>2.5f?2.5f*p.chart.z:10.f) || t.x1<p.chart.x-width || t.x0>p.chart.x+width)continue;
        }
        if(start+n!=unsigned(t.offset))flush();
        if(!n)start=unsigned(t.offset);
        n+=unsigned(t.n);
    }
    flush();
}
void drawCape(id<MTLRenderCommandEncoder> r,PS pipe){
    if(!p.chart.w)return;
    [r setDepthStencilState:ztest];[r setRenderPipelineState:pipe];
    [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:landMesh offset:0 atIndex:1];
    [r setFragmentBytes:&p length:sizeof(p) atIndex:0];
    [r setFragmentTexture:light atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];
    if(lisbon)[r setVertexBuffer:berthPoses offset:0 atIndex:2];
    if(pipe==landMirror){
        [r setFragmentTexture:needles atIndex:4];[r setFragmentTexture:sunDepth atIndex:7];
        chartDraw(r,mirrorPatches,mirrorIndices);
        return;
    }
    [r setFragmentTexture:strata atIndex:3];[r setFragmentTexture:needles atIndex:4];
    [r setFragmentTexture:sunDepth atIndex:7];
    [r setFragmentTexture:(lisbon?paving:tideLine[p.frame%2]) atIndex:8];
    [r setFragmentTexture:relief atIndex:5];[r setFragmentTexture:localLight atIndex:6];
    chartDraw(r,patches,landIndices);
    // Same tile bounds for both stone cages. Simplify below a
    // one-pixel bevel; never switch a subset of a single boulder.
    for(size_t i=0;i<rockTiles.size();++i){
        const auto &cell=rockTiles[i];
        float z=cell.z1-p.chart.y;
        if(z*p.chart.z<10.f || cell.x1<p.chart.x-z*.877f || cell.x0>p.chart.x+z*.877f)continue;
        bool fine=(cell.z0-p.chart.y)<p.height*.134f;
        const auto &span=fine?cell:lowTiles[i];
        [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:unsigned(span.n) indexType:MTLIndexTypeUInt32
            indexBuffer:(fine?rocks:lowRocks) indexBufferOffset:unsigned(span.offset)*4];
    }
    [r setRenderPipelineState:grove];
    chartDraw(r,treePatches,leafIndices);
}

void updateSunDepth(Cmd cb){
    // Same early-out in waterV and landscape. Rebuild on return to sun
    // using the last actually rendered anchor and solar direction.
    if(!p.chart.w || p.overcast>=.998f)return;
    bool moving=dayLength>0 && !lisbon;
    if(sunDepth.width!=(moving?1024:2048)){
        sunDepth=make(moving?1024:2048,moving?640:1280,MTLPixelFormatDepth16Unorm);
        cachedSun=0;
    }
    simd_float3 L=p.orbit.xyz;
    float anchor=64.f*floorf((p.chart.x+32.f)/64.f);
    if(cachedX==anchor && simd_length_squared(cachedSun-L)<1.e-12f)return;
    cachedX=anchor;
    cachedSun=L;
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.depthAttachment.texture=sunDepth;
    pass.depthAttachment.loadAction=MTLLoadActionClear;
    pass.depthAttachment.storeAction=MTLStoreActionStore;
    auto r=[cb renderCommandEncoderWithDescriptor:pass];
    [r setDepthStencilState:ztest];[r setRenderPipelineState:groundCast];
    [r setVertexBytes:&p length:sizeof(p) atIndex:0];
    [r setVertexBuffer:landMesh offset:0 atIndex:1];
    bool compact=moving||lisbon;
    chartDraw(r,compact?sunPatches:patches,compact?movingIndex:landIndices,true);
    if(!moving)chartDraw(r,lowTiles,lowRocks,true);
    [r setRenderPipelineState:foliageCast];[r setFragmentTexture:needles atIndex:0];
    chartDraw(r,treePatches,leafIndices,true);
    [r endEncoding];
}
