#pragma once
#include "../mtl.h"
#include "../ui.h"
#ifdef __OBJC__
typedef NS_ENUM(NSUInteger,MPSImageEdgeMode){MPSImageEdgeModeZero,MPSImageEdgeModeClamp};
@interface MPSImageGaussianBlur:NSObject -(instancetype)initWithDevice:(id<MTLDevice>)d sigma:(float)s;@property MPSImageEdgeMode edgeMode;@property(readonly) float sigma;-(void)encodeToCommandBuffer:(id<MTLCommandBuffer>)c sourceTexture:(id<MTLTexture>)a destinationTexture:(id<MTLTexture>)b;@end
#endif
