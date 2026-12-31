// 试玩：开一扇手机长屏比例的窗口，鼠标当手指。try.sh 编好就开。
//   casino_try 目录                      自己玩。离桌就当过了一个月；CASINO_HOME=城名 当作已经有大本营；CASINO_TOWN=osaka 换一座城
//   CASINO_HAND=2 当成键盘（1 手柄，不给是触屏）；录片和“找”的假人这时只用方向键和那几个钮玩，顺便查每样东西挪不挪得到
//   CASINO_GRAB=1 配拍.py：出图前一刻按一下空的，看他怎么抬眼、嘟囔
//   casino_try 目录 查按 把数   七城都查：“按住对方的手”什么时候按都有反应，没到时候不罚、不乱动
//   casino_try 目录 查骰 宽 高 把数   哈瓦那摇这么多把，骰子互插、进桌面、碰盅、朝上没露全的各几颗；DICE_OUT 放头一回和有毛病的图
//   casino_try 目录 录 宽 高 秒 种子 出.bgra   不开窗，照脚本自己玩一场，像素写进文件（管道），声音的时刻写到 出.bgra.tsv
#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>
#include <mach/mach.h>
// 大本营那条线的 main/play/homeport/guests.h 还没并进来，样本里先用同名的替身；接进游戏时删掉这三行，换成 #include
static const char *homeName;static uint64_t homeGuests;static const char *home_name(void){return homeName;}
static int home_guest(int who){return homeName&&homeGuests>>who&1;}
static int home_invite(int who){if(!homeName)return 0;homeGuests|=1ull<<who;return 1;}
#include "table.inc"
#include "../../app/input.h"
static int hand_;int hand_now(void){return hand_;}int hand_turns(void){return 0;}
const char *hand_word(int act){static const char *const K[2][4]={{"A","B","X","Y"},{"↵","Esc","X","Y"}};return hand_==HAND_TOUCH||act>ACT_SIDE?"":K[hand_-1][act];}
#include "parlor.inc"
static void wish(int k);static int asRobot;
static void press_(int k){if(asRobot&&keyed())wish(k);else press(k);}
#define press(k) press_(k)
#include "cities.inc"
#undef press
static int lastTable;                                        // CASINO_TOWN=last：最后一桌
static const City *cityOf(const char *n){for(int i=0;i<TOWNS;i++)if(!strcmp(CITIES[i]->scene.dir,n))return CITIES[i];return CITIES[0];}
static NSMutableDictionary<NSString*,NSData*> *pcm;static AVAudioEngine *air;static NSArray<AVAudioPlayerNode*> *voice;static NSArray<AVAudioPCMBuffer*> *clipOf;static int nextVoice;
static AVAudioPlayerNode *band;static float bandLoud;static int hush;
static void hear(int k,int take,float loud){if(k==N_ROLL||k==N_GEM){const int me=++hush;band.volume=bandLoud*.4f;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,1800*NSEC_PER_MSEC),dispatch_get_main_queue(),^{if(me==hush)band.volume=bandLoud;});}
    AVAudioPCMBuffer *c=clipOf[k*8+take];if(!c.frameLength)return;AVAudioPlayerNode *n=voice[nextVoice++%voice.count];[n stop];n.volume=loud;[n scheduleBuffer:c completionHandler:nil];[n play];}
static AVAudioPCMBuffer *sound(NSString *f){AVAudioFile *a=[[AVAudioFile alloc] initForReading:[NSURL fileURLWithPath:f] error:nil];if(!a)return [AVAudioPCMBuffer new];AVAudioPCMBuffer *p=[[AVAudioPCMBuffer alloc] initWithPCMFormat:a.processingFormat frameCapacity:(AVAudioFrameCount)a.length];[a readIntoBuffer:p error:nil];return p;}
// 原作的曲子：城里按海域放哪首（原函数 7b2f0：海域加四），赌场里接着放。接进游戏后由原程序自己放，这里只给试玩用
static const struct{const char *town;int no,from;float loud;}TUNE[]={{"havana",9,275504,0.284f},{"osaka",8,156181,0.239f},{"london",3,101794,0.175f},{"calicut",6,191070,0.244f},{"venice",4,400379,0.242f},{"elmina",5,371162,0.228f},{"jakarta",7,201903,0.19f},{"last",8,156181,0.239f}};
#define TUNES "./原声试听/WAV/BGM_%02d.wav"
// loud：七首原来响度差四分贝，都压到 -26 LUFS，别盖住桌上的声音；揭晓前后再让一让
static int tuneOf(const char *t){for(int i=0;i<(int)(sizeof TUNE/sizeof*TUNE);i++)if(!strcmp(TUNE[i].town,t))return i;return 0;}
static void airOpen(const char *town){
    NSMutableArray *b=[NSMutableArray new],*v=[NSMutableArray new];AVAudioFormat *f=nil;for(int i=0;i<NOISES*8;i++){AVAudioPCMBuffer *p=i%8<NOISE[i/8].n?sound([home stringByAppendingFormat:@"/../../../界面/赌场/成品/声/%s_%d.wav",NOISE[i/8].name,i%8]):[AVAudioPCMBuffer new];if(p.frameLength)f=p.format;[b addObject:p];}if(!f)return;
    air=[AVAudioEngine new];for(int i=0;i<14;i++){AVAudioPlayerNode *n=[AVAudioPlayerNode new];[air attachNode:n];[air connect:n to:air.mainMixerNode format:f];[v addObject:n];}clipOf=b;voice=v;
    const int t=tuneOf(town);AVAudioPCMBuffer *m=sound(F_(@TUNES,TUNE[t].no));if(m.frameLength){band=[AVAudioPlayerNode new];[air attachNode:band];[air connect:band to:air.mainMixerNode format:m.format];band.volume=bandLoud=TUNE[t].loud;}
    if(![air startAndReturnError:nil])return;heard=hear;if(!band)return;const AVAudioFrameCount from=TUNE[t].from,n=m.frameLength-from;AVAudioPCMBuffer *loop=[[AVAudioPCMBuffer alloc] initWithPCMFormat:m.format frameCapacity:n];loop.frameLength=n;for(unsigned c=0;c<m.format.channelCount;c++)memcpy(loop.floatChannelData[c],m.floatChannelData[c]+from,n*sizeof(float));
    [band scheduleBuffer:m completionHandler:nil];[band scheduleBuffer:loop atTime:nil options:AVAudioPlayerNodeBufferLoops completionHandler:nil];[band play];
}
@interface View:MTKView @end
@implementation View{double t0,was_;}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{(void)e;return YES;}
-(void)on:(int)w e:(NSEvent*)e{const NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];const float k=cW/self.bounds.size.width;touch(w,p.x*k,(self.bounds.size.height-p.y)*k,e.timestamp);}
-(void)mouseDown:(NSEvent*)e{[self on:0 e:e];}
-(void)mouseDragged:(NSEvent*)e{[self on:1 e:e];}
-(void)mouseUp:(NSEvent*)e{[self on:2 e:e];}
-(void)drawRect:(NSRect)r{(void)r;const double t=CACurrentMediaTime();if(!t0){t0=was_=t;}const CGSize z=self.drawableSize;if(z.width!=cW||z.height!=cH){tableSize(z.width,z.height);safe=cW<2100?60:100;if(!lastTable)piles();dirty_=1;}
    if(lastTable)lsStep(t-t0+.5,t-was_);else step(t-t0,t-was_);was_=t;if(quit_){if(lastTable){t0=t;lsOpen();}else{month_++;begin();}}if(dirty_){dirty_=0;paperDraw(0);}paperTake();id<CAMetalDrawable> d=self.currentDrawable;if(d){tableDraw(d.texture,t-t0,0);[d presentAfterMinimumDuration:0];}}
@end
// ---------- 假人只用键盘：想点哪样，就用方向键挪过去再按确定 ----------
static int lost_,keysUsed;                                   // lost_ 挪不到的次数
static void tapKey(unsigned b){keysUsed++;key(b);if(dirty_){dirty_=0;paperDraw(1);dirty_=0;}}
static int laid_;static void relay(void){                    // 重排一遍，顺手查：从每一样出发，方向键是不是哪样都到得了（哈瓦那轮到你、雅加达挑虫，方向键另有用处，不查）
    if(!dirty_)return;dirty_=0;paperDraw(1);if(phase<100&&((at_->slot==HAVANA&&phase==HP_TURN)||(at_->slot==JAKARTA&&phase==JP_PICK)))return;laid_++;const int was_=pick;
    for(int i=0;i<nHit;i++)if(canPick(hit[i].what)){int seen[24]={0},todo[24],n=1;todo[0]=i;seen[i]=1;while(n){const int a=todo[--n];static const int D[4][2]={{-1,0},{1,0},{0,-1},{0,1}};for(int d=0;d<4;d++){pick=hit[a].what;const int k=pickNear(D[d][0],D[d][1]);for(int j=0;k&&j<nHit;j++)if(hit[j].what==k&&!seen[j]){seen[j]=1;todo[n++]=j;}}}
        for(int j=0;j<nHit;j++)if(!seen[j]&&canPick(hit[j].what)){lost_++;fprintf(stderr,"从 %d 到不了 %d，阶段 %d\n",hit[i].what,hit[j].what,phase);}}pick=was_;
}
static void scoutLast(int n){                                // 最后一桌：轮到我就随便挑一样，只用键盘去点
    for(int k=1;k<=n;k++)@autoreleasepool{luck_=(uint64_t)k;lsMet=k>1;lsOpen();int mine=0,over=0;double t=.5;for(;t<400&&!quit_&&!over;t+=1/30.){lsStep(t,1/30.f);if(phase==LS_OVER){over=1;relay();}relay();if((phase==LS_TALK||phase==LS_RULE)&&held()>.6){tapKey(PAD_A);}if(phase==LS_ME&&held()>.5){int c[8],m=0;for(int i=0;i<nHit;i++)if(canPick(hit[i].what)&&(hit[i].what!=LK_FOLD||rnd()<.3)&&(hit[i].what!=LK_ALL||rnd()<.2))c[m++]=hit[i].what;wish(c[(int)(rnd()*m)]);mine++;}}
        printf("最后一桌 种子 %d：%.0f 秒，轮到我 %d 回，%s，挪不到 %d 回，查了 %d 张\n",k,t,mine,over?"打完":"没打完",lost_,laid_);}
}
static void wish(int k){
    asRobot=0;relay();const int c=at_?at_->slot:-1;
    if(phase>=100){for(int i=0;i<12&&pick!=k;i++){static const unsigned D[]={PAD_LEFT,PAD_RIGHT};const int was_=pick;CGFloat a=0,b=0;for(int j=0;j<nHit;j++){if(hit[j].what==pick)a=CGRectGetMidX(hit[j].r);if(hit[j].what==k)b=CGRectGetMidX(hit[j].r);}tapKey(D[b>a]);if(pick==was_)break;}if(pick!=k&&k)lost_++;else tapKey(PAD_A);}
    else if(k==K_HAND){if(!hasHit(K_HAND))lost_++;tapKey(PAD_X);}else if(phase==P_BET&&k==K_RULE)tapKey(PAD_Y);
    else if(c==HAVANA&&phase==HP_TURN){if(k>HK_FACE&&k<=HK_FACE+6){for(int i=0;i<12&&hv.face!=k-HK_FACE;i++)tapKey(liar_rank(k-HK_FACE)<liar_rank(hv.face)?PAD_LEFT:PAD_RIGHT);if(hv.face!=k-HK_FACE)lost_++;}else tapKey(k==HK_LESS?PAD_DOWN:k==HK_MORE?PAD_UP:k==HK_OPEN?PAD_X:PAD_A);}
    else if(c==JAKARTA&&phase==JP_PICK&&k<JKK_JAR+3){for(int i=0;i<4&&jk.look!=k-JKK_JAR;i++)tapKey(jk.look>=0&&jk.look>k-JKK_JAR?PAD_LEFT:PAD_RIGHT);if(jk.look!=k-JKK_JAR)lost_++;}
    else if(k&&hasHit(k)&&!(c==JAKARTA&&k==JKK_TEASE)){for(int i=0;i<12&&pick!=k;i++){CGPoint a={0},b={0};for(int j=0;j<nHit;j++){const CGPoint m={CGRectGetMidX(hit[j].r),CGRectGetMidY(hit[j].r)};if(hit[j].what==pick)a=m;if(hit[j].what==k)b=m;}const CGFloat x=b.x-a.x,y=b.y-a.y;const int was_=pick;tapKey(fabs(x)>=fabs(y)?x<0?PAD_LEFT:PAD_RIGHT:y<0?PAD_UP:PAD_DOWN);if(pick==was_)break;}if(pick!=k){lost_++;fprintf(stderr,"挪不到 %d，停在 %d，阶段 %d\n",k,pick,phase);}else tapKey(PAD_A);}
    else tapKey(PAD_A);
    asRobot=1;
}
static double jitter;static void ltKeys(double t){            // 推硬币：先挪好，再按住、松手。松手早晚差 jitter 秒（正态）
    static float x,f,a;static int was_=-1;static double off;if(phase!=LP_MINE){keysHeld=0;was_=-1;return;}if(lt.g.thrown!=was_){was_=lt.g.thrown;const double h=shoveWay.hand,m=shoveWay.aim;shoveWay.hand=shoveWay.aim=0;shove_his(&lt.g,&x,&f,&a);shoveWay.hand=h;shoveWay.aim=m;x=fmaxf(-1.8f,fminf(1.8f,x));off=jitter*sqrt(-2*log(rnd()+1e-300))*cos(6.2831853*rnd());}
    relay();if(held()<.5)return;if(!lt.pull){keysHeld=fabsf(lt.x-x)<.045f?0:x<lt.x?PAD_LEFT:PAD_RIGHT;if(!keysHeld){keysHeld=PAD_A;tapKey(PAD_A);}return;}
    keysHeld=PAD_A|(fabsf(lt.slant-a)<.012f?0:a<lt.slant?PAD_LEFT:PAD_RIGHT);if(t-lt.pull>=1.2*fminf(f,LT_LONG)/LT_LONG+off)keysHeld=0;
}
// ---------- 录片：会算、也看得懂他的玩家 ----------
static void robot(double t){
    if(dirty_)robotAt=fmax(robotAt,t+.55);if(phase>=P_OWN){asRobot=1;if(keyed()&&at_->slot==LONDON&&phase!=LP_BEAT)ltKeys(t);else at_->robot(t);asRobot=0;return;}if(t<robotAt)return;
    asRobot=1;if((phase==P_GEM&&t-since>4.5)||(phase==P_RULE&&t-since>5))press_(K_NONE);else if(phase==P_BET&&free_&&!home_guest(at_->slot)&&homeName){press_(K_INVITE);robotAt=t+1;}else if(phase==P_BET){press_(K_BET+(final_||free_?3:t<14?1:3));robotAt=t+.8;}asRobot=0;
}
static int stopAt(void){static int n=-9;if(n==-9){const char *q=getenv("CASINO_AT");n=q?atoi(q):-1;}return n;}      // CASINO_AT=阶段号：头一回走到这一阶段就只拍这一张
#define SKIP_ if(stopAt()>=0){if(phase!=stopAt()||held()<(phase==P_GEM?1.5:.3)||(getenv("CASINO_REAL")&&trial_))continue;secs=0;if(!lastTable&&at_->slot==JAKARTA&&phase==JP_PICK)press(JKK_JAR+1);paperDraw(1);}
static double from_;                                         // CASINO_FROM=秒：前面只走不画，从这一刻起才写。只要一帧就写成比总长少一点
static int recordLast(int w,int h,double secs,const char *out){
    safe=w<2100?60:100;lsOpen();tableSize(w,h);id<MTLTexture> to=target(w,h,MTLPixelFormatBGRA8Unorm,0);FILE *f=fopen(out,"wb");void *px=malloc(4*w*h);
    for(int i=0;i/30.<secs&&(phase!=LS_OVER||held()<1)&&!quit_;i++)@autoreleasepool{const double t=.5+i/30.;lsStep(t,1/30.f);lsRobot(t);if(dirty_){dirty_=0;paperDraw(1);}if(t+.5/30<from_&&phase!=LS_OVER)continue;SKIP_ if(getenv("CASINO_ASK")&&!asking_){asking_=1;paperDraw(1);}tableDraw(to,t,1);[to getBytes:px bytesPerRow:4*w fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];if(fwrite(px,4*w*h,1,f)!=1)break;}
    fclose(f);f=fopen([F_(@"%@.tsv",@(out)) UTF8String],"w");for(int i=0;i<nNoise;i++)fprintf(f,"%.3f\t%s_%d\t%.2f\n",noise[i].t,NOISE[noise[i].kind].name,noise[i].take,noise[i].loud);fclose(f);fprintf(stderr,"显卡每帧 %.2f 毫秒\n",gpuSpent/gpuFrames*1e3);return 0;
}
// CASINO_EYES=1（卡利卡特）：测眼力。不说话、不使坏，一回接一回地换，停两秒半再掀开真有珠子的那只
static void eyesOnly(void){bowlsWay.palm=0;if(phase<P_OWN&&(phase!=P_PAY||held()>1.4f)){at_->clear();taught_=1;trial_=1;hisWord=nil;deal();}else if(phase==KP_PICK&&held()>2.5f)press(KK_BOWL+kl.g.at);}
static int record(int w,int h,double secs,const char *out){
    const int eyes=getenv("CASINO_EYES")!=NULL,wait_=getenv("CASINO_WAIT")?atoi(getenv("CASINO_WAIT")):-1;double from2=0;      // CASINO_WAIT=阶段号：头一回走到就撒手不按，只录这五秒，看对手等人的时候动不动
    tableSize(w,h);safe=w<2100?60:100;sit(at_);id<MTLTexture> to=target(w,h,MTLPixelFormatBGRA8Unorm,0);FILE *f=fopen(out,"wb");void *px=malloc(4*w*h);const float dt=1/30.f;
    for(int i=0;i*dt<secs&&!quit_;i++)@autoreleasepool{const double t=i*dt;step(t,dt);if(wait_>=0&&!from2&&phase==wait_&&(at_->slot!=HAVANA||(hv.g.bid.n&&!hv.g.turn)))from2=t;if(getenv("CASINO_GRAB")&&t>from_-.7&&mayGrab()&&!hasHit(K_HAND)&&!mutter)early();else if(!from2)eyes?eyesOnly():robot(t);if(from2&&t>from2+5)break;if(dirty_){dirty_=0;paperDraw(1);}if(t+.5/30<from_||(wait_>=0&&!from2))continue;SKIP_ if(getenv("CASINO_ASK")&&!asking_){asking_=1;paperDraw(1);}tableDraw(to,t,1);[to getBytes:px bytesPerRow:4*w fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];if(fwrite(px,4*w*h,1,f)!=1)break;}
    fclose(f);f=fopen([F_(@"%@.tsv",@(out)) UTF8String],"w");for(int i=0;i<nNoise;i++)fprintf(f,"%.3f\t%s_%d\t%.2f\n",noise[i].t,NOISE[noise[i].kind].name,noise[i].take,noise[i].loud);fclose(f);
    task_vm_info_data_t m;mach_msg_type_number_t n=TASK_VM_INFO_COUNT;task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&m,&n);fprintf(stderr,"显卡每帧 %.2f 毫秒，占用 %.0f MB\n",gpuSpent/gpuFrames*1e3,m.phys_footprint/1048576.);return 0;
}
// 不画，只走：一颗种子要多久拿到宝物、抓住他几回。挑片子用，也顺便看流程会不会卡住
static void scout(int n){for(int k=1;k<=n;k++)@autoreleasepool{luck_=(uint64_t)k;book=(GamblerBook){1};month_=1;homeGuests=0;gold=1500000;clock_=since=until_=0;sit(at_);int caught=0,finals=0,hands=0,was_=-1;static int plays,wins;double got=0,t=0;for(;t<240&&!got&&!quit_;t+=1/30.){step(t,1/30.f);robot(t);if(phase!=was_){if(phase==P_OWN){hands++;finals+=final_;}if(phase==P_PAY){caught+=caught_;if(!caught_&&!wrong&&!trial_){plays++;wins+=!won_;}}if(phase==P_GEM)got=t;was_=phase;}if(!keyed())dirty_=0;else relay();}if(lost_)printf("[RED] 挪不到 %d 回　",lost_);printf("种子 %d：%s %.0f 秒，%d 把，最后一局 %d 回，抓住 %d 回，钱 %lld 万\n",k,got?"拿到":quit_?"输光走人":"没拿到",got?got:t,hands,finals,caught,(long long)gold/10000);if(k==n)printf("查了 %d 张，没抓手的 %d 把里赢 %d 把，%.0f%%\n",laid_,plays,wins,100.*wins/fmax(1,plays));}}
// 查按：每座城走 n 把，隔半秒按一下“按住对方的手”（键盘、手指各一轮）。没到时候：他嘟囔一句，桌面、押的钱、走到哪都不动；到时候了：只有抓着、抓错两种
static void grabs(int n){
    for(int c=0;c<TOWNS;c++)for(hand_=0;hand_<3;hand_+=2)@autoreleasepool{int soft=0,hard=0,mute=0,moved=0,wrote=0;at_=CITIES[c];
        for(int k=1;k<=n;k++){luck_=(uint64_t)k;book=(GamblerBook){1};month_=1;homeGuests=0;gold=1500000;clock_=since=until_=0;sit(at_);double last=0;
            for(double t=0;t<90&&!quit_;t+=1/30.){step(t,1/30.f);robot(t);if(dirty_){dirty_=0;paperDraw(1);dirty_=0;}if(t-last<.5||!mayGrab()||trial_)continue;last=t;const int open=hasHit(K_HAND),p=phase,kept=won_;const int64_t s=stake_,g=gold;NSString *was=mutter;
                if(hand_)key(PAD_X);else{int hid=0;const float x=CGRectGetMidX(handAt_),y=CGRectGetMidY(handAt_);for(int i=0;i<nHit;i++)hid|=hit[i].what!=K_HAND&&CGRectContainsPoint(hit[i].r,CGPointMake(x,y));if(hid||CGRectIsEmpty(handAt_)){wrote++;continue;}tap(x,y);}
                if(open){if(caught_||wrong)hard++;else mute++;}else{if(mutter)soft++;else if(!was)mute++;if(phase!=p||stake_!=s||gold!=g||won_!=kept||caught_||wrong)moved++;}}}
        printf("%-8s %s：没到时候 %d 回、都有话；到时候 %d 回、都算数；没反应 %d，乱动 %d，手指让给别的 %d\n",at_->scene.dir,hand_?"键盘":"手指",soft,hard,mute,moved,wrote);}
}
// ---------- 查骰：吹牛骰摇 n 把，量骰子互相插没插、插没插进桌面和盅、朝上那面露没露全。量的是画出来的样子：每颗单独点亮，前后两张图上变了的地方才算看得见 ----------
static simd_float3 seen_(simd_float3 at,simd_float3 d){return simd_make_float3(d.x+at.x/at.z*(at.z+d.z),at.y+d.y,at.z+d.z);}      // 着色器 sit() 把东西画在哪：都照正中的样子画，再整个挪过去
static simd_float3 into(simd_float3 at,simd_quatf q,simd_float3 w){return simd_act(simd_inverse(q),simd_make_float3(w.x-at.x/at.z*w.z,w.y-at.y,w.z-at.z));}
static float dieHalf(int i){return die[i].his?DIE_HIS:DIE_MINE;}static simd_float3 dieMid(int i){return die[i].at+simd_make_float3(0,dieHalf(i),0);}
static float inDie(int j,simd_float3 w){const float h=dieHalf(j),r=h*.26f;const simd_float3 a=simd_abs(into(dieMid(j),die[j].q,w))-(h-r);return simd_length(simd_max(a,0))-r+fminf(0,fmaxf(a.x,fmaxf(a.y,a.z)));}
#define CUP_OUT(y) (.5f-.133f*(y))      // 皮盅外壁、内壁，照 table.inc 车出来的那一圈
#define CUP_IN(y) (.462f-.130f*(y))
static id<MTLTexture> diceTo;static uint8_t *diceA,*diceB,*diceC,*diceD;
static void shoot(uint8_t *px,double t){tableDraw(diceTo,t,1);[diceTo getBytes:px bytesPerRow:4*(int)cW fromRegion:MTLRegionMake2D(0,0,(int)cW,(int)cH) mipmapLevel:0];}
static int diceHurt[4],diceSeen,diceBad;static float diceLeast=1;
static int diceTouch(int *desk_,int *wall_){
    int cross=0,desk=0,wall=0;
    for(int i=0;i<DICE;i++)if(die[i].show>0){int x=0,y=0,z=0;const float h=dieHalf(i),r=h*.26f;
        for(int f=0;f<6;f++)for(int a=-6;a<=6;a++)for(int b=-6;b<=6;b++){simd_float3 l;l[f/2]=f&1?-1:1;l[(f/2+1)%3]=a/6.f;l[(f/2+2)%3]=b/6.f;l*=h;const simd_float3 in=simd_clamp(l,-(h-r),h-r);l=in+simd_normalize(l-in+1e-7f*l)*r;
            const simd_float3 w=seen_(dieMid(i),simd_act(die[i].q,l));y|=w.y<-.003f;for(int j=0;j<DICE;j++)if(j!=i&&die[j].show>0)x|=inDie(j,w)<-.003f;
            if(cup.show>0){const simd_float3 c=into(cup.at,cup.q,w);const float q=hypotf(c.x,c.z);z|=c.y>-.02f&&c.y<1.1f&&q>CUP_IN(c.y)&&q<CUP_OUT(c.y)+.003f;}}
        cross+=x;desk+=y;wall+=z;}
    *desk_=desk;*wall_=wall;return cross;
}
static int dicePath,diceFrames;static void diceMoving(void){if(!die[0].show)return;int a,b;const int c=diceTouch(&a,&b);diceFrames++;dicePath+=a||b||c;}      // 路上这一帧碰没碰
static void diceCheck(double t,const char *when,int seed,int save){
    int desk,wall,hid=0;const int cross=diceTouch(&desk,&wall);
    shoot(diceA,t);const int W=cW;
    for(int i=0;i<DICE;i++)if(die[i].show>0){diceSeen++;const float lit=die[i].lit;die[i].lit=!lit;shoot(diceB,t);
        {float show[DICE];const float c=cup.show,w=sc.hole[3];Leaf *leaf=tLeaf;for(int j=0;j<DICE;j++)show[j]=die[j].show,die[j].show=j==i;cup.show=0;sc.hole[3]=0;tLeaf=nil;shoot(diceD,t);die[i].lit=lit;shoot(diceC,t);for(int j=0;j<DICE;j++)die[j].show=show[j];cup.show=c;sc.hole[3]=w;tLeaf=leaf;}      // 分母：只摆这一颗时会变的那些点（点子不跟着亮，不算）
        const float h=dieHalf(i);const simd_float3 m=dieMid(i);int n=0,ok=0;
        for(int a=-8;a<=8;a++)for(int b=-8;b<=8;b++){simd_float3 l=simd_act(simd_inverse(die[i].q),simd_make_float3(0,1,0));int k=fabsf(l.x)>.7f?0:fabsf(l.y)>.7f?1:2;const float g=l[k]>0?1:-1;l=0;l[k]=g*h;l[(k+1)%3]=a/8.f*.70f*h;l[(k+2)%3]=b/8.f*.70f*h;const simd_float3 d=simd_act(die[i].q,l);const float z=m.z+d.z;
            const int X=lroundf((X0+F*(d.x/z+m.x/m.z)-cX)*cK-.5f),Y=lroundf((Y0+F*(H-m.y-d.y)/z-cY)*cK-.5f);if(X<0||Y<0||X>=W||Y>=(int)cH){n++;continue;}const int o=4*(Y*W+X);
            #define MOVED(p,q) (abs(p[o]-q[o])+abs(p[o+1]-q[o+1])+abs(p[o+2]-q[o+2])>4)
            if(MOVED(diceC,diceD)){n++;ok+=MOVED(diceA,diceB);}}
        const float part=n>60?(float)ok/n:0;diceLeast=fminf(diceLeast,part);hid+=part<.98f;}
    shoot(diceA,t);diceHurt[0]+=cross;diceHurt[1]+=desk;diceHurt[2]+=wall;diceHurt[3]+=hid;const int bad=cross||desk||wall||hid;diceBad+=bad;
    if(save||(bad&&diceBad<=3)){char o[1024];snprintf(o,sizeof o,"%s/%dx%d_%d_%s.bgra",getenv("DICE_OUT")?:"/tmp",(int)cW,(int)cH,seed,when);FILE *f=fopen(o,"wb");if(f){fwrite(diceA,1,4*(size_t)cW*(size_t)cH,f);fclose(f);}printf("  第 %d 把 %s：互插 %d，桌面 %d，盅 %d，挡住 %d\n",seed,when,cross,desk,wall,hid);}
}
static void diceAll(int w,int h,int n){
    tableSize(w,h);safe=w<2100?60:100;diceTo=target(w,h,MTLPixelFormatBGRA8Unorm,0);diceA=malloc(4*w*h);diceB=malloc(4*w*h);diceC=malloc(4*w*h);diceD=malloc(4*w*h);sit(at_);double t=0;int mine=0,all=0;
    for(int k=1;k<=n;k++)@autoreleasepool{
        luck_=(uint64_t)k*7919;taught_=1;trial_=1;hisWord=myWord=nil;hv.first=0;deal();const double t0=t;int faces[2][5];
        while(!(phase==HP_TURN&&!hv.g.turn&&held()>.3f)&&t<t0+20){t+=1/30.;step(t,1/30.f);diceMoving();if(dirty_){dirty_=0;paperDraw(1);}}
        memcpy(faces,hv.g.die,sizeof faces);diceCheck(t,"自己看",k,k==1);mine++;
        hv.g.bid=(Bid){3,6};hv.g.last=1;hvOpen(0);
        double shut=0;const char *film=getenv("DICE_FILM");int cel=0;       // 开盅以后每一帧都真画：片段要一帧帧接着放。骰子全亮完、快结账那一刻量
        while(!(phase==HP_COUNT&&t>until_+.4)&&t<t0+40){t+=1/30.;step(t,1/30.f);diceMoving();if(dirty_){dirty_=0;paperDraw(1);}if(film||phase==HP_COUNT)shoot(diceA,t);if(film&&k==1&&++cel%5==0){char o[1024];snprintf(o,sizeof o,"%s/%03d.bgra",film,cel);FILE *f=fopen(o,"wb");fwrite(diceA,1,4*(size_t)w*(size_t)h,f);fclose(f);}}
        if(phase!=HP_COUNT){printf("第 %d 把没走到结账\n",k);continue;}diceCheck(t,"开盅后",k,k==1);all++;
        for(shut=t+2.4;film&&k==1&&t<shut;){t+=1/30.;step(t,1/30.f);if(dirty_){dirty_=0;paperDraw(1);}shoot(diceA,t);if(++cel%5==0){char o[1024];snprintf(o,sizeof o,"%s/%03d.bgra",film,cel);FILE *f=fopen(o,"wb");fwrite(diceA,1,4*(size_t)w*(size_t)h,f);fclose(f);}}
        for(int s=0;s<2;s++)for(int i=0;i<5;i++){const simd_float3 u=simd_act(simd_inverse(die[s*5+i].q),simd_make_float3(0,1,0));static const int F_UP[3][2]={{4,3},{6,1},{5,2}};const int x=fabsf(u.x)>.7f?0:fabsf(u.y)>.7f?1:2,f=F_UP[x][u[x]>0];if(f!=hv.g.die[s][i]||(!s&&f!=faces[0][i]))printf("第 %d 把点数对不上：%d 号是 %d，画成 %d\n",k,s*5+i,hv.g.die[s][i],f);}
    }
    printf("%d×%d：看 %d 回（自己盅里 %d、开盅后 %d），%d 颗。互插 %d 颗，进桌面 %d，碰盅 %d，朝上没露全 %d；有毛病的 %d 回；露得最少的一颗 %.0f%%；掀盅端盅路上 %d 帧，碰着的 %d 帧\n",w,h,mine+all,mine,all,diceSeen,diceHurt[0],diceHurt[1],diceHurt[2],diceHurt[3],diceBad,diceLeast*100,diceFrames,dicePath);
}
int main(int c,char **v){@autoreleasepool{
    home=@(c>1?v[1]:".");{NSError *e=nil;id<MTLDevice> d=MTLCreateSystemDefaultDevice();id<MTLLibrary> l=[d newLibraryWithURL:[NSURL fileURLWithPath:[home stringByAppendingString:@"/casino.metallib"]] error:&e];if(!l){NSLog(@"%@",e);exit(1);}tableKit(d,[d newCommandQueue],l);brushQ=dispatch_queue_create("pen",0);}{const char *w=getenv("CASINO_TOWN");at_=cityOf(w?w:"havana");homeName=getenv("CASINO_HOME");}if(c==6){diceAll(atoi(v[3]),atoi(v[4]),atoi(v[5]));return 0;}if(c==4&&!strcmp(v[2],"查按")){tableSize(1920,1080);brim=safe=60;grabs(atoi(v[3]));return 0;}if(c==4&&!strcmp(v[2],"找")){hand_=getenv("CASINO_HAND")?atoi(getenv("CASINO_HAND")):0;jitter=getenv("CASINO_JIT")?atof(getenv("CASINO_JIT")):.025;{const char *q=getenv("CASINO_SIZE");int a=1920,b=1080;if(q)sscanf(q,"%dx%d",&a,&b);tableSize(a,b);brim=safe=a<2100?60:100;}if(!strcmp(getenv("CASINO_TOWN")?:"","last")){scoutLast(atoi(v[3]));return 0;}scout(atoi(v[3]));return 0;}{const char *q=getenv("CASINO_ROOM");if(q)lsHome=@(q);q=getenv("CASINO_TALK");if(q)lsMet=!atoi(q);q=getenv("CASINO_HAVE");if(q)lsHave=(unsigned)strtoul(q,0,0);q=getenv("CASINO_FROM");from_=q?atof(q):0;}const int rec=c>7;luck_=rec?strtoull(v[6],0,10):(uint64_t)(CFAbsoluteTimeGetCurrent()*1e3);if((hand_=getenv("CASINO_HAND")?atoi(getenv("CASINO_HAND")):0,jitter=getenv("CASINO_JIT")?atof(getenv("CASINO_JIT")):.025,lastTable=getenv("CASINO_TOWN")&&!strcmp(getenv("CASINO_TOWN"),"last"))){if(rec)return recordLast(atoi(v[3]),atoi(v[4]),atof(v[5]),v[7]);}if(rec)return record(atoi(v[3]),atoi(v[4]),atof(v[5]),v[7]);
    [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];airOpen(getenv("CASINO_TOWN")?:"havana");
    NSWindow *n=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1170,540) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];n.title=@"赌场";[n center];
    View *q=[[View alloc] initWithFrame:n.contentView.bounds device:dev];q.colorPixelFormat=MTLPixelFormatBGRA8Unorm;q.framebufferOnly=NO;q.preferredFramesPerSecond=60;n.contentView=q;const CGSize z=[q convertSizeToBacking:q.bounds.size];if(lastTable)lsOpen();tableSize(z.width,z.height);if(!lastTable)sit(at_);
    [n makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];[NSApp run];
}return 0;}
