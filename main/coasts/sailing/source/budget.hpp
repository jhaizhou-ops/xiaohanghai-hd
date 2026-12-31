#pragma once
#include <atomic>
#include <algorithm>
#include <mutex>
#include <cstdio>
#include "../../../thrift.h"
// 海面画多大：所有机器一律长宽各画四分之三，再放大上屏（作者 2026-12-25 看过六档对照定的：四分之三和原大分不出，三分之二起细缆绳开始断）；字和界面在别的层，不受影响。
// 海战单独一个数：长宽各画 65%（作者 2026-12-25 定，为了手机不烫），苹果、安卓、Windows 都用这一处。
// 电脑上画质分三档（app/display.h 的 LOOK_*）：性能模式就是上面这样；1080P、4K 都从满画布画起，差在画布封顶多大（sea.h 的 canvas）。赶不上照样一步步往小里走，最小走到和性能模式的底一样多的点，所以不会比它慢。
// 还赶不上 60 帧，就再往小里走。海战从 65% 往下走，头两步一样大，所以从第 1 步起算；最低到哪一步和航行一样。
// 只看真误了没有：这一张和上一张隔得比一格久，才算误。不看显卡用了几毫秒、也不看从开画到画完多久：活轻的时候手机会自己把显卡放慢，满 60 帧时那两样也能到十六七毫秒。
// （2026-12-25 查到：先前按“从开画到画完超过 16.6”算误，真机一开局明明满帧就先降一步，机身热了还回不来。）
// 一秒里误了八格就往下走一步；稳住一阵再试着往上走一步，走不稳就退回来，隔更久再试。
struct FrameBudget {
    static constexpr int count=4;
    static constexpr float steps[count]={.75f,.67f,.6f,.53f};     // 每步长宽各缩一成，像素少近两成
    static constexpr float battle=.65f;
    static constexpr int fineCount=9;
    static constexpr float fine[fineCount]={1,.9f,.8f,.71f,.63f,.55f,.45f,.35f,.26f};      // 末一步比 4K 那档的底（.53 的一半）还低，由 share 托住
    // 长宽各画几成。rows：上屏多少行。后两档的底按行数算：画布大了，几成就得更小
    static float share(unsigned step,bool fight,int look=0,double rows=1080,float floor=steps[count-1]){
        if(!fast(look))return std::max(fine[std::min(step,unsigned(fineCount-1))],float(floor*std::min(1.,1080/std::max(rows,1.))));
        return fight?std::min(steps[step],battle):steps[step];
    }
    static constexpr int old=3;static bool fast(int look){return !look||look==old;}      // LOOK_OLD 画多大和性能模式一样，锁三十张，误没误按三十张算
    struct Reach{unsigned from,least;};                       // 头一次从哪一步起、最低到哪一步
    std::atomic<unsigned> stage;
    const int look;const unsigned top,least;const int before;              // top：这片海最大画到哪一步；before：进来以前全程序记着的那一步
    explicit FrameBudget(Reach r,bool fight=false,int w=0):stage(std::max(fight&&fast(w)?1u:0u,std::min(learned(w).load()<0?r.from:unsigned(learned(w).load()),r.least))),look(w),top(fight&&fast(w)?1:0),least(std::max(top,r.least)),before(learned(w).load()){}
    // 每片海各有一份，走到哪一步是全程序共用的：从城里出来不必从头摸。海战没缩过，出来就还是进去以前那一步
    static std::atomic<int>& learned(int w){static std::atomic<int> at[4]{{-1},{-1},{-1},{-1}};return at[w];}      // 四档各记各的
    static std::atomic<bool>& crawling(){static std::atomic<bool> on{getenv("SLOW_SAY")!=nullptr};return on;}      // 性能模式画到最小，还连着五段、每段六十张里有四十张过了 28 毫秒：提一句“老电脑”。SLOW_SAY=1 走查
    void sample(double gpu,unsigned drawn,double gap){        // 显卡用了多久；画的是哪一步；和上一张隔了多久
        if(!(gpu>0))return;std::lock_guard<std::mutex> hold(lock);
        if(drawn!=stage.load(std::memory_order_relaxed))return;     // 换步之前交出去的那几格不算
        // 显卡自己很快、只是等别的，画小了也没用
        const bool late=look==old?gap>40&&gpu>22:gap>20&&gpu>11;
        since++;missed+=late;heavy+=gap>28&&gpu>20;if(++seen<60)return;
        const unsigned bad=missed;crawls=!look&&drawn>=least&&heavy>=40?crawls+1:0;if(crawls>=5)crawling()=true;seen=missed=heavy=0;
        if(bad>=8&&drawn<least){if(trying)rest=std::min(rest*2,14400u);move(drawn+1);return;}
        if(Thrift::own()&&!look&&drawn>=least){stuck=bad>=4?stuck+1:0;if(stuck>=3&&!Thrift::on().exchange(true))fprintf(stderr,"[省] 画到最小还赶不上，船和小船换省的模型\n");}
        if(bad>1)since=0;
        if(trying&&since>1800){trying=false;rest=900;}
        if(drawn>top&&since>=rest){move(drawn-1);trying=true;}
    }
private:
    std::mutex lock;unsigned stuck=0,heavy=0,crawls=0,seen=0,missed=0,since=0,rest=900;bool trying=false;      // 都按格数：900 是十五秒
    void move(unsigned to){stage.store(to,std::memory_order_relaxed);learned(look)=top&&to==top?std::min(before,int(to)):int(to);since=0;trying=false;}
};
