// 混战背景里投在帆上的人影。真的在对打：排局用的是前景那一套（bout.h），刀真碰上，砍中了踉跄，最后有人跪下，倒了就换两个人顶上来；开场在后台一次排完，演的时候只查表。
// 前后两排：远的一排矮、淡、多，近的一排比真人大一倍，头和刀正好露在小艇和名牌之间。隔几秒一个特别大的影子从火光前跑过去；报胜负时，别的影子淡下去，只剩一个巨影举刀定住。
// 轮廓缩小存在 melee/vista/shade.pack，每个姿势在图上的哪里记在 shade.tab.pack（tools/vista.py）。
#pragma once
#import <Metal/Metal.h>
#include <simd/simd.h>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "show.h"
#include "../pack/pack.h"
namespace vista{
constexpr float WIDE=1700,TALL=568,TOP=283,FINE=4.25;        // 帆铺多大（画布像素），上沿在地平线以上多高；影子图一格合几个素材像素
struct Umbra{simd_float4 box,cell,more;};                    // box：正中的横坐标、脚下的纵坐标、宽、高（宽是负的就左右反过来）；cell：在图上的左上角、宽、高；more：多浓、哪一层（0 近 1 远 2 掠过去的巨影）
inline double toss(unsigned a,unsigned b,unsigned c){unsigned h=a*374761393u+b*668265263u+c*2147483647u+977;h=(h^(h>>13))*1274126177u;h^=h>>15;h*=2246822519u;return ((h^(h>>16))&0xffffff)/16777216.;}
inline double ease(double x){x=fmin(1,fmax(0,x));return x*x*(3-2*x);}
struct Cut{int n;float u,v,w,h,x,y;};                        // 第几格；图上的位置和大小；左上角在素材的哪里
typedef std::map<std::string,std::vector<Cut>> Book;
inline Book book(NSString*path){size_t n=0;void*p=pack_bytes(path.fileSystemRepresentation,&n);Book b;if(!p)return b;NSDictionary*d=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytesNoCopy:p length:n freeWhenDone:NO] options:0 error:nil];
 for(NSString*k in d)for(NSArray*q in d[k])b[k.UTF8String].push_back({[q[0] intValue],[q[1] floatValue],[q[2] floatValue],[q[3] floatValue],[q[4] floatValue],[q[5] floatValue],[q[6] floatValue]});pack_drop(p);return b;}
inline const Cut*find(const Book&b,const std::string&k,int n){auto i=b.find(k);if(i==b.end())return nullptr;const Cut*best=nullptr;for(auto&c:i->second)if(!best||abs(c.n-n)<abs(best->n-n))best=&c;return best;}
// 一格姿势摆到帆上：x 是锚点在哪，base 脚下多高，size 是真人画布大小的几倍
inline Umbra put(const Cut&c,double x,double base,double size,double root,double foot,double up,bool flip,double dark,float layer){
 const double k=size*bout::SCALE,w=c.w*FINE*k,h=c.h*FINE*k;return {{float(x+(flip?-1:1)*(c.x+c.w*FINE/2-root)*k),float(base+size*up+(foot-(c.y+c.h*FINE))*k),float(flip?-w:w),float(h)},{c.u,c.v,c.w,c.h},{float(dark),layer,0,0}};}
constexpr const char*FOLK[]={"raphael","clifford","carib","huamei"};
struct Theatre{
 struct Row{int n;double size,base,span,dark;float layer;};static constexpr Row rows[]={{7,.56,-140,1600,.62,1},{2,1.10,-250,1420,1,0}};
 struct Pose{const Cut*c=nullptr;float x=0,root=0,foot=0,up=0,fade=0;bool flip=false;};struct Moment{Pose a[2];bool hit=false;};
 Book cuts;std::vector<std::vector<Moment>> pairs;std::vector<Row> at;std::vector<double> home;std::vector<const Cut*> dash[2],salute;unsigned seed=0;int count=0;
 // 后台线程调：排 n 格
 bool open(NSString*root,unsigned seed_,int n){
  seed=seed_;count=n;cuts=book([root stringByAppendingString:@"/melee/vista/shade.tab.pack"]);if(cuts.empty())return false;std::string why;std::shared_ptr<const bout::Man> man[4];for(int i=0;i<4;i++)if(!(man[i]=show::man(root,FOLK[i],&why)))return false;
  auto all=[&](const char*k){std::vector<const Cut*> v;for(auto&c:cuts[k])v.push_back(&c);return v;};dash[0]=all("run.lo");dash[1]=all("run.kl");salute=all("ogsalute.cl");if(dash[0].empty()||dash[1].empty()||salute.empty())return false;
  int id=0;for(auto&r:rows)for(int i=0;i<r.n;i++,id++){at.push_back(r);home.push_back(((i+.5)/r.n-.5)*r.span+(toss(seed,id,3)-.5)*(r.layer?.24*r.span/r.n:50));}
  pairs.resize(id);auto to=pairs.data();auto men=man;const Book*book=&cuts;dispatch_apply(id,DISPATCH_APPLY_AUTO,^(size_t p){to[p]=play(men,*book,unsigned(p));});return true;}
 // 一对影子从头演到尾：一场打完，输的跪下、淡掉，换两个人从两边顶进来
 std::vector<Moment> play(const std::shared_ptr<const bout::Man>*man,const Book&b,unsigned id)const{
  std::vector<Moment> out;const bout::Stage ground{300,1e6};unsigned turn=0;auto r=[&]{return toss(seed,id*131+7,turn++);};int skip=int(r()*70);      // 头一场从半当中看起，免得各对一起举刀
  while(int(out.size())<count){
   const int me=int(r()*4),foe=(me+1+int(r()*3))%4,k=4+int(r()*4),won=int(r()*2);std::vector<bout::Exchange> chain;char last=0;
   for(int i=0;i<k;i++){char c;do c="ABC"[int(r()*3)];while(c==last);last=c;const bool end=i==k-1,cut=end||r()<.28;chain.push_back({end?won:int(r()*2),c,cut?c=='A'?'B':'A':c});}
   auto f=bout::fight(*man[me],*man[foe],ground,chain,true);const int stop=bout::last(*f)+30;auto R=bout::settle(*f,stop);double mid=0;bool first=true;
   for(int n=std::min(skip,stop/2);n<stop;n++){auto&q=R[n];Moment m;const double c=(q.actor[0].shade+q.actor[1].shade)/2;if(first)mid=c,first=false;mid+=(c-mid)*.05;
    const int age=out.empty()||skip?99:n;const double in=ease(age/12.),gone=1-ease((n-(stop-12))/12.);
    for(int s=0;s<2;s++){auto&a=q.actor[s];if(!a.k)continue;m.a[s]={find(b,a.k->name,a.n),float(a.x-mid+(s?1:-1)*(1-in)*110),float(a.root),float(a.foot),float(a.up),float(a.alpha*in*gone),a.flip<0?s==1:a.flip==1};}
    m.hit=q.event&&strcmp(q.event,"slip");out.push_back(m);}
   skip=0;}
  return out;}
 // told：报胜负报了几秒，还没报是负数
 std::vector<Umbra> cast(double t,double told,float*flare)const{
  std::vector<Umbra> o;const int n=std::max(0,int(t*24));const double dim=told<0?1:1-.88*ease(told/.5);
  for(size_t p=0;p<pairs.size();p++){auto&r=at[p];auto&P=pairs[p];auto&m=P[n%P.size()];for(auto&a:m.a)if(a.c&&a.fade>.01)o.push_back(put(*a.c,home[p]+a.x*r.size,r.base,r.size,a.root,a.foot,a.up,a.flip,r.dark*a.fade*dim,r.layer));
   if(!r.layer)for(int k=0;k<5;k++)if(P[std::max(0,n-k)%P.size()].hit)*flare=std::max(*flare,float(.20*(1-k/5.)));}      // 近处的影子碰上刀，火也晃一下
  if(told<0){const double gap=7.5,q=(t-3.2)/gap,k=floor(q),f=(q-k)*gap/1.9;if(k>=0&&f<1){const unsigned i=unsigned(k);const bool left=toss(seed,i,41)<.5;auto&run=dash[int(toss(seed,i,42)*2)];const double x=(f*2-1)*1350;
    o.push_back(put(*run[n%run.size()],left?x:-x,-335,1.55,bout::STAND,bout::FOOT,0,!left,1,2));}}
  else if(told>.12){const int k=std::min(int(salute.size())-1,int((told-.12)*30)+8);o.push_back(put(*salute[k],-150,-470,1.66,bout::STAND,bout::FOOT,0,false,ease((told-.12)/.35),0));}
  return o;}
};
// 船身随浪晃：人这一层的转角、起伏，背景那一层的转角、起伏。两拍叠着走，不重样；浪越大晃得越多。大小照原来那片真海量的
inline simd_float4 rock(double t,float rough){
 const float k=simd_clamp((rough-.16f)/.84f,0.f,1.f);auto w=[&](double p,double q,double a){return float(.62*sin(2*M_PI*t/p+a)+.38*sin(2*M_PI*t/q+2.1*a+1));};auto mix=[&](float a,float b){return a+(b-a)*k;};
 const float roll=w(3.1,4.9,.3);return {roll*mix(.018f,.027f),w(4.1,6.7,1.7)*mix(5,30),-roll*mix(.006f,.009f),w(4.1,6.7,1.1)*mix(8,21)};}
}
