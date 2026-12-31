#pragma once
// 点哪儿去哪儿：从船到点中的那处水面找一条路，绕开陆地、浅滩和停着的船。近处自己铺一张细格子找，
// 点到天边去的交给 Ocean::plan。单位同海图。找到的折线再由 Rail 磨成能开的曲线。
#include "column.hpp"
#include <atomic>
#include <thread>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
namespace passage{
struct Seek{
    static constexpr int N=161;                                  // 细格子一边多少格
    static constexpr double Off=keel+4;                          // 离岸至少这么远，再近的路加价
    const Ocean &sea;const vector<Hull> &lie;                    // lie：停着的船
    const bool local=false;                                      // 只在细格子里找：全球那份航线不认得船，绕不开自己人时别去算它，一次两百多毫秒
    const double floor=-1e9;                                     // 离岸的底线，见 held
    const vector<Site> &ports=sea.ports;                         // 下面几样和 Ocean 同名，Rail 拿它当一片海用：停船也算岸
    double distance(V p)const{return room(p);}
    bool clear(V a,V b,double margin)const{return open(a,b,margin);}
    double room(V p)const{                                       // 离岸、离停船还有多宽
        double d=sea.distance(p);if(d<floor)return d-3*keel;
        for(auto &h:lie){const V r=rel(p,h.at);if(abs(r.x)+abs(r.y)>90)continue;const double u=clamp(r.dot(h.axis),-h.half,h.half);d=min(d,(r-h.axis*u).len()-h.beam+keel-9);}
        return d;
    }
    // 起点挨着船的时候，离船可以按眼下的近处放宽，离岸不许跟着放宽：岸另守一条底线，两头本来就更近的才让到那么近
    Seek held(V a,V b)const{return {sea,lie,local,min({keel,sea.distance(a),sea.distance(b)})-1e-6};}
    bool open(V a,V b,double margin)const{return Rail::probe(*this,a,a+rel(b,a),margin);}
    // 点在岸上、浅滩上、别人船身上：退到最近一处停得下的水面。太远就算点不着
    bool settle(V &to,V from,double far=190)const{
        if(room(to)>=Off)return true;
        double best=1e18;V pick;for(double r=6;r<=far&&best>1e17;r+=6)for(int i=0,n=max(10,int(r/2.5));i<n;i++){const V q=to+unit(i*2*M_PI/n)*r;if(room(q)<Off)continue;const double c=r+.15*rel(q,from).len();if(c<best)best=c,pick=q;}
        if(best>1e17)return false;to=pick;return true;
    }
    // 空的就是走不通
    vector<V> route(V from,V to)const{
        if(floor<0)return held(from,to).route(from,to);
        if(open(from,to,min(Off,min(room(from),room(to))-.1)))return {to};
        bool tried=false;const V d=rel(to,from),mid=from+d*.5;const double span=max(abs(d.x),abs(d.y));
        for(double side:{span+260,span+700,span+1500}){
            const double c=side/(N-1);if(c>26)break;tried=true;
            vector<float> wide(N*N,1e18f),cost(N*N,1e18f);vector<int> prev(N*N,-1);vector<char> shut(N*N);
            auto at=[&](int i){return mid+V{(i%N-(N-1)/2)*c,(i/N-(N-1)/2)*c};};
            auto broad=[&](int i){float &w=wide[i];if(w>1e17f)w=float(room(at(i)));return w;};      // 走到哪格才问哪格，走不到的不问
            auto cell=[&](V p){const V q=rel(p,mid);return clamp(int(lround(q.y/c))+(N-1)/2,0,N-1)*N+clamp(int(lround(q.x/c))+(N-1)/2,0,N-1);};
            const int goal=cell(to),start=cell(from);using Item=pair<float,int>;priority_queue<Item,vector<Item>,greater<Item>> q;cost[start]=0;q.emplace(0.f,start);
            const float need=float(Off+(c>8?min(8.,c*.35):0));
            while(!q.empty()){
                const int i=q.top().second;q.pop();if(shut[i])continue;shut[i]=1;if(i==goal)break;const int x=i%N,y=i/N;
                for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){
                    if((!u&&!v)||x+u<0||y+v<0||x+u>=N||y+v>=N)continue;const int j=(y+v)*N+x+u;if(shut[j])continue;
                    if(broad(j)<need&&j!=goal&&rel(at(j),from).len()>c*2.5)continue;
                    const float g=cost[i]+float(c*(u&&v?1.41421356:1.)*(1+1.2*max(0.,1-(wide[j]-need)/40.)));
                    if(g<cost[j]){cost[j]=g;prev[j]=i;q.emplace(g+float(rel(at(j),to).len()),j);}
                }
            }
            if(!shut[goal])continue;
            vector<V> raw{to};for(int j=prev[goal];j>=0&&j!=start;j=prev[j])raw.push_back(at(j));reverse(raw.begin(),raw.end());
            vector<V> path;V p=from;                             // 一眼望得过去的就直着去
            for(size_t i=0;i<raw.size();){size_t j=raw.size()-1;while(j>i&&!open(p,raw[j],need-.5))j--;p=raw[j];path.push_back(p);i=j+1;}
            return path;
        }
        return local&&tried?vector<V>{}:sea.plan(from,to);
    }
};
// 点一处就开过去，绕开停船，也绕开自己的船队。磨出来的弯会切角，所以排好以后拿船身沿着它再量一遍；
// 碰得着自己人，就先往左、往右、往前让一截再去：十四种一起试，按次序第一种够宽的，都不够宽就挑离得最开的。哪样都绕不过，就只管岸和停船。
// 不掐表：机器快慢只差等多久，选出来的路都一样。要几十毫秒，别在画面那条线程上叫（goto.inc 在后台、在副本上算）。返回假：过不去
inline bool setOut(Pilot &n,const Column &own,const vector<Hull> &lie,V to,int port=-1){
    auto go=[&](Pilot &q,const vector<Hull> &shun,const V *by){
        const Seek way{q.sea,shun,shun.size()>lie.size()};V at=to;if(port<0&&!way.settle(at,q.pos))return false;if(!by)return q.seek(way,way.route(q.pos,at),port);
        if(way.room(*by)<Seek::Off||!way.held(q.pos,*by).open(q.pos,*by,min(Seek::Off,way.room(q.pos))-.1))return false;auto on=way.route(*by,at);if(on.empty())return false;on.insert(on.begin(),*by);return q.seek(way,on,port);
    };
    auto gap=[&](const Pilot &q){double g=1e9;if(q.rail)for(double u=0;u<min(260.,q.rail->length());u+=5){const auto m=q.rail->at(u);for(auto &h:own.line)g=min(g,hullGap(Column::hull(m.at,m.yaw,13),Column::hull(h.at,h.yaw,h.half)));}return g;};
    // 带着速度转过去的那一段：离岸、离停船、离自己人都够宽才许
    auto smooth=[&](Pilot &q){if(!q.rail)return;const Seek way{q.sea,lie};V at=to;if(port<0&&!way.settle(at,q.pos))return;const auto on=way.route(q.pos,at);const double shore=min(double(keel),q.sea.distance(q.pos)-.1);const Hull was=Column::hull(q.pos,q.course,13);
        q.about(way,on,[&](V p){return way.route(p,at);},[&](V p,double yaw){if(const double d=q.sea.distance(p);d<shore||(own.line.size()&&d<Pilot::Broad))return false;const Hull me=Column::hull(p,yaw,13);for(auto &h:lie)if(rel(h.at,p).len()<60&&hullGap(me,h)<2)return false;for(auto &h:own.line)if(rel(h.at,p).len()<60)if(const Hull o=Column::hull(h.at,h.yaw,h.half);hullGap(me,o)<min(2.,hullGap(was,o)-.8))return false;return true;});};      // 本来就挨着的，别挨得更近就行：船队也在往前走
    vector<Hull> all=lie;own.bulk(all);if(all.size()==lie.size()){if(!go(n,lie,nullptr))return false;smooth(n);return true;}
    const Pilot from=n;vector<V> by;for(double r:{70.,45.})for(double a:{1.1,-1.1,0.,.6,-.6,1.7,-1.7})by.push_back(from.pos+unit(from.course+a)*r);
    struct Try{shared_ptr<Pilot> ship;double gap=-1e9;};vector<Try> tries(by.size()+1);atomic<int> next{1},good{int(tries.size())};
    auto one=[&](int i){auto q=make_shared<Pilot>(from);if(go(*q,all,i?&by[i-1]:nullptr)){tries[i]={q,gap(*q)};if(tries[i].gap>=Column::Free)for(int was=good;i<was&&!good.compare_exchange_weak(was,i););}};
    one(0);if(good){
        auto work=[&]{
#ifdef __APPLE__
            pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED,0);
#endif
            for(int i;(i=next++)<int(tries.size());)if(i<good)one(i);};      // 排在前头的已经有够宽的，后头的不用试
        vector<thread> crew;for(int k=1,m=min(4,int(thread::hardware_concurrency())-2);k<m;k++)crew.emplace_back(work);work();for(auto &t:crew)t.join();
    }
    int pick=good<int(tries.size())?int(good):-1;if(pick<0)for(int i=0;i<int(tries.size());i++)if(tries[i].ship&&(pick<0||tries[i].gap>tries[pick].gap))pick=i;
    if(!(pick<0?go(n,lie,nullptr):n.take(*tries[pick].ship)))return false;smooth(n);return true;
}
}
