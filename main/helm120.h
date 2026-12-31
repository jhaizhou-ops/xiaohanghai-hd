#pragma once
#include <algorithm>
#include <cmath>
// 航行和海战同一个钟、同一副舵、同一股劲（作者 2026-12-24：两种模式都是玩家在开，又是无缝切换的，手感要一样）。
// 原版的一拍在海战里是 1/60 秒，太快；在海图上一天只有 48 拍，太慢。这里定一个真秒走几拍，海战的装填、炮弹、敌船和航行的日历、别家的船都跟着它，
// 所以谁比谁快、一轮装填走多远、一天走几格都还是原版的数。全在 Beats 这一个数：18 拍，15 号风力 4 顺风约 100 米/秒，作者 2026-12-25 定的。
// 战钟是书里的秒：.11 秒一拍，船速、转舵都按它量。
namespace helm120{
constexpr float Beats=18;
inline float brisk(){return .11f*Beats;}                                // 一个真秒，战钟走几秒
// 海图上的船按自然秒走多快，折成战钟的秒：span 是原版一格合几个船身单位（grid102）。船后的水就照这个快慢演（surf86.inc），
// 眼前快几倍，水也快几倍，留在海面上的样子和慢慢走时一样
inline float natural(float span){return .11f*3*48*6/90*.5f/.699f/span;}
// 船边的水演多快：times 是眼前比慢慢走快几倍，way 是慢慢走时的船速。船走不满时水慢一点，好让她推得动、有白浪
inline float churn(float times,float way){return times<=1?times:std::max(1.f,times*sqrtf(std::clamp(way/16.f,.40f,1.f)));}
// 战钟每秒最多转多少。原版一拍直接转过去：小船 12、中船 4、大船 2（一圈 256，dd060）；玩家旗舰再加舵手的本事除以 40（cb780）
inline float swing(int size,int steer){return ((size==0?12:size==1?4:2)+steer/40)*float(M_PI)/(128*.11f);}
// 转头只留一点起转的惯性：off 是还差多少，turn 是眼下转多快
inline float turn(float top,float off,float turn,float beat){return turn+(std::clamp(off/1.2f,-top,top)-turn)*(1-expf(-beat/.6f));}
// ---------- 手上推多少，打多少舵 ----------
// 触屏舵轮、手柄左杆、键盘左右，航行和海战，都走这一段（2026-12-28：三位玩家都说转舵太灵。从前推的是“船头往哪边去”，轻轻往右一碰就是右转九十度，松手还接着转）。
// 船最多转多快是原版的（swing），这里一个数都不碰，只定手上推多少、打几成舵：靠中间 14% 不动，往外由慢到快，推到底才是满舵；松手就回正，只剩船自己的惯性
constexpr float Slack=.14f;
inline float rudder(float push){const float u=std::min(1.f,(fabsf(push)-Slack)/(1-Slack));return u<=0?0:copysignf(u*sqrtf(u),push);}      // 推多少（−1 到 1）→ 打几成舵
// 打几成舵 → 去向该领先船头多少：turn 照“还差多少除以 1.2”定转多快，倒着算回去。top 是眼下最多转多快
inline float lead(float part,float top){return std::clamp(1.2f*part*top*(1+.15f*fabsf(part)),-3.f,3.f);}      // 多出的一成半给推满的：每格去向都晚一格，不多给就到不了满舵
// 手上推满时算多快：小船原版一秒能转三百度，手上从来打不到那么满（海战里去向最多领先船头 1.32，一直如此），航行也照这条封顶。点海面、自动开、点敌船都不经手，不受它管
inline float reins(float top){return std::min(top,1.1f);}
inline float settle(float rate){return fabsf(rate)*.6f/brisk();}      // 松手还会滑多少：照眼下转得多快，顺着惯性停住。rate 是真秒里转多快
// 键盘左右：点一下 5 度；按住 0.2 秒以后才算按住，一秒半里由慢加到满舵
struct Key{
    static constexpr float Tap=.0873f;
    static float part(float held){const float u=std::clamp((held-.2f)/1.3f,0.f,1.f);return u*sqrtf(u);}
    static float ahead(float held,float top){return std::max(Tap,lead(part(held),top));}      // 去向领先船头多少；按着至少有点一下的力度，按得越久转得越多
    static float drop(float held,float rate){return std::max(settle(rate),Tap*std::clamp(1.5f-held,0.f,1.f));}      // 抬手还转多少：点一下正好 5 度，按得久的不比点一下少
};
// 舵轮、左杆。跟随视角里只看往左右推了多远（side，往右为正）；自由视角、停着布阵时镜头不跟船头，照画面指方向，推得少就转得慢
struct Stick{
    float peak=0;
    static constexpr float Shake=.14f,Touch=.35f,Light=.18f;      // Shake：指方向时手抖 8 度以内不改航向；Touch：指方向要推过这么多才认；Light：打舵的推过这么多就算推着
    bool steady(float l,float dt){peak=std::max(l,peak-1.5f*dt);return l>peak-.2f;}      // 杆正弹回去的那一下不认
    static float point(float off,float far,float top){const float most=fabsf(lead(rudder(far),top));return std::clamp(off,-most,most);}      // off：指的方向离船头还差多少
};
// 起步和收船。浪和转舵的阻力只管过渡，稳下来就是 want
struct Thrust{
    float rise=1.49f,fall=.87f,drag=.05f;
    float rate(float way,float want)const{return drag+(want>way?rise*(1.f+.83f*std::max(0.f,1.f-way/3.f)):fall);}
    float step(float way,float want,float beat)const{return way+(want-way)*(1-expf(-beat*rate(way,want)));}
};
}
