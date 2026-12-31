// 零碎替身：手柄、信号处理、系统放大器、崩溃时报位置
#include "kit.h"
#include "inc/GameController/GameController.h"
#include "inc/Accelerate/Accelerate.h"
#include <complex>
#include <vector>
#include <cmath>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <xinput.h>
#endif
// ---------- 手柄 ----------
@implementation GCControllerElement @end
@implementation GCControllerButtonInput -(float)value{return v;}-(BOOL)isPressed{return v>.25f;}@end @implementation GCControllerAxisInput -(float)value{return v;}@end
@interface GCControllerDirectionPad(){@public GCControllerAxisInput *x,*y;GCControllerButtonInput *b[4];}@end
@implementation GCControllerDirectionPad -(instancetype)init{x=[GCControllerAxisInput new];y=[GCControllerAxisInput new];for(auto &e:b)e=[GCControllerButtonInput new];return self;}-(GCControllerAxisInput*)xAxis{return x;}-(GCControllerAxisInput*)yAxis{return y;}-(GCControllerButtonInput*)up{return b[0];}-(GCControllerButtonInput*)down{return b[1];}-(GCControllerButtonInput*)left{return b[2];}-(GCControllerButtonInput*)right{return b[3];}@end
@interface GCExtendedGamepad(){@public __weak GCController *home;GCControllerButtonInput *b[12];GCControllerDirectionPad *d[3];}@end
@implementation GCExtendedGamepad @synthesize valueChangedHandler;-(instancetype)init{for(auto &e:b)e=[GCControllerButtonInput new];for(auto &e:d)e=[GCControllerDirectionPad new];return self;}-(GCController*)controller{return home;}
#define B(n,i) -(GCControllerButtonInput*)n{return b[i];}
B(buttonA,0)B(buttonB,1)B(buttonX,2)B(buttonY,3)B(leftShoulder,4)B(rightShoulder,5)B(leftTrigger,6)B(rightTrigger,7)B(buttonMenu,8)B(buttonOptions,9)B(leftThumbstickButton,10)B(rightThumbstickButton,11)-(GCControllerDirectionPad*)dpad{return d[0];}-(GCControllerDirectionPad*)leftThumbstick{return d[1];}-(GCControllerDirectionPad*)rightThumbstick{return d[2];}
@end
@interface GCController(){@public GCExtendedGamepad *g;int make;}@end static GCController *pads[4];
#ifdef _WIN32
static DWORD (WINAPI *look)(DWORD,XINPUT_STATE*);
static void watchPads(){                                     // 插着的一秒看 125 回，空口一秒问一回（问空口很费）；变了才上主线程报
 static dispatch_once_t o;dispatch_once(&o,^{HMODULE h=LoadLibraryW(L"xinput1_4.dll");look=h?(decltype(look))GetProcAddress(h,"XInputGetState"):nullptr;if(!look)return;
  [NSThread detachNewThreadWithBlock:^{XINPUT_STATE was[4]{};bool on[4]{};unsigned n=0;for(;;n++)@autoreleasepool{bool any=false;for(int i=0;i<4;i++){if(!on[i]&&n%125)continue;XINPUT_STATE s{};const bool ok=look(i,&s)==ERROR_SUCCESS;any|=ok;
   if(ok!=on[i]){on[i]=ok;dispatch_async(dispatch_get_main_queue(),^{if(ok){GCController *c=[GCController new];c->g=[GCExtendedGamepad new];c->g->home=c;pads[i]=c;[NSNotificationCenter.defaultCenter postNotificationName:GCControllerDidConnectNotification object:c];}else{GCController *c=pads[i];pads[i]=nil;[NSNotificationCenter.defaultCenter postNotificationName:GCControllerDidDisconnectNotification object:c];}});}
   if(!ok||s.dwPacketNumber==was[i].dwPacketNumber)continue;was[i]=s;{extern std::atomic<double> kit_touch;const auto &q=s.Gamepad;auto tilt=[](int v){return abs(v)>9000;};if(q.wButtons||q.bLeftTrigger>60||q.bRightTrigger>60||tilt(q.sThumbLX)||tilt(q.sThumbLY)||tilt(q.sThumbRX)||tilt(q.sThumbRY))kit_touch=CACurrentMediaTime();}      // 摇杆自己抖那一点不算碰
   dispatch_async(dispatch_get_main_queue(),^{GCController *c=pads[i];if(!c)return;GCExtendedGamepad *g=c->g;const auto &p=s.Gamepad;const WORD k=p.wButtons;static const WORD M[12]={XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,0,0,XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB};for(int j=0;j<12;j++)g->b[j]->v=k&M[j]?1:0;g->b[6]->v=p.bLeftTrigger/255.f;g->b[7]->v=p.bRightTrigger/255.f;
    static const WORD D[4]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT};for(int j=0;j<4;j++)g->d[0]->b[j]->v=k&D[j]?1:0;auto a=[](SHORT v){return std::fmax(-1.f,v/32767.f);};g->d[1]->x->v=a(p.sThumbLX);g->d[1]->y->v=a(p.sThumbLY);g->d[2]->x->v=a(p.sThumbRX);g->d[2]->y->v=a(p.sThumbRY);if(g.valueChangedHandler)g.valueChangedHandler(g,nil);});}
   Sleep(any?8:8);}}];});
}
#else
static void watchPads(){}                                    // 安卓的由系统递进来（port/android/java 的 Pad.java），几只手柄合成一只
// make：-1 没有手柄了，0 一般的，1 任天堂，2 索尼。down：前十二位是上面 b[] 的次序，后四位十字键上下左右
extern "C" void pad_state(int make,unsigned down,const float a[6]){GCController *c=pads[0];NSNotificationCenter *n=NSNotificationCenter.defaultCenter;
 if(make<0){if(c){pads[0]=nil;fprintf(stderr,"[手柄] 没有了\n");[n postNotificationName:GCControllerDidDisconnectNotification object:c];}return;}
 if(!c){c=[GCController new];c->g=[GCExtendedGamepad new];c->g->home=c;pads[0]=c;c->make=make;fprintf(stderr,"[手柄] 有了，%s\n",make==1?"任天堂的":make==2?"索尼的":"一般的");[n postNotificationName:GCControllerDidConnectNotification object:c];}
 c->make=make;GCExtendedGamepad *g=c->g;for(int j=0;j<12;j++)g->b[j]->v=down>>j&1?1:0;g->b[6]->v=std::fmax(g->b[6]->v,a[4]);g->b[7]->v=std::fmax(g->b[7]->v,a[5]);for(int j=0;j<4;j++)g->d[0]->b[j]->v=down>>(12+j)&1?1:0;
 g->d[1]->x->v=a[0];g->d[1]->y->v=a[1];g->d[2]->x->v=a[2];g->d[2]->y->v=a[3];if(g.valueChangedHandler)g.valueChangedHandler(g,nil);}
#endif
@implementation GCController @synthesize playerIndex;+(NSArray*)controllers{watchPads();NSMutableArray *a=[NSMutableArray array];for(auto c:pads)if(c)[a addObject:c];return a;}-(GCExtendedGamepad*)extendedGamepad{return g;}-(NSString*)productCategory{return make==1?@"Switch":make==2?@"DualSense":@"Xbox";}-(NSString*)vendorName{return @"Xbox";}@end
// ---------- 信号处理 ----------
typedef std::complex<double> C2;static void fft(std::vector<C2> &a,int dir){const size_t n=a.size();for(size_t i=1,j=0;i<n;i++){size_t b=n>>1;for(;j&b;b>>=1)j^=b;j|=b;if(i<j)std::swap(a[i],a[j]);}for(size_t L=2;L<=n;L<<=1){std::vector<C2> w(L/2);for(size_t k=0;k<L/2;k++)w[k]=std::polar(1.,-dir*2*M_PI*double(k)/double(L));for(size_t i=0;i<n;i+=L)for(size_t k=0;k<L/2;k++){const C2 u=a[i+k],v=a[i+k+L/2]*w[k];a[i+k]=u+v;a[i+k+L/2]=u-v;}}}
extern "C" {
FFTSetupD vDSP_create_fftsetupD(vDSP_Length n,FFTRadix r){return (FFTSetupD)1;}void vDSP_destroy_fftsetupD(FFTSetupD s){}
void vDSP_ctozD(const DSPDoubleComplex *c,vDSP_Stride ic,const DSPDoubleSplitComplex *z,vDSP_Stride iz,vDSP_Length n){for(vDSP_Length i=0;i<n;i++){z->realp[i*iz]=c[i*ic/2].real;z->imagp[i*iz]=c[i*ic/2].imag;}}void vDSP_ztocD(const DSPDoubleSplitComplex *z,vDSP_Stride iz,DSPDoubleComplex *c,vDSP_Stride ic,vDSP_Length n){for(vDSP_Length i=0;i<n;i++){c[i*ic/2].real=z->realp[i*iz];c[i*ic/2].imag=z->imagp[i*iz];}}
// 实数的变换，打包成一半：第 0 格实部是直流、虚部是最高频。正着做比数学上的大一倍，正反各一趟是 2N 倍——和苹果的一样
void vDSP_fft_zripD(FFTSetupD s,const DSPDoubleSplitComplex *c,vDSP_Stride st,vDSP_Length lg,FFTDirection d){
 const size_t N=size_t(1)<<lg,M=N/2;std::vector<C2> z(M);double *R=c->realp,*I=c->imagp;const C2 i1(0,1);auto w=[&](size_t k){return std::polar(1.,-2*M_PI*double(k)/double(N));};
 if(d>0){for(size_t k=0;k<M;k++)z[k]={R[k*st],I[k*st]};fft(z,1);std::vector<C2> o(M);for(size_t k=1;k<M;k++)o[k]=(z[k]+std::conj(z[M-k]))-i1*w(k)*(z[k]-std::conj(z[M-k]));R[0]=2*(z[0].real()+z[0].imag());I[0]=2*(z[0].real()-z[0].imag());for(size_t k=1;k<M;k++){R[k*st]=o[k].real();I[k*st]=o[k].imag();}}
 else{const double dc=R[0],ny=I[0];auto Y=[&](size_t k){return C2(R[k*st],I[k*st]);};z[0]={dc+ny,dc-ny};for(size_t k=1;k<M;k++)z[k]=(Y(k)+std::conj(Y(M-k)))+i1*std::conj(w(k))*(Y(k)-std::conj(Y(M-k)));fft(z,-1);for(size_t k=0;k<M;k++){R[k*st]=z[k].real();I[k*st]=z[k].imag();}}
}
void vDSP_minv(const float *a,vDSP_Stride i,float *o,vDSP_Length n){float v=INFINITY;for(vDSP_Length k=0;k<n;k++)v=std::fmin(v,a[k*i]);*o=v;}void vDSP_maxv(const float *a,vDSP_Stride i,float *o,vDSP_Length n){float v=-INFINITY;for(vDSP_Length k=0;k<n;k++)v=std::fmax(v,a[k*i]);*o=v;}
double erand48(unsigned short *x){uint64_t v=uint64_t(x[2])<<32|uint64_t(x[1])<<16|x[0];v=(v*0x5DEECE66Dull+0xB)&0xffffffffffffull;x[0]=v;x[1]=v>>16;x[2]=v>>32;return double(v)/281474976710656.;}
}
