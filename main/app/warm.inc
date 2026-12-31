// 每次打开照单子（bin/pipes.json，bake.sh 录的）把显卡程序都建一遍，全好了才进标题（准备页），进了游戏就不再当场现译：不先备，头一次遇敌要停三十七秒（测试手机）。
// 译好的由系统替我们存着，按每条的内容认：换了 app、换了素材的地方都还认，动过的才重译（Mac、测试手机 上 2026-12-25 逐样试过）。所以不用自己记“备过没有”，次次都走一遍，备过的一眨眼就完；系统升级、它自己清了缓存，也不会漏。
// 先后照玩家最快会碰到的排（单子里的 w）
#import <MetalPerformanceShaders/MetalPerformanceShaders.h>
#include "away.h"
#include <dirent.h>
#include <sys/stat.h>
// 白刃战用系统自带的模糊（melee.mm 的 blur），它的着色器跟着半径走，记不进单子：拿小图真模糊一遍，系统就存住了
static void warmBlur(id<MTLDevice> dev){@autoreleasepool{
    id<MTLCommandQueue> q=[dev newCommandQueue];id<MTLCommandBuffer> c=[q commandBuffer];
    auto page=^id<MTLTexture>(MTLPixelFormat f){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:256 height:144 mipmapped:NO];d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;d.storageMode=MTLStorageModePrivate;return [dev newTextureWithDescriptor:d];};
    const struct{MTLPixelFormat f;float s;}all[]={{MTLPixelFormatRG8Unorm,.8f},{MTLPixelFormatRG8Unorm,1.6f},{MTLPixelFormatRG8Unorm,1.7f},{MTLPixelFormatRG8Unorm,3.f},{MTLPixelFormatRG8Unorm,3.4f},{MTLPixelFormatRG8Unorm,6.f},
        {MTLPixelFormatRGBA16Float,1.6f},{MTLPixelFormatRGBA16Float,3.f},{MTLPixelFormatRGBA16Float,5.f},{MTLPixelFormatRGBA16Float,8.f},{MTLPixelFormatRGBA16Float,16.f},{MTLPixelFormatRGBA16Float,44.f},{MTLPixelFormatRGBA8Unorm,3.f}};      // 末一种：奥义的线条（melee.mm 的 lines）
    for(auto &a:all){MPSImageGaussianBlur *m=[[MPSImageGaussianBlur alloc] initWithDevice:dev sigma:a.s];m.edgeMode=MPSImageEdgeModeZero;[m encodeToCommandBuffer:c sourceTexture:page(a.f) destinationTexture:page(a.f)];}
    [c commit];[c waitUntilCompleted];}}
static NSString *const warmTown=@"../../towns/assets/shaders";
// 单子里提到哪个成品就开哪个：航行、海战的在 bin，白刃战的在 main/bin，城里和赌桌的在城镇那边
static NSMutableDictionary<NSString*,id<MTLLibrary>> *warmLibs(id<MTLDevice> dev,NSArray *list){
    NSMutableDictionary *libs=[NSMutableDictionary new];
    for(NSDictionary *x in list)for(NSArray *a in @[x[@"k"]?:@[],x[@"v"]?:@[],x[@"f"]?:@[]]){NSString *const n=a.count>1?pipesFrom(a[0],a[1]):nil;if(n&&!libs[n])for(NSString *d in @[@"bin",@"../../bin",warmTown]){
        NSString *p=[NSString stringWithFormat:@"%@/%@.metallib",d,n];if(![NSFileManager.defaultManager fileExistsAtPath:p])continue;id<MTLLibrary> l=[dev newLibraryWithURL:[NSURL fileURLWithPath:p] error:nil];if(l)libs[n]=l;break;}}
    return libs;}
static id<MTLFunction> warmFn(NSDictionary *libs,NSArray *a){
    if(a.count<3)return nil;id<MTLLibrary> l=libs[pipesFrom(a[0],a[1])];MTLFunctionConstantValues *k=[MTLFunctionConstantValues new];NSDictionary *with=a[2];
    for(NSString *i in with){unsigned v=[with[i] unsignedIntValue];[k setConstantValue:&v type:MTLDataTypeUInt atIndex:i.intValue];}
    return with.count?[l newFunctionWithName:a[1] constantValues:k error:nil]:[l newFunctionWithName:a[1]];}
static BOOL warmOne(id<MTLDevice> dev,NSDictionary *libs,NSDictionary *x){
    NSError *e=nil;if(x[@"k"]){id<MTLFunction> f=warmFn(libs,x[@"k"]);return f&&[dev newComputePipelineStateWithFunction:f error:&e];}
    MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=warmFn(libs,x[@"v"]);d.fragmentFunction=warmFn(libs,x[@"f"]);if(!d.vertexFunction)return NO;
    for(NSArray *a in x[@"c"]){MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[[a[0] intValue]];NSUInteger v[10];for(int i=0;i<10;i++)v[i]=[a[i] unsignedIntegerValue];
        c.pixelFormat=(MTLPixelFormat)v[1];c.writeMask=v[2];c.blendingEnabled=v[3]!=0;c.rgbBlendOperation=(MTLBlendOperation)v[4];c.alphaBlendOperation=(MTLBlendOperation)v[5];
        c.sourceRGBBlendFactor=(MTLBlendFactor)v[6];c.destinationRGBBlendFactor=(MTLBlendFactor)v[7];c.sourceAlphaBlendFactor=(MTLBlendFactor)v[8];c.destinationAlphaBlendFactor=(MTLBlendFactor)v[9];}
    d.depthAttachmentPixelFormat=(MTLPixelFormat)[x[@"z"] unsignedIntegerValue];d.stencilAttachmentPixelFormat=(MTLPixelFormat)[x[@"s"] unsignedIntegerValue];d.rasterSampleCount=[x[@"n"] unsignedIntegerValue];
    d.alphaToCoverageEnabled=[x[@"a"] boolValue];d.rasterizationEnabled=[x[@"r"] boolValue];d.inputPrimitiveTopology=(MTLPrimitiveTopologyClass)[x[@"t"] unsignedIntegerValue];
    return [dev newRenderPipelineStateWithDescriptor:d error:&e]!=nil;}
#ifdef PORT_GAME
extern bool kit_prep;void kit_drain();bool kit_spare();
#endif
// 玩家捏的船要的画法：不进上面那张单子，没捏过船的开机一条都不多译。档里已经有图纸的，进了标题在后台译；没有的，进船厂那一刻译。
// 哪几条照单子现推，不另录：捏船那两份成品（*_own）里有同名入口的，换到那边再来一条，船身几样顶点另有名字，照 forge/own.inc 的 ownPass
static NSArray *warmOwnList(NSArray *list,NSDictionary<NSString*,id<MTLLibrary>> *libs){
    NSDictionary *const swap=@{@"shipV":@"forgeV",@"mirrorV":@"forgeMirrorV",@"castV":@"forgeCastV",@"layerV":@"forgeLayerV",@"castV51":@"forgeCastV51",@"submergedV83":@"forgeSubmergedV",@"touchV88":@"forgeTouchV"};
    NSMutableArray *out=[NSMutableArray new];auto add=^(NSDictionary *z){if(![out containsObject:z])[out addObject:z];};NSMutableDictionary<NSString*,NSSet*> *has=[NSMutableDictionary new];for(NSString *n in libs)has[n]=[NSSet setWithArray:libs[n].functionNames];
    for(NSDictionary *x in list){NSArray *a=x[@"k"]?:x[@"v"];if(a.count<3||!([a[0] isEqual:@"ocean"]||[a[0] isEqual:@"duel"]))continue;NSString *own=[a[0] stringByAppendingString:@"_own"];NSSet *in=has[own];NSMutableDictionary *y=x.mutableCopy;[y removeObjectForKey:@"w"];
        if(x[@"k"]){if([in containsObject:a[1]]){y[@"k"]=@[own,a[1],a[2]];add(y);}continue;}
        NSArray *f=x[@"f"];NSString *v=swap[a[1]]?:a[1];if(f.count<3||![in containsObject:v]||![in containsObject:f[1]])continue;NSDictionary *const none=@{@"108":@0};const int kinds=!swap[a[1]]?0:[a[1] isEqual:@"touchV88"]?1:2;      // 船身几样 108 号分两份：0 会动的件，1 钉死的件
        y[@"v"]=@[own,v,kinds?none:a[2]];y[@"f"]=@[own,f[1],kinds?none:f[2]];add(y);
        if(kinds==2){NSMutableDictionary *z=y.mutableCopy;z[@"v"]=@[own,v,@{@"108":@1}];z[@"f"]=@[own,f[1],@{@"108":@1}];add(z);}
        if([a[1] isEqual:@"shipV"]&&[f[1] isEqual:@"opaqueF"]){
            for(NSString *g in @[@"stuffF",@"gemF"]){for(int k=0;k<2;k++){NSMutableDictionary *z=y.mutableCopy;z[@"v"]=@[own,v,@{@"108":@(k)}];z[@"f"]=@[own,g,@{@"108":@(k)}];add(z);}}
            // 冒的烟，和船台自己的几样：场地、撑木、地上的影子、把手。混色照 sea.h 的 render
            NSArray *c=[y[@"c"] firstObject];if(c.count==10)for(NSArray *q in @[@[@"forgeFume",@1],@[@"forgeGround",@1],@[@"forgeDab",@1],@[@"forgeYard",@0],@[@"forgeBeam",@0]]){NSString *vs=[q[0] stringByAppendingString:@"V"],*fs=[q[0] stringByAppendingString:@"F"];if(![in containsObject:vs])continue;
                NSMutableDictionary *z=y.mutableCopy;z[@"v"]=@[own,vs,none];z[@"f"]=@[own,fs,none];if([q[1] intValue])z[@"c"]=@[@[c[0],c[1],c[2],@YES,@0,@0,@1,@5,@1,@5]];add(z);}}}
    for(NSString *n in has)if([has[n] containsObject:@"forgeWatch"])add(@{@"k":@[n,@"forgeWatch",@{@"108":@0}]});      // 值更的人站哪儿，原单子里没有对应的
    // 船台上就要用的排前头，再是海上别的，海战最后
    auto turn=^int(NSDictionary *x){NSArray *a=x[@"k"]?:x[@"v"];return [a[0] isEqual:@"duel_own"]?2:[a[1] hasPrefix:@"forge"]||[a[1] isEqual:@"solvePose"]?0:1;};
    NSMutableArray *all=[NSMutableArray new];for(int k=0;k<3;k++)for(NSDictionary *x in out)if(turn(x)==k)[all addObject:x];return all;}
static bool ownEarly=false;                              // 准备页里已经把捏船那份一起译了，后台那遍不用再走
static std::atomic<int> ownWarmed{-1};                     // 译完了：几条没成
extern "C" void forge_warm(void){if(ownEarly)return;static dispatch_once_t once;dispatch_once(&once,^{dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{
    while(pipesWarm<99)[NSThread sleepForTimeInterval:.2];
#ifdef PORT_GAME
    while(kit_prep)[NSThread sleepForTimeInterval:.2];            // 准备页要等工人全闲下来才进标题：别抢在它前头
#endif
    [NSThread sleepForTimeInterval:1];NSData *raw=[NSData dataWithContentsOfFile:@"bin/pipes.json"];NSArray *list=raw?[NSJSONSerialization JSONObjectWithData:raw options:0 error:nil]:nil;if(!list){ownWarmed=1;return;}
    id<MTLDevice> dev=MTLCreateSystemDefaultDevice();const double t=CACurrentMediaTime();NSMutableDictionary *libs=[NSMutableDictionary new];
    for(NSString *n in @[@"ocean_own",@"duel_own"]){id<MTLLibrary> l=[dev newLibraryWithURL:[NSURL fileURLWithPath:[NSString stringWithFormat:@"bin/%@.metallib",n]] error:nil];if(l)libs[n]=l;}
    NSArray *own=warmOwnList(list,libs);static std::atomic<int> bad;NSOperationQueue *q=[NSOperationQueue new];q.maxConcurrentOperationCount=max<NSInteger>(1,NSProcessInfo.processInfo.activeProcessorCount/3);q.qualityOfService=NSQualityOfServiceUtility;      // 玩家正玩着，慢慢来
    for(NSDictionary *x in own){
#ifdef PORT_GAME
        while(!kit_spare()&&forge_lost()!=1)[NSThread sleepForTimeInterval:.02];      // 这边造管线是交了就回：一口气全交上去，玩家当下要用的就得排在它们后头
#endif
        [q addOperationWithBlock:^{@autoreleasepool{BOOL ok=NO,cut=YES;while(!ok&&cut&&forge_lost()!=1){Away::Job here;ok=warmOne(dev,libs,x);cut=here.due();}if(!ok)bad++;}}];
#ifdef PORT_GAME
        [q waitUntilAllOperationsAreFinished];                                      // 真交上去了再数闲着的工人
#endif
    }
    [q waitUntilAllOperationsAreFinished];
#ifdef PORT_GAME
    kit_drain();
#endif
    fprintf(stderr,"[先译] 捏船 %lu 条，%.1f 秒%s\n",(unsigned long)own.count,CACurrentMediaTime()-t,bad?[NSString stringWithFormat:@"，[RED] %d 条没成",bad.load()].UTF8String:"");ownWarmed=bad.load();
}});});}
// 哪一格存档里有图纸（play/shells/craft.h 的 craft_几）
static bool warmCrafted(){const char *v=getenv("SEA_VOYAGE");if(!v||!*v)return false;const std::string d=std::string(v)+"/save";bool yes=false;if(DIR *o=opendir(d.c_str())){while(auto *e=readdir(o)){struct stat s;if(!strncmp(e->d_name,"craft_",6)&&!stat((d+"/"+e->d_name).c_str(),&s)&&s.st_size>8)yes=true;}closedir(o);}return yes;}
void warmPipes(){
    static dispatch_once_t once;dispatch_once(&once,^{
    NSData *raw=[NSData dataWithContentsOfFile:@"bin/pipes.json"];if(!raw){fprintf(stderr,"[先译] 没有单子\n");return;}
    NSString *town=warmTown;NSArray *yards=[[[NSFileManager.defaultManager contentsOfDirectoryAtPath:town error:nil] filteredArrayUsingPredicate:[NSPredicate predicateWithFormat:@"self ENDSWITH '.metallib'"]] sortedArrayUsingSelector:@selector(compare:)];
    pipesWarm=0;pipesDone=0;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{
        id<MTLDevice> dev=MTLCreateSystemDefaultDevice();const double began=CACurrentMediaTime();NSArray *list=[NSJSONSerialization JSONObjectWithData:raw options:0 error:nil];
        NSMutableDictionary *const libs=warmLibs(dev,list);NSArray *mine=nil;
        // 档里已经有捏的船：她的画法也在小船这一页译完。原来进了标题才在后台慢慢译，核显要译一分多钟，人早开打了，备战等着现译的，卡住退一步（2026-12-30，空账本：56 条、合计 78 秒，最长一条 6.5 秒）。没捏过的一条不多译。iPhone 上也一样：更新后头一回，后台要译三四十秒，正赶上人刚开打
        if(warmCrafted()&&!forge_lost()){for(NSString *n in @[@"ocean_own",@"duel_own"]){id<MTLLibrary> l=[dev newLibraryWithURL:[NSURL fileURLWithPath:[NSString stringWithFormat:@"bin/%@.metallib",n]] error:nil];if(l)libs[n]=l;}NSMutableDictionary *two=[NSMutableDictionary new];for(NSString *n in @[@"ocean_own",@"duel_own"])if(libs[n])two[n]=libs[n];mine=warmOwnList(list,two);}
        const float room=mine.count?.8f:1;auto make=^BOOL(NSDictionary *x){return warmOne(dev,libs,x);};
        static std::atomic<int> slow;slow=0;NSMutableArray *failed=[NSMutableArray new];
        auto each=^(NSArray *all,float share){NSOperationQueue *q=[NSOperationQueue new];q.maxConcurrentOperationCount=NSProcessInfo.processInfo.activeProcessorCount;q.qualityOfService=NSQualityOfServiceUserInitiated;
            for(id x in all)[q addOperationWithBlock:^{@autoreleasepool{const BOOL one=[x isKindOfClass:NSDictionary.class];BOOL ok=NO,cut=YES;
                while(!ok&&cut){Away::Job here;const double t=CACurrentMediaTime();ok=one?make(x):[dev newComputePipelineStateWithFunction:x error:nil]!=nil;cut=here.due();if(CACurrentMediaTime()-t>.05)slow++;}      // 人切走了就停在这一条，回来接着备；切走那一下系统可能把手上的掐了，回来重来
                if(!ok)@synchronized(failed){NSArray *f=one?(x[@"k"]?:x[@"f"]):nil;if(one&&f.count<2)f=x[@"v"];[failed addObject:one?[NSString stringWithFormat:@"%@/%@",f[0],f[1]]:((id<MTLFunction>)x).name];}
                float a=pipesDone;while(!pipesDone.compare_exchange_weak(a,a+share/all.count));}}];[q waitUntilAllOperationsAreFinished];};
        NSArray *const names=@[@"航行",@"海战",@"单挑群战",@"城里",@"船厂",@"赌桌"];NSMutableString *said=[NSMutableString new];static const float took[]={.285f,.558f,.013f,.114f,.027f,.003f};      // 各档占全程几成，照测试手机 全力现译的时间
        for(int w=0;w<6;w++){
            const double from=CACurrentMediaTime();NSMutableArray *own=[NSMutableArray new];
            if(w==3)for(NSString *f in yards){id<MTLLibrary> l=[dev newLibraryWithURL:[NSURL fileURLWithPath:[town stringByAppendingPathComponent:f]] error:nil];for(NSString *n in l.functionNames){id<MTLFunction> g=[l newFunctionWithName:n];if(g.functionConstantsDictionary.count)g=[l newFunctionWithName:n constantValues:[MTLFunctionConstantValues new] error:nil];if(g.functionType==MTLFunctionTypeKernel)[own addObject:g];}}      // 城镇的不在单子里，是计算着色器就译
            for(NSDictionary *x in list)if([x[@"w"] intValue]==w)[own addObject:x];
            each(own,took[w]*room);if(w==2){Away::Job here;warmBlur(dev);}
            pipesWarm=w+1;[said appendFormat:@"%@ %lu 条 %.1f 秒，",names[w],(unsigned long)own.count,CACurrentMediaTime()-from];
        }
        if(mine.count){const double from=CACurrentMediaTime();const NSUInteger was=failed.count;each(mine,1-room);ownWarmed=int(failed.count-was);ownEarly=true;[said appendFormat:@"捏船 %lu 条 %.1f 秒，",(unsigned long)mine.count,CACurrentMediaTime()-from];}
        fprintf(stderr,"[先译] %s共 %.2f 秒，现译 %d 条%s\n",said.UTF8String,CACurrentMediaTime()-began,slow.load(),failed.count?[NSString stringWithFormat:@"，[RED] %lu 条译不成，留到用时再说：%@",(unsigned long)failed.count,[failed componentsJoinedByString:@" "]].UTF8String:"");
        [NSUserDefaults.standardUserDefaults setObject:@"1" forKey:@"warmPipes"];      // 只管准备页写“头一次”还是“更新好了”
        pipesBad=(int)failed.count;pipesDone=1;pipesWarm=99;if(warmCrafted()&&!forge_lost())forge_warm();
    }});});
}
// 只备，不开窗口：打包时核单子（bake.sh）
int warmOnly(){@autoreleasepool{warmPipes();while(pipesWarm<99)[NSThread sleepForTimeInterval:.02];if(!getenv("OWN_WARM"))return pipesBad>0;forge_warm();while(ownWarmed<0)[NSThread sleepForTimeInterval:.02];return pipesBad>0||ownWarmed>0;}}      // OWN_WARM=1：捏船那份也备一遍
