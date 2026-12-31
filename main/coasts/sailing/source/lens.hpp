// 镜头升降：一个数 at，0 在船边，1 最高。游戏（loft.inc）和尺子（qa/航行/镜头.cpp、秒账.cpp）用的是这同一份。
#pragma once
#include "pilot.hpp"
struct Lens97{
    static constexpr double Peak=20,Lead=.196;       // 1 倍挂在船边；Peak：快到 1 倍的几倍就升到顶；Lead：倍率最多领先镜头这么一截，合 1.8 倍
    double at=0,v=0,pull=0;
    static double height(double haste,double pace){return passage::clamp(log(std::max(1.,haste/passage::Pilot::gait(0,pace)))/log(Peak),0.,1.);}
    double roof(double pace)const{return passage::Pilot::gait(0,pace)*pow(Peak,at+Lead);}

    // 自己掌舵时船速一会儿一变：推一下舵、贴着岸走、海峡口，都是慢几秒又快起来。镜头待在 level，短短一慢不动；真慢下来了、有事、要停，才稳稳落一回；
    // 落下去以后 Rest 秒里不升，免得刚落又起（内测 某位玩家：“一会儿变一回，看起来非常晕”）
    static constexpr double Keep=9,Patience=18,Long=30,Push=5,Rest=8,Back=.6,Slack=.10;      // Keep：慢了这么久还没跑起来才算真慢。推舵那几秒不算在里头，可连着推、一直没跑起来过了 Patience 也算；按住舵不放 Push 秒就算。跑是跑起来了，可过了 Long 都到不了原来那么快，就降到这阵子到过的最高处。Back：是按着舵落下去的，松手船马上要跑回去，只歇这么一会儿
    double level=0,slow=0,since=0,low=0,best=0,pushed=0,rest=0;bool sinking=false,wheel=false;int gear=-1;double drop=0,quay=0;
    // 真有事：望见敌队、看名胜、收着帆、倒着船、顶着岸、到了港口跟前
    static bool real(const passage::Pilot &n){return n.berthed||n.swing||n.heed||n.wary||n.gazing||n.glimpse||n.sail<=0||n.moored||n.backing>0||n.blocked||n.nearby>=0;}
    static bool halt(const passage::Pilot &n){return n.berthed||n.swing||n.heed||n.wary||n.gazing||n.glimpse||n.sail<=0||n.moored;}      // 少晃时：蹭着岸、倒两步、路过港口都不算
    void step(const passage::Pilot &n,double want,double dt,bool jump=false,bool shut=false){      // want：照眼下的倍率该多高；jump：不过渡，直接摆好；shut：开战、摆好的机位，马上收回船边
        // 升的时候镜头赶在倍率前头：照倍率涨的势头提前走（弹簧本来要落后 2/5.2 秒）；落的时候跟在后头，倍率先慢下来
        const double now=log(std::max(1.,n.haste)),push=dt>0?std::max(0.,(now-pull)/dt)/log(Peak):0;pull=now;
        const double lead=want>0&&want<1?std::min(1.,want+std::min(.25,push*(2/5.2+.1))):want;double w=5.2;
        if(steadyView&&!jump&&!shut){       // 少晃：高低只跟档位走，这一档该多高就稳稳升到多高，不等船跑起来，船一快一慢也不动。换了档、有事才慢慢落一回，过了 Rest 秒再升
            quay=n.nearby>=0&&n.haste<=n.pace*1.5?quay+dt:0;const bool must=halt(n)||quay>2;      // quay：在港口跟前慢下来几秒了
            if(gear!=n.gear)gear=n.gear,drop=1.5;drop=std::max(0.,drop-dt);rest=must?Rest:std::max(0.,rest-dt);
            if(must||drop>0)level=std::min(level,want);else if(rest<=0)level=height(n.ask>0?n.ask:n.sped(passage::clamp(n.gear,0,passage::Pilot::Gears-1)),n.pace);slow=since=low=best=pushed=0;sinking=false;w=level<at?1.4:2.2;
        }else if(jump||shut||n.riding()){level=jump?want:lead;slow=since=low=best=pushed=rest=0;sinking=false;if(lead<at&&n.dipping())w=1.1;}
        else{
            const bool hand=n.calm>0;pushed=n.hard?pushed+dt:0;rest=std::max(0.,rest-dt);
            if(push<=0&&want<level&&level>at)level=std::max(want,at);      // 正升着就慢了：停在当下这么高，别再往上冲
            if(want>=level-Slack)slow=since=low=best=0;else{low+=dt;best=std::max(best,want);if(want>.4*level)slow=since=0;else{since+=dt;if(!hand)slow+=dt;}}
            const bool must=real(n),faster=push>.02;
            if(!must&&!sinking&&low>Long&&!faster&&best<level-Slack)level=best,low=best=0;      // 一小步，不算落
            if(must||pushed>Push||!faster&&(slow>Keep||since>Patience)){if(want<level-.02&&at>want+Slack&&!sinking)sinking=true,wheel=!must&&pushed>Push;level=std::min(level,want);if(!must)w=1.6;}
            else if(level<at)w=1.6;
            if(sinking&&at<level+.03)sinking=false,rest=wheel?Back:Rest;
            if(!sinking&&rest<=0&&want>=level-.02&&lead>level)level=lead;
        }
        if(jump){at=level;v=0;return;}
        const int k=std::max(1,int(ceil(dt*120)));const double h=dt/k;for(int i=0;i<k;i++)v+=h*(w*w*(level-at)-2*w*v),at+=h*v;
        at=passage::clamp(at,0.,1.);
    }
};
