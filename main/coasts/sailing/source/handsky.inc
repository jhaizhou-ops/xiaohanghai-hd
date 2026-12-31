// The sky under the hand. `handRing` is where the hand has pulled the weather,
// counted along six skies that follow from one another; `handSeen` trails it, so
// the clouds and the swell slide from one to the next. `handSpin` holds the
// hours still to pass. They run by the display clock: a halted voyage can
// still be given another sky.
bool handVeil=false;double handRing=0,handSeen=0,handSpin=0,handSkyClock=0;float handSkyStep=0;
static constexpr int handSkies[6]={0,3,1,4,2,5};
static int handSkyAt(double r){int k=int(floor(r))%6;return handSkies[k<0?k+6:k];}
void handOpenSky(int weather){gentle=false;if(handVeil)return;handVeil=true;for(int k=0;k<6;k++)if(handSkies[k]==weather)handRing=handSeen=k;}
// 天自己变（skydrift.inc）：从 driftFrom 慢慢过到 driftTo。中途来了风暴、被手一划，就从眼前的天色接着走
static constexpr float DriftSecs=24;int driftFrom=0,driftTo=0;float driftAt=1;
// 自己变出来的多云，浪收到和薄云长涌一样高（起伏 .43）：比风暴平得多，手机上水面也还能照平常天只算一半（过 .44 就不行）。手划出来的照原样
bool gentle=getenv("GENTLE")!=nullptr;
void driftSky(int from,int to){driftFrom=from;driftTo=to;driftAt=0;gentle=true;}
void handTurnSky(){
    double now=CACurrentMediaTime();handSkyStep=float(clamp(now-handSkyClock,0.,.05));handSkyClock=now;
    double go=handSpin*(1-exp(-handSkyStep/.13)),lean=(handRing-handSeen)*(1-exp(-handSkyStep/.16));
    handSpin-=go;hour+=float(go);hour-=24*floorf(hour/24);handSeen+=lean;if(fabs(go)>1e-4||fabs(lean)>1e-4)newSky=true;
    if(fabs(handSpin)<1e-3)handSpin=0;
}
// 玩家推拉远近，放在所有取景之后：带着船队时那一道会把前面的都盖掉。眼睛和船一起按倍数退，船在画面上的位置、看海的俯角都不变。
// 靠着港、开场、自家港，镜头是排好的，慢慢让回去。时间停着也照走，所以按显示的钟算
float free97=0;
#include "loft.inc"
void pullBack97(unsigned frame){
    const bool set=nav.berthed||nav.cameraRig.fixed;free97=frame<=45?!set:clamp(free97+(set?-handSkyStep:handSkyStep)/1.2f,0.f,1.f);
    const float k=passage::FollowCamera::reached(handSkyStep,free97*free97*(3-2*free97)*(1-homeHold()));p.focus*=k;p.distance=p.focus.y;p.eye*=k;p.blastInfo54.w=min(1.f,(1-1/k)/.62f);      // 末一项：退远的是镜头，船前头的雾照没退时算（skylight.inc 的 shipHaze45）
}
