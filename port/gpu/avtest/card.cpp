// 真声卡：开起来、送全零（要带 SILENT=1，没带就不跑），看回调多久一次、准不准时，AudioUnit 那几个接口给内核的数对不对。不出声
#define AV_INSIDE
#include "../av.h"
#include <windows.h>
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static std::atomic<int> calls,most;static std::atomic<uint64_t> got,worst;static uint64_t last;static double first,end;
static OSStatus cb(void *c,AudioUnitRenderActionFlags*,const AudioTimeStamp *t,UInt32,UInt32 n,AudioBufferList *b){const uint64_t k=av::now();if(last&&k-last>worst)worst=k-last;last=k;calls++;if(int(n)>most)most=n;got+=n;if(!first)first=k*1e-9;end=k*1e-9;memset(b->mBuffers[0].mData,0,b->mBuffers[0].mDataByteSize);return 0;}
int main(){if(!getenv("SILENT")){puts("要带 SILENT=1");return 2;}AudioComponentDescription d={kAudioUnitType_Output};AudioComponent c=AudioComponentFindNext(0,&d);AudioUnit u;AudioComponentInstanceNew(c,&u);UInt32 n=4,fr=0;const OSStatus e=AudioUnitGetProperty(u,kAudioDevicePropertyBufferFrameSize,0,0,&fr,&n);char s[256];av_device(s,sizeof s);printf("声卡 %s，一次 %u 格（%d）\n",s,fr,e);
 AudioStreamBasicDescription f={48000,kAudioFormatLinearPCM,kLinearPCMFormatFlagIsSignedInteger|kLinearPCMFormatFlagIsPacked,4,1,4,2,16,0};AURenderCallbackStruct k={cb,0};printf("设格式 %d 设回调 %d 初始化 %d 起 %d\n",AudioUnitSetProperty(u,kAudioUnitProperty_StreamFormat,1,0,&f,sizeof f),AudioUnitSetProperty(u,kAudioUnitProperty_SetRenderCallback,1,0,&k,sizeof k),AudioUnitInitialize(u),AudioOutputUnitStart(u));
 for(int i=0;i<4;i++){Sleep(1000);printf("%d 秒：叫了 %d 回，一回最多 %d 格，每秒 %.1f 格，最长隔 %.2f 毫秒\n",i+1,calls.load(),most.load(),got/(end-first+1e-9),worst*1e-6);worst=0;}
 const uint64_t a=av::now();AudioOutputUnitStop(u);printf("停用了 %.2f 毫秒",(av::now()-a)*1e-6);const int was=calls;Sleep(100);printf("，停后又叫了 %d 回\n",calls-was);AudioOutputUnitStart(u);Sleep(100);printf("再起又叫了 %d 回\n",calls-was);AudioComponentInstanceDispose(u);return 0;}
