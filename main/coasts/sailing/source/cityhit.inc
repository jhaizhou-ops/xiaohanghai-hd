// ---------- 点着的是不是城 ----------
// 从镜头顺着手指那条视线往前走：先碰着房子、城墙，或者落在城里的街上，才算点着这座城；先落到水面，就是点水。
// 房子在哪、多高，照画面用的那几张表现排成一张高低图（footing114），一座城头一回用到时排，4 到 11 毫秒，往后一次查 0.002 毫秒。以前拿离城心 150 以内当城，锚地前头的水也算进去了（2026-12-27 内测：点海面开船，误进杭州）
struct Roofs122{
    static constexpr double Cell=2.5,Street=14;              // Street：离房子这么近的地都算街上
    passage::V road;double x0=0,y0=0,far=0;int w=0,h=0;vector<float> top;vector<bool> ground;passage::V mid;      // top：这一格最高的东西离水面多高，没有是 0；ground：街上
    int at(passage::V r)const{const int i=int(floor((r.x-x0)/Cell)),j=int(floor((r.y-y0)/Cell));return i<0||j<0||i>=w||j>=h?-1:j*w+i;}
};
mutable unordered_map<int,Roofs122> roofs122;               // 城长大、改了样子就全作废（layTowns）
const Roofs122& roofsOf(int id)const{
    if(auto a=roofs122.find(id);a!=roofs122.end())return a->second;
    auto &c=roofs122[id];const auto &site=nav.sea.ports[id];c.road=site.road;vector<pair<passage::V,float>> dots;double ax=1e9,ay=1e9,bx=-1e9,by=-1e9;
    const auto put=[&](passage::V q,float top){const auto r=passage::rel(q,c.road);ax=min(ax,r.x);ay=min(ay,r.y);bx=max(bx,r.x);by=max(by,r.y);dots.push_back({r,top});};
    const Ward &ward=wardOf[id];
    if(ward.scale>0){                                       // 四座专属场景：民居另有自己的坐标和比例（wardPlace）
        const auto u=passage::unit(site.phi),v=passage::unit(site.phi-M_PI/2);auto *all=static_cast<const Parcel*>(homeRows.contents);
        for(unsigned k=0;k<homeSpan[id].count;k++){const auto &b=all[homeSpan[id].first+k];const float ch=cosf(b.body.w),sh=sinf(b.body.w),half=.5f*fabsf(b.size.z),deep=.5f*fabsf(b.size.w);const int n=max(1,int(ceilf(half))),m=max(1,int(ceilf(deep)));
            for(int i=-n;i<=n;i++)for(int j=-m;j<=m;j++){const float x=half*i/n,z=deep*j/m;const double X=(b.size.x+ch*x-sh*z)*ward.scale,Y=(b.size.y+sh*x+ch*z)*ward.scale+ward.z0-104;put(site.road+u*X+v*Y,(b.body.x+tall122(b))*ward.scale);}}
    }else footing114(id,[&](passage::V q,int kind,float top){if(kind<2)put(q,top);},true);      // 木码头不算：它就架在水上。炮台不算：多半孤零零立在城外一两百远的岬角上，点它有 fortAt97
    if(dots.empty())return c;const double rim=Roofs122::Street+2*Roofs122::Cell;c.x0=ax-rim;c.y0=ay-rim;c.w=int((bx-ax+2*rim)/Roofs122::Cell)+1;c.h=int((by-ay+2*rim)/Roofs122::Cell)+1;c.mid={(ax+bx)/2,(ay+by)/2};c.far=hypot(bx-ax,by-ay)/2+rim;
    const auto &plan=plans[id];const bool drawn=ward.scale<=0&&plan.extent.x>0;
    const auto dry=[&](passage::V r){return drawn?r.x*plan.bank.y-r.y*plan.bank.x>bank122(id,float(r.x*plan.bank.x+r.y*plan.bank.y))+1:nav.sea.shore(c.road+r)<=0;};      // 是不是画出来的岸
    vector<float> raw(c.w*c.h);for(auto &d:dots)if(const int k=c.at(d.first);k>=0)raw[k]=max(raw[k],d.second);c.top=raw;c.ground.assign(raw.size(),false);const int reach=int(Roofs122::Street/Roofs122::Cell);
    for(int j=0;j<c.h;j++)for(int i=0;i<c.w;i++){
        const int k=j*c.w+i;if(!dry({c.x0+(i+.5)*Roofs122::Cell,c.y0+(j+.5)*Roofs122::Cell})){if(c.top[k]<3)c.top[k]=0;continue;}      // 水上不往外放宽；石阶、浮台这些一人来高的也不算，伸到水上的棚屋才算
        for(int v=max(0,j-reach);v<=min(c.h-1,j+reach);v++)for(int u=max(0,i-reach);u<=min(c.w-1,i+reach);u++)if(const float t=raw[v*c.w+u];t>0){if(hypot(u-i,v-j)<=reach)c.ground[k]=true;if(abs(u-i)<2&&abs(v-j)<2)c.top[k]=max(c.top[k],t);}
    }
    return c;
}
// side：这条视线往前走一步横着走几步；drop：往前走一步降多少（负的是往上看）。都照画面里的长短。open(i) 这座城算不算。没有是 -1
template<class F>int cityOn122(double side,double drop,F &&open)const{
    using namespace passage;const double k=p.scale/.699,plane=drop>1e-6?p.eye/drop:1e9;      // plane：视线落到水面有多远
    const auto spot=[&](double depth){return seaEye({(side*depth-p.focus.x)/k,(depth-p.focus.y)/k},nav.view);};      // 离船多远
    const V a=spot(0),step=spot(k)-a;const double len=step.len();int best=-1;double first=1e9;
    for(int i=0;i<int(nav.sea.ports.size());i++){
        const V road=rel(nav.sea.ports[i].road,nav.pos);const double away=road.len();if(away>1000||!open(i))continue;      // 再远就沉到地平线下，不画了
        const auto &c=roofsOf(i);if(c.top.empty())continue;
        const double sink=9*smooth(526,862,away)+27*smooth(801,978,away);const V m=road+c.mid-a;const double t=m.dot(step)/(len*len),off=(m-step*t).len();if(off>c.far)continue;
        const double from=max(1.,t-c.far/len),to=min({t+c.far/len,first,plane/k});
        for(double d=from;d<=to;d+=1.2/len){
            const int q=c.at(a+step*d-road);if(q<0)continue;const double high=(p.eye-drop*d*k)/k;if(c.top[q]>0&&high<=c.top[q]-sink){first=d;best=i;break;}
        }
        if(plane/k<=t+c.far/len&&plane/k<first)if(const int q=c.at(a+step*(plane/k)-road);q>=0&&c.ground[q]&&sink<2)first=plane/k,best=i;      // 落在街上
    }
    return best;
}
