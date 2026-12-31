    // 连拍：SNAP=秒,帧数 开起来以后过这么多秒，把上屏的画面一帧不落存下来，查闪烁用。最后打出目录和每帧的时刻、步长、清晰度；没设 SNAP 什么都不做。
    // 真机取回：devicectl device copy from --domain-type appDataContainer --domain-identifier com.example.xhh --source tmp/连拍 --destination 哪儿
    double snapFrom=-1;int snapLeft=0,snapAt=0;Buf snapRoom[6];dispatch_semaphore_t snapFree=nil;dispatch_queue_t snapDesk=nil;NSString *snapDir=nil;
    bool snapping(){static const char *want=getenv("SNAP");return want;}
    void snap(Cmd cb,Tex out,float dt){
        if(!snapping())return;const double now=CACurrentMediaTime();
        if(snapFrom<0){double wait=10;snapLeft=60;sscanf(getenv("SNAP"),"%lf,%d",&wait,&snapLeft);snapFrom=now+wait;return;}
        if(now<snapFrom||snapLeft<=0)return;
        const int w=int(out.width),h=int(out.height),row=(w*4+255)&~255;
        if(!snapFree){snapFree=dispatch_semaphore_create(6);snapDesk=dispatch_queue_create("连拍",DISPATCH_QUEUE_SERIAL);snapDir=[NSTemporaryDirectory() stringByAppendingPathComponent:@"连拍"];[NSFileManager.defaultManager removeItemAtPath:snapDir error:nil];[NSFileManager.defaultManager createDirectoryAtPath:snapDir withIntermediateDirectories:YES attributes:nil error:nil];
            for(auto &b:snapRoom)b=[dev newBufferWithLength:size_t(row)*h options:MTLResourceStorageModeShared];}
        dispatch_semaphore_wait(snapFree,DISPATCH_TIME_FOREVER);const int k=snapAt++;Buf to=snapRoom[k%6];const bool last=!--snapLeft;auto e=[cb blitCommandEncoder];
        [e copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:to destinationOffset:0 destinationBytesPerRow:row destinationBytesPerImage:size_t(row)*h];[e endEncoding];
        fprintf(stderr,"SNAP %d at=%.4f dt=%.4f scene=%ux%u\n",k,now-snapFrom,dt,W,H);NSString *dir=snapDir;dispatch_semaphore_t free=snapFree;dispatch_queue_t desk=snapDesk;
        [cb addCompletedHandler:^(id<MTLCommandBuffer>){dispatch_async(desk,^{@autoreleasepool{
            CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(to.contents,w,h,8,row,s,(CGBitmapInfo)kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);CGImageRef m=CGBitmapContextCreateImage(c);
            CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:[dir stringByAppendingPathComponent:[NSString stringWithFormat:@"%03d.jpg",k]]],CFSTR("public.jpeg"),1,nil);
            CGImageDestinationAddImage(d,m,(__bridge CFDictionaryRef)@{(id)kCGImageDestinationLossyCompressionQuality:@.9});CGImageDestinationFinalize(d);CFRelease(d);CGImageRelease(m);CGContextRelease(c);CGColorSpaceRelease(s);dispatch_semaphore_signal(free);
            if(last)fprintf(stderr,"SNAP 存好 %d 帧 → %s\n",k+1,dir.UTF8String);}});}];
    }
