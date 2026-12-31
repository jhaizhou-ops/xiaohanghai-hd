// 少晃（作者 2026-12-30，内测 某位玩家 说头晕）：航行、海战、标题页同一个数。开关记在 app/options.h 的 OPTION_STEADY，读写在 sea.h 的 steadyWant、steadySet
// 地平线和眼睛本来就不跟着浪动（qa/航行/晃.py 量的）。让人晕的是：视角一秒转四五十度、镜头随船速升降、开炮挨炮时抖、船身在脚底下大幅点头摇摆。开了以后：
// 不是玩家转的（自动航行、起锚、进出港、镜头自己去看什么），视角一秒四度上下，差远了放到十二度，船头偏在八度以内不跟（pace）；
// 玩家自己打舵，视角像拴着一根阻尼刚好的弹簧跟在船后：起得缓、收得缓，不过头，松手两三秒就回到船后（haul）。一律四度的话船早拐过去了，镜头还看着侧面，舵没法打；
// 船身的点头、摇摆画面上只剩 Rock 成，随浪起落、浪和白沫照旧；海战不收，人要看准炮口
#pragma once
#include <algorithm>
#include <cmath>
inline bool steadyView=false;
struct Steady{
    static inline double Quick=1.6,Lead=.5;      // 弹簧多紧（松手后大约 4/Quick 秒回到船后）；船头正转多快，镜头先跟几成
    static constexpr double deg=3.14159265358979/180,Slack=8*deg,Push=7*deg,Most=110*deg,Swing=40*deg;static constexpr float Rock=.4f;      // Push：转速一秒最多加这么多
    static double pace(double off){const double far=std::abs(off),k=std::clamp((far-50*deg)/(90*deg),0.,1.),top=deg*(4+8*k*k*(3-2*k));return far<=Slack?0:std::clamp((far-Slack)*.6,0.,top)*(off<0?-1:1);}      // 差这么多，这会儿该转多快
    static double haul(double off,double speed,double turning){const double top=std::max(2.1*std::abs(turning),Swing);return std::clamp(2*Quick*(std::clamp(Quick/2*off+Lead*turning,-top,top)-speed),-Most,Most);}      // 一秒里转速该加多少，最多 Most，不比没开时猛；船没在转、镜头自己落后的，最快 Swing，不一把甩回来。turning：船头正转多快
    struct Hand{bool on=false;void step(bool mine,double idle,double off,double speed,double far=9){if(mine&&(idle<.1||std::abs(off)>far))on=true;else if(!mine||(idle>.6&&std::abs(off)<2*deg&&std::abs(speed)<2*deg))on=false;}};      // 玩家正打着舵，或者松了手、镜头还没跟到船后。mine：舵归玩家管；idle：手离开几秒；far：没人碰舵，船贴着岸自己拐出去这么多也算
};
