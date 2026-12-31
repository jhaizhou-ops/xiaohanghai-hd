// AppKit owns the window. A display-linked thread owns Metal acquisition and all
// simulation ticks. Never wait for the main queue, even with a drawable held.
-(void)finishActivity {
    if(visibleActivity){
        [NSProcessInfo.processInfo endActivity:visibleActivity];
        visibleActivity=nil;
    }
}
// 开机头一回走稳。这时切到后台就走不成，记着，回来再走一趟（observeSurface）
-(void)rollIn{unsettled=!rollUp(*sea,weather,sea->make(sea->W,sea->H,MTLPixelFormatBGRA8Unorm));frame=45;last=0;}
-(void)observeSurface {
    NSWindow *win=self.window;
    BOOL shown=(win.occlusionState&NSWindowOcclusionStateVisible)!=0;
    // Match the 60 Hz vessel renderer. Avoid App Nap on a visible
    // voyage. Do not request a wake lock or permanent critical latency.
    if(shown && !visibleActivity && !halted.load())
        visibleActivity=[NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep reason:@"世界航行"];
    if(!shown)[self finishActivity];
    if(shown&&unsettled&&sea){std::lock_guard<std::recursive_mutex> lock(sceneGate);[self rollIn];}
    bool prior=surfaceVisible.exchange(shown);
    if(prior!=shown){
        std::lock_guard<std::recursive_mutex> lock(sceneGate);
        pace.reset();last=0;
    }
    if(worldTest && prior!=shown)fprintf(stderr,"VISIBILITY shown=%d active=%d key=%d time=%.8f\n",shown,NSApp.active,win.keyWindow,CACurrentMediaTime());
    if(!STAGE_DRAGGING(self)){
        NSSize size=NSMakeSize(self.bounds.size.width*win.backingScaleFactor,self.bounds.size.height*win.backingScaleFactor);
        if(getenv("WORLD_TEST"))fprintf(stderr,"BACKING %.0fx%.0f\n",size.width,size.height);
    }
}
-(void)windowDidResize:(NSNotification*)note{[self observeSurface];}
-(void)windowDidEndLiveResize:(NSNotification*)note{[self observeSurface];}
-(void)windowDidChangeBackingProperties:(NSNotification*)note{[self observeSurface];}
-(void)windowDidChangeOcclusionState:(NSNotification*)note{[self observeSurface];}
-(void)beginClock{
    [self observeSurface];
#if TARGET_OS_IPHONE                                      // 手机上没有窗口代理来报“又看得见了”，自己听程序回到前台
    __weak OceanView *me=self;[NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidChangeOcclusionStateNotification object:nil queue:nil usingBlock:^(NSNotification*){[me observeSurface];}];
#endif
    surface=(CAMetalLayer*)self.layer;
    surface.maximumDrawableCount=2;
    if(getenv("SNAP"))surface.framebufferOnly=NO;             // 连拍要读上屏的那张（snap.inc）
    worldTest=getenv("WORLD_TEST")!=nullptr;
    townTest=getenv("TOWN_TEST")!=nullptr;
    surface.drawableSize=self.drawableSize;
    ticker=[[CAMetalDisplayLink alloc] initWithMetalLayer:surface];
    ticker.delegate=self;
    {const float hz=display_hz();ticker.preferredFrameRateRange=CAFrameRateRangeMake(hz,hz,hz);}
    // 手机上留两拍。满六十张时显卡会降速，一张摊到十八毫秒，比一拍长：有面板叠着时系统合成多给一拍，看不出；赏景时面板全收，
    // 手机直接拿这一层去显示，只留一拍就张张迟到，掉到每秒三十张。叫醒到上屏两种都是 33 毫秒，手感不变（测试手机，2026-12-25）。电脑上没量过，不动
#if TARGET_OS_IPHONE
    ticker.preferredFrameLatency=2;
#else
    ticker.preferredFrameLatency=1;
#endif
    CAMetalDisplayLink *link=ticker;
    // Invalidation waits for an active delegate. Queue it behind that
    // delegate on its owner thread; AppKit can close while holding sceneGate.
    displayThread=[[NSThread alloc] initWithBlock:^{
        @autoreleasepool {
            NSThread.currentThread.name=@"海上画面";
            NSThread.currentThread.qualityOfService=NSQualityOfServiceUserInteractive;
            [link addToRunLoop:NSRunLoop.currentRunLoop forMode:NSDefaultRunLoopMode];
            CFRunLoopRun();
        }
    }];
    [displayThread start];
}
-(void)testBeat {
    dispatch_async(dispatch_get_main_queue(),^{
        std::lock_guard<std::recursive_mutex> lock(self->sceneGate);
        if(self->worldTest)[self testWorld];
        else if(!self->townTask)[self testTown];
    });
}
-(void)metalDisplayLink:(CAMetalDisplayLink*)link needsUpdate:(CAMetalDisplayLinkUpdate*)update {
  @autoreleasepool {
    if(engaged.load()||townTask)Sea::retouch=0;                // 仗里、城里这片海的画布已经放掉，不许补画
    const int again=Sea::retouch.load();const bool once=halted.load()&&frozen&&again>0;      // 设置页开着、暂停着：船不走，换了画质、拉了窗口照样当场补画
    if((halted.load()&&!once)||asleep.load())return;if(again>0)Sea::retouch=again-1;
    if(coreAir.hide&&coreAir.up&&sheetFull.load()){          // 日志、甲板这类整页盖着，海看不见：停在这一格，揭开时从这里接着走
        if(!coreAir.rest){std::lock_guard<std::recursive_mutex> guard(sceneGate);coreAir.rest=1;last=0;pace.reset();}
        if(townTest)[self testBeat];return;
    }
    double tickStart=CACurrentMediaTime();
    if(const float hz=display_hz();link.preferredFrameRateRange.maximum!=hz)link.preferredFrameRateRange=CAFrameRateRangeMake(hz,hz,hz);      // 画质当场换
    if(!surfaceVisible.load()){
        if(!hiddenStart){
            hiddenStart=tickStart;
            if(worldTest && observedFrames)fprintf(stderr,"OBSCURED tick=%u start=%.8f\n",observedFrames,tickStart);
        }
        if(worldTest||townTest){
            if(tickStart-hiddenStart>4.){
                halted=true;
                dispatch_async(dispatch_get_main_queue(),^{fprintf(stderr,"HUD INCOMPLETE window obscured\n");[NSApp terminate:nil];});
            }
            return;
        }
        // Keep a running voyage alive without requesting a blocked drawable.
        std::lock_guard<std::recursive_mutex> guard(sceneGate);
        if(sea && !halted && !frozen && last){
            float step=min(.06,tickStart-last);
            time+=step;
            sea->draw(weather,time,step,frame++,nil,nil,nil,true);
        }
        last=tickStart;
        return;
    }
    bool resumed=hiddenStart>0;
    if(hiddenStart){
        if(worldTest && observedFrames)fprintf(stderr,"RESUMED tick=%u hidden_ms=%.3f\n",observedFrames,1000.*(tickStart-hiddenStart));
        hiddenStart=0;
    }
    id<CAMetalDrawable> d=update.drawable;
    if(!d)return;
    if(!observedFrames && worldTest)fprintf(stderr,"SURFACE size=%lux%lu\n",(unsigned long)d.texture.width,(unsigned long)d.texture.height);
    double waitMs=1000.*(CACurrentMediaTime()-tickStart);
    if(waitMs>16.667)fprintf(stderr,"SURFACE tick=%u wait_ms=%.3f\n",observedFrames,waitMs);
    // No reference to the window, HUD, or an AppKit event below this point.
    std::lock_guard<std::recursive_mutex> guard(sceneGate);
    const double waited=1000*(CACurrentMediaTime()-tickStart);
    if(!sea || (halted&&(!once||engaged||townTask)) || !surfaceVisible.load())return;      // 等锁的这一会儿，海可能刚被放掉（上岸、标题出来）
    unsigned index=observedFrames++;
#ifdef _WIN32
    if(!sea->nav.berthed&&!sea->nav.moored&&!frozen&&(sea->nav.sail>0||sea->nav.speed>.05))stage_underway();      // 船在走：没人碰也照样 60 张（kit.mm 的 lazy）
#endif
    sea->pickTier();
    if(worldTest)fprintf(stderr,"TICK %u %.8f %.8f\n",index,tickStart,update.targetPresentationTimestamp);
    sea->tickBegan=tickStart;
    sea->adaptTargets(d.texture);
    if(!pace)pace=make_shared<WindowPace>();
    auto watch=pace;
    int portID=sea->nav.active,destination=sea->nav.goal;
    double target=update.targetPresentationTimestamp;
    bool inChart=frozen;
    bool report=worldTest;
    watch->cpuTime[index%16].store(0.);
    [d addPresentedHandler:^(id<MTLDrawable> obj){
        if(report)fprintf(stderr,"SHOW %u %.8f\n",index,obj.presentedTime);
        coreAir.rest=0;watch->presented(index,obj.presentedTime,waitMs,watch->cpuTime[index%16].load(),portID,destination,inChart,target);
    }];
    double now=CACurrentMediaTime();
    float dt=motion.advance(update.targetPresentationTimestamp,now-last,!last||resumed||frozen);
    if(worldTest)fprintf(stderr,"STEP %u %.8f\n",index,dt);
    if(static const char *t=getenv("DT");t)dt=atof(t);           // 走查：装作一张隔了这么久，在快机器上走慢机器的路
    last=now;
    if(!frame){
        const double began=CACurrentMediaTime();double first=0;
        for(int i=0;i<45;i++){sea->draw(weather,(i-45)/15.f,1.f/15,frame++,nil,nil,nil,true);if(!i)first=CACurrentMediaTime()-began;}
        last=CACurrentMediaTime();fprintf(stderr,"SEA raised anew in %.0f ms, the first tick %.0f\n",1000*(last-began),1000*first);
    }
    if(!frozen)time+=dt;
    [self padStep:dt];
    const double before=CACurrentMediaTime();sea->draw(weather,time,frozen?0.f:dt,frame++,d.texture,nil,d);
    if(waited>60||CACurrentMediaTime()-before>.06)fprintf(stderr,"STUCK tick=%u 等别人放手 %.0f 毫秒，自己画 %.0f 毫秒\n",index,waited,1000*(CACurrentMediaTime()-before));
    watch->cpuTime[index%16].store(1000.*(CACurrentMediaTime()-tickStart)-waitMs);
    if(worldTest||townTest)[self testBeat];
    if(frame%5==0 && !hudPending.exchange(true)){
        dispatch_async(dispatch_get_main_queue(),^{
            self->hudPending=false;
            if(!self->hud->chart && !self->halted)[self refreshRoute];
        });
    }
  }
}
