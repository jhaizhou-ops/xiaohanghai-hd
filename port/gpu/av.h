// 苹果的声音和视频解码接口在 Windows 上的替身，只收 main/ 真用到的。实现：av_out.cpp（出声口、混音、AudioUnit，纯 C++，规则内核也链它）、av.mm（AVFAudio）、av_vid.mm（CoreMedia、CoreVideo、VideoToolbox、AVAssetReader）
// 没人用的不给：写了 enableRate、installTap 之类会编不过，不会悄悄不起作用
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <CoreFoundation/CoreFoundation.h>
#ifdef __cplusplus
#define AVC extern "C"
#else
#define AVC extern
#endif
// ---------- AudioToolbox：C 接口 ----------
typedef int32_t OSStatus,SInt32;typedef uint32_t UInt32,AudioUnitPropertyID,AudioUnitScope,AudioUnitElement,AudioObjectID,AudioDeviceID,AudioObjectPropertySelector,AudioUnitRenderActionFlags,AudioFormatID,AudioFormatFlags;typedef double Float64;typedef float Float32;typedef struct AvUnit *AudioUnit,*AudioComponent;enum{noErr=0};
typedef struct{AudioObjectPropertySelector mSelector;UInt32 mScope,mElement;}AudioObjectPropertyAddress;typedef struct{Float64 mMinimum,mMaximum;}AudioValueRange;
typedef struct{int16_t mSubframes,mSubframeDivisor;UInt32 mCounter,mType,mFlags;int16_t mHours,mMinutes,mSeconds,mFrames;}SMPTETime;typedef struct{Float64 mSampleTime;uint64_t mHostTime;Float64 mRateScalar;uint64_t mWordClockTime;SMPTETime mSMPTETime;UInt32 mFlags,mReserved;}AudioTimeStamp;enum{kAudioTimeStampSampleTimeValid=1,kAudioTimeStampHostTimeValid=2};
typedef struct{UInt32 mNumberChannels,mDataByteSize;void *mData;}AudioBuffer;typedef struct{UInt32 mNumberBuffers;AudioBuffer mBuffers[1];}AudioBufferList;
typedef struct{Float64 mSampleRate;UInt32 mFormatID,mFormatFlags,mBytesPerPacket,mFramesPerPacket,mBytesPerFrame,mChannelsPerFrame,mBitsPerChannel,mReserved;}AudioStreamBasicDescription;
typedef struct{UInt32 mChannelLabel,mChannelFlags;float mCoordinates[3];}AudioChannelDescription;typedef struct{UInt32 mChannelLayoutTag,mChannelBitmap,mNumberChannelDescriptions;AudioChannelDescription mChannelDescriptions[1];}AudioChannelLayout;
typedef struct{UInt32 componentType,componentSubType,componentManufacturer,componentFlags,componentFlagsMask;}AudioComponentDescription;typedef OSStatus(*AURenderCallback)(void*,AudioUnitRenderActionFlags*,const AudioTimeStamp*,UInt32,UInt32,AudioBufferList*);typedef struct{AURenderCallback inputProc;void *inputProcRefCon;}AURenderCallbackStruct;
typedef void(*AudioUnitPropertyListenerProc)(void*,AudioUnit,AudioUnitPropertyID,AudioUnitScope,AudioUnitElement);typedef OSStatus(*AudioObjectPropertyListenerProc)(AudioObjectID,UInt32,const AudioObjectPropertyAddress*,void*);
enum{kAudioObjectUnknown=0,kAudioObjectSystemObject=1,kAudioObjectPropertyElementMain=0,kAudioObjectPropertyScopeGlobal='glob',kAudioObjectPropertyScopeOutput='outp',kAudioObjectPropertyName='lnam',kAudioHardwarePropertyDevices='dev#',kAudioHardwarePropertyDefaultOutputDevice='dOut',kAudioDevicePropertyStreamFormat='sfmt',kAudioDevicePropertyPreferredChannelLayout='srnd',kAudioDevicePropertyStreamConfiguration='slay',kAudioDevicePropertyBufferFrameSize='fsiz',kAudioDevicePropertyBufferFrameSizeRange='fsz#',kAudioHardwareUnknownPropertyError='who?',
 kAudioUnitScope_Global=0,kAudioUnitScope_Input=1,kAudioUnitScope_Output=2,kAudioUnitProperty_StreamFormat=8,kAudioUnitProperty_AudioChannelLayout=19,kAudioUnitProperty_SetRenderCallback=23,kAudioOutputUnitProperty_CurrentDevice=2000,kAudioUnitErr_InvalidProperty=-10879,kAudioUnitErr_FormatNotSupported=-10868,kAudioUnitErr_FailedInitialization=-10875,
 kAudioUnitType_Output='auou',kAudioUnitSubType_DefaultOutput='def ',kAudioUnitManufacturer_Apple='appl',kAudioFormatLinearPCM='lpcm',kAudioFormatProperty_ChannelMap='chmp',kAudioFormatFlagIsFloat=1,kAudioFormatFlagIsBigEndian=2,kAudioFormatFlagIsSignedInteger=4,kAudioFormatFlagIsPacked=8,kAudioFormatFlagIsNonInterleaved=32,kLinearPCMFormatFlagIsFloat=1,kLinearPCMFormatFlagIsSignedInteger=4,kLinearPCMFormatFlagIsPacked=8,kAudioChannelLayoutTag_UseChannelDescriptions=0,kAudioChannelLayoutTag_MPEG_5_1_A=(121<<16)|6};
AVC AudioComponent AudioComponentFindNext(AudioComponent,const AudioComponentDescription*);AVC OSStatus AudioComponentInstanceNew(AudioComponent,AudioUnit*),AudioComponentInstanceDispose(AudioUnit),AudioUnitInitialize(AudioUnit),AudioUnitUninitialize(AudioUnit),AudioOutputUnitStart(AudioUnit),AudioOutputUnitStop(AudioUnit),AudioUnitGetProperty(AudioUnit,UInt32,UInt32,UInt32,void*,UInt32*),AudioUnitSetProperty(AudioUnit,UInt32,UInt32,UInt32,const void*,UInt32),AudioUnitAddPropertyListener(AudioUnit,UInt32,AudioUnitPropertyListenerProc,void*),AudioUnitRemovePropertyListenerWithUserData(AudioUnit,UInt32,AudioUnitPropertyListenerProc,void*);
AVC OSStatus AudioObjectGetPropertyData(AudioObjectID,const AudioObjectPropertyAddress*,UInt32,const void*,UInt32*,void*),AudioObjectGetPropertyDataSize(AudioObjectID,const AudioObjectPropertyAddress*,UInt32,const void*,UInt32*),AudioObjectAddPropertyListener(AudioObjectID,const AudioObjectPropertyAddress*,AudioObjectPropertyListenerProc,void*),AudioObjectRemovePropertyListener(AudioObjectID,const AudioObjectPropertyAddress*,AudioObjectPropertyListenerProc,void*);
static inline OSStatus AudioFormatGetPropertyInfo(UInt32 p,UInt32 n,const void *d,UInt32 *o){return kAudioHardwareUnknownPropertyError;}static inline OSStatus AudioFormatGetProperty(UInt32 p,UInt32 n,const void *d,UInt32 *o,void *r){return kAudioHardwareUnknownPropertyError;}      // 只有查环绕声时才问；这边一律报两声道，走不到
typedef struct AvExt *ExtAudioFileRef;enum{kExtAudioFileProperty_ClientDataFormat='cfmt'};AVC OSStatus ExtAudioFileOpenURL(CFURLRef,ExtAudioFileRef*),ExtAudioFileSetProperty(ExtAudioFileRef,UInt32,UInt32,const void*),ExtAudioFileRead(ExtAudioFileRef,UInt32*,AudioBufferList*),ExtAudioFileDispose(ExtAudioFileRef);
// ---------- 自检用：不开声卡，自己一段段取混好的声音 ----------
AVC void av_offline(void);AVC void av_render(float *left,float *right,unsigned frames);AVC int av_device(char *name,int size);      // av_offline 要在出第一声之前叫；av_device 回声卡一次要多少格，0 是没开着
#ifdef __cplusplus
// ---------- 里头几份实现之间用的 ----------
#ifdef AV_INSIDE
#include <atomic>
#include <functional>
#include <vector>
namespace av{
constexpr int RATE=48000,MOST=4096;                         // 总线一律 48 千赫两声道；一趟最多多少格
struct Source{virtual ~Source(){}virtual void pull(float *l,float *r,unsigned n,uint64_t at)=0;};      // 往里加，不是盖掉。at：这段头一格几时出声（开机起的纳秒）
void enter(Source*);void leave(Source*);                    // leave 回来以后，出声那条线程再不碰它
uint64_t now();                                             // 和 CACurrentMediaTime 同一个钟；离线时是取到哪儿算哪儿
void poke();void chore(void(*)());                          // 出声线程不能等、不能放内存：放东西、叫回调都交给后台那条线程，poke 叫醒它
// 多头推、一头取，谁也不等谁
struct Link{std::atomic<Link*> next{nullptr};virtual ~Link(){}};
struct Belt{Link stub;std::atomic<Link*> head{&stub};Link *tail=&stub;
 void push(Link *n){n->next.store(nullptr,std::memory_order_relaxed);Link *p=head.exchange(n,std::memory_order_acq_rel);p->next.store(n,std::memory_order_release);}
 Link *pop(){Link *t=tail,*n=t->next.load(std::memory_order_acquire);if(t==&stub){if(!n)return nullptr;tail=t=n;n=n->next.load(std::memory_order_acquire);}if(n){tail=n;return t;}if(t!=head.load(std::memory_order_acquire))return nullptr;push(&stub);n=t->next.load(std::memory_order_acquire);if(n){tail=n;return t;}return nullptr;}};
// 变采样率：照苹果混音节点的核做的（32 点凯泽窗，截止 0.9，慢 16 格），和它的输出差在 -110 分贝以下
struct Src{int up=1,down=1,q=31,ph=0,have=31,cap=0,quiet=32;std::vector<float> tab,buf[2];
 void set(double from,double to);void reset();bool plain()const{return up==down;}
 template<class F>bool run(float *const out[2],unsigned n,int ch,F feed){      // feed(float*const[2],格数)：回假就是这段没声
  bool any=false;for(unsigned m=0;m<n;){const unsigned k=n-m<512?n-m:512;const int need=q+int((ph+int64_t(k-1)*down)/up)+1-have;
   if(need>0){float *to[2]={buf[0].data()+have,buf[1].data()+have};if(feed(to,unsigned(need)))quiet=0;else{for(int c=0;c<ch;c++)for(int i=0;i<need;i++)to[c][i]=0;quiet=quiet<100000?quiet+need:quiet;}have+=need;}
   if(quiet>=32+need){for(int c=0;c<ch;c++)for(unsigned i=0;i<k;i++)out[c][m+i]=0;for(int c=0;c<2;c++)for(int i=0;i<31;i++)buf[c][i]=0;q=have=31;ph=0;m+=k;continue;}      // 没声就停着，再响时从头起步
   else{any=true;for(unsigned i=0;i<k;i++){const float *w=tab.data()+32*ph;for(int c=0;c<ch;c++){const float *x=buf[c].data()+q-31;float s[8]={};for(int j=0;j<32;j+=8)for(int v=0;v<8;v++)s[v]+=x[j+v]*w[j+v];out[c][m+i]=((s[0]+s[4])+(s[1]+s[5]))+((s[2]+s[6])+(s[3]+s[7]));}ph+=down;q+=ph/up;ph%=up;}}
   const int drop=q-31<have?q-31:have;if(drop>0){for(int c=0;c<ch;c++)for(int i=drop;i<have;i++)buf[c][i-drop]=buf[c][i];have-=drop;q-=drop;}m+=k;}
  return any;}};
// 音量不许跳：每格最多变 1/(采样率×0.025)。改节点音量是走到就停；只改总音量是在这一段里匀着走完。都和苹果的混音节点一样
struct Ramp{float now=0;int left=0;void go(float to,float step,unsigned n,bool even,float &from,float &by){from=now;const float d=to-now,a=d<0?-d:d;left=0;by=0;if(a==0)return;const float k=a/step;if(k<=float(n)){left=even?int(n):int(k)+(float(int(k))<k);by=d/left;now=to;}else{by=d<0?-step:step;left=int(n);now+=by*n;}}};      // 前 left 格每格加 by，之后停在 to
}
#endif
#endif
#ifdef __OBJC__
#include "inc/mtl.h"
#include "inc/ui.h"
// 这里的 CF 对象都是真的 Objective-C 对象，能放进数组；别的 CF 东西照旧交给 port/win/apple.c
AVC CFTypeRef av_retain(CFTypeRef);AVC void av_release(CFTypeRef);
#ifndef CFRetain                                             // 编整个游戏时 cg.h 已经换过一回，它那对认得所有对象
#define CFRetain(x) av_retain(x)
#define CFRelease(x) av_release(x)
#endif
#ifndef kCFAllocatorNull
#define kCFAllocatorNull ((CFAllocatorRef)-1)
#endif
// ---------- AVFAudio ----------
typedef uint32_t AVAudioFrameCount,AVAudioChannelCount;typedef int64_t AVAudioFramePosition;typedef void(^AVAudioNodeCompletionHandler)(void);typedef OSStatus(^AVAudioSourceNodeRenderBlock)(BOOL *isSilence,const AudioTimeStamp *timestamp,AVAudioFrameCount frameCount,AudioBufferList *outputData);
@interface AVAudioFormat:NSObject -(instancetype)initStandardFormatWithSampleRate:(double)r channels:(AVAudioChannelCount)c;@property(readonly) double sampleRate;@property(readonly) AVAudioChannelCount channelCount;@end      // 一律 32 位浮点、各声道分开
@interface AVAudioPCMBuffer:NSObject -(instancetype)initWithPCMFormat:(AVAudioFormat*)f frameCapacity:(AVAudioFrameCount)n;@property(readonly) AVAudioFormat *format;@property(readonly) AVAudioFrameCount frameCapacity;@property AVAudioFrameCount frameLength;@property(readonly) float *const *floatChannelData;@end
@interface AVAudioFile:NSObject -(instancetype)initForReading:(NSURL*)u error:(NSError**)e;@property(readonly) AVAudioFormat *processingFormat;@property(readonly) AVAudioFramePosition length;@property AVAudioFramePosition framePosition;-(BOOL)readIntoBuffer:(AVAudioPCMBuffer*)b error:(NSError**)e;-(BOOL)readIntoBuffer:(AVAudioPCMBuffer*)b frameCount:(AVAudioFrameCount)n error:(NSError**)e;@end
@interface AVAudioTime:NSObject +(instancetype)timeWithSampleTime:(AVAudioFramePosition)s atRate:(double)r;+(instancetype)timeWithHostTime:(uint64_t)t;+(uint64_t)hostTimeForSeconds:(NSTimeInterval)s;+(NSTimeInterval)secondsForHostTime:(uint64_t)t;@property(readonly) AVAudioFramePosition sampleTime;@property(readonly) double sampleRate;@property(readonly) uint64_t hostTime;@property(readonly) BOOL hostTimeValid,sampleTimeValid;@end
@interface AVAudioNode:NSObject @end
@interface AVAudioMixerNode:AVAudioNode @property float outputVolume;@end
typedef NS_OPTIONS(NSUInteger,AVAudioPlayerNodeBufferOptions){AVAudioPlayerNodeBufferLoops=1,AVAudioPlayerNodeBufferInterrupts=2,AVAudioPlayerNodeBufferInterruptsAtLoop=4};
@interface AVAudioPlayerNode:AVAudioNode @property float volume,pan;@property(readonly,getter=isPlaying) BOOL playing;-(void)play;-(void)playAtTime:(AVAudioTime*)t;-(void)pause;-(void)stop;
-(void)scheduleBuffer:(AVAudioPCMBuffer*)b completionHandler:(AVAudioNodeCompletionHandler)h;-(void)scheduleBuffer:(AVAudioPCMBuffer*)b atTime:(AVAudioTime*)t options:(AVAudioPlayerNodeBufferOptions)o completionHandler:(AVAudioNodeCompletionHandler)h;-(void)scheduleSegment:(AVAudioFile*)f startingFrame:(AVAudioFramePosition)s frameCount:(AVAudioFrameCount)n atTime:(AVAudioTime*)t completionHandler:(AVAudioNodeCompletionHandler)h;-(void)scheduleFile:(AVAudioFile*)f atTime:(AVAudioTime*)t completionHandler:(AVAudioNodeCompletionHandler)h;@end
@interface AVAudioSourceNode:AVAudioNode @property float volume,pan;-(instancetype)initWithFormat:(AVAudioFormat*)f renderBlock:(AVAudioSourceNodeRenderBlock)b;@end
typedef NS_ENUM(NSInteger,AVAudioEngineManualRenderingMode){AVAudioEngineManualRenderingModeOffline=0,AVAudioEngineManualRenderingModeRealtime=1};typedef NS_ENUM(NSInteger,AVAudioEngineManualRenderingStatus){AVAudioEngineManualRenderingStatusError=-1,AVAudioEngineManualRenderingStatusSuccess=0};
@interface AVAudioEngine:NSObject @property(readonly) AVAudioMixerNode *mainMixerNode;@property(readonly,getter=isRunning) BOOL running;-(void)attachNode:(AVAudioNode*)n;-(void)detachNode:(AVAudioNode*)n;-(void)connect:(AVAudioNode*)a to:(AVAudioNode*)b format:(AVAudioFormat*)f;-(BOOL)connect:(AVAudioNode*)a to:(AVAudioNode*)b format:(AVAudioFormat*)f error:(NSError**)e;-(void)prepare;-(BOOL)startAndReturnError:(NSError**)e;-(void)pause;-(void)stop;
-(BOOL)enableManualRenderingMode:(AVAudioEngineManualRenderingMode)m format:(AVAudioFormat*)f maximumFrameCount:(AVAudioFrameCount)n error:(NSError**)e;@property(readonly) AVAudioFormat *manualRenderingFormat;-(AVAudioEngineManualRenderingStatus)renderOffline:(AVAudioFrameCount)n toBuffer:(AVAudioPCMBuffer*)b error:(NSError**)e;@end
AVC NSString *const AVAudioEngineConfigurationChangeNotification;      // 换声卡在里头自己接上，这个通知不会来
@interface AVAudioPlayer:NSObject -(instancetype)initWithContentsOfURL:(NSURL*)u error:(NSError**)e;-(BOOL)prepareToPlay;-(BOOL)play;-(BOOL)playAtTime:(NSTimeInterval)t;-(void)pause;-(void)stop;-(void)setVolume:(float)v fadeDuration:(NSTimeInterval)d;@property(readonly,getter=isPlaying) BOOL playing;@property(readonly) NSUInteger numberOfChannels;@property(readonly) NSTimeInterval duration,deviceCurrentTime;@property NSTimeInterval currentTime;@property NSInteger numberOfLoops;@property float volume;@end
// ---------- CoreMedia ----------
typedef int32_t CMTimeScale;typedef int64_t CMTimeValue;typedef struct{CMTimeValue value;CMTimeScale timescale;uint32_t flags;int64_t epoch;}CMTime;enum{kCMTimeFlags_Valid=1};static const CMTime kCMTimeInvalid={0,0,0,0},kCMTimeZero={0,1,1,0};static inline CMTime CMTimeMake(int64_t v,int32_t s){CMTime t={v,s,1,0};return t;}static inline double CMTimeGetSeconds(CMTime t){return t.timescale?(double)t.value/t.timescale:NAN;}
typedef struct{CMTime duration,presentationTimeStamp,decodeTimeStamp;}CMSampleTimingInfo;typedef struct{int32_t width,height;}CMVideoDimensions;typedef uint32_t CMVideoCodecType,CMBlockBufferFlags;enum{kCMVideoCodecType_HEVC='hvc1'};
typedef struct AvBlock *CMBlockBufferRef;typedef struct AvSample *CMSampleBufferRef;typedef const struct AvForm *CMFormatDescriptionRef,*CMVideoFormatDescriptionRef;typedef struct AvPix *CVPixelBufferRef,*CVImageBufferRef,*CVBufferRef;
AVC OSStatus CMVideoFormatDescriptionCreateFromHEVCParameterSets(CFAllocatorRef,size_t n,const uint8_t *const *sets,const size_t *sizes,int nalBytes,CFDictionaryRef,CMVideoFormatDescriptionRef*);AVC CMVideoDimensions CMVideoFormatDescriptionGetDimensions(CMVideoFormatDescriptionRef);
AVC OSStatus CMBlockBufferCreateWithMemoryBlock(CFAllocatorRef,void *p,size_t n,CFAllocatorRef,const void*,size_t from,size_t len,CMBlockBufferFlags,CMBlockBufferRef*);      // 只收 kCFAllocatorNull：内存归叫的人，解完之前别放
AVC OSStatus CMSampleBufferCreateReady(CFAllocatorRef,CMBlockBufferRef,CMFormatDescriptionRef,long long samples,long long timings,const CMSampleTimingInfo*,long long sizes,const size_t*,CMSampleBufferRef*);AVC CMFormatDescriptionRef CMSampleBufferGetFormatDescription(CMSampleBufferRef);AVC size_t CMSampleBufferGetTotalSampleSize(CMSampleBufferRef);AVC CVImageBufferRef CMSampleBufferGetImageBuffer(CMSampleBufferRef);AVC CMTime CMSampleBufferGetPresentationTimeStamp(CMSampleBufferRef);
// ---------- CoreVideo ----------
typedef int32_t CVReturn;typedef uint64_t CVOptionFlags,CVPixelBufferLockFlags;enum{kCVReturnSuccess=0,kCVReturnError=-6660,kCVReturnInvalidArgument=-6661,kCVReturnInvalidPixelFormat=-6680,kCVPixelBufferLock_ReadOnly=1,kCVPixelBufferPoolFlushExcessBuffers=1,kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange='420v',kCVPixelFormatType_420YpCbCr8BiPlanarFullRange='420f',kCVPixelFormatType_32BGRA='BGRA'};
AVC const CFStringRef kCVPixelBufferPixelFormatTypeKey,kCVPixelBufferWidthKey,kCVPixelBufferHeightKey,kCVPixelBufferMetalCompatibilityKey,kCVPixelBufferIOSurfacePropertiesKey,kCVMetalTextureUsage;
#ifndef PORT_IOSREF
#define PORT_IOSREF
typedef struct __IOSurface *IOSurfaceRef;
#endif
IOSurfaceRef CVPixelBufferGetIOSurface(CVPixelBufferRef b);
AVC CVPixelBufferRef CVPixelBufferRetain(CVPixelBufferRef);AVC void CVPixelBufferRelease(CVPixelBufferRef);AVC CVReturn CVPixelBufferLockBaseAddress(CVPixelBufferRef,CVPixelBufferLockFlags),CVPixelBufferUnlockBaseAddress(CVPixelBufferRef,CVPixelBufferLockFlags);AVC void *CVPixelBufferGetBaseAddress(CVPixelBufferRef),*CVPixelBufferGetBaseAddressOfPlane(CVPixelBufferRef,size_t);AVC size_t CVPixelBufferGetWidth(CVPixelBufferRef),CVPixelBufferGetHeight(CVPixelBufferRef),CVPixelBufferGetBytesPerRow(CVPixelBufferRef),CVPixelBufferGetPlaneCount(CVPixelBufferRef),CVPixelBufferGetWidthOfPlane(CVPixelBufferRef,size_t),CVPixelBufferGetHeightOfPlane(CVPixelBufferRef,size_t),CVPixelBufferGetBytesPerRowOfPlane(CVPixelBufferRef,size_t);AVC uint32_t CVPixelBufferGetPixelFormatType(CVPixelBufferRef);
typedef struct AvPool *CVPixelBufferPoolRef;AVC CVReturn CVPixelBufferPoolCreate(CFAllocatorRef,CFDictionaryRef,CFDictionaryRef,CVPixelBufferPoolRef*),CVPixelBufferPoolCreatePixelBuffer(CFAllocatorRef,CVPixelBufferPoolRef,CVPixelBufferRef*);AVC void CVPixelBufferPoolFlush(CVPixelBufferPoolRef,CVOptionFlags),CVPixelBufferPoolRelease(CVPixelBufferPoolRef);
typedef struct AvTexCache *CVMetalTextureCacheRef;typedef struct AvTex *CVMetalTextureRef;AVC CVReturn CVMetalTextureCacheCreate(CFAllocatorRef,CFDictionaryRef,id<MTLDevice>,CFDictionaryRef,CVMetalTextureCacheRef*),CVMetalTextureCacheCreateTextureFromImage(CFAllocatorRef,CVMetalTextureCacheRef,CVImageBufferRef,CFDictionaryRef,MTLPixelFormat,size_t w,size_t h,size_t plane,CVMetalTextureRef*);AVC void CVMetalTextureCacheFlush(CVMetalTextureCacheRef,CVOptionFlags);AVC id<MTLTexture> CVMetalTextureGetTexture(CVMetalTextureRef);
// ---------- VideoToolbox ----------
typedef struct AvReader *VTDecompressionSessionRef;typedef struct AvPress *VTCompressionSessionRef;typedef CFTypeRef VTSessionRef;typedef uint32_t VTDecodeFrameFlags,VTDecodeInfoFlags,VTEncodeInfoFlags;enum{kVTDecodeFrame_EnableAsynchronousDecompression=1,kVTInvalidSessionErr=-12903,kVTParameterErr=-12902,kVTPropertyNotSupportedErr=-12900,kVTVideoDecoderBadDataErr=-12909,kVTVideoDecoderUnsupportedDataFormatErr=-12910,kVTCouldNotFindVideoEncoderErr=-12908};
typedef struct{void *decompressionOutputCallback,*decompressionOutputRefCon;}VTDecompressionOutputCallbackRecord;typedef void(^VTDecompressionOutputHandler)(OSStatus,VTDecodeInfoFlags,CVImageBufferRef,CMTime pts,CMTime duration);typedef void(^VTCompressionOutputHandler)(OSStatus,VTEncodeInfoFlags,CMSampleBufferRef);
AVC OSStatus VTDecompressionSessionCreate(CFAllocatorRef,CMVideoFormatDescriptionRef,CFDictionaryRef,CFDictionaryRef want,const VTDecompressionOutputCallbackRecord*,VTDecompressionSessionRef*),VTDecompressionSessionDecodeFrameWithOutputHandler(VTDecompressionSessionRef,CMSampleBufferRef,VTDecodeFrameFlags,VTDecodeInfoFlags*,VTDecompressionOutputHandler),VTDecompressionSessionWaitForAsynchronousFrames(VTDecompressionSessionRef);AVC void VTDecompressionSessionInvalidate(VTDecompressionSessionRef);AVC Boolean VTDecompressionSessionCanAcceptFormatDescription(VTDecompressionSessionRef,CMFormatDescriptionRef);
// 压缩只给 loop105.h 那一圈活动画面用：压了自己解，不出这个程序。每格单独压（MJPEG），码率那几项设了不起作用
AVC OSStatus VTCompressionSessionCreate(CFAllocatorRef,int32_t w,int32_t h,CMVideoCodecType,CFDictionaryRef,CFDictionaryRef,CFAllocatorRef,void*,void*,VTCompressionSessionRef*),VTSessionSetProperty(VTSessionRef,CFStringRef,CFTypeRef),VTCompressionSessionEncodeFrameWithOutputHandler(VTCompressionSessionRef,CVImageBufferRef,CMTime pts,CMTime duration,CFDictionaryRef,VTEncodeInfoFlags*,VTCompressionOutputHandler),VTCompressionSessionCompleteFrames(VTCompressionSessionRef,CMTime);AVC void VTCompressionSessionInvalidate(VTCompressionSessionRef);
AVC const CFStringRef kVTCompressionPropertyKey_ProfileLevel,kVTProfileLevel_HEVC_Main_AutoLevel,kVTCompressionPropertyKey_AllowFrameReordering,kVTCompressionPropertyKey_AverageBitRate,kVTCompressionPropertyKey_MaxKeyFrameInterval,kVTCompressionPropertyKey_ExpectedFrameRate,kVTEncodeFrameOptionKey_ForceKeyFrame;
// ---------- AVFoundation 里读片子的 ----------
AVC NSString *const AVMediaTypeVideo;@class AVAssetTrack;typedef NS_ENUM(NSInteger,AVAssetReaderStatus){AVAssetReaderStatusUnknown=0,AVAssetReaderStatusReading=1,AVAssetReaderStatusCompleted=2,AVAssetReaderStatusFailed=3,AVAssetReaderStatusCancelled=4};
@interface AVAsset:NSObject -(NSArray<AVAssetTrack*>*)tracksWithMediaType:(NSString*)t;@end @interface AVURLAsset:AVAsset +(instancetype)URLAssetWithURL:(NSURL*)u options:(NSDictionary*)o;@property(readonly) NSURL *URL;@end
@interface AVAssetTrack:NSObject @property(readonly) CGSize naturalSize;@property(readonly) float nominalFrameRate;@end
@interface AVAssetReaderTrackOutput:NSObject +(instancetype)assetReaderTrackOutputWithTrack:(AVAssetTrack*)t outputSettings:(NSDictionary*)s;@property BOOL alwaysCopiesSampleData;-(CMSampleBufferRef)copyNextSampleBuffer;@end
@interface AVAssetReader:NSObject +(instancetype)assetReaderWithAsset:(AVAsset*)a error:(NSError**)e;-(void)addOutput:(AVAssetReaderTrackOutput*)o;-(BOOL)startReading;-(void)cancelReading;@property(readonly) AVAssetReaderStatus status;@end
#endif
