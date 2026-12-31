#ifdef __OBJC__                                            // 捏船有四份纯 C++（main/forge），用不着这些
// 只给模拟器：它的系统头文件里，画面没有“几时真的亮出来”这两个接口，真机有。编译时先塞进来补上，实现在 view.m，报的时间都是 0。
#import <Foundation/Foundation.h>
#define present present;-(void)addPresentedHandler:(void(^)(id<MTLDrawable>))act;@property(nonatomic,readonly) CFTimeInterval presentedTime;-(void)stagePresent
#import <Metal/MTLDrawable.h>
#undef present
#endif
