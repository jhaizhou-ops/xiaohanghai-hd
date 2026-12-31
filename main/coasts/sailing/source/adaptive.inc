    // 按显卡的代数定从哪一步起、最低到哪一步：都不高过四分之三，老手机直接从更小的起
    static FrameBudget::Reach reach(id<MTLDevice> dev,int look){
#ifdef PORT_GAME
        if(gpu_dated())return {3,3};                           // 安卓上几年前的芯片：一开始就画最小的一步，别让人头一眼就卡
#endif
#if !TARGET_OS_IPHONE
        if(look==LOOK_OLD)return {2,3};                       // 先从六成起，稳得住自己会往上走
        if(look)return {!dev.lowPower?0u:look==LOOK_4K?6u:2u,FrameBudget::fineCount-1};      // 小显卡 4K 先从 972 行起、1080P 从 864 行起，撑得住自己会往上走（Windows 核显 2026-12-25 量的：威尼斯 4K 就在 972 和 1188 之间）
#endif
#if TARGET_OS_IPHONE && !TARGET_OS_SIMULATOR
        return [dev supportsFamily:MTLGPUFamilyApple10]?FrameBudget::Reach{0,1}:[dev supportsFamily:MTLGPUFamilyApple9]?FrameBudget::Reach{0,2}:[dev supportsFamily:MTLGPUFamilyApple8]?FrameBudget::Reach{1,3}:[dev supportsFamily:MTLGPUFamilyApple7]?FrameBudget::Reach{2,3}:FrameBudget::Reach{3,3};
#elif !TARGET_OS_IPHONE
        return {0,dev.lowPower?3u:1u};                         // 处理器自带的小显卡（Windows 笔记本）和老手机一样，可以缩到底
#else
        return {0,1};
#endif
    }
    static simd_int2 shrink(int w,int h,unsigned step,bool fight,int look){const double k=FrameBudget::share(step,fight,look,h);return {int(lround(w*k/2))*2,int(lround(h*k/2))*2};}
    // 上屏 w×h 的窗口，海先开多大的画布：头一张要画多大就开多大，不先开一张原大的再扔
    static simd_int2 opening(double w,double h,bool fight=false){
        static const id<MTLDevice> d=MTLCreateSystemDefaultDevice();const int look=display_fine();return shrink(int(w),int(h),FrameBudget(reach(d,look),fight,look).stage.load(),fight,look);
    }
    shared_ptr<FrameBudget> budget;
    bool pinnedResolution=getenv("LOCK_4K")!=nullptr;                  // 测试：定在头一步（航行四分之三，海战 65%），慢了也不再缩
    double tickBegan=0,tickWas=0;                                     // 这一张、上一张几时开画
    unsigned renderTier=0;
    Surge surge;
    PS windowScale;
    Tex nativeColor;
    void initWindowScale(){
        if(!budget)budget=make_shared<FrameBudget>(reach(dev,display_fine()),duel,display_fine());
        if(windowScale)return;
        if(surge.preset)nativeColor=make(W,H,MTLPixelFormatBGRA8Unorm);
        auto d=[MTLRenderPipelineDescriptor new];
        d.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
        d.vertexFunction=[lib newFunctionWithName:@"windowV"];
        d.fragmentFunction=[lib newFunctionWithName:@"windowF"];
        NSError *error=nil;windowScale=[dev newRenderPipelineStateWithDescriptor:d error:&error];
        if(!windowScale)throw runtime_error(error.localizedDescription.UTF8String);
    }
    // 这一张画多大：全游戏一套规矩，见 budget.hpp。STEP=几 是测试，定死在第几步（0 是四分之三，海战是 65%）
    void pickTier(){
        if(const int look=display_fine();!budget||budget->look!=look)budget=make_shared<FrameBudget>(reach(dev,look),duel,look),renderTier=0;      // 画质当场换：旧的那份由还没画完的几格拿着，自己会放
        if(pinnedResolution)return;
        static const char *held=getenv("STEP");
        renderTier=held?min(unsigned(atoi(held)),unsigned((!FrameBudget::fast(budget->look)?FrameBudget::fineCount:FrameBudget::count)-1)):budget->stage.load(std::memory_order_relaxed);
    }
    // Attachment changes are private to the scene. Never resize the layer
    // or reset ship, time, wake or chart state.
    void adaptTargets(Tex target){
        const simd_int2 z=shrink(int(target.width),int(target.height),renderTier,duel,budget?budget->look:0);const int w=z.x,h=z.y;
        if(w==W&&h==H&&nativeColor)return;
        resize(w,h);tall123=float(target.height)/h;nativeColor=make(w,h,MTLPixelFormatBGRA8Unorm);
        fprintf(stderr,"RESOLUTION tick=%u target=%dx%d of %lux%lu step=%u\n",p.frame-44,w,h,(unsigned long)target.width,(unsigned long)target.height,renderTier);
    }
    // 放回原大。战报拍照用：上屏的那张自己在 finishWindow 里放
    Tex enlarge(Cmd cb,Tex small){
        Tex whole=make(int(lround(W*tall123)),int(lround(H*tall123)),MTLPixelFormatBGRA8Unorm);auto pass=[MTLRenderPassDescriptor renderPassDescriptor];auto c=pass.colorAttachments[0];c.texture=whole;c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionStore;
        auto r=[cb renderCommandEncoderWithDescriptor:pass];const simd_float4 still{};[r setRenderPipelineState:windowScale];[r setFragmentTexture:small atIndex:0];[r setFragmentBytes:&still length:sizeof(still) atIndex:0];[r setFragmentBytes:&still length:sizeof(still) atIndex:1];
        [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[r endEncoding];return whole;
    }
    void finishWindow(Cmd cb,Tex drawable){
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        auto c=pass.colorAttachments[0];c.texture=drawable;
        c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionStore;
        auto r=[cb renderCommandEncoderWithDescriptor:pass];
        [r setRenderPipelineState:windowScale];
        [r setFragmentTexture:nativeColor atIndex:0];
        // Angular flow depends on world translation and depth, not camera motion.
        float rate=p.dt>0?.82f/p.dt:0.f;
        simd_float4 flow={p.travelStep.x*p.scale*rate,p.travelStep.y*p.scale*rate,horizonLine(),p.eye};
        [r setFragmentBytes:&flow length:sizeof(flow) atIndex:0];
        [r setFragmentBytes:&p.surge length:sizeof(p.surge) atIndex:1];
        [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        if(duel)drawTally115(r,true);                       // 伤亡数字是字，放大以后再画，不跟着变糊
        [r endEncoding];
    }
