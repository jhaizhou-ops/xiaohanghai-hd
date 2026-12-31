    PS rockMark,treeMark;
    Tex imprint;
    CS groveList;
    Buf treeInstances;
    #include "farms.inc"
    PS stampPipeline(NSString* vs){
        auto d=[MTLRenderPipelineDescriptor new];
        d.vertexFunction=[lib newFunctionWithName:vs];
        d.fragmentFunction=[lib newFunctionWithName:@"stampF"];
        auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatRG8Unorm;
        a.blendingEnabled=YES;a.rgbBlendOperation=MTLBlendOperationMax;
        a.sourceRGBBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=MTLBlendFactorOne;
        NSError *err=nil;auto ps=[dev newRenderPipelineStateWithDescriptor:d error:&err];
        if(!ps)throw runtime_error(err.localizedDescription.UTF8String);
        return ps;
    }
    void initImprint(){
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG8Unorm width:1024 height:1024 mipmapped:NO];
        d.usage=MTLTextureUsageShaderRead|MTLTextureUsageRenderTarget;
        d.storageMode=MTLStorageModePrivate;
        imprint=[dev newTextureWithDescriptor:d];
        treeInstances=[dev newBufferWithLength:(160*160+4*128+240*240)*32 options:MTLResourceStorageModePrivate];
        groveList=compute(@"findGrove");
        rockMark=stampPipeline(@"rockStamp");treeMark=stampPipeline(@"shadeStamp");
    }
    void imprintCoast(Cmd cb){
        reefless=nav.lastGap>=282.||reefs->load()==0;
        if(nav.lastGap>=282. || !shoreMoved)return;
        auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
        auto c=desc.colorAttachments[0];c.texture=imprint;
        c.loadAction=MTLLoadActionClear;c.clearColor=MTLClearColorMake(0,0,0,0);
        c.storeAction=MTLStoreActionStore;
        auto r=[cb renderCommandEncoderWithDescriptor:desc];
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];
        [r setRenderPipelineState:rockMark];[r setVertexBuffer:stones offset:0 atIndex:1];
        [r drawPrimitives:MTLPrimitiveTypeTriangle indirectBuffer:stoneArgs indirectBufferOffset:32];
        [r setRenderPipelineState:treeMark];[r setVertexBuffer:treeInstances offset:0 atIndex:1];
        [r drawPrimitives:MTLPrimitiveTypeTriangle indirectBuffer:stoneArgs indirectBufferOffset:48];
        drawFarms(r,true);
        [r endEncoding];
        // 找着几块礁石，抄一份给处理器看，过两三格才读得到
        auto &seen=rockCount[++rockTurn%4];if(!seen)seen=[dev newBufferWithLength:4 options:MTLResourceStorageModeShared];
        auto copy=[cb blitCommandEncoder];[copy copyFromBuffer:stoneArgs sourceOffset:100 toBuffer:seen destinationOffset:0 size:4];[copy endEncoding];
        auto keep=reefs;Buf from=seen;[cb addCompletedHandler:^(Cmd){keep->store(*static_cast<const unsigned*>(from.contents));}];
    }
    array<Buf,4> rockCount{};unsigned rockTurn=0;shared_ptr<atomic<unsigned>> reefs=make_shared<atomic<unsigned>>(1u);bool reefless=false;      // 没有礁石：近岸的水换不查石头的那份
