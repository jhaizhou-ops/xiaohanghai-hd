#pragma once
// 拖着的船：缆一头在前船船尾，一头在她船头，前船走到哪拽到哪。她自己不会开，也没有谁等她。
// 前船照直走，她自然落在同一条水上；拐弯时会往里抄一点，抄得离岸近了就往前船走过的航迹上靠（那条水一定走得过）。谁挤过来，她往外让。单位同海图。
#include "column.hpp"
namespace passage{
struct Tow{
    Column::Hand h;double rope=0;bool laid=false,loose=false,adrift=false;V was;double wasYaw=0;int to=-1;            // h 只用 at、yaw、rudder、way、half；was：前船上一拍在哪儿；loose：刚打完，还躺在战场上；adrift：从那会儿起，到头一回收到队尾为止；to：拴在几号身上，-1 是旗舰
    static constexpr double End=.9;                                                // 缆拴在船身半长的几成处
    static Hull hull(V at,double yaw,double half){return Column::hull(at,yaw,half);}
    static double slack(double lead,double half){return Column::room(lead,half)-End*(lead+half);}      // 缆多长：和僚舰一样的间距
    static double dry(const Ocean &sea,V at,double yaw,double half){double d=1e9;for(int m=-2;m<=2;m++)d=min(d,sea.distance(at+unit(yaw)*(half*m/2)));return d;}
    static double beside(const Hull &m,const vector<Hull> &all){double g=1e9;for(auto &o:all)if(rel(o.at,m.at).len()<2.4*(o.half+m.half))g=min(g,hullGap(m,o));return g;}
    // 停着的时候摆在前船身后：正后头不行就偏开一点，找离岸够宽、不压着谁的地方
    void lay(const Ocean &sea,V lead,double yaw,double half,const vector<Hull> &all){
        const double L=Column::room(half,h.half);double best=1e18;V at=lead-unit(yaw)*L;double head=yaw;
        for(int i=0;i<25;i++){const double a=(i&1?1:-1)*((i+1)/2)*.13,y=yaw+a*1.5;const V stern=lead-unit(yaw)*(End*half),c=stern-unit(yaw+a)*(L-End*half);
            const double cost=abs(a)+3*max(0.,13-dry(sea,c,y,h.half))+4*max(0.,2.5-beside(hull(c,y,h.half),all));if(cost<best)best=cost,at=c,head=y;}
        adrift=false;h.at=at;h.yaw=head;h.way=h.rudder=0;rope=max(slack(half,h.half),0.);laid=true;was=lead;wasYaw=yaw;
    }
    // 打完一仗她躺在别处：缆先放那么长，再慢慢收
    // 贴着船俘的她，两条还挤在一起：先挪开再拴缆
    void pick(const Ocean &sea,V at,double yaw,V lead,double leadYaw,double half,const vector<Hull> &all){adrift=true;to=-2;h.at=at;h.yaw=yaw;h.way=h.rudder=0;for(double r=0;r<60&&beside(hull(h.at,yaw,h.half),all)<1.5;r+=1.5)for(int k=0;k<24;k++){const V p=at+unit(k*M_PI/12)*r;if(beside(hull(p,yaw,h.half),all)>=1.5&&dry(sea,p,yaw,h.half)>=9.5){h.at=p;break;}}at=h.at;rope=rel(lead-unit(leadYaw)*(End*half),at+unit(yaw)*(End*h.half)).len();laid=true;was=lead;wasYaw=leadYaw;}
    // track：前船身后那条航迹上，她该在的那一处；没有就空。ready：队归拢了，刚打完放长的缆可以收了（那一处要等旗舰走出一条整队长才有，不能等它）
    void drag(const Ocean &sea,V lead,double leadYaw,double half,const vector<Hull> &all,const Column::Mark *track,double dt,double haste,int who=-1,bool ready=false){
        // 刚打完，僚舰还在归队：她在原处躺着，不收缆，前船走远了才带得动；队伍一重排队尾换了人，只放缆，别当成前船跳走了；归拢了一秒最多收六个单位。
        // 以前一秒收二十，前船没动她就被原地拽过去，扫过旁边的船，六局里蹭一局（qa/拖船/归队.cpp）
        // 平常赶路重排也一样（出窄湾打了结），以前只管刚打完的，换了人她就一下跳到新队尾身后，压着别的船
        if(laid&&who!=to&&rel(lead,h.at).len()<400)adrift=true,was=lead,wasYaw=leadYaw,rope=max(slack(half,h.half),rel(lead-unit(leadYaw)*(End*half),h.at+unit(h.yaw)*(End*h.half)).len());
        to=who;ready|=track!=nullptr;if(adrift&&ready&&rope<slack(half,h.half)*1.3)adrift=false;
        if(!laid||rel(lead,was).len()>30+40*haste*dt){lay(sea,lead,leadYaw,half,all);return;}
        const double want=slack(half,h.half),go=rel(lead,was).len()+abs(delta(leadYaw,wasYaw))*half;const int n=max(1,int(ceil(go/2.)));const V from=h.at;const double yaw0=h.yaw;const double t=dt/n;
        for(int i=1;i<=n;i++){
            const double u=double(i)/n;const V a=was+rel(lead,was)*u;const double y=wasYaw+delta(leadYaw,wasYaw)*u;
            if(!adrift)rope=max(want,rope-(4+.35*max(0.,rope-want))*t*max(1.,haste*.5));else if(ready)rope=max(want,rope-min(6.,2+.1*(rope-want))*t*max(1.,haste*.5));
            const V stern=a-unit(y)*(End*half);V bow=h.at+unit(h.yaw)*(End*h.half);const V d=rel(stern,bow);const double l=d.len();
            if(l>rope){bow=stern-d*(rope/l);const V back=rel(h.at,bow);const V c=bow+back*(End*h.half/max(1e-6,back.len()));const V held=h.at;const double cy=rel(bow,c).angle();bool force=l>(adrift?rope+60:want*1.7+30),stuck=false;
                // 硬拽过去要上岸的不拽：落到前船走过的航迹上，那条水一定走得过；航迹还没有，就先斜着绕，落下太远了才重摆到前船身后。要压着谁的，航迹上空着也改落那儿
                if(const bool land=dry(sea,c,cy,h.half)<9.5;force&&adrift&&land)force=false;
                else if(force&&(land||beside(hull(c,cy,h.half),all)<.5)&&track&&dry(sea,track->at,track->yaw,h.half)>=9.5&&(land||beside(hull(track->at,track->yaw,h.half),all)>=.5)){put(sea,all,track->at,track->yaw,true);continue;}
                else if(force&&land){if(l>want*1.7+230){lay(sea,lead,leadYaw,half,all);return;}force=false;stuck=true;}
                put(sea,all,c,cy,force);
                if((adrift||stuck)&&h.at.x==held.x&&h.at.y==held.y){const V go=rel(c,h.at);const double far=min(go.len(),12.);for(double e:{.4,-.4,.8,-.8,1.2,-1.2,1.5,-1.5}){const V q=h.at+unit(go.angle()+e)*far;put(sea,all,q,h.yaw+clamp(delta(rel(stern,q).angle(),h.yaw),-.6*t,.6*t),false);if(h.at.x!=held.x||h.at.y!=held.y)break;}}}      // 直着拽要上岸、要碰人：斜着绕过去
            // 往航迹上靠：平常轻轻地，离岸近了用力
            if(track&&l>=rope*.98){const V off=rel(track->at,h.at);const double q=off.len();if(q<60&&q>.02){const double near=dry(sea,h.at,h.yaw,h.half),pull=(near<20?.9+.25*(20-near):.25)*max(1.,haste*.6);put(sea,all,h.at+off*min(1.,pull*t),h.yaw+delta(track->yaw,h.yaw)*min(1.,.4*pull*t),false);}}
            shove(sea,all,t,haste,1.3*go/n);      // 前船掉了头正冲着她开回来：让得至少和前船一样快，不然当场压上去
        }
        const double all_=max(dt,1e-6);h.way=rel(h.at,from).len()/all_;h.rudder=clamp(delta(h.yaw,yaw0)/all_,-1.,1.);was=lead;wasYaw=leadYaw;
    }
    // 刚打完躺着的时候，旗舰要从这儿过：和挡路的僚舰一样慢慢往旁边让，不碰谁、不靠岸。lane：旗舰接下来要走的一段，头一个是她自己
    void yield(const Ocean &sea,const vector<Hull> &all,const vector<Hull> &lane,double t){
        if(!adrift||lane.empty())return;for(double rest=min(t,1.);rest>1e-9;rest-=1/30.){
            const double dt=min(rest,1/30.);auto off=[&](const Hull &m){double g=1e9,d=1e9;for(auto &o:lane){const double q=rel(o.at,m.at).len();d=min(d,q);if(q<m.half+o.half+4)g=min(g,hullGap(m,o));}return pair{g,d};};
            const Hull me=hull(h.at,h.yaw,h.half);const auto [g0,d0]=off(me);if(g0>=2.5)return;const double w0=dry(sea,h.at,h.yaw,h.half),b0=beside(me,all);double best=min(g0,6.)+.05*min(d0,60.)+1e-6;V to=h.at;double yaw=h.yaw;
            for(int a=-1;a<16;a++)for(int e:{0,1,-1}){const V p=a<0?h.at:h.at+unit(h.yaw+a*M_PI/8)*(5*dt);const double y=h.yaw+e*.22*dt;const Hull m=hull(p,y,h.half);const auto [g,d]=off(m);const double f=min(g,6.)+.05*min(d,60.);
                if(f<=best||dry(sea,p,y,h.half)<min(9.5,w0)||beside(m,all)<min(.6,b0))continue;best=f;to=p;yaw=y;}
            if(to.x==h.at.x&&to.y==h.at.y&&yaw==h.yaw)return;h.at=to;h.yaw=yaw;}
    }
private:
    // 挪到 at：不许比眼下离岸更近，也不许压着谁。force：缆绷得太久了，先跟上再说
    void put(const Ocean &sea,const vector<Hull> &all,V at,double yaw,bool force){
        const Hull m=hull(at,yaw,h.half),k=hull(h.at,h.yaw,h.half);const double w=dry(sea,at,yaw,h.half),g=beside(m,all);
        if(force||((w>=9.5||w>=dry(sea,h.at,h.yaw,h.half)-1e-6)&&(g>=.5||g>=beside(k,all)-1e-6)))h.at=at,h.yaw=yaw;
    }
    void shove(const Ocean &sea,const vector<Hull> &all,double t,double haste,double least){
        const Hull m=hull(h.at,h.yaw,h.half);const double g=beside(m,all);if(g>=1.5)return;double best=g;V to=h.at;const double step=min(1.5-g+.05,max(least,7*max(1.,haste)*t)),w0=dry(sea,h.at,h.yaw,h.half);
        for(int k=0;k<16;k++){const V p=h.at+unit(h.yaw+k*M_PI/8)*step;const double w=dry(sea,p,h.yaw,h.half);if(w<min(9.5,w0))continue;const double q=beside(hull(p,h.yaw,h.half),all);if(q>best)best=q,to=p;}
        h.at=to;
    }
};
}
