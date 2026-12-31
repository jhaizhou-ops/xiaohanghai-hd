-(void)duelAudio50{
  if(getenv("DUEL_QUIET"))return;
  const bool alone=!home97;__weak BattleView *me=self;const double from=CACurrentMediaTime();
  dispatch_async(sound_line(),^{@autoreleasepool{           // 不在主线程上等声卡，见 app/view.h 的 sound_line
  auto audio=std::make_shared<Mixer56>();
  if(!audio->load()){NSLog(@"Battle sound bank is missing or incomplete");return;}
  audio->silent=getenv("DUEL_SILENT_TEST")!=nullptr;
  AVAudioFormat *fmt=[[AVAudioFormat alloc] initStandardFormatWithSampleRate:44100 channels:2];
  AVAudioSourceNode *source=[[AVAudioSourceNode alloc] initWithFormat:fmt renderBlock:^OSStatus(BOOL *silent,const AudioTimeStamp *,AVAudioFrameCount frames,AudioBufferList *buffers){
     if(buffers->mNumberBuffers!=2)return -50;
     audio->render((float*)buffers->mBuffers[0].mData,(float*)buffers->mBuffers[1].mData,frames);
     *silent=audio->silent;return 0;
  }];
  AVAudioEngine *engine=[AVAudioEngine new];if(getenv("SILENT"))engine.mainMixerNode.outputVolume=0;      // 自动检查跑的时候不出声，别的照走
  [engine attachNode:source];
  NSError *err=nil;
#if __MAC_OS_X_VERSION_MIN_REQUIRED >= 270000
  if(![engine connect:source to:engine.mainMixerNode format:fmt error:&err]){
     NSLog(@"Duel output unavailable %@",err);return;
  }
#else
  [engine connect:source to:engine.mainMixerNode format:fmt];
#endif
  [engine prepare];
  if(![engine startAndReturnError:&err]){NSLog(@"Duel audio offline %@",err);return;}stage_engine(engine);
  void *kept=(void*)CFBridgingRetain(engine);engine=nil;
  dispatch_async(dispatch_get_main_queue(),^{
     BattleView *v=me;if(!v||v->left120){if(getenv("STREAM_LOG"))fprintf(stderr,"[海战声音] 没等备好仗就收了，拆掉\n");[BattleView part50:kept];return;}      // 引擎还没建好，仗已经收了
     v->engine53=(__bridge AVAudioEngine*)kept;CFRelease(kept);v->mixer53=audio;if(getenv("STREAM_LOG"))fprintf(stderr,"[海战声音] 开战后 %.0f 毫秒备好\n",1e3*(CACurrentMediaTime()-from));if(alone)[v tune111];
  });
  }});
}
// 停、放都交给那条队伍。最后一份引用在它手上，销毁不会落到主线程
+(void)part50:(void*)kept{if(kept)dispatch_async(sound_line(),^{@autoreleasepool{AVAudioEngine *e=CFBridgingRelease(kept);[e stop];}});}
-(void)quiet50{
  if(mixer53)mixer53->stop();mixer53=nullptr;tuned111=nil;
  void *kept=engine53?(void*)CFBridgingRetain(engine53):nullptr;engine53=nil;[BattleView part50:kept];
}
// 单独打一场时没有城镇程序在后台放曲，自己放原作的海战曲（BGM_19）：先放引子，再绕着原包里的循环段走；胜负一分就停。航行里开的战不归这里，见 ui/logbook/score.h
-(void)tune111{
  AVAudioFile *f=[[AVAudioFile alloc] initForReading:[NSURL fileURLWithPath:@"model/battle19.m4a"] error:nil];if(!f){NSLog(@"缺海战曲 model/battle19.m4a");return;}
  constexpr AVAudioFramePosition from=545626,to=2832807;AVAudioPCMBuffer *ring=[[AVAudioPCMBuffer alloc] initWithPCMFormat:f.processingFormat frameCapacity:AVAudioFrameCount(to-from)];
  f.framePosition=from;if(![f readIntoBuffer:ring error:nil])return;
  AVAudioPlayerNode *node=[AVAudioPlayerNode new];[engine53 attachNode:node];
#if __MAC_OS_X_VERSION_MIN_REQUIRED >= 270000
  if(![engine53 connect:node to:engine53.mainMixerNode format:f.processingFormat error:nil])return;
#else
  [engine53 connect:node to:engine53.mainMixerNode format:f.processingFormat];
#endif
  tuned111=^(bool over,bool mute){                        // 界面每画一帧叫一次：停着也管得住静音；重新开战就从头放
    node.volume=mute?0:.5;if(over==!node.playing)return;if(over){[node stop];return;}
    [node scheduleSegment:f startingFrame:0 frameCount:AVAudioFrameCount(from) atTime:nil completionHandler:nil];
    [node scheduleBuffer:ring atTime:nil options:AVAudioPlayerNodeBufferLoops completionHandler:nil];[node play];
  };
}
-(void)soundEvents50{
  if(mixer53)stage56.update(*mixer53,*sea->fight,sea->p,mute50);
}
