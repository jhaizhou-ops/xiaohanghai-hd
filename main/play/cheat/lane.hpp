// 到岸页那条红线走哪儿（某位玩家 提的：别从陆地上直穿）：照航行同一份海图找一条海上的路，通了的运河也走。只为画线，不给船开：
// 船自己的 Ocean::plan 每一步都量岸，远路要一秒多，等不起；这里只认格子是不是海，近岸贵一些，几十毫秒。找不到就空着，画的那头照旧画直线
#pragma once
#include "../../coasts/sailing/source/pilot.hpp"
namespace passage {
// 从 from 到 to 的一串点，单位是海图格；x 从 to 往回接着数，过了海图接缝不跳
// 只要海图那张表：它整个程序共用一份、不会收走，别的线程上也能用
inline vector<V> seaLane(const Table<Pair> field,V from,V to){
    auto depth=[&](int x,int y){return y<1||y>=H-1?-9.f:float(field[y*W+wrap(x)].d);};
    auto wet=[&](V p){int bx=-1,by=0;double best=1e9;const int cx=int(lround(p.x/cell)),cy=int(lround(p.y/cell));for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++)if(depth(cx+i,cy+j)>0){const double r=hypot(cx+i-p.x/cell,cy+j-p.y/cell);if(r<best)best=r,bx=wrap(cx+i),by=cy+j;}return bx<0?-1:by*W+bx;};
    const int a=wet(from),b=wet(to);if(a<0||b<0)return {};
    // 从 to 往 from 找，找到以后顺着 back 走就是从 from 出发的次序。一步直 10 斜 14，近岸贵；桶按总价轮着用
    struct Free{void operator()(void *p)const{free(p);}};std::unique_ptr<uint32_t,Free> g((uint32_t*)calloc(W*H,4));std::unique_ptr<uint8_t,Free> back((uint8_t*)calloc(W*H,1));if(!g||!back)return {};
    const int ax=a%W,ay=a/W;auto ahead=[&](int x,int y){int dx=abs(x-ax);dx=min(dx,W-dx);const int dy=abs(y-ay);return 10*max(dx,dy)+4*min(dx,dy);};
    static constexpr int Ring=64;vector<int> bin[Ring];int left=1,f=ahead(b%W,b/W);g.get()[b]=1;bin[f%Ring].push_back(b);bool found=false;
    for(;left&&!found;f++)for(auto &q=bin[f%Ring];!q.empty()&&!found;){
        const int c=q.back();q.pop_back();left--;const int x=c%W,y=c/W;const uint32_t at=g.get()[c];if(int(at-1)+ahead(x,y)!=f)continue;if(c==a){found=true;break;}
        for(int k=0;k<9;k++){const int i=k%3-1,j=k/3-1;if(!i&&!j)continue;const float d=depth(x+i,y+j);if(d<=0||(i&&j&&depth(x+i,y)<=0&&depth(x,y+j)<=0))continue;
            const int m=(y+j)*W+wrap(x+i),step=i&&j?(d<1?28:d<3?20:d<7?16:14):(d<1?20:d<3?14:d<7?11:10);const uint32_t to_=at+step;if(g.get()[m]&&g.get()[m]<=to_)continue;g.get()[m]=to_;back.get()[m]=uint8_t(9-k);bin[(int(to_-1)+ahead(x+i,y+j))%Ring].push_back(m);left++;}}
    if(!found)return {};
    vector<V> raw;{int x=ax,y=ay;raw.push_back({double(x),double(y)});while(y*W+wrap(x)!=b){const int k=back.get()[y*W+wrap(x)]-1;x+=k%3-1;y+=k/3-1;raw.push_back({double(x),double(y)});}}
    // 拉直：两点之间一路是水、又不比原来更贴岸，就直着走。来回各拉一遍
    auto open=[&](V p,V q,double least){const double l=hypot(q.x-p.x,q.y-p.y);for(double t=.25;t<l;t+=.25)if(depth(int(lround(p.x+(q.x-p.x)*t/l)),int(lround(p.y+(q.y-p.y)*t/l)))<least)return false;return true;};
    for(int turn=0;turn<2;turn++){vector<V> out{raw[0]};for(size_t i=0;i+1<raw.size();){size_t j=i+1;double low=9;for(size_t k=i+1,miss=0;k<raw.size()&&miss<24;k++){low=min(low,double(depth(int(lround(raw[k].x)),int(lround(raw[k].y)))));if(open(raw[i],raw[k],min(5.,max(.01,low*.7))))j=k,miss=0;else miss++;}out.push_back(raw[j]);i=j;}raw=out;reverse(raw.begin(),raw.end());}
    raw.front().x+=from.x/cell-ax-W*round((from.x/cell-ax)/W);raw.front().y=from.y/cell;{V &e=raw.back();const double w=e.x;e.x=to.x/cell+W*round((w-to.x/cell)/W);e.y=to.y/cell;}
    // 拐角抹圆：角两边各让出一段，中间一条弧；抹到岸上就少让一点
    vector<V> way{raw[0]};for(size_t i=1;i+1<raw.size();i++){const V p=raw[i-1],c=raw[i],q=raw[i+1];const double l=hypot(c.x-p.x,c.y-p.y),r=hypot(q.x-c.x,q.y-c.y);double cut=min({l*.5,r*.5,64.});vector<V> arc;
        for(int t=0;t<7;t++,cut*=.5){const V s{c.x+(p.x-c.x)*cut/l,c.y+(p.y-c.y)*cut/l},e{c.x+(q.x-c.x)*cut/r,c.y+(q.y-c.y)*cut/r};arc.clear();bool dry=false;for(int k=0;k<=8;k++){const double u=k/8.,v=1-u;const V z{s.x*v*v+2*c.x*u*v+e.x*u*u,s.y*v*v+2*c.y*u*v+e.y*u*u};arc.push_back(z);dry|=!open(arc[k?k-1:0],z,.01);}dry|=!open(e,{(e.x+q.x)/2,(e.y+q.y)/2},.01);if(!dry)break;arc={c};}
        way.insert(way.end(),arc.begin(),arc.end());}
    way.push_back(raw.back());const double turn=W*round((way.back().x-to.x/cell)/W);for(auto &p:way)p.x-=turn;return way;
}
}
