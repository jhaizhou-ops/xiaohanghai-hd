// 应用外壳：一个窗口、一套输入、一块显卡。同时只有一个场景，页面叠在场景上面。Mac 和 iOS 共用。
// 全部在主线程调。Objective-C 和 Objective-C++ 用。
#pragma once
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <simd/simd.h>
#include "scenes.h"
#include "screen.h"

// ---------- 显卡资源 ----------
// 一个场景一个 Stock，场景要的贴图、缓冲都从这里拿或登记在这里。离场时外壳等最后一帧画完，整个放掉，再逐件核对：谁还被别处拿着，就按名字报错。
@interface Stock:NSObject
@property(nonatomic,readonly) id<MTLDevice> device;
@property(nonatomic,readonly) id<MTLCommandQueue> queue;    // 全应用一条
-(instancetype)initWithQueue:(id<MTLCommandQueue>)q;        // 只有外壳调，离场时再叫一次 clear
-(void)clear;
-(id<MTLTexture>)texture:(MTLTextureDescriptor*)d name:(NSString*)name;
-(id<MTLBuffer>)buffer:(NSUInteger)bytes options:(MTLResourceOptions)o name:(NSString*)name;
-(id<MTLBuffer>)map:(NSString*)path;                        // 硬盘上的文件直接当只读缓冲，不读进内存
-(id<MTLTexture>)keep:(id<MTLTexture>)t name:(NSString*)name;   // 别处造好的登记进来，例如 pack_texture()
-(void)drop:(id<MTLResource>)r;                             // 不等离场，先放一件
@end
// 着色器全应用共用，编一次留到退出，不归场景。lib 是 metallib 的名字
id<MTLLibrary> shell_library(NSString *lib);
id<MTLComputePipelineState> shell_compute(NSString *lib,NSString *kernel);
id<MTLRenderPipelineState> shell_render(MTLRenderPipelineDescriptor *d);
NSString *shell_path(NSString *asset);                      // 素材的完整路径，asset 从 main/ 算起；手机上在应用包里

// ---------- 屏幕 ----------
const Screen *shell_screen(void);                           // 随时可读，到这一帧画完之前不变
float shell_loud(void);                                     // 日记页“音效”的音量，0 是关了。场景自己开的声音每一刷照它来
bool shell_quiet(void);                                     // 玩家按了静音（海上、海战的 M）：场景自己的声音跟着关，时间照走

// ---------- 输入 ----------
enum{INPUT_DOWN,INPUT_MOVE,INPUT_UP,INPUT_HOVER,INPUT_PINCH,INPUT_KEY,INPUT_KEYUP};
typedef struct{int kind;float x,y,by;unichar key;bool again;}SceneInput;   // x、y 是画布坐标，见 screen.h；by：捏合或滚轮，正是拉近；key：小写字符，方向键上下左右是 0xF700–0xF703；again 是按住不放的重复

// ---------- 场景 ----------
typedef struct{__unsafe_unretained id<MTLCommandBuffer> cb;__unsafe_unretained id<MTLTexture> to;double dt;bool offline;}SceneFrame;   // 画进 to，它铺满整个屏幕，像素数是 shell_screen() 的 pxW×pxH；dt 是这一帧走多少秒，切到后台再回来不会补
@protocol Scene<NSObject>
-(void)resize;                                               // 屏幕大小、比例或安全边距变了，下一帧之前来一次；刚进场不来
-(void)draw:(SceneFrame)f;
-(void)input:(SceneInput)i;                                 // 页面摆着时不会来
-(void)hush:(BOOL)on;                                       // 页面摆上、收走：自己的界面淡出淡入，该停的停
@end
@protocol SeaScene<Scene>
-(void)meet:(BattleEnter*)m;                                // 内核说要打仗，把这片海和各船的位置填好；with 外壳已经填了
@end
@protocol BattleScene<Scene>
-(id)park;                                                  // 让位给白刃战：把战局收成一个只占内存的对象，显卡资源随后全放
@end

// ---------- 进场：各线实现自己那一个。返回 nil 是起不来，原因写进 why ----------
#ifdef __cplusplus
extern "C" {
#endif
id<Scene> town_open(Stock*,const TownEnter*,NSString **why);
id<SeaScene> sea_open(Stock*,const SeaEnter*,NSString **why);
id<BattleScene> battle_open(Stock*,const BattleEnter*,id parked,const MeleeLeave*,NSString **why);   // 后两个：从白刃战回来时给 park 的那个对象和结果，平时是 nil、NULL
id<Scene> melee_open(Stock*,const MeleeEnter*,NSString **why);

// ---------- 离场：场景自己演完收尾再调，外壳在这一帧之后换场 ----------
void battle_over(const BattleLeave*);
void battle_board(const MeleeEnter*,const BattleLeave *now);   // 海战里打起来了，去白刃战。now 是此刻的海和各船
void melee_over(const MeleeLeave*);                         // 演完或打完，把结果交回来，外壳原样带给海战。手动打的结果跟着玩家走，不能再问 melee_judge
#ifdef __cplusplus
}
#endif
