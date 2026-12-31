// 自己调帆（作者 2026-12-26：“默认自动，玩家点击以后变成手动，帆的全帆半帆还是自动，但是方向玩家可调”）。右上角一个开关，记在 app/options.h，不进存档。
// 玩家只管帆朝哪边。海图上选了去处、由航海士带路的那一程归水手调，到了、接过舵了再还给玩家，从那一刻最好的角度接着来。
// 快慢照原版 d1fd0：帆角本来就是它的一项。原版自己开船只认这一条，57580 是航海士带路，里头没有帆角。我们平时两条取快的，直接换帆角会被 57580 盖住，
// 所以拿 d1fd0 的“这个角 ÷ 自动那个角”去乘平时的数：摆在自动那个角，和自动一个数；靠帆走的时候，摆歪了逐数就是 d1fd0。
// 比值封顶在 1。原版自动那个角不总是最快的：帆转过 42/256 圈三角帆就不算力，侧逆风时少转一点反而快，最多三倍。作者 定的是手动不比自动快，这一段都算吃满。
struct Trim120{
    bool hand=false,live=false;                             // 开关；此刻真归玩家
    float yard=0;                                           // 帆对船头的角度，原版的单位：一圈 256，左右各到 64，和海战的 yard112 同向
    int best=0;                                             // 自动会摆的那个角
    int low=0,high=0;                                       // 从 best 往两头，吃风不少于九成五的有多宽；两头加起来满 128 就是怎么摆都一样
    float first=0;                                          // 出图用：TRIM=1,20 是一接手就歪 20
    float share=1,mix=0;                                    // 吃到自动的几成；mix：罗盘上那张帆从自动的样子过到玩家的手里，走到几成
    static float wrap(float y){return y-128*ceilf((y-64)/128);}      // 差半圈的帆是同一个样子（cfe30），收在 (-64,64]
    float off()const{return wrap(yard-best);}
    static float turn(float y){return -y*float(M_PI)/128;}  // 换成画面里的弧度，和 fore 同向
}trim120;
bool trimming()const{return trim120.hand&&!duel&&!nav.automatic&&!nav.seeing()&&!nav.berthed&&opening97<0;}
void takeTrim(bool hand){trim120.hand=hand;}
void haulTrim(float by){if(trim120.live)trim120.yard=Trim120::wrap(trim120.yard+by);}
// off：算航速用的风差，fair：真的风差，只有荷兰人号两个不一样。under：这个帆角 d1fd0 给多少
template<class F>int trimmed120(int v,int fair,int off,F under){
    auto &t=trim120;t.best=Duel::best112(128+fair,128);const bool on=trimming();if(on&&!t.live)t.yard=Trim120::wrap(t.best+t.first),t.first=0;t.live=on;if(!on){t.share=1;return v;}
    const int home=Duel::best112(128+off,128),top=max(1,under(home));auto part=[&](int by){return min(top,under(int(Trim120::wrap(home+by))));};
    const int got=part(int(lroundf(t.off())));t.share=float(got)/top;
    for(t.low=0;t.low<64&&part(-t.low-1)*20>=top*19;)t.low++;for(t.high=0;t.high+t.low<128&&t.high<64&&part(t.high+1)*20>=top*19;)t.high++;
    return int((long long)v*got/top);
}
void easeTrim(float dt){auto &t=trim120;t.mix=clamp(t.mix+(t.live?dt:-dt)/.35f,0.f,1.f);}
float shownTrim()const{const float m=trim120.mix;return m<=0?fore:fore+remainderf(Trim120::turn(trim120.yard)-fore,float(M_PI))*m*m*(3-2*m);}      // 罗盘上那张帆
// 真帆：摆在最好的角度时和自动一个样，歪多少跟着转多少，到桅索为止；吃不满就瘪下去、抖起来
void bendTrim(float &a,float &b,float &c)const{
    if(!trim120.live)return;const float by=Trim120::turn(trim120.off());auto bend=[&](float &w,float most){most=max(most,fabsf(w));w=clamp(w+by,-most,most);};bend(a,.893f);bend(b,.832f);bend(c,.98f);
}
void slackTrim(Params &v)const{if(!trim120.live)return;const float s=clamp(1.2f*(1-trim120.share),0.f,.9f);v.spill.x+=(1-v.spill.x)*s;v.spill.y+=(1-v.spill.y)*s;v.spill.z+=(1-v.spill.z)*s;}
