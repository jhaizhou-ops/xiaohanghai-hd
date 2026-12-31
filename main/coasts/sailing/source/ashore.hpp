#pragma once
// 宝物埋在岸里头，小艇从哪一处岸边上去：离埋藏点最近、船又真开得到的那片水，它边上的岸。
#include "pilot.hpp"
namespace passage {
struct Ashore{
    vector<uint8_t> sort=vector<uint8_t>(W*H);                       // 海图每个点：0 没看过 1 通海 2 湖
    static V node(int i){return {(i%W)*cell,(i/W)*cell};}
    // 从海图的点上走，不从格子中间走：窄的海峡只有一个点宽，格子中间已经挨着岸，芬兰湾、里加湾这样的会被看成湖（内测 某位玩家）
    bool wide(const Ocean &o,int from){
        if(sort[from])return sort[from]==1;vector<int> q{from};sort[from]=3;bool big=false;
        for(size_t k=0;k<q.size()&&!big;k++){const V p=node(q[k]);if(q.size()>9000||o.nearSite(p,140)>=0){big=true;break;}
            for(int b=-1;b<2;b++)for(int a=-1;a<2;a++){const int v=q[k]/W+b;if((!a&&!b)||v<0||v>=H)continue;const int i=v*W+wrap(q[k]%W+a);if(sort[i]==2||sort[i]==3)continue;
                if(o.distance(p+V{a*cell,b*cell})<=keel||o.distance(p+V{a*cell/2,b*cell/2})<=keel)continue;if(sort[i]==1){big=true;break;}sort[i]=3;q.push_back(i);}}
        for(int i:q)sort[i]=big?1:2;return big;
    }
    bool open(const Ocean &o,V p){const int x=int(floor(p.x/cell)),y=int(p.y/cell);for(int b=0;b<2;b++)for(int a=0;a<2;a++)if(y+b<H){const int i=(y+b)*W+wrap(x+a);if(o.distance(node(i))>keel&&o.clear(p,p+rel(node(i),p))&&wide(o,i))return true;}return false;}
    // 从埋的地方一圈圈往外找船停得下的水，返回它边上的岸。ring 是离埋的地方多近算到了最近处：两边都有水、远近差不多的，到哪一边都算，所以多给半格
    V landing(const Ocean &o,V grave,double &ring){
        for(double d=0;d<9000;d+=8)for(int n=max(96,int(d*2*M_PI/16)),a=0;a<n;a++){
            V p=grave+unit(a*2*M_PI/n)*d;if(p.y<0||p.y>=H*cell)continue;p.x-=period*floor(p.x/period);if(o.distance(p)<keel+6||!open(o,p))continue;
            ring=d+cell/2;return strand(o,p,grave);}
        ring=0;return grave;
    }
    static V strand(const Ocean &o,V ship,V to){const V q=rel(to,ship);const double far=q.len();for(double s=0;s<far;s+=2){const V e=ship+q*(s/far);if(o.shore(e)<.5)return e;}return to;}      // 从船往那边走，头一处岸
};
}
