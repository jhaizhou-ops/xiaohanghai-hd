// 标题底下的海（作者 2026-12-24 定）：北大西洋中间，一条船自己走、自己调帆，logo 和选单浮在上面（titleboard.inc）。
// 头一次打开游戏先放开场：镜头从船头正面的高空起，慢慢转满一圈，落到贴着水面、斜着往上看的地方；停一停，再往后退，船跟着开过来。以后从落定的地方起。
// opening97 是走了几秒，-1 是不在标题。离开标题这片海就拆，太阳、风、船队都不带进游戏。
double opening97=-1;simd_float4 openingAir97{};            // 云从哪儿起：挑一处没压在船上的
static constexpr double OPENING_DOWN=12.5,OPENING_HOLD=13.5,OPENING_TITLE=14.5;      // 几秒转完落到位；停到几秒，往后退；几秒出 logo
float openingKept97[2]{};bool openingSteer97=false;
static double openingEase97(double x){x=clamp(x,0.,1.);const double a=.28;return x<a?x*x/(2*a*(1-a)):x>1-a?1-(1-x)*(1-x)/(2*a*(1-a)):(x-a/2)/(1-a);}      // 慢慢起、匀着转、慢慢停
simd_float4 openingSea97()const{return {.18f,.52f,0,.3f};}      // 平、风浪、暴风、长涌各占几成
void openAtSea97(double from){
    openingKept97[0]=hour;openingKept97[1]=wind;openingSteer97=customWind;
    nav.reset(18);nav.pos={985*passage::cell,395*passage::cell};nav.lastGap=nav.minimum=nav.sea.distance(nav.pos);nav.nearby=-1;      // 西经 38°，北纬 33°
    begin103();hold103.resize(1);wanted97.clear();
    tradeHeld=customWind=true;wind=-1.65f;windGain=1;hour=15.6f;openingAir97={600,600,600,600};
    nav.course=nav.order=from<7?2.15:2.55;nav.manual();nav.sail=1;nav.speed=4.6;back98=true;opening97=from;openingLook97(0);
    newSky=true;
}
void closeOpening97(){opening97=-1;p.skyFloor=0;hour=openingKept97[0];wind=openingKept97[1];customWind=openingSteer97;nav.reset(18);nav.dock();}
void openingLook97(double dt){
    if(opening97<0)return;if(opening97<7&&opening97+dt>=7)nav.order=nav.course+.4;opening97+=dt;      // 半路转一把舵，帆跟着调
    nav.cameraRig.reset(nav.view=1.25-(2*M_PI+.6)*(1-openingEase97(opening97/OPENING_DOWN)));nav.cameraRig.fixed=true;
}
void openingLens97(){
    gpu_title(opening97>=0);
    if(opening97<0)return;const float size=unit(caravel);const auto mix=[](double a,double b,double k){return float(a+(b-a)*k);};
    const double down=openingEase97(opening97/OPENING_DOWN),back=openingEase97((opening97-OPENING_HOLD)/8);
    // 船落在 logo 底下。比 16:9 宽的屏幕上 logo 更大，船也更大、更靠下
    const double r=stretch()*stretch(),low=.5+.18/r;
    p.horizon=mix(-.5,low,down);p.eye=size*mix(78,6.5,down);p.distance=size*(mix(84,42*r,down)+float(28*r*back));
    p.focus={size*mix(0,-1.5,down),p.distance};p.skyFloor=float(.5+(low-.5)*stretch())+.01f;
}
