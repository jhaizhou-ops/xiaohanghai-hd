// 录单子的挂件，只在打包时挂在程序上：程序每建一条管线，记下用哪个成品里的哪个函数、常量、画面格式，写进 BAKE 指的 .json。每次打开照这张单子先备（warm.inc）。
// MISS=单子（放在 ocean.metallib 旁边的那份）是倒过来查：挂着玩一趟，单子上没有、却在游戏里现建的都报出来（[漏] 带几毫秒、是不是主线程），补进 pipes_more.json。
//   [后台] 是城里按场面分开编的那份（watch.inc 的 own_pipe），两百来种，用到哪处编哪处，编好前先用通用的画，不停画面，所以不进单子。
// EVERY=1 挂在 bin/world warm 上：备完以后，成品里哪个函数一条管线都没用上的报出来。新加了着色器忘了进单子，在这里当场就红
// LOOSE=1 是凑合着录：白刃战、赌桌用，系统自带的滤镜不知道从哪来，跳过；不带时有一条认不出就算没录成
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>
#include <stdatomic.h>
#include <unistd.h>
typedef id (*Render)(id,SEL,MTLRenderPipelineDescriptor*,NSError**);typedef id (*Compute)(id,SEL,id<MTLFunction>,NSError**);
static Render render_;static Compute compute_;static NSString *to;static _Atomic int all,bad;static NSObject *gate;
static NSMutableOrderedSet *list;static bool loose,miss,every;static NSMutableSet *used;static NSMutableDictionary *opened;static __thread bool strange;static const char FROM,WITH;                                // 函数从哪个成品来、带什么常量
static id (*url_)(id,SEL,NSURL*,NSError**),(*fn_)(id,SEL,NSString*),(*fnc_)(id,SEL,NSString*,MTLFunctionConstantValues*,NSError**);static void (*set_)(id,SEL,const void*,MTLDataType,NSUInteger);
static id url(id d,SEL s,NSURL *u,NSError **e){id l=url_(d,s,u,e);if(l){NSString *n=u.lastPathComponent.stringByDeletingPathExtension;objc_setAssociatedObject(l,&FROM,n,OBJC_ASSOCIATION_RETAIN);if(every)@synchronized(gate){opened[n]=l;}}return l;}
static id fn(id l,SEL s,NSString *n){id f=fn_(l,s,n);if(f)objc_setAssociatedObject(f,&FROM,objc_getAssociatedObject(l,&FROM),OBJC_ASSOCIATION_RETAIN);return f;}
static id fnc(id l,SEL s,NSString *n,MTLFunctionConstantValues *c,NSError **e){id f=fnc_(l,s,n,c,e);if(f){objc_setAssociatedObject(f,&FROM,objc_getAssociatedObject(l,&FROM),OBJC_ASSOCIATION_RETAIN);objc_setAssociatedObject(f,&WITH,[objc_getAssociatedObject(c,&WITH) copy],OBJC_ASSOCIATION_RETAIN);}return f;}
static void set(id c,SEL s,const void *v,MTLDataType t,NSUInteger i){
    set_(c,s,v,t,i);if(t!=MTLDataTypeUInt&&loose&&!miss)return;if(t!=MTLDataTypeUInt&&!miss){fprintf(stderr,"[备着色器] 单子只认无符号整数的常量，%lu 号不是\n",(unsigned long)i);bad++;return;}
    NSMutableDictionary *d=objc_getAssociatedObject(c,&WITH);if(!d)objc_setAssociatedObject(c,&WITH,d=[NSMutableDictionary new],OBJC_ASSOCIATION_RETAIN);d[@(i).stringValue]=t==MTLDataTypeFloat?[NSString stringWithFormat:@"%g",*(const float*)v]:@(*(const unsigned*)v);}
static NSArray *whose(id<MTLFunction> f){if(!f)return @[];NSString *from=objc_getAssociatedObject(f,&FROM);if(!from&&loose){strange=true;return @[];}if(!from){fprintf(stderr,"[备着色器] 不知道 %s 从哪来\n",f.name.UTF8String);bad++;return @[];}return @[from,f.name,objc_getAssociatedObject(f,&WITH)?:@{}];}
static void note(NSDictionary *what){const bool skip=strange;strange=false;all++;if(every){@synchronized(gate){for(NSArray *f in what.allValues)if([f isKindOfClass:NSArray.class]&&f.count==3&&[f[0] isKindOfClass:NSString.class])[used addObject:[NSString stringWithFormat:@"%@/%@",f[0],f[1]]];}return;}if(!skip)@synchronized(gate){
    const NSUInteger was=list.count;[list addObject:what];if(loose&&list.count>was)[[NSJSONSerialization dataWithJSONObject:list.array options:NSJSONWritingSortedKeys error:nil] writeToFile:to atomically:YES];}}      // 只要单子的边录边存：那一场收尾时出事也不丢
// 反查时比的是真用得上的常量：没用到那个常量的函数，带几都是同一个，系统给的也是同一个对象，照原样比会冤枉
static NSArray *plain(NSArray *f){
    if(f.count<3||![f[2] count])return f;static NSMutableDictionary *uses;static NSString *const at[]={@"bin/",@"../../bin/",@"../../towns/assets/shaders/"};
    @synchronized(gate){if(!uses)uses=[NSMutableDictionary new];NSString *k=[NSString stringWithFormat:@"%@/%@",f[0],f[1]];NSSet *u=uses[k];
        if(!u){static NSMutableDictionary *libs;if(!libs)libs=[NSMutableDictionary new];id<MTLLibrary> l=libs[f[0]];for(int i=0;i<3&&!l;i++)l=url_(MTLCreateSystemDefaultDevice(),@selector(newLibraryWithURL:error:),[NSURL fileURLWithPath:[NSString stringWithFormat:@"%@%@.metallib",at[i],f[0]]],nil);if(l)libs[f[0]]=l;
            NSMutableSet *w=[NSMutableSet new];for(MTLFunctionConstant *c in [fn_(l,@selector(newFunctionWithName:),f[1]) functionConstantsDictionary].allValues)[w addObject:@(c.index).stringValue];uses[k]=u=w;}
        NSMutableDictionary *with=[NSMutableDictionary new];for(NSString *i in f[2])if([u containsObject:i])with[i]=f[2][i];return @[f[0],f[1],with];}
}
static NSDictionary *bare(NSDictionary *x){NSMutableDictionary *y=x.mutableCopy;[y removeObjectForKey:@"w"];for(NSString *k in @[@"k",@"v",@"f"])if(y[k])y[k]=plain(y[k]);return y;}
// 建好以后来：头一回见、单子上又没有的报一声。城镇的计算着色器不带常量的，准备页全译过，不算
static id told(id made,id what,NSString *name,double began,bool behind){
    const bool skip=strange;strange=false;if(!miss)return made;const double ms=(CACurrentMediaTime()-began)*1e3;NSArray *k=what[@"k"];static NSSet *sea;if(!sea)sea=[NSSet setWithArray:@[@"ocean",@"duel",@"melee"]];
    if(k.count==3&&![sea containsObject:k[0]]&&![k[2] count])return made;
    if(!skip)what=bare(what);@synchronized(gate){if(skip)what=[@"来路不明 " stringByAppendingString:name];if([list containsObject:what])return made;[list addObject:what];}
    fprintf(stderr,"[%s] %.0f 毫秒%s %s\n",behind?"后台":"漏",ms,NSThread.isMainThread?" 主线程":"",skip?[what UTF8String]:[[NSString alloc]initWithData:[NSJSONSerialization dataWithJSONObject:what options:NSJSONWritingSortedKeys error:nil] encoding:NSUTF8StringEncoding].UTF8String);return made;
}
static id render(id dev,SEL s,MTLRenderPipelineDescriptor *d,NSError **e){
    NSMutableArray *c=[NSMutableArray new];for(int i=0;i<8;i++){MTLRenderPipelineColorAttachmentDescriptor *a=d.colorAttachments[i];if(a.pixelFormat)[c addObject:@[@(i),@(a.pixelFormat),@(a.writeMask),@(a.blendingEnabled),@(a.rgbBlendOperation),@(a.alphaBlendOperation),@(a.sourceRGBBlendFactor),@(a.destinationRGBBlendFactor),@(a.sourceAlphaBlendFactor),@(a.destinationAlphaBlendFactor)]];}
    if(d.vertexDescriptor){MTLVertexDescriptor *v=d.vertexDescriptor;for(int i=0;i<31;i++)if(v.attributes[i].format){if(loose){strange=true;break;}fprintf(stderr,"[备着色器] 单子不认顶点排布 %s\n",d.vertexFunction.name.UTF8String);bad++;break;}}
    NSDictionary *what=@{@"v":whose(d.vertexFunction),@"f":whose(d.fragmentFunction),@"c":c,@"z":@(d.depthAttachmentPixelFormat),@"s":@(d.stencilAttachmentPixelFormat),@"n":@(d.rasterSampleCount),@"a":@(d.alphaToCoverageEnabled),@"r":@(d.rasterizationEnabled),@"t":@(d.inputPrimitiveTopology)};if(!miss)note(what);const double t=CACurrentMediaTime();
    return told(render_(dev,s,d,e),what,d.fragmentFunction.name?:d.vertexFunction.name,t,false);
}
static id compute(id dev,SEL s,id<MTLFunction> f,NSError **e){NSDictionary *what=@{@"k":whose(f)};if(!miss)note(what);const double t=CACurrentMediaTime();return told(compute_(dev,s,f,e),what,f.name,t,false);}
// 城里每处景专用的那份（watch.inc 的 own_pipe）是后台译的，走带回话的那两个口子
static void (*later_)(id,SEL,NSString*,MTLFunctionConstantValues*,void(^)(id<MTLFunction>,NSError*)),(*soon_)(id,SEL,id<MTLFunction>,void(^)(id<MTLComputePipelineState>,NSError*));
static void later(id l,SEL s,NSString *n,MTLFunctionConstantValues *c,void(^then)(id<MTLFunction>,NSError*)){NSDictionary *with=[objc_getAssociatedObject(c,&WITH) copy];
    later_(l,s,n,c,^(id<MTLFunction> f,NSError *e){if(f){objc_setAssociatedObject(f,&FROM,objc_getAssociatedObject(l,&FROM),OBJC_ASSOCIATION_RETAIN);objc_setAssociatedObject(f,&WITH,with,OBJC_ASSOCIATION_RETAIN);}then(f,e);});}
static void soon(id dev,SEL s,id<MTLFunction> f,void(^then)(id<MTLComputePipelineState>,NSError*)){NSDictionary *what=@{@"k":whose(f)};const double t=CACurrentMediaTime();soon_(dev,s,f,^(id<MTLComputePipelineState> p,NSError *e){told(p,what,f.name,t,true);then(p,e);});}
__attribute__((constructor)) static void hang(void){@autoreleasepool{
    const char *m=getenv("MISS");every=getenv("EVERY")!=NULL;if(!getenv("BAKE")&&!m&&!every)return;if(TARGET_OS_IPHONE)chdir([NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"game/main/coasts/sailing"].fileSystemRepresentation);      // 手机上程序进 main 才换目录，这里早一步
    used=[NSMutableSet new];opened=[NSMutableDictionary new];
    miss=m!=NULL;to=miss||every?nil:@(getenv("BAKE"));loose=miss||every||getenv("LOOSE");gate=[NSObject new];list=[NSMutableOrderedSet new];
    id<MTLDevice> dev=MTLCreateSystemDefaultDevice();Class k=object_getClass(dev);
    url_=(void*)method_setImplementation(class_getInstanceMethod(k,@selector(newLibraryWithURL:error:)),(IMP)url);
    set_=(void*)method_setImplementation(class_getInstanceMethod(object_getClass([MTLFunctionConstantValues new]),@selector(setConstantValue:type:atIndex:)),(IMP)set);
    id<MTLLibrary> any=url_(dev,@selector(newLibraryWithURL:error:),[NSURL fileURLWithPath:m?[@(m).stringByDeletingLastPathComponent stringByAppendingPathComponent:@"ocean.metallib"]:@"bin/ocean.metallib"],nil);Class l=object_getClass(any);
    fn_=(void*)method_setImplementation(class_getInstanceMethod(l,@selector(newFunctionWithName:)),(IMP)fn);
    fnc_=(void*)method_setImplementation(class_getInstanceMethod(l,@selector(newFunctionWithName:constantValues:error:)),(IMP)fnc);
    if(miss)for(NSDictionary *x in [NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@(m)] options:0 error:nil])[list addObject:bare(x)];if(miss)fprintf(stderr,"[倒查] 挂上了，单子 %d 条\n",(int)list.count);
    render_=(Render)method_setImplementation(class_getInstanceMethod(k,@selector(newRenderPipelineStateWithDescriptor:error:)),(IMP)render);
    if(miss){later_=(void*)method_setImplementation(class_getInstanceMethod(l,@selector(newFunctionWithName:constantValues:completionHandler:)),(IMP)later);soon_=(void*)method_setImplementation(class_getInstanceMethod(k,@selector(newComputePipelineStateWithFunction:completionHandler:)),(IMP)soon);}
    compute_=(Compute)method_setImplementation(class_getInstanceMethod(k,@selector(newComputePipelineStateWithFunction:error:)),(IMP)compute);
}}
// 用不着备的，各有各的缘故；别的都得在单子里
static NSString *const IDLE[]={
    @"ocean/volleyV50",@"ocean/volleyF50",@"ocean/beastCastV",@"ocean/beastWetF",@"ocean/beastMirrorV",@"ocean/beastMirrorF",      // 只有海战用，海战用的是 duel 那份
    @"duel/slipAimF",@"duel/slipBeamV",@"duel/slipBeamF",@"duel/slipFloorV",@"duel/slipFloorF",@"duel/slipOut",                      // 船台用的是 ocean 那份
    @"*/passageF70",@"*/clearance34",@"*/drawnShore",@"*/seenLand",                                                                               // 量东西、单船试航才开
    @"*/landV",@"*/landMirrorV",@"*/sunMapV",@"*/tideMemory"};                                                                       // 没人用了
static void left(void){
    int n=0,miss=0;for(NSString *l in [opened.allKeys sortedArrayUsingSelector:@selector(compare:)])for(NSString *f in ((id<MTLLibrary>)opened[l]).functionNames){n++;NSString *k=[NSString stringWithFormat:@"%@/%@",l,f],*any=[@"*/" stringByAppendingString:f];if([used containsObject:k])continue;
        BOOL idle=NO;for(int i=0;i<(int)(sizeof IDLE/sizeof*IDLE);i++)idle|=[IDLE[i] isEqualToString:k]||[IDLE[i] isEqualToString:any];if(!idle)miss++,fprintf(stderr,"[备着色器] %s 不在单子里\n",k.UTF8String);}
    fprintf(stderr,"[备着色器] 核过 %d 个成品、%d 个函数，漏 %d 个\n",(int)opened.count,n,miss);if(miss||!n)_exit(1);      // 一个都没核到也算没过
}
__attribute__((destructor)) static void save(void){@autoreleasepool{
    if(!gate||miss)return;if(every){left();return;}
    if(![[NSJSONSerialization dataWithJSONObject:list.array options:NSJSONWritingSortedKeys error:nil] writeToFile:to atomically:YES]){fprintf(stderr,"[备着色器] 单子写不下\n");_exit(1);}
    fprintf(stderr,"[备着色器] %d 条管线，认不出的 %d 条\n",all,bad);if(bad)_exit(1);
}}
