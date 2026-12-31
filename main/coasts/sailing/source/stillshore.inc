// 镜头停死时（停在港外），岸上不动的那些——房子、地面、石头、树——存一张底：颜色一张，远近一张，隔四张重画一回，中间拿来就贴。码头上的人和摊子、小船、旗标、名胜（火山冒烟，半透明的存不得）照旧每张现画。树只是微微晃，隔四张看不出；城和野地互相淡入的那一带是靠采样拼的，树不一起存就拼不拢，少一座房子。
// 贴回去带着远近，船、水、树照样挡得住它。镜头一动当张就回到老样子。自己的港不用：那儿在盖房子。只给苹果的机器用：别的平台不赶这几瓦，也没核过“多重采样的远近合成一份”
int still9=0;                                             // 岸这一遍画哪半：0 都画 1 只画不动的 2 只画会动的
Tex shoreInk9,shoreFar9;PS shoreBack9;float seat9[24]{};int calm9=0,kept9=0,away9=0;double drawn9=0;simd_float4 light9[3]{};
bool settled9(){                                          // 和上一张比，镜头、城、画布都没变
    const float now[24]={p.eye,p.horizon,p.distance,p.focus.x,p.focus.y,p.scale,p.world.x,p.world.y,p.world.z,p.world.w,p.chart.x,p.chart.y,p.chart.z,p.chart.w,p.portTurn.x,p.portTurn.y,p.cityVisible,p.worldWeight,p.width,p.height,p.loft.x,p.loft.y,float(chartSlot),float(standby)};
    const bool same=!memcmp(now,seat9,sizeof now);memcpy(seat9,now,sizeof now);calm9=same?min(calm9+1,1000):0;return calm9>=6;
}
void shores9(id<MTLRenderCommandEncoder> r){
    [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setFragmentTexture:skytex atIndex:0];
    if(still9!=1)drawMarks(r,false);shoreline(r);if(still9!=1)beacons97(r);if(still9!=2)drawOpposite(r);drawCape(r,land);if(still9!=1)drawCrowd(r);
}
bool keepShore9(Cmd cb){                                  // 主画面开画以前叫。真：底已经备好，主画面只画会动的，静的贴底
#ifdef PORT_GAME
    return false;
#else
    static const bool off=getenv("STILL9")&&!atoi(getenv("STILL9"));
    if(!settled9()||off||duel||p.drydock||samples<2||nav.lastGap>900||homeSlot()>=0||p.dt>.05f){kept9=0;if(++away9==600)shoreInk9=shoreFar9=nil;return false;}      // 十来秒用不上就放掉，手机上两张十一兆
    away9=0;
    if(p.climate.w>.002f){kept9=0;return false;}           // 闪电一张一个亮法，照老样子每张现画
    const simd_float4 now[3]={{0,p.skyTime.y,p.skyTime.z,p.skyTime.w},p.climate,{p.orbit.x,p.orbit.y,p.orbit.z,p.overcast}};float moved=0;for(int i=0;i<3;i++)moved=max(moved,simd_reduce_max(simd_abs(now[i]-light9[i])));
    const double at=CACurrentMediaTime();if(at-drawn9>.15||moved>.003f)kept9=0;drawn9=at;      // 切后台、进城回来，或者天色变得快：当张重画，不贴旧的
    if(!shoreInk9||shoreInk9.width!=msColor.width||shoreInk9.height!=msColor.height){
        shoreInk9=make(int(msColor.width),int(msColor.height),MTLPixelFormatBGRA8Unorm);
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:msColor.width height:msColor.height mipmapped:NO];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;shoreFar9=[dev newTextureWithDescriptor:d];kept9=0;
    }
    if(!kept9&&streamLog)fprintf(stderr,"[岸底] 从头画 %lux%lu，画布 %lux%lu，第 %u 张\n",(unsigned long)shoreInk9.width,(unsigned long)shoreInk9.height,(unsigned long)msColor.width,(unsigned long)msColor.height,p.frame);
    if(kept9++%4)return true;
    memcpy(light9,now,sizeof now);
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];auto c=pass.colorAttachments[0];c.texture=msColor;c.resolveTexture=shoreInk9;c.loadAction=MTLLoadActionClear;c.clearColor=MTLClearColorMake(0,0,0,0);c.storeAction=MTLStoreActionMultisampleResolve;
    auto z=pass.depthAttachment;z.texture=depth;z.resolveTexture=shoreFar9;z.loadAction=MTLLoadActionClear;z.clearDepth=1;z.storeAction=MTLStoreActionMultisampleResolve;z.depthResolveFilter=MTLMultisampleDepthResolveFilterMin;
    auto r=[cb renderCommandEncoderWithDescriptor:pass];still9=1;shores9(r);still9=0;[r endEncoding];return true;
#endif
}
void layShore9(id<MTLRenderCommandEncoder> r){
    [r setDepthStencilState:ztest];[r setRenderPipelineState:shoreBack9];[r setFragmentTexture:shoreInk9 atIndex:0];[r setFragmentTexture:shoreFar9 atIndex:1];const uint32_t n=uint32_t(samples);[r setFragmentBytes:&n length:4 atIndex:1];
    [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}
