#pragma once
#include "../../../steady.hpp"
#include <future>
#include <thread>
#include "sites.h"
#include "../../../play/landmark/ground.h"
#include "../../../helm120.h"
#include "../../../play/landmark/views.h"
#include <fstream>
#include <memory>
#include <map>
#include <set>
#include <mutex>
#include <filesystem>
#include <cstdint>
#include <sstream>
#include <vector>
#include <array>
#include <algorithm>
#include <queue>
#include <unordered_map>
#include <cmath>
#include <stdexcept>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <chrono>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "leeway.hpp"
#include <atomic>
#ifndef SEA_EACH
#define SEA_EACH      // 一个程序里同时开好几条船的尺子（qa/拖船/归队.cpp）写成 thread_local：下面几样按“只有一条旗舰”记，几局共用会互相串
#endif
namespace passage {
using namespace std;
constexpr int W=2500,H=1250;
constexpr double cell=96,period=W*cell,rad=M_PI/180, keel=14;
struct V{
    double x=0,y=0;
    V operator+(V v)const{return {x+v.x,y+v.y};}
    V operator-(V v)const{return {x-v.x,y-v.y};}
    V operator*(double d)const{return {x*d,y*d};}
    double len()const{return hypot(x,y);}
    double dot(V p)const{return x*p.x+y*p.y;}
    double angle()const{return atan2(y,x);}
};
inline V unit(double t){return {cos(t),sin(t)};}
inline V rel(V a,V b){return {remainder(a.x-b.x,period),a.y-b.y};}
inline double delta(double a,double b){return remainder(a-b,2*M_PI);}
inline int wrap(int x){return (x%W+W)%W;}
inline double smooth(double a,double b,double v){v=clamp((v-a)/(b-a),0.,1.);return v*v*(3-2*v);}
struct Site{
    string id,name,kind,verified;
    V town,road; double phi;
    V local(V pos) const {V q=rel(pos,road);return {q.dot(unit(phi)),104+q.dot(unit(phi-M_PI/2))};}
};
// 海图的底表非有不可。读不出来歇 0.2 秒再读，一共三回，规矩和素材箱一样（pack/pack.h）。三回都不成：游戏里交给 lost 去跟玩家说、退，不再回来；单独编的尺子没有它，照旧抛。feign 是走查装作读不出
inline void (*lost)(const char*)=nullptr;inline int (*feign)(const char*)=nullptr;
template<class F>void firm(const string& file,F read){
    const string at="assets/"+file;for(int go=1;;go++){
        errno=0;if(!(feign&&feign(at.c_str()))&&read(at)){if(go>1)fprintf(stderr,"[读盘] 第 %d 回读出来了：%s\n",go,at.c_str());return;}
        fprintf(stderr,"%s[读盘] 第 %d 回没读出来：%s，海图底表，错误 %d\n",go<3?"":"[RED] ",go,at.c_str(),errno);
        if(go==3){if(lost)lost(at.c_str());throw runtime_error("bad atlas "+file);}this_thread::sleep_for(chrono::milliseconds(200));}
}
template<class T>vector<T> readTable(string file,size_t count){
    vector<T> b(count);firm(file,[&](const string& at){ifstream f(at,ios::binary|ios::ate);if(!f||size_t(f.tellg())!=count*sizeof(T))return false;f.seekg(0);return bool(f.read((char*)b.data(),count*sizeof(T)));});return b;
}
// 读好就不再改的大表，全程序一份：航行、海战、单挑舷外各有一片海，看的是同一张海图
// 直接指着文件，不抄进内存：系统不把它算在程序头上
template<class T>struct Table{const T *at=nullptr;size_t n=0;const T& operator[](size_t i)const{return at[i];}const T *data()const{return at;}size_t size()const{return n;}const T *begin()const{return at;}const T *end()const{return at+n;}};
template<class T>Table<T> chartTable(const string& file,size_t count,void (*mend)(T*)=nullptr){
    static auto &gate=*new mutex;static auto &all=*new map<string,Table<T>>;lock_guard<mutex> l(gate);
    auto &t=all[file];if(t.at)return t;
    void *p=MAP_FAILED;firm(file,[&](const string& at){const int f=open(at.c_str(),O_RDONLY);struct stat s;p=f<0||fstat(f,&s)||size_t(s.st_size)!=count*sizeof(T)?MAP_FAILED:mmap(nullptr,s.st_size,mend?PROT_READ|PROT_WRITE:PROT_READ,MAP_PRIVATE,f,0);if(f>=0)close(f);return p!=MAP_FAILED;});
    if(mend)mend(static_cast<T*>(p));madvise(p,count*sizeof(T),MADV_WILLNEED);return t={static_cast<const T*>(p),count};
}
struct Pair{_Float16 d,h;};
// 开峡（straits.py）：world.bin 冻在资源包里，有几处窄海峡是断的。映射进来以后把那几格的离岸远近换掉，was 是原来的；系统只给写到的那几页另留一份
struct Cut{uint32_t cell;_Float16 d,was;};
inline vector<Cut> cuts(const char *name="straits.bin"){
    vector<Cut> c;firm(name,[&](const string& at){ifstream f(at,ios::binary|ios::ate);const auto n=f?size_t(f.tellg()):0;if(!n||n%sizeof(Cut))return false;c.resize(n/sizeof(Cut));f.seekg(0);return f.read((char*)c.data(),n)&&none_of(c.begin(),c.end(),[](auto &q){return q.cell>=W*H;});});return c;
}
// 花钱挖的两条运河（harbours/canals.tsv）：挖通了把那几格换成水，读到没挖通的档再换回去。位 0 苏伊士 1 巴拿马
constexpr int Canals=2;constexpr const char *CanalFile[Canals]={"canal7.bin","canal8.bin"};
inline const vector<Cut>& canal(int k){static const vector<Cut> all[Canals]={cuts(CanalFile[0]),cuts(CanalFile[1])};return all[k];}
struct Ocean{
    vector<Site> ports;
    const Table<Pair> field=chartTable<Pair>("world.bin",W*H,[](Pair *at){for(auto &c:cuts())at[c.cell].d=c.d;});
    static inline int dug=0;                                         // 眼下通着哪几条。海图全程序共用一份，开合也是
    void dig(int mask)const{                                         // 只许在读档、落成那一下叫：别的线程正排着路，看到的是一格新一格旧，排出来的路下一回还要重核
        for(int k=0;k<Canals;k++)if((mask^dug)>>k&1)for(auto &c:canal(k))const_cast<Pair&>(field[c.cell]).d=mask>>k&1?c.d:c.was;
        dug=mask;
    }
    Table<Pair> detail;
    // 立在水里的炮台，海图上没有，船照样得绕开。按石脚的外接方框算（17 种外形最大 23.8×18.7，统一取整）。
    // 位置一开始就排好，以后只改 up：没开港、没成镇的地方还没有炮台
    struct Wall{V at,out;bool up=false;};
    static constexpr double wallHalf=24,wallDeep=19;
    vector<Wall> walls;vector<vector<int>> wallBuckets;
    void wall(vector<Wall> all){
        if(walls.size()==all.size()){for(size_t i=0;i<all.size();i++)walls[i].up=all[i].up;return;}
        wallBuckets.assign(buckets.size(),{});walls=std::move(all);
        for(size_t i=0;i<walls.size();i++)near(walls[i].at,300,[&](size_t b){wallBuckets[b].push_back(int(i));});
    }
    // 圈里的每一格
    template<class F>static void near(V u,int reach,F tell){
        for(int wrap=-1;wrap<=1;wrap++){
            const double x=u.x+wrap*period;
            for(int j=max(0,int((u.y-reach)/bucketWidth));j<=min(H*int(cell)/bucketWidth,int((u.y+reach)/bucketWidth));j++)
            for(int k=max(0,int(floor((x-reach)/bucketWidth)));k<=min(cols-1,int(floor((x+reach)/bucketWidth)));k++)tell(size_t(j*cols+k));
        }
    }
    vector<int> pilot;
    // Bucket indices cover the patch plus its bilinear footprint. This
    // lookup is also used by the inner loop of every water path query.
    static constexpr int bucketWidth=768,cols=int(period)/bucketWidth+1;
    vector<vector<int>> buckets=vector<vector<int>>(cols*(H*int(cell)/bucketWidth+1));
    vector<unsigned char> graph=readTable<unsigned char>("itineraries.bin",86*86*28);

    // Empty for an unbuilt, outdated or incomplete cache. Never rely on it
    // to determine permission, port order or manual collision.
    vector<vector<V>> direct;
    vector<double> lengths;
    double legDistance(int origin,int to)const{
        if(direct.empty()||origin<0||origin>=86||to<0||to>=86)return -1.;
        return lengths[origin*86+to];
    }
    // 航线表是照哪一份海图烘的：认内容，不认文件时刻（玩家那边资源包和 app 各解各的，时刻是乱的）。两张大表只抽 64 处
    uint64_t stamp()const{
        uint64_t h=14695981039346656037ull;auto eat=[&](const void *p,size_t n){for(size_t i=0;i<n;i++)h=(h^static_cast<const uint8_t*>(p)[i])*1099511628211ull;};
        for(auto file:{"ports.tsv","patches.ids","edges.tsv","itineraries.bin","straits.bin"}){ifstream f(string("assets/")+file,ios::binary);const string s{istreambuf_iterator<char>(f),{}};eat(s.data(),s.size());}
        for(auto *t:{&field,&detail})for(size_t k=0;k<64;k++)eat(&(*t)[(t->n-1)*k/63],sizeof(Pair));
        return h;
    }
    void loadTracks(){
        ifstream in("assets/direct.bin",ios::binary);uint64_t mark;if(!in.read((char*)&mark,sizeof mark)||mark!=stamp())return;
        vector<vector<V>> table(86*86);
        for(int j=0;j<336;j++){
            uint32_t h[3];if(!in.read((char*)h,sizeof(h)))return;
            unsigned a=h[0],b=h[1],n=h[2];
            if(a>=86||b>=86||!n||n>4096||itinerary(a,b)!=vector<int>{int(b)})return;
            auto& path=table[a*86+b];if(!path.empty())return;
            path.resize(n);if(!in.read((char*)path.data(),n*sizeof(V)))return;
            for(V v:path)if(!(v.x>=0&&v.y>=0&&v.x<period&&v.y<cell*(H-1)))return;
            if(rel(path.back(),ports[b].road).len()>.01)return;
        }
        if(in.peek()!=EOF)return;
        lengths.assign(86*86,-1.);
        for(int k=0;k<86*86;k++)if(!table[k].empty()){
            V a=ports[k/86].road;
            double total=0.;
            for(V v:table[k]){total+=rel(v,a).len();a=v;}
            lengths[k]=total;
        }
        direct.swap(table);
    }
    vector<V> track(V start,int origin,int destination)const{
        if(!direct.empty() && origin>=0&&origin<86&&destination>=0&&destination<86){
            const auto& saved=direct[origin*86+destination];
            if(!saved.empty()){
                double offset=rel(start,ports[origin].road).len();
                if(offset<.0001||(offset<3.81&&clear(start,saved.front(),keel+1)))return saved;
            }
        }
        return plan(start,ports[destination].road);
    }
    Ocean(){
        ifstream f("assets/ports.tsv");Site p;
        while(f>>p.id>>p.name>>p.kind>>p.town.x>>p.town.y>>p.road.x>>p.road.y>>p.phi>>p.verified){
            p.phi*=rad;p.road=p.road*cell;p.town=p.town*cell;ports.push_back(p);
        }
        if(ports.size()!=CHART_SITES)throw runtime_error("missing ports");
        ifstream index("assets/patches.ids");int key;
        while(index>>key){
            if(key<0||key>=int(ports.size())||find(pilot.begin(),pilot.end(),key)!=pilot.end())throw runtime_error("invalid port index");
            near(ports[key].road,254,[&](size_t b){buckets[b].push_back(int(pilot.size()));});
            pilot.push_back(key);
        }
        if(pilot.empty())throw runtime_error("missing harbour registry");
        detail=chartTable<Pair>("patches.bin",pilot.size()*65536);
        if(ifstream f("assets/leeway.bin",ios::binary|ios::ate);f){       // 没有它就全照海图拦
            const size_t size=f.tellg();uint32_t n=0;f.seekg(0);f.read((char*)&n,4);if(size!=4+n*size_t(4+Leeway::M*Leeway::M))firm("leeway.bin",[](auto&){return false;});
            const uint8_t *at=chartTable<uint8_t>("leeway.bin",size).data();lee={reinterpret_cast<const uint32_t*>(at+4),at+4+size_t(n)*4,n};
        }
        loadTracks();
    }
    static double bilinear(const Pair* f,int stride,int x,int x1,int y,double tx,double ty,bool second){
        auto sample=[&](int i,int j){return double(second?f[j*stride+i].h:f[j*stride+i].d);};
        return (1-ty)*((1-tx)*sample(x,y)+tx*sample(x1,y))+ty*((1-tx)*sample(x,y+1)+tx*sample(x1,y+1));
    }
    // 这一格挨着那几块礁石：深海里选路平时不查障碍，它们四周两格要查。漏了的话线从礁石上穿过去，拉直时才发现，整条作废，报“航道不通”
    static bool rocky(int x,int y){static constexpr double at[ISLETS][3]={ISLET_LIST};for(auto &r:at)if(fabs(x-r[0])<3&&fabs(y-r[1])<3)return true;return false;}
    // 名胜里立在海中的礁石：海图上没有，离它多远在这儿补。多远都算：原先出了四格的框就不提，冰圈半径 132，最快档一头冲到跟前才收船
    static double islets(V q,double d){static constexpr double at[ISLETS][3]={ISLET_LIST};for(auto &r:at){const double y=q.y-r[1]*cell,near=d+r[2];if(near<=0||fabs(y)>=near)continue;const double x=remainder(q.x-r[0]*cell,period);if(x*x+y*y<near*near)d=hypot(x,y)-r[2];}return d;}
    // 空值（nan）跟谁比都不成立，能混过下面的越界判断；它转成整数在苹果芯片上得 0，在 Intel 上得负的二十一亿，当下标就停机。一律当陆地：走不过去
    static bool real(V q){return isfinite(q.x)&&isfinite(q.y);}
    // 通了的运河，两边的石堤（canal.py：内壁离正中 38 米，外脚 60 米，两头各让出 16 米）。海图一格 96 米，记不下这道堤；一侧临海的那截不拦着，船会斜穿过去
    static double embankment(V q){
        static constexpr float at[CANALS][4]={CANAL_LIST};double d=1e9;
        for(int i=0;i<CANALS;i++)if(dug>>i&1){const V v=rel(q,{at[i][0]*cell,at[i][1]*cell});const bool down=at[i][3]>.5f;const double al=abs(down?v.y:v.x),ac=abs(down?v.x:v.y);if(al>900||ac>400)continue;
            const double x=al-(at[i][2]*cell-16),y=abs(ac-49)-11;d=min(d,hypot(max(0.,x),max(0.,y))+min(0.,max(x,y)));}
        return d;
    }
    // 近岸放开的水（leeway.hpp）。照航线自动走不认它，路线、耗时都不变；自己掌舵、别家的船、敌船、海怪、海战一直认它（hand）。
    // 她真越过了旧线，跟前 Ford 这么大一圈就连自动那套也认：僚舰跟得进来，从里头点海面、起航找得着路出去。ford 是记着的那一处（0 没有），海图全程序共用一份，它也是
    Leeway lee;
    // 旗舰走远了，后头的僚舰、拖着的船可能还在那圈水里：换下来的几处先留着（fords），等队尾也过去了再收。最快档一冲就是上千步，收早了她们脚下当场成了陆地，动不了，再被硬拽上岸。tail：队尾落在旗舰后头多远，column.hpp 的 drive 每拍报
    static constexpr double Ford=700;static inline SEA_EACH atomic<uint64_t> ford{0};static inline SEA_EACH array<atomic<uint64_t>,6> fords{};static inline SEA_EACH atomic<float> tail{0};
    static bool forded(V q){for(const uint64_t k:{ford.load(memory_order_relaxed),fords[0].load(memory_order_relaxed),fords[1].load(memory_order_relaxed),fords[2].load(memory_order_relaxed),fords[3].load(memory_order_relaxed),fords[4].load(memory_order_relaxed),fords[5].load(memory_order_relaxed)})if(k&&rel(q,spot(k)).len()<Ford)return true;return false;}
    static uint64_t spot(V p){return uint64_t(uint32_t(lround(p.x))+1)<<32|uint32_t(lround(p.y));}
    static V spot(uint64_t k){return {double(uint32_t(k>>32))-1,double(uint32_t(k))};}
    void wade(V p)const{                                            // 船在 p：每一步报一声，读档摆船之前也报
        const double behind=tail.load(memory_order_relaxed);for(auto &f:fords)if(const uint64_t o=f;o&&rel(p,spot(o)).len()>Ford+behind+200)f=0;
        const auto keep=[&](uint64_t o){if(!o||behind<Ford/2)return;auto *to=&fords[0];double far=-1;for(auto &f:fords){const uint64_t at=f;if(!at){to=&f;break;}if(const double l=rel(p,spot(at)).len();l>far)far=l,to=&f;}*to=o;};      // 队伍挨着旗舰的用不着
        const uint64_t k=ford;const double off=k?rel(p,spot(k)).len():1e9;if(off<Ford/2)return;
        if(real(p)&&p.y>=0)if(const double d=shore(p);d<keel-.05&&lee.read(p.x,p.y,W)>max(d+.5,keel-3)){keep(k);ford=spot(p);return;}
        if(k&&off>1.6*Ford)keep(k),ford=0;
    }
    // 船队里有比旗舰长的，过弯时她的船头船尾甩得更出去：近岸那圈水按最长的那条少放一点。column.hpp 的 drive 每拍报
    static inline SEA_EACH atomic<float> girth{0};static float swells(double half){const double k=max(0.,half-13);return float(k*4/13+k*(half+13)/80);}
    // 离画出来的岸、露头的礁石有多远，拿船身去问的。海图上旧线以外也有礁石、岸角伸出来，只管船心就会扎进去。没存的格子跟前没有东西
    double drawn(V q)const{
        if(!real(q)||q.y<0)return -12;if(q.x<0||q.x>=period)q.x-=floor(q.x/period)*period;
        return lee.n&&lee.cell(uint32_t(q.y/cell)*W+uint32_t(q.x/cell)%W)?lee.read(q.x,q.y,W):99;
    }
    // 岸有多远，近岸那圈水也算，不算炮台、石堤。hand：不管 ford，一律算上
    double coast(V q,bool hand=false)const{
        double d=shore(q);if(d<40&&real(q)&&q.y>=0){if(hand||forded(q))d=max(d,lee.read(q.x,q.y,W)-girth.load(memory_order_relaxed));}
        return d;
    }
    // 离走不过去的地方多远：岸，加上炮台、运河的石堤。问陆地在哪儿用 shore。hand：自己掌舵，近岸那圈水也算
    double distance(V q,bool hand=false)const{
        if(!real(q))return -cell;
        if(q.x<0||q.x>=period)q.x-=floor(q.x/period)*period;
        double d=islets(q,coast(q,hand));if(dug)d=min(d,embankment(q));if(walls.empty()||q.y<0||q.y>=cell*(H-1))return d;
        for(int i:wallBuckets[int(q.y/bucketWidth)*cols+int(q.x/bucketWidth)]){
            const Wall &w=walls[i];const V r=rel(q,w.at);const double most=d+31;if(!w.up||r.dot(r)>=most*most)continue;      // 31 比方框的半对角长：离墙一定比离岸远
            const double x=abs(r.x*w.out.y-r.y*w.out.x)-wallHalf,y=abs(r.dot(w.out))-wallDeep;
            d=min(d,hypot(max(0.,x),max(0.,y))+min(0.,max(x,y)));
        }
        return d;
    }
    // 船不许摆在岸上：脚下水不够，就从近到远找最近一处够宽的海面。运河没通的档、小账丢了的档，船都可能存在陆地上
    V afloat(V at,double room=keel+6)const{
        if(distance(at)>=room)return at;
        for(double r=6;r<6000;r+=r<900?6:24)for(int a=0;a<(r<900?24:72);a++){const V q=at+unit(a*2*M_PI/(r<900?24:72))*r;if(distance(q)>room)return q;}
        return at;
    }
    double shore(V q,bool solid=true) const {
        if(!real(q))return -cell;
        if(q.y<0||q.y>=cell*(H-1))return -cell;
        if(q.x<0||q.x>=period)q.x-=floor(q.x/period)*period;
        auto& hits=buckets[int(q.y/bucketWidth)*cols+int(q.x/bucketWidth)];
        for(int i:hits){
            V v=rel(q,ports[pilot[i]].road);
            if(abs(v.x)>=253||abs(v.y)>=253)continue;
            v=v*.5+V{128,128};int x=int(v.x),y=int(v.y);
            return bilinear(detail.data()+i*65536,256,x,x+1,y,v.x-x,v.y-y,solid);
        }
        q=q*(1/cell);
        if(q.y<0||q.y>=H-1)return -cell;
        int x=floor(q.x),y=int(q.y);
        return cell*bilinear(field.data(),W,wrap(x),wrap(x+1),y,q.x-x,q.y-y,false);
    }
    const Ocean& held(V,V)const{return *this;}                       // 和 Seek 同名：没有停船，不用分开守
    bool clear(V a,V b,double margin=keel,bool hand=false)const{
        V d=rel(b,a);int n=max(1,int(ceil(d.len()/3.)));
        for(int i=0;i<=n;i++)if(distance(a+d*(double(i)/n),hand)<margin)return false;
        return true;
    }
    int nearSite(V p,double limit,const array<bool,CHART_SITES> *shut=nullptr)const{
        int index=-1;
        for(int i=0;i<int(ports.size());i++){
            if(shut&&(*shut)[i])continue;
            double d=rel(ports[i].road,p).len();
            if(d<limit){limit=d;index=i;}
        }
        return index;
    }
    vector<int> itinerary(int from,int to)const{
        vector<int> out;
        if(from<0||from>=86||to<0||to>=86||from==to)return out;
        int k=(from*86+to)*28;
        for(int j=0;j<28&&graph[k+j]!=255;j++)out.push_back(graph[k+j]);
        return out;
    }
    static void tidy(){unique_ptr<Desk> d;lock_guard g(Pad::lock());d=move(Pad::spare());}                   // 用完把 37 MB 草稿还回去
    // Weighted A* on the connected ocean. Every link is certified against
    // the continuous shoreline. Only smooth when the entire chord is clear.
    struct Desk{vector<float> cost;vector<int> prev,seen;int seq=0;};
    // 草稿全程序共用：要用时借一张，用完放回去，闲着的只留一张。别按线程各留：海图那边丢给系统的后台线程算，每回换一条，一条留 37 MB，
    // iPhone 给的地址本来就紧，2026-12-28 有玩家开了四十分钟就要不到了。要不到时 bad_alloc 由 plan 接住，当没找到航路
    struct Pad{
        unique_ptr<Desk> d;
        static unique_ptr<Desk> &spare(){static unique_ptr<Desk> idle;return idle;}static mutex &lock(){static mutex m;return m;}
        Pad(){{lock_guard g(lock());d=move(spare());}if(!d){d=make_unique<Desk>();d->cost.resize(W*H);d->prev.resize(W*H);d->seen.resize(W*H);}}
        ~Pad(){lock_guard g(lock());if(d)spare()=move(d);}
    };
    // 从 start 往外漫：附近每座港沿着水走有多远，够不着的是 1e18。漫到 reach 为止；一座能停的（fit）都没碰上就接着漫，碰上头一座再多漫一半。漫一回管所有的港，几十毫秒
    template<class F>vector<double> around(V start,double reach,F fit,double more=1.5)const{
        unique_ptr<Pad> pad;try{pad=make_unique<Pad>();}catch(const bad_alloc&){fprintf(stderr,"[RED] 量远近要不到草稿\n");return vector<double>(ports.size(),1e18);}Desk &D=*pad->d;vector<float> &cost=D.cost;vector<int> &seen=D.seen;const int seq=++D.seq;vector<double> out(ports.size(),1e18);unordered_map<int,vector<int>> at;for(int i=0;i<int(ports.size());i++)at[int(lround(ports[i].road.y/cell))*W+wrap(lround(ports[i].road.x/cell))].push_back(i);
        auto coord=[](int i){return V{double(i%W)*cell,double(i/W)*cell};};using Item=pair<float,int>;priority_queue<Item,vector<Item>,greater<Item>> open;bool met=false;
        auto push=[&](int id,double g){if(seen[id]==-seq||(seen[id]==seq&&cost[id]<=g))return;seen[id]=seq;cost[id]=g;open.emplace(g,id);};
        const int sx=lround(start.x/cell),sy=lround(start.y/cell);
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){const int y=sy+dy;if(y<1||y>=H-1)continue;const int id=y*W+wrap(sx+dx);if(distance(coord(id))>=keel+3&&clear(start,coord(id),keel-.01))push(id,rel(coord(id),start).len());}
        while(!open.empty()){
            const int id=open.top().second;const double g=open.top().first;open.pop();if(seen[id]==-seq)continue;if(met&&g>reach)break;
            seen[id]=-seq;if(auto i=at.find(id);i!=at.end()){for(int k:i->second){out[k]=.95*g;if(!met&&fit(k))met=true,reach=max(reach,more*g);}}      // 沿格子走比真开的长一点
            const int x=id%W,y=id/W;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
                if((!i&&!j)||y+j<1||y+j>=H-1)continue;const int b=(y+j)*W+wrap(x+i);const double to=g+cell*(i*j?1.41421356f:1.f);if(seen[b]==-seq||(seen[b]==seq&&cost[b]<=to))continue;
                if(!(field[id].d>3.6&&field[b].d>3.6)&&(distance(coord(b))<keel+3||!clear(coord(id),coord(b),keel+3)))continue;push(b,to);}
        }
        return out;
    }
    // 从近岸放开的那圈水里出去：弯弯绕绕的，粗格子一个都望不见。八步一格漫到最近一处海图上也够宽的水面
    vector<V> outlet(V start)const{
        constexpr int M=121,mid=M/2;constexpr double c=8;vector<int> prev(M*M,-1);vector<int> q{mid*M+mid};prev[q[0]]=q[0];auto at=[&](int i){return start+V{(i%M-mid)*c,(i/M-mid)*c};};
        for(size_t k=0;k<q.size();k++){const int i=q[k],x=i%M,y=i/M;const V p=at(i);
            if(k&&shore(p)>=keel+6&&distance(p)>=keel+6){vector<V> raw;for(int j=i;j!=q[0];j=prev[j])raw.push_back(at(j));reverse(raw.begin(),raw.end());vector<V> path;V from=start;
                for(size_t n=0;n<raw.size();){size_t j=raw.size()-1;while(j>n&&!clear(from,raw[j],keel+1))j--;path.push_back(from=raw[j]);n=j+1;}return path;}
            for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){const int m=i+v*M+u;if((!u&&!v)||x+u<0||y+v<0||x+u>=M||y+v>=M||prev[m]>=0||distance(at(m))<(k<9?keel-.01:keel+1.5))continue;prev[m]=i;q.push_back(m);}}
        return {};
    }
    vector<V> plan(V start,V target)const{try{
        auto way=search(start,target);if(way.size()||shore(start)>=keel)return way;
        const auto out=outlet(start);if(out.empty()||(way=search(out.back(),target)).empty())return way;
        way.insert(way.begin(),out.begin(),out.end());
        return way;
    }catch(const bad_alloc&){fprintf(stderr,"[RED] 找航路要不到草稿\n");return {};}}
    vector<V> search(V start,V target)const{
        const Pad pad;Desk &D=*pad.d;vector<float> &cost=D.cost;vector<int> &prev=D.prev,&seen=D.seen;int &seq=D.seq;
        int endY=lround(target.y/cell),endX=wrap(lround(target.x/cell)),end=endY*W+endX;
        ++seq;
        auto coord=[](int i){return V{double(i%W)*cell,double(i/W)*cell};};
        using Item=pair<float,int>;priority_queue<Item,vector<Item>,greater<Item>> open;
        auto push=[&](int id,int parent,double g){
            if(seen[id]==seq&&cost[id]<=g)return;
            if(seen[id]==-seq)return;
            seen[id]=seq;cost[id]=g;prev[id]=parent;
            open.emplace(g+1.11*rel(target,coord(id)).len(),id);
        };
        int sx=lround(start.x/cell),sy=lround(start.y/cell);
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
            int y=sy+dy;if(y<1||y>=H-1)continue;
            int id=y*W+wrap(sx+dx);
            if(distance(coord(id))>=keel+3&&clear(start,coord(id),keel-.01))
                push(id,-1,rel(coord(id),start).len());
        }
        while(!open.empty()){
            int id=open.top().second;open.pop();if(seen[id]==-seq)continue;
            if(id==end)break;
            seen[id]=-seq;
            int x=id%W,y=id/W;
            for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
                if((!i&&!j)||y+j<1||y+j>=H-1)continue;
                int b=(y+j)*W+wrap(x+i);
                if(seen[b]==-seq)continue;
                float inc=cell*(i*j?1.41421356f:1.f);
                if(seen[b]==seq&&cost[b]<=cost[id]+inc)continue;
                // Deep ocean diagonal travel cannot reach a coastal patch.
                bool deep=field[id].d>3.6 && field[b].d>3.6 && !rocky(wrap(x+i),y+j);
                double room=deep?400.:distance(coord(b));
                if(!deep && (room<keel+3||!clear(coord(id),coord(b),keel+3)))continue;
                push(b,id,cost[id]+inc*(1.+.43*max(0.,1-room/151.)));
            }
        }
        if(seen[end]!=seq)return {};
        vector<V> raw{target};
        for(int j=prev[end];j>=0;j=prev[j])raw.push_back(coord(j));
        reverse(raw.begin(),raw.end());
        vector<V> path;
        for(int i=0;i<(int)raw.size();){
            int j=min(int(raw.size())-1,i+18);
            while(j>i && !clear(start,raw[j],22))--j;
            if(!clear(start,raw[j],keel-.01))return {};
            start=raw[j];path.push_back(start);i=j+1;
        }
        return path;
    }
};
#include "compass.hpp"
#include "rail.hpp"
struct Pilot{
    FollowCamera cameraRig;
    static constexpr double Aside=-.36,Beside=-.48;      // 僚舰落在画面左下，右下是罗盘。往浮标开的时候多让一点，单船也让：浮标正在船头前头，不让就一路藏在帆后面
    // haste 是倍率：船走的路、日历、别家的船一起乘它。开阔水面上的底子是 pace，和海战同一个钟（helm120.h）；靠着港、前头是岸，自己落回 1。
    // 亲自掌舵时转舵、起步也跟着这个钟，到底子为止；骑着航迹走时，弯上转多快仍按真实的秒。
    // 倍速只有一个开关，三档，界面上直接写几倍（作者 2026-12-27：“改成具体的倍速吧，咱不造词了用户看不懂”）。自己掌舵、点海面、海图选城、去名胜都认它，换走法、进出港都不变；玩家没动过它的时候，头一回在海图上起航替他拨到第二档。
    // gait 是每一档总共多少倍。1 倍是底子的 3 倍，约 15 秒一天，满帆一秒五个半船身（作者 2026-12-30：“1 倍速就按现在 3 倍的快慢走”）；第二档再快两倍，约 5 秒一天；第三档 235，追平原版一天 0.8 秒，镜头跟着升到高处（loft.inc）。
    // 底子 pace 不动，随船大小从 3.9 到 9：海战是这个钟，前头有岸、有港、有船队，慢下来也落到它。倍数一律拿新的 1 倍（cruise）当 1 来写
    static constexpr int Gears=3;static constexpr double Quick=12,Most=235;      // 235：一天 0.8 秒，和原版一样快（一天是钟上的 90，钟走得是船的一半）
    static double gait(int g,double base){return g<1?max(Quick,3*base):g==1?3*max(Quick,3*base):Most;}
    double cruise()const{return gait(0,pace);}
    int gear=0;double ask=0;                       // ask：出片、量尺子时直接给总倍数，盖过档位
    // 船队里有一条装着大鹫像（0 号船首像），照航线自动走时快进那一档再快一倍，不超过 Most。原版自动航行的面板上因此多一个“高速移动”，海上一帧走两格（d5ce0、cdc60）；并进倍速那一个开关，平常的 1 倍不动，最快档本来就到顶
    bool eagle=false;double sped(int g)const{const double k=gait(g,pace);return eagle&&automatic&&g>0?min(2*k,max(k,Most)):k;}
    double top()const{const double most=ask>0?ask:easy()?pace:sped(clamp(gear,0,Gears-1));return max(pace,loading||lull>0||chased||gazing||glimpse?min(most,cruise()):most);}
    // 赶着路，打舵、点海面都不落回平常快慢，前头真有岸才收（内测 某位玩家：自己开船忽快忽慢）。被人找上门当场收住（calm，还剩几秒）；船员喊了话，慢一慢让人看一眼，不理就接着赶（lull，还剩几秒）
    static constexpr double Hand=.8;double calm=0,lull=0;
    bool easy()const{return calm>0;}
    double brake()const{return easy()?4.2:lull>0?2.6:0;}
    bool loading=false;                            // 前头那座港的贴图还没装好（stream.inc），最多 1 倍
    // 赶路的时候，转头、起步、收船都快放 Spry 倍；港里也不另外压着，由弯道、靠泊、眼前的水面来管（作者 2026-12-27：“这种莫名其妙的限速要优化掉”）。1 倍还是真实的秒，慢慢进出港。
    // 一天走几格不变：走得快，日历一样快
    static constexpr double Spry=2;double spry()const{return top()>pace+.01?max(Spry,haste/pace/6):1;}      // 升到高处以后弯道也按比例放开：从上面看下来，船头转得快一点不晃眼，镜头另外慢慢转（compass.hpp 的 aloft）
    // 照航迹走（自动航行、点海面）时弯上放开几倍：船头每秒最多转 Helm×brisk，1 倍 40 度、中间档 60 度、最快档 79 度，升降快慢也乘它。是个定数，不跟着眼下的倍率走：
    // 原来跟着倍率，倍率一掉弯就收得更紧，本来减一成就过得去的缓弯会一路掉到底再爬回来。自己掌舵的还用 spry
    double brisk()const{const double most=ask>0?ask:sped(clamp(gear,0,Gears-1));return easy()||most<=pace+.01?1:nimble(most);}
    static double nimble(double most){return most<30?3:most<100?4.5:6;}
    bool chased=false;                             // 正叫人追着：最多照 1 倍走，来得及打舵；两边一个钟，谁快谁慢不受影响
    bool heed=false,wary=false;                    // heed：眼前有事（望见敌队、岸上有古迹、说着话……），先按平常走，过了自己升回去，画面那边每帧报来；wary：望得见的那支船队是敌对的
    static constexpr double Tempo=.5;              // 倍率是 1 时，船走一秒，航程的钟走半秒：一天三分钟。船照原版的脚程一天走几格
    double pace=3.9,beat=.5;                       // beat：倍率是 1 时，一个真秒战钟走几秒
    // 赶着路打满舵，倍率落回平常，转头的上限也跟着放开：放开是平着抬上去的，不是一下子（lid，一直抬到这条船自己的上限）。Open：落到底子的几倍开始抬；Loosen、Late：抬多快，落到一倍半以后快一点，转得快的船抬得急。数是照着推满一把总共转几度和原来差不多配出来的，底子从 3.9 到 9 都算上
    static constexpr double Loosen=1.8,Late=2,Open=2.5;double lid=9;
    bool fast()const{return (ask>0?ask:sped(clamp(gear,0,Gears-1)))>pace+.01;}      // 选的是快进的档，不管眼下落没落下来
    helm120::Thrust thrust;float swiftest=.45f,reins=.45f;    // 这条船的劲头、战钟里最多转多快，每格由 sea_step 报来
    double backing=0, rudderRate=0, gather=0, haste=1;
    enum Curb{Free,Bend,Mates,Berthing,Leaving,Heed,Watch,Loading,Lens,Rising,Falling,Muster,Turning};Curb curb=Free;      // 这一刻是谁压着快慢：只给走查记账，不拿来开船
    double leash=1e9;                                             // 后头跟着的船还在弯里：地上最多走这么快
    bool gazing=false,glimpse=false;                              // gazing：正抬眼看一处名胜；glimpse：岸上有古迹、海豚这类难得一见的在跟前。都只落到 1 倍，看完再赶路
    double guard=1e9;                                             // 亲自掌舵时前头横着自家的船：地上最多走这么快
    int cramp=0;                                                 // 船头再往这边转就扫着自家的船：1 左 2 右；4 前 8 后，再走半步就碰上
    bool cramped()const{return (rudderRate>0&&cramp&1)||(rudderRate<0&&cramp&2);}
    bool mustering=false;                                         // 僚舰还没归队：慢着走，不赶路
    // 自动航行时船骑在 rail 上，run 是走到了哪儿。aside 是被浪、被鲸推开的那一点，自己化掉。
    shared_ptr<const Rail> rail;double run=0;size_t hint=0,leg=0;
    V aside;
    // Travel through an intermediate anchorage as a single manoeuvre.
    // Keep track of the furthest progress so a bend back toward the
    // harbour does not trigger acceleration and braking a second time.
    double departureRun=0;
    bool passing()const{return automatic && plannedLegs>int(legs.size()) && miles-departureRun<112.;}
    // After the initial berth survey, the chart is immutable. An instrument
    // snapshot only copies pilot state and shares this chart.
    std::shared_ptr<Ocean> atlas=std::make_shared<Ocean>();
    Ocean& sea=*atlas;
    V pos;double course=0,order=0,view=0,speed=0,sail=.91,time=0,miles=0,lastGap=0;
    int last=11,goal=-1,via=-1,nearby=-1,active=-1,turns=0,arrivals=0;
    bool bound=false;V mark;int harbour=-1;                      // 正往点中的那处水面去；harbour：点的是哪座港，到了就靠上去
    bool automatic=false,berthed=false,blocked=false,skipper=true,surveyor=true,openRoutes=true;
    vector<int> legs;vector<V> path;size_t wp=0;
    array<bool,CHART_SITES> discovered{};
    array<bool,CHART_SITES> shut{};      // 还没开港的城。原版海上当它不存在（cc6d0、db470）：靠不了、不算发现、海图上没有。只由账本改（towns103）
    int spy=32;                          // 了望看得多远，原版单位（dac30），由账本填
    array<bool,97> big=[]{array<bool,97> a;a.fill(true);return a;}();array<signed char,97> home=[]{array<signed char,97> a;a.fill(-1);return a;}();      // 大港；在哪片海（0–6），-1 不知道。都由账本填，单跑海面时当大港认
    bool unseen(int i)const{if(i>=97&&i==hearth)return false;return shut[i]||(!discovered[i]&&(i>=97||!big[i]));}      // 海图上不画、不列、点不着：没开港的城，没发现的小港（原版 105970，大港没到过也认得）、补给站
    array<bool,86> rights{};
    // 发现过的名胜、盖着的奇观（marks.h 的次序）海图上有记号，能当目的地：照“点哪儿去哪儿”那套走，不按城一段段走，也不看份额，只要舰长、测量员都在
    array<bool,MARKN> charted{};array<signed char,97> ruin{};int crewGate=0;      // ruin：城里看过第几处遗迹＋1；crewGate：缺谁
    bool pinned=false;V pin{};                                    // 图上随手点的一处当方位标：只指方向，自己开过去，水上陆上都行
    int landmark=-1,came=-1;double reckon=0;                      // 正往哪处去（半路打舵也记着，好续航）；刚到了哪处；起航时算的路程
    static V markAt(int k){return {MARKS[k].x*cell,MARKS[k].y*cell};}
    static V viewAt(int k){V p=markAt(k)+V{double(VIEWS[k][0]),double(VIEWS[k][1])};p.x-=floor(p.x/period)*period;return p;}
    bool seeing()const{return bound&&landmark>=0;}
    // 海图上选城的门槛照原版，由规则内核判断（link.h 的 core_routes）。没有内核的时候（单跑海面、录片用 DEST 指定去处）按核过的航路放行
    bool books=false;                                         // 接着内核：能不能走只听它的，它还没答上来就先不让走。退回自己那张航线表是不看份额的（内测 某位玩家）
    bool ruled=false;int gateFrom=-1;array<signed char,97> gate{};vector<vector<int>> lane;
    bool known(int from)const{return ruled&&from==gateFrom&&lane.size()==97;}
    // 自家的大本营：第几站，没有是 -1。编号在 97 往后，gate、lane 这些 97 格的表里没有它，绝不能拿它当下标，走自己的一条路（内测 某位玩家）：
    // 回去，从船这儿直接排一条水路，不借港，也就不看份额；从那儿去别的城，从附近自家有份额的港接上原版的航线，那座城和沿途照旧要有份额。舰长、测量员照旧都要
    int hearth=-1;array<bool,97> ours{};                       // ours：哪些城有自家份额，由账本填
    bool homing(int to)const{return hearth>=97&&(to==hearth||last==hearth);}
    bool mapped()const{return chartered&&chartered->way.size()==97&&chartered->last==last&&chartered->hearth==hearth&&rel(chartered->at,pos).len()<(strayed()?.5:3)*cell;}      // 后台那一份还是不是这会儿的。靠着港起航前会在港里重摆一回，挪个几十步也还算
    int verdict(int to)const{if(berthed&&to==last)return 1;
        if(homing(to)){
            if(to!=hearth&&(to<0||to>96))return 1;
            if(!books)return route(to).empty()?1:0;
            if(!ruled||!mapped()||(to==hearth&&!chartered->homed))return 4;
            return crewGate?crewGate:(to==hearth?chartered->homeward.empty():chartered->way[to].empty())?1:0;
        }
        if(books&&to>=0&&to<97&&(!known(last)||(strayed()&&!surveyed())))return 4;return !known(last)?authorized(stops(to))?0:1:to<0||to>96?1:gate[to];}
    // 从上一座停过的港去 to，依次停哪几座；回刚离开的那座就是它自己
    vector<int> stops(int to)const{if(hearth>=97&&to==hearth&&to!=last)return {to};if(to==last)return berthed?vector<int>{}:vector<int>{last};return known(last)&&to>=0&&to<97&&!gate[to]?lane[to]:sea.itinerary(last,to);}
    // 船在海上，去哪儿该从船这儿算起。只照 stops 走，人自己开出来老远再点自动航行，会先折回上一座港再绕一圈
    // （内测 某位玩家：船在亚丁跟前去亚丁，排出来 412 格，直接开 9 格）。所以离开那座港六格以外就量一遍附近的港（around），
    // 从哪座港接上原版的名单总路最短就走哪座；stops 那条也算在里头比。刚出港的、还靠着的照旧
    bool strayed()const{return !berthed&&rel(pos,sea.ports[last].road).len()>=6*cell;}
    static constexpr double Hop=130*cell;                      // 原版一程九成在这以内
    static constexpr int Entries=4;                            // 最近的几座港拿来接。四座和八座总路只差千分之二，海图少等一半（960 趟，qa/航行/远近.cpp）
    struct Entry{int port;vector<vector<int>> lane;};          // 从这座港去各处依次停哪几座，空的是去不了
    struct Nearby{                                              // homeward：从这儿回大本营的整条水路，homed 是排过了；way：后台都算好的，去每一座依次停哪几座
        V at;int last=-1,hearth=-1;bool homed=false;vector<V> homeward;vector<double> hop;vector<Entry> in;vector<vector<int>> way;mutable map<int,double> first;};      // first：老名单头一座在远处时，漫过去有多远
    shared_ptr<const Nearby> chartered;                        // 海图摊开时问过内核的那一份（controls.inc 的 askRoutes）：沿途份额够不够、运河通没通，都是它说了算
    shared_ptr<Nearby> survey()const{
        auto w=make_shared<Nearby>();w->at=pos;w->last=last;w->hearth=hearth;const bool out=hearth>=97&&last==hearth;if(!out&&!strayed()){w->hop.assign(sea.ports.size(),1e18);return w;}      // 没走远的照名单走，只有回大本营那条要另排
        bool any=false;for(int i=0;i<86&&known(last);i++)any|=!gate[i];const auto fit=[&](int i){return i<86&&!shut[i]&&(out?!books||ours[i]:!any||!gate[i]);};
        w->hop=sea.around(pos,Hop,fit);vector<int> near;for(int i=0;i<86;i++)if(w->hop[i]<1e17&&fit(i))near.push_back(i);      // 停不了的港、村庄不拿来接
        sort(near.begin(),near.end(),[&](int a,int b){return w->hop[a]<w->hop[b];});if(near.size()>Entries)near.resize(Entries);
        for(int k:near){Entry e{k,vector<vector<int>>(97)};for(int to=0;to<86;to++){auto way=sea.itinerary(k,to);bool ok=true;for(int i:way)ok&=!any||!gate[i];if(ok)e.lane[to]=move(way);}w->in.push_back(move(e));}
        return w;
    }
    bool surveyed()const{return chartered&&chartered->way.size()==97&&chartered->last==last&&rel(chartered->at,pos).len()<.5*cell;}
    vector<int> route(int to,shared_ptr<const Nearby> w=nullptr)const{
        if(hearth>=97&&last==hearth&&to!=hearth){              // 从大本营出发：附近的港、沿原版航线去得了的，挑总路最短的
            if(to<0||to>=97||shut[to])return {};if(!w){if(mapped())return chartered->way[to];w=survey();}
            vector<int> all;double best=1e17;if((!books||ours[to])&&w->hop[to]<best)best=w->hop[to],all={to};
            for(auto &e:w->in)if(e.port!=to&&e.lane[to].size()){double d=w->hop[e.port];int at=e.port;for(int k:e.lane[to]){const double leg=sea.legDistance(at,k);d+=leg>0?leg:1.1*rel(sea.ports[at].road,sea.ports[k].road).len();at=k;}if(d<best){best=d;all={e.port};all.insert(all.end(),e.lane[to].begin(),e.lane[to].end());}}
            return all;
        }
        auto all=stops(to);if(all.empty()||!strayed()||to<0||to>=97)return all;if(!w){if(surveyed())return chartered->way[to];w=survey();}
        auto rest=[&](int at,const vector<int> &way,size_t from){double d=0;for(size_t k=from;k<way.size();at=way[k++]){const double leg=sea.legDistance(at,way[k]);d+=leg>0?leg:1.1*rel(sea.ports[at].road,sea.ports[way[k]].road).len();}return d;};
        const auto old=all;double best=1e17;if(w->hop[to]<best)best=w->hop[to],all={to};
        for(auto &e:w->in)if(e.port!=to&&e.lane[to].size()&&w->hop[e.port]<best)if(const double d=w->hop[e.port]+rest(e.port,e.lane[to],0);d<best){best=d;all={e.port};all.insert(all.end(),e.lane[to].begin(),e.lane[to].end());}
        const int one=old[0];const double after=rest(one,old,1);double d=w->hop[one];if(auto k=w->first.find(one);k!=w->first.end())d=k->second;
        if(d>1e17&&rel(sea.ports[one].road,pos).len()+after<best){      // 老名单头一座不在附近，直线又还划算：再漫远一点，把老名单会用到的头一座一起量出来，只漫这一回
            set<int> want;for(int i=0;i<97;i++)if(const auto way=stops(i);way.size())want.insert(way[0]);
            const auto far=sea.around(pos,0,[&](int k){want.erase(k);return want.empty();},1.);for(int k=0;k<97;k++)w->first[k]=min(far[k],1e17);d=w->first[one];
        }
        if(d+after>=best)return all;if(auto k=w->first.find(to);k!=w->first.end()&&k->second<=d+after)return {to};      // 老名单最短，可半路就经过要去的港：别开过头再折回来（锡兰南边去南特，会先到哥本哈根）
        return old;
    }
    bool authorized(const vector<int>& nodes) const{
        if(nodes.size()&&hearth>=97&&(nodes.back()==hearth||last==hearth))return !crewGate;
        if(known(last))return !nodes.empty()&&nodes.back()<97&&!gate[nodes.back()];
        if(nodes.empty()||!openRoutes||!skipper||!surveyor||last>=86||!rights[last])return false;
        for(int id:nodes)if(id>=86||!rights[id])return false;
        return true;
    }
    double minimum=1e9;
    double departureMiles=0;
    int plannedLegs=0;
    double sailed()const{return miles-departureMiles;}
    // Sails in sight, for the instruments and for the pace of the route.
    int foes=0,mates=0;bool hunting=false;double sight=1e9;array<V,9> foeAt{};
    string notice;
    Pilot(int start=11){
        rights.fill(true);
        if(auto list=getenv("ROUTE_RIGHTS")){
            rights.fill(false);stringstream ss(list);string id;
            while(getline(ss,id,','))if(!id.empty()){int i=atoi(id.c_str());if(i>=0&&i<86)rights[i]=true;}
        }
        reset(start);
    }
    void reset(int start){
        deeds++;
        last=clamp(start,0,CHART_SITES-1);pos=sea.ports[last].road;
        discovered.fill(false);discovered[last]=true;view=sea.ports[last].phi;course=order=view+M_PI;
        rail.reset();run=0;hint=leg=0;aside={};gather=0;haste=1;backing=rudderRate=0;departureRun=0;swing=false;then=0;plannedLegs=0;departureMiles=0;time=miles=speed=0;sail=.91;lastGap=sea.distance(pos);notice.clear();arrivals=turns=0;minimum=1e9;goal=via=-1;pinned=false;
        landmark=came=door=-1;cameraRig.reset(view);nearby=last;automatic=bound=blocked=berthed=outward=false;legs.clear();path.clear();wp=0;camera(0);
    }
    void camera(double dt){
        active=-1;double best=452;
        for(int i:sea.pilot){
            double q=rel(pos,sea.ports[i].road).len();
            if(q<best){best=q;active=i;}
        }
        // Start turning once, toward the selected destination. Never chase
        // an incidental port on the other shore, or spin on an ocean waypoint.
        int target=-1;
        double origin=rel(pos,sea.ports[last].road).len();
        double dist=origin;
        if(automatic && via>=0){
            double arrival=rel(pos,sea.ports[via].road).len();
            dist=min(origin,arrival);
            double separation=rel(sea.ports[last].road,sea.ports[via].road).len();
            double horizon=clamp(separation*.991,275.,2600.);
            // On short crossings a tailwind can take us through the channel
            // in seconds. Begin easing away as the stern clears the berth.
            bool clear=origin>min(24.,separation*.055);
            if(passing() && miles-departureRun<min(82.,separation*.19))target=last;
            else if(clear && (arrival<horizon || cameraRig.aiming==via))target=via;
        }else if(berthed || (!automatic && arrivals && origin<32. && speed<.05 && sail==0)){
            target=last;
        }else if(active>=0 && best<235. && active!=last) {
            target=active;
            dist=min(dist,best);
        }
        if(active>=0)dist=min(dist,best);
        if(dt>0)cameraRig.aside+=((bound&&harbour<0?Beside:mates?Aside:0.)-cameraRig.aside)*(1-exp(-dt/1.2));
        // 快到弯了镜头先退开，别推近了又拉远
        if(riding() && !cameraRig.fixed && cameraRig.width>.65 &&
           abs(rail->at(run+max(20.,speed*haste*2.6),hint).yaw-course)>22.*rad)cameraRig.hold=2.4;
        // 赶着路自己打舵，镜头跟紧船头；手松开、船头稳住了再放回平常的跟法。1 倍不碰
        cameraRig.grip(fast()&&!riding()&&!swing&&!berthed&&!mustering&&sail>0,palm,abs(rudderRate),dt);
        constexpr double Out=150,Home=600;cameraRig.heading=swing?order:riding()&&automatic&&run<Out&&rel(pos,sea.ports[last].road).len()<2*Out?rail->at(min(Out,rail->length()),0).yaw:riding()&&automatic&&legs.size()==1&&goal>=0&&goal<int(sea.ports.size())&&rail->length()-run<Home?sea.ports[goal].phi-M_PI/2-cameraRig.aside:NAN;      // 到港同一个道理：快到了直接转到看城的那一面，不追船头最后那道弯
        cameraRig.gentle=!berthed&&settled<Settle;
        cameraRig.update(dt,view,course,order,automatic,berthed||(!automatic&&sail==0&&speed<.1),
           dist,target,target<0?view:sea.ports[target].phi,origin<145.,lastGap);
    }
    // ---------- 自己转去看别的 ----------
    // 望见名胜、奇观、异象、宝物、岸上的灯，镜头一律不自己扭过去，只让水手喊、摊开画（作者 2026-12-31，内测 某位玩家“一出港就天旋地转”：里斯本出港五秒，每秒四十度扭去看马夫拉，偏一百五十度）。
    // 只有敌船来了还转（foe）：她得进到画面里，“迎敌布阵”才点得着，转到看得见为止。刚出港、刚读档、刚打完仗的头 Settle 秒不转；“少晃”、自由视角、玩家手上正转着镜头的不转。返回转没转
    static constexpr double Settle=12;double settled=0;
    bool look(V at,bool foe=false,double secs=4.5){
        const V d=rel(at,pos);if(!foe||d.len()<=1||cameraRig.still()||steadyView||settled<Settle||swing||(cameraRig.hand&&cameraRig.peek>0))return false;
        const double off=delta(d.angle(),course);cameraRig.nudge(off-clamp(off,-25*rad,25*rad),28*rad,secs);return true;
    }
    // ---------- 离泊 ----------
    // 靠港时船头多半朝着岸。一起锚就张帆往前走，走一道弧线把船头带到开阔水面，不停也不在原地转（作者：“走个弧线就走了”）。
    // 帆一直是玩家要的那个数（sail），画面和推进认 canvas()：头两秒它是 hoist，从零张满。
    static constexpr double Whirl=.42;                                     // 弧线上最快转多快，弧度/秒
    bool swing=false;double hoist=0,held=0,tried=0,arc=13;int then=0,awayTo=-1,spinway=0;vector<V> away;       // arc：弧线半径。then：转完接着做什么。0 亲自掌舵 1 走 legs 2 去点中的那处（away）
    struct Lie{V at;double yaw,half;};vector<Lie> lies;                    // 身边躺着的船：自家僚舰、停着的小船。画面那边每帧报来
    // 从港里排到下一座港要几十毫秒，船正动着，放在后台排：先算出弧线走完人在哪儿，再从那儿往前一点点试，头一条过得去的就用
    struct Draft{bool ok=false;V joint;shared_ptr<const Rail> rail;vector<V> path;vector<double> marks;};shared_future<Draft> draft;
    static inline bool patient=false;                                      // 离线走查一拍接一拍不停地跑，等它排完
    void sketch(double propulsion){
        Pilot q=*this;q.draft={};auto due=make_shared<promise<Draft>>();draft=due->get_future().share();
        auto work=[due,propulsion,q=move(q)]()mutable{
            q.then=0;for(int i=0;i<1800&&q.swing;i++)q.turnabout(1/60.,propulsion);q.swing=false;q.rudderRate=0;q.course=q.order;Draft d;
            for(double on:{3.,12.,24.,38.,55.,75.,100.,130.}){
                Pilot r=q;r.pos=q.pos+unit(q.order)*on;if(on>3&&sea_(q,r))break;if(!r.beginLeg())continue;const bool clear=r.past();if(!clear&&d.ok)continue;
                d.ok=true;d.joint=r.pos;d.rail=r.rail;d.path=move(r.path);d.marks=move(r.marks);if(clear)break;
            }
            due->set_value(move(d));};
        if(patient)work();else thread(move(work)).detach();
    }
    double brink()const{const double d=sea.distance(pos);return min(keel+3,max(min(keel,d),d-.5));}      // 掉头、起步这一段离岸至少多远：本来就贴着的，别再近
    static bool sea_(const Pilot &q,const Pilot &r){return r.sea.distance(r.pos)<q.brink();}      // 再照直就要碰岸了
    // 旗舰接下来一百多要走过的地方，僚舰出港时别往上靠
    void coming(vector<V> &out)const{
        out.clear();shared_ptr<const Rail> r=rail;double from=run;
        if(!r&&draft.valid()&&draft.wait_for(chrono::seconds(0))==future_status::ready)r=draft.get().rail,from=0;
        if(r&&(rail||swing))for(double u=0;u<150&&from+u<r->length();u+=2.5)out.push_back(r->at(from+u).at);else for(double u=0;u<100;u+=7)out.push_back(pos+unit(order)*u);
    }
    // 停泊（作者 2026-12-27）：收了帆、下了锚，位置一点不漂；不推舵船头不动，推舵就原地转，转速和走着时一样。原版停泊时舵也打不动（d1fd0 一开头就返回），
    // 原地转是 TA 要的，比原版宽。一张帆（点海面、选航线、追击、加帆）就算启航
    bool moored=false;
    // 停稳了，日子照玩家选的那一档走（内测 某位玩家：停着等暴风雨过去，调到最快也只有三倍）。只快这一只钟：倍率 haste 不跟着抬，镜头、僚舰、拖着的船、水面都照平常，起锚也就从平常快慢往上爬，不会一下蹿出去。
    // 船还没停死、眼前有事、有人说话、海面上露着别家船队（不分敌友，她们的位置认这只钟，钟一快就飞过去了）、海上的事刚起头或刚收场（风暴来了、过去了），当场落回平常；过了再升
    // 水粮只够 Scant 天了也落回，说一声：最快一档三天只要两秒多，来不及看左上角的天数就断了水
    static constexpr int Scant=3;double idle=0;bool abroad=false,scant=false;                         // idle：眼下钟走多快，0 是跟着 haste；abroad：画面那边每帧报来，别家船队露着面，或海上的事刚变了四秒以内
    double clock()const{return max(haste,idle);}
    void wait(double dt){
        if(!moored||berthed||speed>0||swing||sail>0||heed||wary||abroad||gazing||glimpse||lull>0){idle=0;return;}
        const int left=min(water(),food());if(left>Scant)scant=false;else{if(!scant&&top()>pace)notice=left>0?"水粮只够 "+to_string(left)+" 天了 · 日子先慢下来":"水粮断了 · 日子先慢下来";scant=true;idle=0;return;}
        idle=min(max(pace,top()),max({idle,haste,min(pace,1.)})*exp(Rail::Rise*dt));
    }
    void moor(){if(berthed)return;manual();ease(delta(order,course)>0?1:-1,helm120::settle(float(rudderRate)));sail=0;backing=balk=0;moored=true;}
    void weighed(){if(!moored)return;moored=false;manual();sail=1;}
    double canvas()const{return swing?min(sail,hoist):sail;}
    // 起锚：挑往哪边转、弧多大、朝哪儿出去。弧线上不碰岸不碰船，出去前头水面要长，少转；keen 是多想去 wish 那一头。返回真：正在走弧线，走完再办 next
    bool faced=false;                              // 停着的时候已经摆成朝外了（column.hpp 的 face）：直着就走，不掉头
    void face(V at,double yaw){pos=at;course=order=yaw;faced=true;lastGap=sea.distance(pos);}
    // 去 to 的航线从泊位往哪边出去：看一百来步外
    double heads(int to)const{const V road=sea.ports[last].road;const auto s=stops(to);if(s.empty())return course;const auto way=lead(road,last,s.front());V mark=road;for(auto &q:way){mark=q;if(rel(q,road).len()>120)break;}return way.empty()?course:rel(mark,road).angle();}
    bool weigh(int next,double wish,double keen){
        berthed=blocked=false;backing=0;sail=1;
        if(faced){faced=false;order=course;return false;}
        const double tight=brink();double best=1e18,turn=0;arc=13;
        auto near=[&](V p,double yaw){double g=1e9;for(auto &l:lies)if(rel(l.at,p).len()<l.half+30)for(double a:{-13.,-6.5,0.,6.5,13.})for(double k:{-1.,-.5,0.,.5,1.})g=min(g,rel(l.at+unit(l.yaw)*(l.half*k),p+unit(yaw)*a).len());return g;};
        for(double r:{15.,11.,7.,3.5})for(int side:{1,-1}){
            const V c=pos+unit(course+side*M_PI_2)*r;double foul=0;
            for(int i=0;i<=40;i++){                                    // 每多转五度看一眼
                const double t=i*5*rad,yaw=course+side*t;const V p=c+unit(yaw-side*M_PI_2)*r;
                if(i){if(sea.distance(p)<tight)foul+=3;if(sea.distance(p+unit(yaw)*13.)<8)foul+=.6;if(const double g=near(p,yaw);g<10.5)foul+=.25*(10.5-g);}
                const V u=unit(yaw);double far=0;while(far<240&&sea.distance(p+u*(far+4))>=tight)far+=4;
                double cost=foul+.45*t+5*max(0.,1-far/210)+(far<100?5:0)+keen*abs(delta(yaw,wish))+(15-r)*.05;
                for(auto &l:lies){double hit=0;for(double k:{-1.,0.,1.}){const V d=rel(l.at+unit(l.yaw)*(l.half*k),p);const double go=d.dot(u),off=(d-u*go).len();if(go>8&&go<170)hit=max(hit,1-off/21);}cost+=2.6*hit;}
                if(cost<best)best=cost,turn=side*t,arc=r;
            }
        }
        order=course+turn;if(abs(turn)<.3)return false;
        swing=true;then=next;draft={};hoist=held=tried=0;speed=gather=rudderRate=0;spinway=turn>0?1:-1;return true;
    }
    void castOff(){manual();if(!weigh(0,course,0))sail=1;outward=true;}      // 从城里直接出来的，海上一步没走过，这个记号得在这儿立
    // 这条航迹从躺着的船旁边过得去吗：船身从头到尾都离她们十一以上；刚出去那一段也不许急着往回兜
    bool past()const{
        for(double u=0;u<min(560.,rail->length());u+=6){const auto n=rail->at(u);
            if(u<90&&abs(delta(n.yaw,rail->at(0).yaw))>1.35)return false;
            for(auto &l:lies)if(rel(l.at,n.at).len()<45)for(double a:{-13.,-6.5,0.,6.5,13.})for(double k:{-1.,-.5,0.,.5,1.})if(rel(l.at+unit(l.yaw)*(l.half*k),n.at+unit(n.yaw)*a).len()<11)return false;}
        return true;
    }
    void turnabout(double dt,double propulsion){
        if(sail<=0){swing=false;then=0;draft={};return;}        // 玩家收了帆：不走了
        if(then==1&&!draft.valid())sketch(propulsion);
        double left=delta(order,course);if(abs(left)>2.4&&left*spinway<0)left+=2*M_PI*spinway;else spinway=left>0?1:-1;      // 正好掉个头的时候，别左右摇摆
        const double most=min(Whirl,sqrt(2*.16*abs(left))),want=left>0?most:-most;
        rudderRate+=clamp((want-rudderRate)*5,-.55,.55)*dt;course+=rudderRate*dt;
        hoist=min(1.,hoist+.6*dt);const double off=abs(left);
        if(off>.5||speed<arc*Whirl)gather=0,speed+=clamp(max(1.5,min(arc*Whirl,propulsion))-speed,-3*dt,2.8*dt);else pull(min(sail,hoist)*propulsion,dt);
        const V to=pos+unit(course)*(speed*dt);if(sea.distance(to)>=min(keel,sea.distance(pos)))pos=to,miles+=speed*dt;else speed=gather=0;
        held+=dt;if(off>.05||abs(rudderRate)>.06||hoist<.95)return;
        if(!then){swing=false;draft={};return;}
        if(then==1){
            if(draft.wait_for(chrono::seconds(0))!=future_status::ready)return;
            const Draft d=draft.get();if(d.ok&&rel(d.joint,pos).dot(unit(order))>0)return;
            draft={};swing=false;then=0;if(!d.ok){automatic=false;order=course;notice="航道不通 · 请手动驶入开阔水域";return;}
            rail=d.rail;path=d.path;marks=d.marks;wp=0;hint=leg=0;run=max(0.,rel(pos,rail->at(0).at).dot(unit(rail->at(0).yaw)));aside=rel(pos,rail->at(run,hint).at);automatic=true;return;
        }
        if(tried>0&&(tried-=speed*dt)>0)return;                  // 去点中的那处：路短，当场排。从躺着的船身上过就再往外开一截
        const auto way=away;swing=false;then=0;
        if(!seek(sea,way,awayTo))automatic=bound=false,order=course;
        else if(held<40&&!past()){swing=true;then=2;tried=9;rail.reset();path.clear();wp=0;order=course;}
    }
    // 先朝开阔处出去，再拐上去下一座港的水道，路上可能压着停船（她们只让开了原来那条水道）：这一段照着每条船往宽的那边挪开
    void skirt(vector<V> &way)const{
        vector<V> line{pos};V p=pos;size_t next=0;double run=0;
        while(next<way.size()&&run<640){const V d=rel(way[next],p);const double l=d.len();if(l<8){p=way[next++];continue;}p=p+d*(8/l);run+=8;line.push_back(p);}
        auto beset=[&](V q,const Lie &but){for(auto &o:lies)if(&o!=&but)for(double k:{-1.,0.,1.})if(rel(o.at+unit(o.yaw)*(o.half*k),q).len()<17)return true;return false;};
        for(int again=0;again<4;again++)for(auto &l:lies){           // 挪开这条可能又压上那条，来回几遍
            size_t c=0;double near=1e18;for(size_t i=0;i<line.size();i++)if(const double d=rel(l.at,line[i]).len();d<near)near=d,c=i;
            if(c+1>=line.size()||!c||near>60)continue;
            const V t=rel(line[c+1],line[c-1])*(1/max(1e-6,rel(line[c+1],line[c-1]).len())),n{-t.y,t.x};const double off=rel(l.at,line[c]).dot(n),need=19+l.half*abs(unit(l.yaw).dot(n));if(abs(off)>=need)continue;
            double by=1e9,least=1e9;for(double s:{off-need,off+need})if(sea.distance(line[c]+n*s)>keel+6)if(const double cost=abs(s)+(beset(line[c]+n*s,l)?60:0);cost<least)least=cost,by=s;if(by>1e8)continue;
            const double reach=max(80.,5*abs(by));for(size_t i=1;i<line.size();i++)if(const double u=abs(double(i)-double(c))*8/reach;u<1){const double k=cos(u*M_PI_2);line[i]=line[i]+n*(by*k*k);}
        }
        vector<V> out;for(size_t i=4;i<line.size();i+=3)out.push_back(line[i]);if(next<way.size())out.insert(out.end(),way.begin()+next,way.end());else out.push_back(way.back());way=out;
    }
    // 停船也算岸的一片海，排离港这段弯时用。和 seek.hpp 的 Seek 同一套口径
    struct Crowded{
        const Ocean &sea;const vector<Lie> &lies;const vector<Site> &ports=sea.ports;
        double distance(V p)const{double d=sea.distance(p);for(auto &l:lies){const V r=rel(p,l.at);if(abs(r.x)+abs(r.y)>90)continue;const V u=unit(l.yaw);d=min(d,(r-u*clamp(r.dot(u),-l.half,l.half)).len()-3+keel-9);}return d;}
        bool clear(V a,V b,double margin)const{const V d=rel(b,a);const int n=max(1,int(ceil(d.len()/4)));for(int i=0;i<=n;i++)if(distance(a+d*(double(i)/n))<margin)return false;return true;}
    };
    // 从这儿照 legs 排一条航迹
    bool lay(){
        vector<vector<V>> way;int from=last;vector<V> plain;
        for(size_t i=0;i<legs.size();i++){way.push_back(lead(i?sea.ports[from].road:pos,from,legs[i]));if(way.back().empty())return false;if(!i&&lies.size())plain=way[0],skirt(way[0]);from=legs[i];}
        const double least=speed*haste/(Rail::Helm*brisk());shared_ptr<const Rail> r;
        // 绕着自家的船画，起点挨着船，离船放宽的时候离岸也跟着放宽了：线画到岸跟前，走上去就叫靠岸保护掐断，船搁在那儿（内测 某位玩家）。画完量一遍，够不着 follow 那条底线的不要，先换成只看岸的，再换成没挪过的水道
        const double shore=min(Ocean::ford?7.5:10.5,sea.distance(pos)-.1);auto wet=[&]{if(!r)return false;for(double u=0;u<min(900.,r->length());u+=2)if(sea.distance(r->at(u).at)<shore)return false;return true;};
        if(lies.size()){r=Rail::lay(Crowded{sea,lies},pos,course,way,least);if(!wet())r=Rail::lay(sea,pos,course,way,least);if(!wet()){way[0]=plain;r=nullptr;}}
        if(!r)r=Rail::lay(sea,pos,course,way,least);if(!r)return false;
        rail=r;run=0;hint=leg=0;aside={};path.clear();marks.clear();wp=0;
        double at=0;for(auto &n:rail->line)if(n.s>=at){path.push_back({n.at.x-floor(n.at.x/period)*period,n.at.y});marks.push_back(n.s);at=n.s+24;}
        return true;
    }
    // 一程的水路。回大本营那条动辄横跨半个地图，现排要大半秒，海图摊开时后台已经排好：从船这儿接上它，半路停下再续航也一样
    vector<V> lead(V from,int origin,int to)const{
        if(hearth>=97&&to==hearth&&chartered&&chartered->hearth==hearth&&chartered->homeward.size()){
            const auto &h=chartered->homeward;size_t k=0;double near=1e18;for(size_t i=0;i<h.size();i++)if(const double d=rel(h[i],from).len();d<near)near=d,k=i;
            const auto seen=[&](size_t i,double margin){return sea.clear(from,from+rel(h[i],from),margin);};
            for(size_t i=min(h.size(),k+3);i-->k;)if(seen(i,22))return {h.begin()+i,h.end()};
            for(size_t i=k;i<min(h.size(),k+3);i++)if(seen(i,keel-.01))return {h.begin()+i,h.end()};
        }
        return sea.track(from,origin,to);
    }
    vector<double> marks;                                        // path 上每一点在航迹的哪儿
    bool beginLeg(){
        if(legs.empty())return false;
        via=legs.front();marks.clear();bound=false;
        if(berthed){                                             // 还靠着港：先掉头朝着要去的那一头，转完再上航迹
            const auto way=lead(pos,last,via);V mark=way.empty()?pos:way.front();for(auto &q:way)if(rel(q,pos).len()<95)mark=q;else{const V d=rel(q,pos);mark=pos+d*(95/d.len());break;}
            const bool ahead=faced;const auto turn=[&]{if(!way.size()||!weigh(1,rel(mark,pos).angle(),1.2))return false;automatic=true;rail.reset();path.clear();wp=0;notice.clear();return true;};
            if(turn())return true;if(ahead&&(!lay()||!past())&&turn())return true;      // 直着出去再拐会压着自家的船：还是先掉头
        }
        automatic=lay();
        if(!automatic){notice="航道不通 · 请手动驶入开阔水域";return false;}
        backing=0;sail=1.;berthed=false;blocked=false;notice.clear();return true;
    }
    bool select(int to){
        deeds++;onward=false;
        if(verdict(to)){notice="这条路还不能自动走";return false;}
        goal=to;legs=route(to);landmark=-1;pinned=false;if(to==last)outward=false;
        plannedLegs=int(legs.size());departureMiles=miles;
        return beginLeg();
    }
    bool resume(){if(!authorized(legs))return false;return beginLeg();}
    bool onward=false;                                           // 照航线自动走着，被人找上门、被海怪拦下才停的：了结了自己接着走，不用玩家再按“续航”。玩家中间动过舵、改了去处就作罢
    void halt(){const bool on=automatic||(onward&&!riding());if(riding())manual();onward=on&&legs.size();}
    bool riding()const{return (automatic||bound)&&rail;}
    bool guided()const{return riding()||swing||bearing;}            // 船正自己走着：骑着航线、起锚掉头、点了一处正边走边转。手一搭舵就交还给人
    unsigned deeds=0;                                            // 动过几回舵、改过几回去处：后台排好的航线回来时对一对，变了就作废
    void manual(){deeds++;if(automatic||bound||berthed||swing)order=course,hug=0;automatic=bound=berthed=swing=bearing=faring=through=false;then=0;harbour=-1;notice.clear();}
    // 点开阔海面，是说往那边去，不是停在那儿：照那个方向开，到了接着开，等玩家再点、停船，或者前头有岸、有港、有船队才收（内测 某位玩家：一点一停，一分钟停死十来回）。点近岸、点港口照旧到了收住
    // faring：直着望得过去的，船头追着点的那一处，和打舵一个走法。离得近、弯转不过来的只认方向，不绕着它兜圈。through：要绕岸的，照排好的航迹走，走完了不收帆
    bool faring=false,tracking=false,through=false;      // tracking：还追着那一处调船头；近了就定住方向，转弯时离它又远了也不回头去找
    static constexpr double Roomy=60;                          // 点的那处离岸这么远就不算近岸：两个多船身。放宽到一百五，贴着海岸赶路时点哪儿都算近岸，又是一点一停
    bool open(V to)const{return top()>pace+.01&&sea.distance(to)>Roomy;}
    template<class H>bool fareTo(V to,const vector<H> &lie){
        if(berthed||swing||backing>0||cramp||mustering||!open(to)||!sea.clear(pos,to,min(Roomy,sea.distance(pos)-1)))return false;
        const V d=rel(to,pos),u=unit(d.angle());for(auto &h:lie){const V o=rel(h.at,pos);const double t=o.dot(u);if(t>-30&&t<d.len()+60&&abs(o.dot(V{-u.y,u.x}))<50)return false;}
        manual();faring=tracking=true;mark=to;order=d.angle();sail=1;return true;
    }
    void fare(){
        const V d=rel(mark,pos);const double l=d.len(),go=speed*haste;if(sail<=0||backing>0||d.dot(unit(order))<=0||l<max(60.,.3*go)){faring=false;return;}
        if(tracking&=l>2.5*go/(Rail::Helm*nimble(top())))order=d.angle();
    }
    // 点海面：先照手动打舵那样边走边转，转正了再骑上航迹（内测 某位玩家：点一下船先停住再走）。停着的船点一下，也是边走边转。
    // 骑着航迹转弯，每秒最多十三度，急的地方拿船速去填，侧面、身后的一点下去当场掉到一半以下，近的就在原地拧；手上打舵每秒五十度，一点不掉。
    // 点得近，满速画不进去：收一点速，正好画一道弧过去，像人开的那样，不停。
    // 在副本上叫（seek.hpp 的 setOut）：rail 已经排好、要慢下来才转得过去的，照手动转一遍看，从转正的地方重新排。find 从一处重新找路（转完已经挪了地方，照旧的拐点走会切着岸角），fit 看这一处离船离岸够不够宽。返回假：照原来的航迹走
    // 开阔海面上刚带着速度转过来的那一段，和手动打舵一样，不等僚舰过弯。开出船队那么长就照旧等；水窄、弯急的地方一直照旧，不然僚舰会给甩出去
    static constexpr double Broad=150,Trail=450;double freed=-1e9;bool loose()const{return bound&&!mustering&&miles<freed&&sea.distance(pos)>Broad;}
    bool bearing=false;shared_ptr<const Rail> onto;double borne=0,urge=7.4;      // onto：转正以后接哪条，空的是一道弧就到了；borne：转了几秒；urge：眼下的风能推多快
    V aim()const{for(auto &v:away)if(rel(v,pos).len()>70)return v;return away.back();}
    bool square()const{return abs(delta(rel(aim(),pos).angle(),course))<.05&&abs(rudderRate)<.12;}
    bool there()const{const V d=rel(away.back(),pos);const double l=d.len();return l<max(1.5,speed*min(haste,pace)*.5)||(l<12&&d.dot(unit(course))<0);}      // 收了帆还要滑这么远
    // bow：转着的时候倍率最高到多少。快进时船头转多快是封死的，越快圈越大，圈大过那一点的远近就绕着它一圈圈转（内测 某位玩家：最快档半路点港口，天旋地转）。圈的半径不过远近的四分之一，转完离它还远，正好接上航线再快起来；
    // 到过的拐点（七十步以内）划掉，不然擦过去以后又退到七十步外，会掉头回来追
    double bow=1e9;
    void veer(double dt,double propulsion){
        while(away.size()>1&&rel(away[0],pos).len()<=70)away.erase(away.begin());
        const V d=rel(aim(),pos);const double l=d.len(),left=rel(away.back(),pos).len();if(l>10)order=d.angle();const double off=min(M_PI_2,abs(delta(d.angle(),course)));
        const double arc=.8*beat*pace*swiftest*l/max(.05,2*sin(off));      // 照眼下的船头，画一道弧正好过那一点，最多走这么快
        bow=max(pace,.25*Rail::Helm*nimble(top())*l/max(4.,speed));
        steerage(dt,min({propulsion,max(1.2,arc/pace),max(.25,min(sqrt(2*.42*left),.4*left))}));
    }
    template<class Sea,class Find,class Fit>bool about(const Sea &water,const vector<V> &way,Find find,Fit fit){
        if(!bound||!rail||swing||backing>0||cramp||mustering||hug||way.empty())return false;
        const double ground=max(speed,.8*urge)*pace;double least=1e9;for(double u=0;u<min(max(9.,rail->length()-30),3*ground);u+=3)least=min(least,rail->at(u).top);if(least>=.95*ground&&abs(delta(rail->at(0).yaw,course))<.2)return false;      // 头一截朝向对不上的，是要在原地拧过去
        Pilot r=*this;r.rail.reset();r.away=way;r.sail=1;r.bearing=true;const double due=abs(delta(rel(r.aim(),pos).angle(),course))+M_PI_2;double round=0;int i=0;      // round：一共转了多少。比该转的多出四分之一圈，就是那一点落在转弯的圈里头、绕着它兜圈子，不认这个转法，照原来的航迹走
        for(;i<30*12&&!(i&&(r.square()||r.there()));i++){const double was=r.course;r.veer(1/30.,urge);if((round+=abs(delta(r.course,was)))>due||!fit(r.pos,r.course))return false;}
        onto.reset();if(r.there()){}else if(!r.square())return false;else{
            const auto on=find(r.pos);if(on.empty()||!r.seek(water,on,harbour))return false;
            for(double u=0;u<r.rail->length();u+=4)if(sea.distance(r.rail->at(u).at)<min(keel,min(sea.distance(pos),sea.distance(way.back())))-.1)return false;
            for(double u=0;u<min(200.,r.rail->length());u+=6){const auto m=r.rail->at(u);if(!fit(m.at,m.yaw))return false;}onto=r.rail;}
        rail.reset();away=way;awayTo=harbour;borne=0;return bearing=true;
    }
    // 正转着：船头追着要去的那一点，转正了就接上航迹。差得远了、转了太久，就从眼下重排
    void bear(double dt,double propulsion){
        veer(dt,propulsion);if(!bound)return;if(there()){if(through){pass();return;}const double v=speed,h=haste,w=rudderRate;bearing=false;onto.reset();reach();speed=v;haste=h;rudderRate=w;return;}      // 收帆，靠着惯性滑到那一点，不是一下钉住
        if((borne+=dt)<.05||(!square()&&borne<14))return;
        bearing=false;double u=0,near=1e18;if(onto)for(double s=0;s<=min(160.,onto->length());s+=.5)if(const double d=rel(onto->at(s).at,pos).len();d<near)near=d,u=s;
        if(near<25&&square()){                                 // 差的那几步是慢慢挪到线上的，挪的这一路也得离岸够远
            const V off=rel(pos,onto->at(u).at);const double ground=max(4.,speed*haste),shore=min(keel,sea.distance(pos)-.1);bool wet=true;for(double s=0;s<ground*7&&wet;s+=4)wet=sea.distance(onto->at(u+s).at+off*exp(-s/ground/2.5))>=shore;
            if(wet){freed=miles+Trail;rail=onto;run=u;hint=rail->find(u,0);leg=0;aside=off;onto.reset();return;}
        }
        onto.reset();const auto way=away;if(!seek(sea,sea.clear(pos,way.back(),keel)?vector<V>{way.back()}:sea.plan(pos,way.back()),awayTo))automatic=bound=false,order=course;      // 接不上（中间给风、给自家的船带偏了）：从眼下直着去，望不过去就找一遍路
    }
    // 点哪儿去哪儿。way 是已经绕开了岸和停船的折线，见 seek.hpp
    template<class Sea>bool seek(const Sea &water,const vector<V> &way,int port=-1){
        if(way.empty())return false;deeds++;bearing=faring=through=false;
        if(swing){automatic=false;bound=true;rail.reset();away=way;awayTo=harbour=port;mark=way.back();then=2;notice.clear();return true;}      // 正掉着头：转完再去
        auto r=Rail::lay(water.held(pos,way.back()),pos,course,{way},speed*haste/(Rail::Helm*brisk()),.2);if(!r)return false;
        if(automatic)haste=min(haste,max(4.,pace));
        automatic=onward=false;bound=true;berthed=blocked=false;backing=0;rail=r;run=0;hint=leg=0;aside={};mark=way.back();harbour=port;sail=1;notice.clear();return true;
    }
    // 在副本 q 上排好的去处换到真船上。排的工夫里船又走了几格：从线上离她最近的地方接，差的那点自己慢慢回到线上。返回假：对不上了，得重排
    bool take(const Pilot &q){
        if(q.swing!=swing)return false;faring=through=false;
        if(swing){deeds++;automatic=false;bound=true;rail.reset();away=q.away;awayTo=harbour=q.harbour;mark=q.mark;then=2;notice.clear();return true;}
        if(q.bearing){deeds++;automatic=onward=false;bound=bearing=true;berthed=blocked=false;backing=0;rail.reset();onto=q.onto;away=q.away;awayTo=q.awayTo;borne=0;mark=q.mark;harbour=q.harbour;sail=1;notice.clear();return true;}
        bearing=false;if(!q.rail)return false;double u=0,near=1e18;for(double s=0;s<=min(20+speed*haste,q.rail->length());s+=.5)if(const double d=rel(q.rail->at(s).at,pos).len();d<near)near=d,u=s;
        if(near>20)return false;deeds++;if(automatic)haste=min(haste,max(4.,pace));
        automatic=onward=false;bound=true;berthed=blocked=false;backing=0;rail=q.rail;run=u;hint=rail->find(u,0);leg=0;aside=rel(pos,rail->at(u,hint).at);mark=q.mark;harbour=q.harbour;sail=1;notice.clear();return true;
    }
    // 自己掌舵，动一下舵慢不慢，看打得重不重（内测 某位玩家：点一下五度，也要十来秒才回到原来那么快）。小修一下航向——推不到八成、点一下、短短甩一下——照样赶路，船头转多快有自动航行那条硬顶管着，前头的水照正转着的弧线看（bend）。
    // 打满舵（推过八成 Heavy 不放、键盘按住 Held 秒）或者这两秒（Fade）里转得又急又多，过了 Wide：开阔海面照样赶路，船头转到那条硬顶为止，照正转着的弧线往前看，前头真有岸才收（内测 某位玩家；原来当场落回平常快慢）
    static constexpr double Heavy=.7,Light=.5,Held=.45,Wide=45*rad,Fade=2;double palm=9,part=0,force=0,swept=0,fleet=0;bool hard=false;int handed=0;      // handed：手上一回往哪边打。palm：手离开舵几秒；part：这一格打了几成舵；force：打满了几秒；swept：这一会儿转了多少，边记边忘，拇指一直搭着轻轻修不会攒出一个大弯，船自己贴岸顺过去的（lean）也不算在手上
    bool fresh()const{return palm<1.2&&!hard;}                    // 手正小修着，或者刚松开
    void grip(){palm=part=0;}                                   // 手搭在舵上（触屏舵轮、手柄摇杆每帧来报），打了几成由后头的 tiller 说
    void hand(double dt){
        palm+=dt;if(palm>.06){force=swept=0;hard=false;}else{swept+=((lean?0:abs(rudderRate))-swept/Fade)*dt;force=part>=Heavy?force+dt:part<Light?0:force;hard=force>.25||swept>Wide||(hard&&part>=Light);}
        if(calm<=0&&haste>=fleet*.97||sail<=0||berthed||riding())fleet=0;
    }
    void helm(){deeds++;onward=false;palm=0;if(swing){automatic=bound=false;then=0;harbour=-1;}else manual();}      // 改由人掌舵；正掉着头就接着掉，只是换个朝向
    void steer(double turn){helm();order+=turn;handed=turn<0?-1:1;}
    // 手上打着舵：去向领先船头多少，规矩在 helm120.h。reins 是这会儿最多转多快，水流慢时转得慢
    void tiller(double by){if(berthed)return;if(guided())helm();else deeds++;palm=0;handed=by<0?-1:1;part=(sqrt(1+.5*abs(by)/max(.01,double(reins)))-1)/.3;order=course+by;}      // part：helm120::lead 倒着算
    void hold(int way,double t){if(t>=.2)tiller(way*helm120::Key::ahead(float(t),reins));if(t>=Held)part=1;}
    void ease(int way,double more=.0873){if(!berthed&&!riding()&&!swing&&way*delta(order,course)>more)order=course+way*more;}      // 松手：最多再转 5 度就稳住；手柄推到底时转得快，more 是顺势还要滑多少
    // Days of water and bread, from the books (ledger.inc).
    int casks=0,bread=0,weary=0;
    int water()const{return casks;}
    int food()const{return bread;}
    int fatigue()const{return weary;}
    double remaining()const{
        const double length=rail?rail->calls[min(leg,rail->calls.size()-1)]-run:0.;
        return length;
    }
    // Only the leg under sail changes after a detour. The rest follows
    // the route table exactly, including intermediate calls.
    double voyageLength()const{
        if(!automatic||legs.empty())return 0.;
        double total=remaining();
        for(size_t k=1;k<legs.size();k++){
            double segment=sea.legDistance(legs[k-1],legs[k]);
            if(segment<0.)return -1.;
            total+=segment;
        }
        return total;
    }
    bool canDock()const{return nearby>=0&&rel(pos,sea.ports[nearby].road).len()<=21&&sea.clear(pos,sea.ports[nearby].road,keel-.01);}
    // 纸条上「入港」给哪座港，没有是 -1。进了锚地的圈就是那一座；圈外 Offer 以内也给。
    // 几座挨着，先认船头朝着的，再认近的，认了就不来回跳；刚离开、正往外走的那座不给。own：自己的大本营是第几站，别的补给站停不停要先问，圈外不给；foe：敌对的港，圈外不给
    static constexpr double Offer=240,Near=60;int door=-1;      // 按下去当场就进（goto.inc 的 comeIn）；点着城开过去的，到 Near 也直接进（作者 2026-12-27：等船收到 0 节太慢）
    // 刚从泊位出来：出了 Offer 那么远，或者船头掉回来冲着港，才算不是在往外走。这之前不给「入港」，回车也不进，点着城先问一声
    bool outward=false;
    void clearing(){if(!outward)return;const V d=rel(sea.ports[last].road,pos);const double l=d.len();if((l>Offer&&miles-departureMiles>Offer/2)||(l>30&&!swing&&abs(delta(d.angle(),course))<60*rad&&abs(delta(d.angle(),order))<60*rad))outward=false;}
    int haven(int own,int foe)const{
        if(berthed)return -1;if(bound&&harbour>=0&&rel(pos,sea.ports[harbour].road).len()<=Offer)return harbour;
        auto leaving=[&](int i){return i==last&&!(automatic&&goal==last)&&(outward||swing||speed>.5&&rel(pos,sea.ports[i].road).dot(unit(course))>-3);};
        if(canDock())return swing||leaving(nearby)||automatic&&nearby==last&&goal!=last?-1:nearby;
        int at=-1;double least=1e9;
        for(int i=0;i<int(sea.ports.size());i++){
            if((i<97?shut[i]:i!=own)||i==foe||automatic&&goal!=i||leaving(i))continue;const V d=rel(sea.ports[i].road,pos);const double l=d.len();if(l>Offer)continue;
            const double cost=l+(abs(delta(d.angle(),course))<75*rad?0:1000)-(i==door?15:0);if(cost<least)least=cost,at=i;}
        return at;
    }
    void dock(){
        if(nearby<0||rel(pos,sea.ports[nearby].road).len()>21||!sea.clear(pos,sea.ports[nearby].road,keel-.01))return;
        landmark=-1;rail.reset();gather=0;haste=1;backing=rudderRate=0;plannedLegs=0;swing=false;then=0;departureMiles=miles;last=nearby;goal=via=-1;pinned=false;path.clear();legs.clear();automatic=bound=false;berthed=true;faced=false;sail=speed=0;notice.clear();
    }
    double appliedRate=-1.;
    double shownKnots()const{return speed*min(1.,haste/pace)/.699*1.944;}      // 左上角写的节数：眼前真挪多快就写多快。赶路时写的是船自己的脚程，快几倍另写在倍速上
    // 离港远近：港里慢慢走，出去才是大海上的快慢。只算刚离开的那座、船头正对着开过去的那座；从别的城外头路过不慢，和照航线走一样
    double offing()const{
        if(berthed)return 1;const double f=spry();if(swing)return f;double room=miles-departureMiles<400&&f<=1?rel(pos,sea.ports[last].road).len():1e9;
        if(active>=0){const V d=rel(sea.ports[active].road,pos);const double toward=1-smooth(15*rad,35*rad,abs(delta(d.angle(),course)));room=min(room,max(d.len(),135*(1-toward)));}
        return f+(pace-f)*(f>1?smooth(12.,90.,room):smooth(21.,135.,room));
    }
    // 照航线走的倍率。只在三处放慢：离开出发的港、快到终点、望见敌队；路过别的港不慢。弯上另有限速，见 follow
    double rate(double request=-1.)const{
        const double most=request<0?top():clamp(request,1.,Most);
        if(!riding())return offing();
        const double f=brisk();if(f>1)return heed?pace:max(pace,min(most,alert()));      // 进出港、弯道都由 follow 里的地上快慢来管
        const bool out=(!automatic||int(legs.size())>=plannedLegs);      // 过了头一个中转港，出发的港就早在身后了
        const double left=rail->length()-run,room=min(left,out?rel(pos,sea.ports[last].road).len():1e9),ease=smooth(21.,135.,room);
        const double base=1+(pace-1)*ease;if(most<=pace||heed)return base;
        return max(base,min({base+(most-pace)*ease,.55*(room-60)/max(4.,speed),alert()}));
    }
    // 赶着路到终点：地上最多走多快。外头按弯道一样的坡收，末了 Glide 这么长匀着减到停，一秒半上下。原来末三步要磨五秒，直着进港的又一张画面里从几百停死
    static constexpr double Halt=38,Glide=40;
    double berth(double left)const{const double g=min(left,Glide);return sqrt(2*Halt*max(0.,g))+brisk()*Rail::Fall*max(0.,left-Glide);}
    // 赶路途中过个弯，慢只慢一两秒：镜头留在高处，不跟着掉下来又升上去（loft.inc）。快到终点、有事、玩家推了舵，才照常落
    bool dipping()const{return riding()&&!easy()&&!heed&&!wary&&!gazing&&(through||rail->length()-run>420);}
    // 望见名胜到摊开画要转镜头、对准，五秒上下。望见了只落到 1 倍，不再停死，所以看五秒以后船到哪儿：现在或者那时候进了 near 就算望见，画摊开时山还在跟前。at 是山，foot 是山脚离中心多远
    bool sights(V at,double foot,double near)const{const V d=rel(at,pos);return d.len()-foot<=near||(d-unit(course)*(5*speed*min(haste,cruise()))).len()-foot<=near;}
    // 骑着航线、照 1 倍走，不到 secs 秒就到头了：画还没摊开，船先进港上了街
    bool shortOf(double secs)const{return riding()&&remaining()<Near+secs*max(4.,speed)*cruise();}
    // 望见敌队就早早慢下来：离得还远，来得及看清、来得及选打不打
    double alert()const{return wary?max(pace,.8*(sight-250)/max(4.,speed)):1e9;}
    // 自己掌舵的倍率：敞着走就是玩家选的那一档，离岸多近都不慢，照原版（作者：“这种莫名其妙的限速要优化掉”；内测 某位玩家：马六甲跑不起来）。
    // 只看一样：照眼下的船头、正转着的那道弯开下去，前头还有多少水（room），几秒撞上。来得及就不降；来不及，落到平常快慢的时候前头还剩 Clear 秒的水，够看清、够打舵。Sight：每快一倍要多留几秒的水，得比收得下来的（hurry 的 fall）宽松
    static constexpr double Clear=6,Sight=.6;
    // 船头正冲着哪座港，离它的锚地多远；没有是很大的数。97 座都认，active 那张单子只有一部分港
    double portAhead()const{
        double least=1e9;const V bow=unit(course);const int n=min(97,int(sea.ports.size()));
        for(int i=0;i<n;i++){const V d=rel(sea.ports[i].road,pos);const double l=d.len(),on=d.dot(bow);if(l<min(least,600.)&&on>0&&l*l-on*on<1e4)least=l;}
        return least;
    }
    double rove(double room)const{
        const double most=top();if(heed||swing||most<=pace)return offing();
        const double v=max(4.,speed);bool in=false;double all=min(most,alert());
        if(const double l=portAhead();l<1e8)in=l>90,all=min(all,cruise()+max(0.,l-Clear*v*pace)/(Sight*v));      // 船头正冲着一座港：落到 1 倍，别从港口跟前冲过去
        all=min(all,pace+max(0.,room-(in?0:Clear*v*pace))/(Sight*v));      // 港后头总是岸：对着港开的，不留那六秒；离锚地 90 以内才照常收，不然冲过了头要绕回来（qa/航行/进出港.cpp），不然靠每座港都忽然慢三倍（作者 2026-12-30 定）
        return max(pace,all);
    }
    // 船速：先慢慢起、后慢慢收。gather 是加速度，它自己也有快慢，所以起步、停船都没有顿一下的地方
    // 起步和海战同一股劲；骑着航迹收船要停得准，照自己的来
    void pull(double want,double dt,bool own=false){
        if(own||want>speed){const double was=speed,k=.699*beat;speed=k*thrust.step(float(speed/k),float(max(0.,want)/k),float(dt*min(haste,pace)*beat));gather=clamp((speed-was)/dt,-1.9,1.15);}
        else{const double aim=max((want-speed)*1.7,-1.9);gather+=(aim-gather)*(1-exp(-dt/.2));speed=max(0.,speed+gather*dt);}
        if(want<=0&&speed<.02)speed=gather=0;
    }
    // 倍率：对数上匀着加、匀着减
    double roof=1e9;                               // 镜头眼下这么高，倍率最多到几（loft.inc 每张画报来）：镜头没升上去，水一张挪得比船还长，前后两张对不上，看着乱闪
    void hurry(double want,double dt,double rise=Rail::Rise,double fall=1.1,double grip=2.2){      // grip：差一截补多快。坡收得陡，补得也得快，不然冲过了限速才收
        const double gap=log(max(1.,min(want,max(haste,roof)))/haste);haste=max(1.,haste*exp(clamp(gap*grip,-fall,rise)*dt));
        if(abs(want-haste)<.002)haste=want;
    }
    void arrive(){
        last=via;departureRun=miles;discovered[last]=true;legs.erase(legs.begin());arrivals++;leg++;
        if(legs.size()){via=legs.front();return;}
        automatic=false;goal=via=-1;order=course;speed=sail=gather=rudderRate=0;haste=1;nearby=last;notice="已到锚地";
    }
    // 航迹走完了接着往前开：不收帆，交回手上
    void pass(){bound=bearing=through=false;onto.reset();order=course;}
    // 到了点中的地方：船已经自己收住
    void reach(){bound=false;if(landmark>=0)came=landmark,landmark=-1;order=course;speed=sail=gather=rudderRate=0;haste=1;nearby=sea.nearSite(pos,94,&shut);}
    // 前头叫自家的船堵死了六秒：身后有水就慢慢倒一小段，给她腾地方，再从那儿重新选路。返回真：这一拍在倒
    double balk=0,numb=0,back=0,sternway=0;V stall;
    // 离开了航线，从眼下接回去：后半段照原来那条走，别拉直线，直线会穿岸
    bool rejoin(){
        if(automatic)return lay();                               // 照航线一段段走的：从眼下重排，去处不变。排不出就还骑原来那条
        const bool on=through;struct Keep{bool &to,was;~Keep(){to=was;}}keep{through,on};vector<V> way;for(double u=run+24;u<rail->length()-12;u+=24)way.push_back(rail->at(u).at);way.push_back(mark);
        size_t k=0;for(size_t i=0;i<way.size()&&i<8;i++)if(sea.clear(pos,pos+rel(way[i],pos),keel))k=i;way.erase(way.begin(),way.begin()+k);      // 望得见的最远那点接起
        return seek(sea,way,harbour)||seek(sea,sea.plan(pos,mark),harbour);
    }
    bool giveBack(double dt){
        if(back<=0){if(rel(pos,stall).len()>5)stall=pos,balk=0;if(speed<.3&&(cramp&4||guard<1))balk+=dt;if(balk<6)return false;back=16;sternway=0;}      // 偶尔往前蹭一下不算脱身：挪出 5 格才重新计时
        sternway=min({sternway+.8*dt,2.,sqrt(1.6*back)+.1});const V next=pos-unit(course)*(sternway*dt);speed=gather=rudderRate=0;haste=1;      // 慢慢加、慢慢收
        if(cramp&8||sea.distance(next)<min(keel,sea.distance(pos)))back=0;else pos=next,back-=sternway*dt;
        if(back<=0){back=balk=0;rejoin();}
        return true;
    }
    Curb curbed(double want,bool bend,bool mates)const{
        if(mustering)return Muster;if(haste>want*1.06)return Falling;if(haste<want*.94)return roof<want&&haste>roof*.94?Lens:Rising;
        if(bend)return mates?Mates:Bend;if(heed||gazing||glimpse)return Heed;if(want>=this->top()*.98)return loading||lull>0?Loading:easy()?Watch:Free;
        const double left=rail->length()-run;return left<90||.55*(left-60)/max(4.,speed)<=want*1.02?Berthing:Watch;
    }
    void follow(double dt,double propulsion,double most){
        if(giveBack(dt))return;
        const double left=rail->length()-run,ground=speed*haste,f=brisk();if(through&&left<=.02){pass();return;}
        // 弯道的限速是算好的；看远半秒，因为帆和倍率都要一会儿才放得下来
        const double top=min({f*rail->at(run,hint).top,f*rail->at(run+ground*.6/f,hint).top,loose()?1e9:leash,f>1&&!through?berth(left-ground*.05):1e9});
        if(mustering)propulsion=min(propulsion,5.4),most=min(most,pace);
        if(abs(delta(rail->at(run,hint).yaw,course))>.4)propulsion=min(propulsion,.7),most=f;      // 挤得掉不出弯来：原地慢慢转，转正了再走
        pull(f>1?min(sail*propulsion,top/min(haste,pace)):min({sail*propulsion,top,sqrt(2*.42*max(0.,left-.6*speed)),.4*left+.006}),dt*max(f,haste/pace));      // 赶着路的时候，风变了船速也跟得上，一趟的天数才不因快慢差出去
        hurry(min(most,f>1?max(pace,top/max(.5,speed)):top/max(.5,speed)),dt,Rail::Rise*f,max(brake(),heed||wary?2.2:1.1*f),1.1*max(2.,f));
        curb=curbed(min(most,top/max(.5,speed)),top/max(.5,speed)<most,!loose()&&leash<=top*1.0001);
        if(cramp&4)speed=gather=0;run=min(rail->length(),run+speed*haste*dt);hint=rail->find(run,hint);while(automatic&&wp+1<path.size()&&marks[wp]<=run)wp++,turns++;
        const auto n=rail->at(run,hint);aside=aside*exp(-dt/2.5);
        const V next=n.at+aside;
        if(sea.distance(next)<min(Ocean::ford?7.:10.,sea.distance(pos))){automatic=bound=false;order=course;blocked=true;speed=gather=rudderRate=0;haste=1;notice="靠岸保护 · 请调整航向";return;}
        // 船头跟着线转，中间隔着一副舵：线上再急的地方，转速也是推上去、收回来的
        const double swing=n.bend*speed*haste/f;double r=rudderRate/f;r+=clamp(12*delta(n.yaw,course)+7*(swing-r),-.40,.40)*dt*f;r=clamp(r,-min(.36,1.8/f),min(.36,1.8/f));rudderRate=r*f;if(cramped())rudderRate=0;course+=rudderRate*dt;miles+=speed*haste*dt;pos=next;
        order=rail->at(run+max(14.,ground*1.6),hint).yaw;
        if(bound&&(left<.2&&speed<.03||left<.02||(left<6&&cramp&4)))reach();      // 终点边上躺着自家的船：到跟前就算到了
        while(automatic&&leg<rail->calls.size()&&(legs.size()>1?run>=rail->calls[leg]:left<.2&&speed<.03||left<.02))arrive();
    }
    // 船头顶住了岸、舵又不动：自己顺着岸慢慢滑开。挑离要去的方向最近、前头有水的那一头，认准一边不回头，要去的方向通了才转回去。多留半格，免得擦着岸线走，又给挡住
    // 手离开了舵，顺着滑最多偏开 Slide 步（一步七度半，合八十二度）：再偏就不是玩家要去的那边了。一边滑不出去，记在 dead 里，换另一边；两边都不行，就停在那儿等玩家打舵，和海战“碰上贴着滑，正顶着就停住”一个规矩。
    // 手还搭着的（palm 不到 0.3 秒，和 skim 一条线）不封：是人在找路，绕多大都听 TA 的
    // 从前没有这个封顶，开进死汊会顺着岸转满一圈：雅典手动出港、不碰舵，四十秒自己转 467 度（2026-12-30）
    static constexpr int Slide=11;int dead=0;double deadly=0;      // deadly：记 dead 时玩家要的方向，改了一成主意（十度）就重新找
    static constexpr double Wait=1.5;                             // 等自家的船让路，等几秒就自己倒
    int hug=0;double meant=0;                                      // meant：认准那一边时手上要去哪儿。推着舵方向一直在小动，转过六十度才算改了主意，重新挑
    // 滑进了出不去的小湾：哪头都滑不远，角度又一直在变，会在原地一圈圈转下去（内测 某位玩家：李华梅去长崎，在南边转圈）。两格半以内顶着岸转过一圈半，就收帆停住，说一声
    static constexpr double Pocket=9;V nook;double spun=0;unsigned spunDeeds=0;
    bool pocket(double turned){
        if(deeds!=spunDeeds||rel(pos,nook).len()>2.5*cell||(!hug&&backing<=0&&sea.distance(pos)>60)||sail<=0){nook=pos;spun=0;dead=0;spunDeeds=deeds;return false;}      // 玩家一动舵就从头算
        spun+=abs(turned);if(spun<Pocket)return false;moor();spun=0;blocked=true;notice="前头绕不过去，船停下了 · 点开阔的海面再走";return true;
    }
    // 船头（倒着走就是船尾）、船舷离画出来的岸和礁石还有多远。至少留 Snug；本来就更近的，只要不更近
    static constexpr double Snug=1;
    double stride(double gap,V at)const{return max(3.,sea.drawn(at)<99?min(.8*gap,6.):.8*gap);}      // 往前看水路，一步跨多远。跟前有礁石就小步看：石头小，大步会跨过去，到了跟前才急停
    double nose(V at,double yaw,bool back=false)const{const V u=unit(yaw)*(back?-1:1),n{-u.y,u.x};return min({sea.drawn(at+u*13),sea.drawn(at+u*9+n*3),sea.drawn(at+u*9-n*3)});}
    double flank(V at,double yaw)const{const V u=unit(yaw),n{-u.y,u.x};double d=99;for(double t:{-9.,-4.,0.,4.,9.})for(double s:{-4.,4.})d=min(d,sea.drawn(at+u*t+n*s));return d;}
    double along(double shoal){
        auto open=[&](double a,double most){const V u=unit(a);if(sea.distance(pos+u*.7,true)<shoal||nose(pos,a)<Snug)return 0.;double r=0;for(double gap;r<most&&(gap=min(sea.distance(pos+u*(r+3),true)-shoal-.5,sea.drawn(pos+u*(r+16))-Snug))>=0;)r+=stride(gap,pos+u*(r+16));return r;};
        if(open(order,110)>=110){hug=0;return order;}const bool held=palm<.3;if(held||(dead&&abs(delta(order,deadly))>10*rad))dead=0;
        double best=order,most=-1;int side=1;
        for(int i=1;i<=(!held?Slide:hug?47:24);i++)for(int s:{1,-1}){if((hug&&s!=hug)||dead&(s>0?1:2))continue;const double a=order+s*i*7.5*rad,r=open(a,48);if(r>most)most=r,best=a,side=s;if(r>=48){if(!hug)meant=order;hug=s;return a;}}
        if(held){if(!hug)hug=side,meant=order;return best;}
        dead|=hug?hug>0?1:2:3;deadly=order;hug=0;return order;
    }
    // 赶着路，照 want 直着去前头不多远就是岸：两边挨着找，偏得最少、前头够开（need）的那一头，船头自己顺过去，过了这一截再回到玩家要的方向。人的手来不及，慢下来又没道理（作者：航速照原版）。
    // 偏过 Lean 还找不着的是真冲着岸去，不帮，照旧收船；认准一边不来回换（lean，歇一秒才忘）。返回该朝哪儿
    static constexpr double Lean=50*rad;int lean=0;double leant=0;static constexpr double Help=4;double helps=0,balked=0;      // 刚慢下来的 Help 秒里还帮着找：不然正好慢在岔口上，前头那点水永远不够她再快起来
    double skim(double want,double need,double shoal,double dt){
        auto open=[&](double a){const V u=unit(a);double d=0;for(double gap;d<need&&(gap=min(sea.distance(pos+u*(d+3),true)-shoal-6,sea.drawn(pos+u*(d+16))-Snug))>=0;)d+=stride(gap,pos+u*(d+16));return min(d,need);};
        const double straight=open(want);if(straight>=need){if((leant+=dt)>1)lean=0;return want;}
        if(palm<.3&&handed&&lean!=handed)lean=0;const int only=palm<.3?handed:lean;      // 手刚往哪边打，就只往哪边帮，不跟人拧着
        double best=want,far=straight*1.25+10;int side=0;
        for(int i=1;i*5*rad<=Lean+1e-6;i++)for(int s:{1,-1}){if(only&&s!=only)continue;const double a=want+s*i*5*rad,d=open(a);if(d>=need){lean=s;leant=0;return a;}if(d>far*(1+.02*i))far=d,best=a,side=s;}      // 哪头都不够开的窄处，朝最开的那头
        if(side)lean=side,leant=0;else if((leant+=dt)>1)lean=0;return best;
    }
    // 亲自掌舵。前头是岸就早早把船收住，不是撞上才停
    void steerage(double dt,double propulsion){
        if(mustering)propulsion=min({propulsion,5.4,backing>0?max(leash,2.1):leash});if(swing){const double f=spry();if(f<=1)hurry(1,dt);else haste=f,rudderRate/=f;turnabout(dt*f,propulsion);rudderRate*=f;return;}
        const double shoal=min(keel,sea.distance(pos,true));                // 海战里能贴岸贴得更近，打完落在圈里的：只要不更靠岸就许走，不然往哪边打舵都动不了
        // 前头横着自家的船，或者船头叫她别住了转不动：收住等她让。一会儿还不让，多半是她贴着岸、让不开，身后有水就倒一小段，给她腾地方，和岸挡住时一样
        if(sail>0&&backing<=0&&speed<.3&&(cramp&4||guard<1||cramped()))balk+=dt;else if(speed>1||backing>0)balk=0;if(balk>=Wait)balk=0,backing=16;
        if(backing>0&&speed<.1){if((numb+=dt)>=Wait)backing=numb=0;}else numb=0;      // 倒也倒不动（身后是自家的船）：别守着这段倒退，不然谁也不动
        if(sail<=0||(hug&&abs(delta(order,meant))>1.05))hug=0;helps=haste>pace*1.3?Help:max(0.,helps-dt);const bool rush_=top()>pace&&helps>0&&sail>0&&backing<=0&&!hug&&!hard&&!(active>=0&&abs(delta(rel(sea.ports[active].road,pos).angle(),order))<12*rad);
        const double error=delta(hug?along(shoal):rush_?skim(order,max(4.,speed)*(Clear*pace+1.25*Sight*haste),shoal,dt):order,course);if(!rush_)lean=0;bool reverse=backing>0&&sail>0;
        const double see=top()>pace?max(4.,speed)*(Clear*pace+1.1*Sight*max(haste,min(top(),haste*2))):150;      // 赶得越快看得越远
        auto ahead=[&]{const V bow=unit(course)*(reverse?-1:1);const double snug=min(Snug,nose(pos,course,reverse)-.02);double u=0;for(double gap;u<see&&(gap=min(sea.distance(pos+bow*(u+3),true)-shoal,nose(pos+bow*(u+3),course,reverse)-snug))>=0;)u+=stride(gap,pos+bow*(u+16));return u;};double room=ahead();
        if(reverse&&room<3){backing=speed=gather=0;reverse=false;room=ahead();}      // 身后没水，倒不动：别欠着这段倒退，不然怎么打舵都停在原地
        // 转着的时候，前头的水照这条弧看：直着看还空着，一转过去就是岸
        const double sweep=fresh()||hard?M_PI_2:min(abs(error),M_PI_2),rush=speed*haste;if(!reverse&&haste>pace*1.2&&abs(error)>.03&&rush>1){
            const double bent=beat*pace*min(double(reins),abs(error)/1.2)/rush*(error>0?1:-1);V at=pos;double u=0,a=course;
            while(u<see){const double gap=sea.distance(at+unit(a)*3)-shoal;if(gap<0)break;const double go=min(max(3.,.8*gap),.12/abs(bent));at=at+unit(a+.5*bent*go)*go;u+=go;if(abs(delta(a,course))<sweep)a+=bent*go;}
            room=min(room,u);}
        double want=sail*propulsion;if(reverse)want=min({2.1,want,.5*backing+.03});
        if(hug)want=min(want,.5*propulsion);if(!reverse)want=min(want,guard/max(1.,haste));if(room<46)want=min(want,sqrt(2*1.1*max(0.,room-1.5)));
        double most_=moored?min(pace,offing()):rove(room);if(bearing)most_=min(most_,bow);if(!moored&&!reverse){if(most_<haste*.95&&haste>pace)balked=.3;else if((balked-=dt)>0)most_=min(most_,haste);}      // 擦着岬角转，前头的水一下有一下没：刚收过船，稳 0.3 秒再升
        if(!reverse&&!moored&&haste>pace*1.5&&most_<haste*.95)fleet=max({fleet,haste,top()});      // 前头有岸落下来的，岸一让开就一口气回到这一档，不从头爬；升得比镜头快不了（roof）
        hurry(reverse?1:min({most_,moored||room>1.6*max(4.,speed)*pace?1e9:max(1.,room/(1.6*max(4.,speed))),moored?1e9:max(1.,guard/max(.5,speed))}),dt,haste<pace*.98?2.2:haste<fleet?4.4:Rail::Rise,max({brake(),fresh()||hard?4.2:2.2,haste>most_&&!moored?min(7.,1.4*speed*(haste-pace)/max(12.,room-4*speed*pace)):0.}),haste<fleet?4.4:2.2);
        pull(want,dt,true);if(moored){speed*=exp(-dt*min(haste,pace)*.9);if(speed<.05)speed=gather=0;}      // 锚咬住了，比光收帆停得快
        if(cramp&(reverse?8:4))speed=gather=0;
        // 有水流过舵才转得动；慢的时候转得慢，但总转得动
        const double k=beat*min(haste,pace),full=moored?swiftest:swiftest*min(1.,((hug?.9:.35)+speed)/2.5)*(reverse?.7:1);
        if(haste>pace*(!hard||!fast()?1.5:top()<100?1e9:Open))lid=Rail::Helm*nimble(top())/k;else if(!fast())lid=9;else if(lid<9){const double top_=helm120::reins(float(full));if((lid+=(haste>pace*1.5?Loosen:Late)*top_*top_*dt)>=full)lid=9;}
        const double most=min(lid,full);reins=helm120::reins(float(most));rudderRate=k*helm120::turn(float(most),float(error),float(rudderRate/k),float(dt*k));
        if(abs(error)<.0008&&abs(rudderRate)<.0008)rudderRate=0;
        if(cramped())rudderRate=0;const double travel=speed*haste*dt,was=course;course+=rudderRate*dt;
        // 船头扫到礁石、岸角：就着船头转，让船尾甩出去；甩不开就不转
        for(bool back:{false,true})if(nose(pos,course,back)<min(Snug,nose(pos,was,back)-1e-4)){const V q=pos-(unit(course)-unit(was))*(back?-13:13);if(sea.distance(q,true)>=shoal&&nose(q,course,!back)>=min(Snug,nose(pos,was,!back)-1e-4))pos=q;else course=was,rudderRate=0;}
        // 船舷挨着了，往宽的那边让一点。带着长船的多让一点
        if(const double wide=Snug+min(5.f,sea.girth.load()),f=flank(pos,course);f<wide)for(double s:{-1.,1.}){const V q=pos+unit(course+M_PI_2)*(s*min(wide-f,2*dt));if(flank(q,course)>f&&sea.distance(q,true)>=shoal&&nose(q,course)>=min(Snug,nose(pos,course)-1e-4)){pos=q;break;}}
        const V step_=unit(was+.5*rudderRate*dt)*(reverse?-travel:travel);V next=pos+step_;const double keen=min(Snug,nose(pos,course,reverse)-1e-4);bool struck=travel>0&&nose(next,course,reverse)<keen;
        if(struck)for(double s:{-.7,.7}){const V q=next+unit(course+M_PI_2)*(s*travel);if(nose(q,course,reverse)>=keen&&sea.distance(q,true)>=shoal){next=q;struck=false;break;}}      // 擦着边滑过去
        if(travel>0&&(struck||sea.distance(next,true)<shoal)){
            blocked=true;speed=gather=0;
            if((hug||abs(error)>.50)&&!reverse)backing=12.;else backing=0;
        }else{
            if(reverse){backing=max(0.,backing-travel);if(backing<.02)backing=speed=gather=0;}
            if(room<4&&speed<.3){if(!reverse&&sail>0){blocked=true;if(hug||abs(error)>.50)backing=12.;}}else if(speed>.3)blocked=false;
            miles+=travel;pos=next;
        }
        if(blocked&&!hug&&!reverse&&sail>0&&propulsion>0){along(shoal);if(hug)backing=12.;}
        if(!bound&&!mustering)pocket(rudderRate*dt);
    }
    // 往后 n 步、每步 beat 秒，她会在哪儿：给让路的船看的
    template<class F>void foresee(int n,double beat,F tell)const{
        if(riding()){
            double s=run,g=speed*haste;size_t h=hint;const double cruise=max(1.,rate())*max(speed,6.);
            for(int i=0;i<n;i++){const auto q=rail->at(s,h);tell(i,q.at+aside,q.yaw);const double f=brisk(),want=min({cruise,f*rail->at(s+g*.6/f,h).top,f>1?berth(rail->length()-s):1e9});g=max(.3,g*exp(clamp(log(want/max(.3,g)),-Rail::Fall*f*beat,Rail::Rise*f*beat)));s=min(rail->length(),s+g*beat);h=rail->find(s,h);}
            return;
        }
        Pilot g=*this;const double v=max(speed,6.*sail);for(int i=0;i<n;i++){tell(i,g.pos,g.course);if(!g.berthed&&sail>0)g.steerage(beat,blocked?0:v/max(.1,sail));}
    }
    void step(double dt,double propulsion,double requestedRate=-1.){
        if(pinned&&!berthed&&rel(pin,pos).len()<60){pinned=false;notice="到了方位标那一处";}
        if(dt<=0)return;urge=propulsion;if(berthed||sail>0)moored=false;calm=max(0.,calm-dt);lull=max(0.,lull-dt);if(!bound)through=false;hand(dt);if(faring)fare();
        settled=berthed||swing||(speed<.1&&rel(pos,sea.ports[last].road).len()<200)?0:settled+dt;      // 停在港边等着的，也从动身算起
        if(berthed){outward=true;haste=1;camera(dt);return;}clearing();
        if(riding()){                                             // 外头把船挪开了一点：记着，慢慢回到线上；挪远了就从这儿重排
            aside=rel(pos,rail->at(run,hint).at);if(aside.len()>40){if(bound&&rejoin()){}else if(bound||!beginLeg()){automatic=bound=false;order=course;}}
        }
        appliedRate=-1.;
        for(double rest=dt;rest>1e-9;){
            const double h=min(rest,1/30.);rest-=h;
            if(riding()||bearing)lid=9;if(riding())follow(h,propulsion,rate(requestedRate));else if(bearing&&bound&&!swing)bear(h,propulsion);else steerage(h,propulsion);
            if(pos.x<0)pos.x+=period;if(pos.x>=period)pos.x-=period;
            wait(h);time+=h*clock()*Tempo;minimum=min(minimum,sea.distance(pos));
        }
        appliedRate=haste;sea.wade(pos);
        lastGap=sea.distance(pos);
        nearby=sea.nearSite(pos,94,&shut);
        // 望见就算发现，照原版（db470）：了望的远近（dac30），大港再加二十四、小港加十六，不管隔没隔着地；原版一单位是十六分之一格。补给站发现没发现听账本的（take103）。照航线自动走不算，也照原版（d11a0 只在自己开的时候叫它）
        if(!automatic)for(int i=0;i<97;i++)if(!discovered[i]&&!shut[i])discovered[i]=min(rel(sea.ports[i].town,pos).len(),rel(sea.ports[i].road,pos).len())<=(spy+(big[i]?24:16))*cell/16;
        camera(dt);
    }
};
}
