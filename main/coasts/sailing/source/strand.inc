    // Per-harbour ranges contain three cumulative levels. All geometry,
    // including house interiors and boats, is final before the first tick.
    array<simd_uint4,CHART_SITES> strandRanges{};
    Tex handwork;
    array<unsigned,CHART_SITES> strandBases{};
    Buf strandVertices,strandIndices;
    PS strandColour,strandMirror,strandCast;
    vector<unsigned char> loadStrand(unsigned lots){
        const auto blob=unpacked("joinery.pack");
        const size_t header=sizeof(strandRanges)+sizeof(strandBases);
        const size_t prefix=header+((lots+3u)&~3u);
        if(blob.length<=prefix)throw runtime_error("missing shoreline joinery");
        auto bytes=(const unsigned char*)blob.bytes;
        memcpy(strandRanges.data(),bytes,sizeof(strandRanges));
        size_t end=0;
        for(auto range:strandRanges){
            if(range.x!=end || range.y>range.z || range.z>range.w ||
               range.y%3 || range.z%3 || range.w%3)
                throw runtime_error("invalid shoreline ranges");
            end+=range.w;
        }
        memcpy(strandBases.data(),bytes+sizeof(strandRanges),sizeof(strandBases));
        size_t offset=prefix+end*2;
        if(offset>=blob.length || (blob.length-offset)%32)throw runtime_error("joinery vertex count");
        strandIndices=shelf_bytes(dev,bytes+prefix,end*2);
        strandVertices=shelf_bytes(dev,bytes+offset,blob.length-offset);
        if(!strandVertices || !strandIndices)throw runtime_error("shoreline allocation");
        auto first=bytes+header;vector<unsigned char> swapped(first,first+lots);if(strandColour)return swapped;
        strandColour=render(@"strandV",@"strandF");
        strandMirror=render(@"strandMirrorV",@"strandMirrorF");
        auto d=[MTLRenderPipelineDescriptor new];
        d.vertexFunction=[lib newFunctionWithName:@"strandCastV"];
        d.fragmentFunction=[lib newFunctionWithName:@"massCastF"];
        auto a=d.colorAttachments[0];a.pixelFormat=MTLPixelFormatR8Unorm;
        a.blendingEnabled=YES;a.rgbBlendOperation=MTLBlendOperationMax;
        a.sourceRGBBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=MTLBlendFactorOne;
        NSError *err=nil;
        strandCast=[dev newRenderPipelineStateWithDescriptor:d error:&err];
        if(!strandCast)throw runtime_error(err.localizedDescription.UTF8String);
        return swapped;
    }
    void drawStrand(id<MTLRenderCommandEncoder> r,bool shadow,bool mirror){
        bool bound=false;
        for(unsigned j=0;j<p.numTowns;j++){
            auto site=coastSlots[j];auto span=strandRanges[site];
            if(!span.w||homeCleared(site))continue;
            auto d=p.district[j].xy;
            float r2=simd_length_squared(d);
            if(r2>(shadow?690.f*690.f:902.f*902.f))continue;
            float ex=simd_dot(d,p.world.zw)+p.focus.x/p.chart.z;
            float ez=d.x*p.world.w-d.y*p.world.z+p.focus.y/p.chart.z;
            float reach=plans[site].bank.z+plans[site].extent.x+plans[site].extent.y+28;
            if(!shadow && (ez+reach<0 || fabsf(ex)>(slope()+.084f)*ez+1.5f*reach))continue;
            auto count=r2>284.f*284.f?span.y:(!shadow && !mirror && r2<155.f*155.f?span.w:span.z);
            if(!count)continue;
            if(!bound){
                [r setRenderPipelineState:shadow?strandCast:mirror?strandMirror:strandColour];
                [r setVertexBuffer:strandVertices offset:0 atIndex:1];
                if(!shadow && !mirror){
                    [r setFragmentTexture:handwork atIndex:17];
                    [r setFragmentTexture:streetLight atIndex:13];
                }
                bound=true;
            }
            [r setVertexBytes:&j length:4 atIndex:3];if(!shadow&&!mirror){const float cut=homeCut(site);[r setFragmentBytes:&cut length:4 atIndex:6];}
            [r setVertexBufferOffset:strandBases[site]*32 atIndex:1];
            [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt16 indexBuffer:strandIndices indexBufferOffset:span.x*2];
        }
    }
