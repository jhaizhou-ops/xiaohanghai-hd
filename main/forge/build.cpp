// 图纸 → 网格。坐标是船身单位：一条船 35 格长，x 朝船头，y 朝上、0 是水线，z 右舷为正。别处量出来是米的，都乘 k（一米几格）。
#include "build.h"
#include "clay.h"
#include <algorithm>
#include <functional>
#include <unordered_map>
#include <cstring>
namespace forge {
constexpr float PI=3.14159265f;
static float sat(float x){return std::clamp(x,0.f,1.f);}static float ease(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}static float lerp(float a,float b,float t){return a+(b-a)*t;}
static float curve(const float *v,float t){                               // 过每个控制点、不冒头的光滑曲线（Fritsch–Carlson）
  constexpr int n=RIBS;float d[n-1],m[n];for(int i=0;i<n-1;i++)d[i]=v[i+1]-v[i];m[0]=1.5f*d[0]-.5f*d[1];m[n-1]=1.5f*d[n-2]-.5f*d[n-3];
  auto end=[](float &a,float s){if(a*s<=0)a=0;else if(std::fabs(a)>3*std::fabs(s))a=3*s;};end(m[0],d[0]);end(m[n-1],d[n-2]);
  for(int i=1;i<n-1;i++)m[i]=d[i-1]*d[i]<=0?0:2*d[i-1]*d[i]/(d[i-1]+d[i]);
  const float x=sat(t)*(n-1);const int i=std::min(n-2,int(x));const float s=x-i,s2=s*s,s3=s2*s;return v[i]*(2*s3-3*s2+1)+m[i]*(s3-2*s2+s)+v[i+1]*(3*s2-2*s3)+m[i+1]*(s3-s2);
}
Shape::Shape(const Hull &a):h(a){metre=h.length/(x1-x0);keel=h.twin.kind==1?.24f*h.top[3]/metre:-h.depth/metre;if(h.twin.kind==1)h.full=std::max(h.full,.8f);}      // 双体：船身架在水上
float Shape::low()const{return h.twin.kind==1?keel+.16f*(top(.5f)-keel)+.85f/metre:std::max(.35f/metre,keel+.45f/metre);}
float Shape::apart()const{const float b=*std::max_element(h.half,h.half+RIBS)/metre;return std::min(15.f,h.twin.kind==1?b*.62f*h.twin.gap:h.twin.kind==2?b*(1.f+.85f*h.twin.gap):0);}
float Shape::slim()const{const float b=*std::max_element(h.half,h.half+RIBS)/metre;return h.twin.kind==1?b*.27f*h.twin.size:b*.17f*h.twin.size;}
V3 Sheet::flat(float u,float v)const{
  if(kind<4)return mix(mix(a,b,u),mix(c,d,u),v);
  if(kind==4){const float scal=1-e1*std::pow(std::max(0.f,std::sin(PI*(u*b.z-std::floor(u*b.z+1e-4f)))),.8f),side=1-std::fabs(2*u-1),r=b.x*lerp(scal*(1-e2*side*side),.05f,v),q=(2*u-1)*b.y;return a+V3{0,r*std::cos(q),r*std::sin(q)};}
  const float scal=1-e1*std::pow(std::max(0.f,std::sin(PI*(u*5-std::floor(u*5+1e-4f)))),.8f),L=b.x*(1-.45f*u)*scal,r=L*(1-.96f*v),q=lerp(-.22f,1.38f,u)+.40f*b.y*(1-u*.4f);return a+V3{-r*std::sin(q),r*std::cos(q)*std::sin(e2)+b.x*.16f*std::sin(PI*.8f*r/b.x),b.z*r*std::cos(q)*std::cos(e2)};}
float Shape::plan(float t)const{return curve(h.half,t)/metre;}
float Shape::top(float t)const{return curve(h.top,t)/metre;}
float Shape::deck(float t)const{return top(t)-1.05f/metre;}
static float sweep(float q){q=sat(q);return .62f*(1-std::sqrt(std::max(0.f,q*(2-q))))+.38f*(1-q);}
float Shape::bow(float y)const{return x1-h.bow/metre*sweep((y-keel)/(top(1)-keel));}
float Shape::stern(float y)const{const float q=sat((y-keel)/(top(0)-keel));return x0+h.stern/metre*(1-q);}
float Shape::half(float t,float y)const{
  t=sat(t);const float up=top(t),q=(y-keel)/(up-keel),k=sat(q),full=.30f+.55f*h.full;constexpr float swell=.58f;        // swell：最宽处在多高
  float s;if(k<swell){const float a=1-k/swell,p=1.55f+3.4f*full;s=std::pow(std::max(0.f,1-std::pow(a,p)),1/(1.15f+1.0f*full));s=lerp(s,k/swell,.34f*(1-full));}else{const float a=(q-swell)/(1-swell);s=1-h.tumble*(q<=1?a*a:2*a-1);}
  const float b=plan(t),nose=sat(h.half[RIBS-1]/std::max(.1f,h.half[RIBS-2])*1.3f-.12f),tail=sat(h.half[0]/std::max(.1f,h.half[1])*1.25f);
  const float low=std::pow(1-k,.85f),wb=.09f+.34f*low,ws=.07f+.34f*low;auto bite=[](float x){x=1-sat(x);return 1-x*x;};
  const float fb=lerp(bite((1-t)/wb),1.f,nose*std::pow(k,1.7f)),fs=lerp(bite(t/ws),1.f,tail*ease(.40f,.70f,k));
  return std::max(.13f/metre*(k<.02f?.8f:1.f),b*s*std::min(fb,1.f)*std::min(fs,1.f));
}
V3 Shape::at(float t,float y,float side,float out)const{const float a=stern(y),b=bow(y);V3 p{a+(b-a)*t,y,side*half(t,y)};return out?p+normal(t,y,side)*out:p;}
V3 Shape::normal(float t,float y,float side)const{
  const float e=.006f,g=.05f;const float t0=std::max(0.f,t-e),t1=std::min(1.f,t+e);auto P=[&](float t,float y){const float a=stern(y),b=bow(y);return V3{a+(b-a)*t,y,half(t,y)};};
  V3 n=norm(cross(P(t,y+g)-P(t,y-g),P(t1,y)-P(t0,y)));if(n.z<0)n=n*-1;return {n.x,n.y,n.z*side};}
float Shape::tOf(float x,float y)const{return sat((x-stern(y))/(bow(y)-stern(y)));}

struct Skin{uint32_t c;int m;};
static uint32_t tint(uint32_t c,float k){uint32_t o=c&0xff000000u;      // 顶上八位是哪个部位，别丢
  for(int s=0;s<24;s+=8)o|=uint32_t(std::clamp(float(c>>s&255)*k,0.f,255.f))<<s;return o;}
static uint32_t dye(Mat k){static const uint32_t c[]={0x7d4c2e,0xb08150,0x93602f,0x2e2622,0xd9cfb8,0x8c2f22,0x2f5c49,0x1f3654,0x4a5054,0xc07a44,0xdcad65,0x9aa4aa,0xd8dce0,0x4f9a72,0xbfe0ee,0xe2d6b6,0x3f86b8,0x3a1c14,0x2e5a4c,0x3a2c24,0x808080};return c[k];}
// 料号 20 往上是自己的画法（forge.metal 的 forgeStuff）：0 黑铁 1 铜 2 金 3 钢 4 银 5 玉 6 冰 7 骨 8 琉璃 9 熔岩 10 鬼火 11 漆（玩家自己调的颜色，照调的画） 12 木头（只给捏的泥用）
static int stuff(Mat k){static const int s[]={-1,-1,-1,-1,-1,-1,-1,-1,0,1,2,3,4,5,6,7,8,9,10,-1,11};return s[k];}
static Skin skinOf(Mat k,uint32_t ink,int wood){const int s=stuff(k);return {k==PAINT?ink:dye(k),s<0?wood:20+s};}
constexpr uint32_t GLASS=0x214753,HOLE=0x0d0b0a,HEMP=0x59412b,TAR=0x271b17,BRASS=0xa17943;

struct Yard{
  struct Heap{std::vector<Vertex> v;std::vector<uint8_t> who;};Heap bone,shell,solid,cloth;Heap *to=&solid;bool far,tiny;
  const Plan &p;Shape s;float k;                                            // k：一米几格
  std::vector<Vertex> table;Built out;
  Yard(const Plan &a,int f):far(f>0),tiny(f>1),p(a),s(a.hull),k(1/s.metre){}
  Skin board(int q)const{Skin s=skinOf(*matOf(const_cast<Plan&>(p),q),*inkOf(const_cast<Plan&>(p),q),1);if(s.m>=20)s.m+=40;s.c|=uint32_t(q+1)<<24;return s;}      // 一大片的板；料号加四十是要画出拼缝
  Skin rail_(int q)const{const Mat m=*matOf(const_cast<Plan&>(p),q);Skin s=skinOf(m,*inkOf(const_cast<Plan&>(p),q),m==GOLD?13:0);s.c|=uint32_t(q+1)<<24;return s;}        // 杆、条、框
  Skin loose(Mat plain,float k=1)const{if(stuff(p.look.deck)>=0||p.look.deck==PAINT)return rail_(DECK);return {tint(dye(plain),k)|uint32_t(DECK+1)<<24,0};}      // 甲板上的零碎：木甲板就是木头的，甲板换了料就跟着换
  bool sorted=false;
  int stick=-1;                                                             // 正造着哪一组桅：0 前 1 主 2 后，和海战里断桅的三组一样；不动的杆子也记着，断了要一起倒
  uint8_t part=HULL;                                                        // 没写明的算哪个部位
  void vert(V3 a,Skin c,int j,float u,float w,V3 n={}){
    if(stick>=0&&!j&&to==&solid)plain(a,c,9,float(stick),0,n);else plain(a,c,j,u,w,n);}
  void plain(V3 a,Skin c,int j,float u,float w,V3 n={}){
    to->who.push_back(c.c>>24?uint8_t((c.c>>24)-1):part);c.c&=0xffffff;
    if(c.m>=20){const bool plate=c.m>=60;const int kind=c.m-(plate?60:20);if(j){if(kind==11)to->v.push_back({a.x,a.y,a.z,c.c|uint32_t(j)<<28,u,w});else to->v.push_back({a.x,a.y,a.z,(c.c&0xfffff0u)|uint32_t(kind)|12u<<24|uint32_t(j)<<28,u,w});return;}      // 料号只占颜色末四位：倒影、水下、手机上的简单画法只认颜色，全占了会画成黑的
      to->v.push_back({a.x,a.y,a.z,c.c|13u<<24,pack(n),-10200.f-600.f*kind-(plate?300.f:0)-235.f});return;}
    if(c.m==13&&!j)u=0,w=-7000;to->v.push_back({a.x,a.y,a.z,c.c|uint32_t(c.m)<<24|uint32_t(j)<<28,u,w});}
  static float pack(V3 N){const float w=std::max(1e-6f,std::fabs(N.x)+std::fabs(N.y)+std::fabs(N.z));float ex=N.x/w,ey=N.y/w;if(N.z<0){const float ox=ex;ex=(1-std::fabs(ey))*(ox>=0?1:-1);ey=(1-std::fabs(ox))*(ey>=0?1:-1);}return std::round((ex*.5f+.5f)*4095)*4096+std::round((ey*.5f+.5f)*4095);}
  void tri(V3 a,V3 b,V3 c,Skin q,int j=0){const V3 n=q.m>=20?norm(cross(b-a,c-a)):V3{};vert(a,q,j,0,0,n);vert(b,q,j,1,0,n);vert(c,q,j,1,1,n);}
  void quad(V3 a,V3 b,V3 c,V3 d,Skin q,int j=0,float jx=0,float jy=0,const V3 *n=nullptr){      // n：四个角各朝哪边，弯面给了才光滑
    if(j){for(V3 e:{a,b,c,c,d,a})vert(e,q,j,jx,jy);return;}V3 f[4];if(q.m>=20){if(n)std::copy(n,n+4,f);else std::fill(f,f+4,norm(cross(c-a,d-b)));}
    vert(a,q,0,0,0,f[0]);vert(b,q,0,1,0,f[1]);vert(c,q,0,1,1,f[2]);vert(c,q,0,1,1,f[2]);vert(d,q,0,0,1,f[3]);vert(a,q,0,0,0,f[0]);}
  void box(V3 c,V3 h,Skin q,V3 X={1,0,0},V3 Y={0,1,0}){                      // h 半长
    V3 Z=cross(X,Y),a[3]={X*h.x,Y*h.y,Z*h.z};for(int i=0;i<3;i++)for(float e:{-1.f,1.f}){V3 o=c+a[i]*e,u=a[(i+1)%3],w=a[(i+2)%3];quad(o-u-w,o+u-w,o+u+w,o-u+w,q);}}
  void rod(V3 a,V3 b,float r,float R,Skin q,int n=6,int j=0,float jx=0,float jy=0,bool cap=false){
    if(far)n=std::min(n,4);V3 d=norm(b-a),e=norm(cross(d,std::fabs(d.z)<.85f?V3{0,0,1}:V3{1,0,0})),f=cross(d,e);V3 p0,p1,z0;
    for(int i=0;i<=n;i++){const float t=2*PI*i/n;V3 z=e*std::cos(t)+f*std::sin(t),x=a+z*r,y=b+z*R;if(i){const V3 N[4]={z0,z,z,z0};quad(p0,x,y,p1,q,j,jx,jy,N);if(cap){if(j){vert(p0,q,j,jx,jy);vert(x,q,j,jx,jy);vert(a,q,j,jx,jy);vert(p1,q,j,jx,jy);vert(y,q,j,jx,jy);vert(b,q,j,jx,jy);}else tri(p0,x,a,q),tri(p1,y,b,q);}}p0=x;p1=y;z0=z;}}
  void rope(V3 a,V3 b,float r=.018f,uint32_t c=HEMP){rod(a,b,r*k,r*k,{c,3},3);}
  void path(const std::vector<V3> &L,float r,Skin q,int n=5){for(size_t i=1;i<L.size();i++)rod(L[i-1],L[i],r,r,q,n);}
  void ball(V3 c,float r,Skin q,int n=8){const int m=std::max(3,n/2);auto P=[&](int i,int j){const float a=PI*i/m,b=2*PI*j/n;return c+V3{r*std::sin(a)*std::cos(b),r*std::cos(a),r*std::sin(a)*std::sin(b)};};for(int i=0;i<m;i++)for(int j=0;j<n;j++)quad(P(i,j),P(i,j+1),P(i+1,j+1),P(i+1,j),q);}
  void lathe(V3 c,std::initializer_list<std::pair<float,float>> prof,Skin q,int n=8){if(far)n=5;std::vector<std::pair<float,float>> f(prof);for(size_t i=1;i<f.size();i++)rod(c+V3{0,f[i-1].first,0},c+V3{0,f[i].first+1e-4f,0},f[i-1].second,f[i].second,q,n);}
  // 沿船舷走的一条方木：高低跟着 y(t)，h 高，d 凸出多少
  void strake(float a,float b,const std::function<float(float)> &y,float h,float d,Skin q,int n=48,float base=-.02f){
    if(far)n/=2;for(float side:{-1.f,1.f}){V3 was[4];for(int i=0;i<=n;i++){const float t=lerp(a,b,float(i)/n),m=y(t);V3 now[4]={s.at(t,m-h/2,side,base),s.at(t,m-h/2,side,d),s.at(t,m+h/2,side,d),s.at(t,m+h/2,side,base)};
      if(i)for(int j=0;j<3;j++)quad(was[j],now[j],now[j+1],was[j+1],{tint(q.c,j==0?.72f:j==1?1.f:1.12f),q.m});if(!i||i==n)quad(now[0],now[1],now[2],now[3],q);std::copy(now,now+4,was);}}}

  // —— 骨架 ——
  void timber(const std::vector<V3> &L,const std::vector<V3> &outward,float w,float d,Skin q){   // 沿一串点的方料：w 宽，d 厚（朝里）
    V3 was[4];for(size_t i=0;i<L.size();i++){V3 dir=norm(L[std::min(i+1,L.size()-1)]-L[i?i-1:0]),o=norm(outward[i]-dir*dot(outward[i],dir)),z=cross(dir,o)*(w/2);V3 now[4]={L[i]-z,L[i]+z,L[i]+z-o*d,L[i]-z-o*d};
      if(i)for(int j=0;j<4;j++)quad(was[j],now[j],now[(j+1)%4],was[(j+1)%4],{tint(q.c,j==0?1.08f:j==2?.8f:.93f),q.m});if(!i||i+1==L.size())quad(now[0],now[1],now[2],now[3],{tint(q.c,1.25f),q.m});std::copy(now,now+4,was);}}
  void bones(){
    to=&bone;const Skin a{0x9a6b40,0},b{0xc79a62,0};const int n=std::clamp(int(p.hull.length*.62f),14,34)/2*2;
    for(int i=0;i<=n;i++){const float t=lerp(.03f,.965f,float(i)/n);const float up=s.top(t);bool main=false;for(int r=1;r<RIBS-1;r++)main|=std::fabs(t-float(r)/(RIBS-1))<.5f/n;
      for(float side:{-1.f,1.f}){std::vector<V3> L,O;for(int j=0;j<=16;j++){const float y=lerp(s.keel+.04f,up+.35f*k,std::pow(j/16.f,1.25f));L.push_back(s.at(t,y,side,-.03f));O.push_back(s.normal(t,y,side));}timber(L,O,(main?.34f:.27f)*k,.26f*k,main?b:a);}
      const float y=s.deck(t)-.12f*k,w=s.half(t,y)-.2f*k;if(w>.4f*k&&i%2==0){V3 c=s.at(t,y,1);std::vector<V3> L,O;for(int j=0;j<=6;j++){const float z=lerp(-w,w,j/6.f);L.push_back({c.x,y+.16f*k*(1-z*z/(w*w)),z});O.push_back({0,1,0});}timber(L,O,.24f*k,.22f*k,{0xb58250,0});}}
    std::vector<V3> L,O;const float low=s.keel;for(int i=0;i<=20;i++){L.push_back({lerp(s.stern(low),s.bow(low),i/20.f),low,0});O.push_back({0,-1,0});}timber(L,O,.46f*k,.5f*k,{0x7b5230,0});
    for(int e=0;e<2;e++){L.clear();O.clear();const float up=s.top(e)+.5f*k;for(int j=0;j<=18;j++){const float y=lerp(low-.05f,up,j/18.f);L.push_back({e?s.bow(y)+.1f*k:s.stern(y)-.1f*k,y,0});O.push_back({e?1.f:-1.f,0,0});}timber(L,O,.40f*k,.46f*k,{0x7b5230,0});}
    for(float q:{.24f,.46f,.70f,1.f})for(float side:{-1.f,1.f}){L.clear();O.clear();for(int i=0;i<=40;i++){const float t=.012f+.976f*i/40,y=lerp(s.keel,s.top(t),q);L.push_back(s.at(t,y,side,.09f*k));O.push_back(s.normal(t,y,side));}timber(L,O,.16f*k,.09f*k,q==1?b:Skin{0xd2a86f,0});}
    if(p.hull.half[0]>.5f){const float y=s.top(0),w=s.half(0,y);for(float q:{.55f,.78f,1.f}){const float h=lerp(s.keel,y,q),z=s.half(0,h);box({s.stern(h),h,0},{.13f*k,.14f*k,z},b);}(void)w;}
  }

  // —— 船板 ——
  void planks(){
    to=&shell;const int m=far?30:72,n=far?9:22;const Skin q=board(HULL),low_=board(BOTTOM);const bool iron=p.look.plate;
    std::vector<float> T;for(int i=0;i<=m;i++){float t=float(i)/m;t=t+.045f*std::sin(2*PI*t)*-1;T.push_back(sat(t));}      // 两头密一些
    const int wet=int(n*.42f);const float line=.05f*k;                       // 水线以下刷焦油：头几排正好排到水线，黑线是平的
    for(int j=0;j<n;j++){const float a=j,b=j+1;const float lot[]={1.f,.94f,1.05f,.9f,.98f};
      for(int i=0;i<m;i++){const float t=T[i],u=T[i+1];auto Y=[&](float t,float r){return s.keel>line?lerp(s.keel,s.top(t),r/n):r<=wet?lerp(s.keel,line,std::pow(r/wet,1.25f)):lerp(line,s.top(t),(r-wet)/(n-wet));};
        for(float side:{-1.f,1.f}){V3 A=s.at(t,Y(t,a),side),B=s.at(u,Y(u,a),side),C=s.at(u,Y(u,b),side),D=s.at(t,Y(t,b),side);
          if(iron&&j>=wet){const Skin f{tint(0x565d60u|(q.c&0xff000000u),lot[(i/3+j*2)%5]),9};const float x0=(i%3)/3.f,x1=x0+1/3.f;vert(A,f,0,x0,0);vert(B,f,0,x1,0);vert(C,f,0,x1,1);vert(C,f,0,x1,1);vert(D,f,0,x0,1);vert(A,f,0,x0,0);}
          else{const Skin &z=j<wet?low_:q;const V3 N[4]={s.normal(t,A.y,side),s.normal(u,B.y,side),s.normal(u,C.y,side),s.normal(t,D.y,side)};quad(A,B,C,D,{tint(z.c,z.m==1?lot[(j*3+i/6)%5]:1),z.m},0,0,0,z.m>=20?N:nullptr);}}
        if(!i||i==m-1){const float e=i?1.f:0.f;quad(s.at(e,Y(e,a),-1),s.at(e,Y(e,a),1),s.at(e,Y(e,b),1),s.at(e,Y(e,b),-1),j<wet?low_:Skin{tint(q.c,.92f),q.m});}}}
    to=&solid;
    floats();
    // 龙骨、艏柱、艉柱
    const Skin w=rail_(WALE);std::vector<V3> L,O;const float low=s.keel;for(int i=0;i<=16;i++){L.push_back({lerp(s.stern(low),s.bow(low),i/16.f),low-.16f*k,0});O.push_back({0,-1,0});}timber(L,O,.36f*k,.4f*k,rail_(BOTTOM));
    for(int e=0;e<2;e++){L.clear();O.clear();const float up=s.top(e)+(e?.35f:0)*k;for(int j=0;j<=22;j++){const float y=lerp(low-.16f*k,up,j/22.f);L.push_back({e?s.bow(y)+.17f*k:s.stern(y)-.13f*k,y,0});O.push_back({e?1.f:-1.f,0,0});}timber(L,O,.34f*k,.42f*k,w);}
    rudder();
    // 护舷木两道、色带、舷墙上沿
    auto off=[&](float d){return [this,d](float t){return s.top(t)-d*k;};};const float room=p.hull.top[3];
    strake(.004f,.994f,off(room*.60f),.24f*k,.11f*k,w);strake(.004f,.994f,off(room*.36f),.18f*k,.09f*k,w);
    strake(.004f,.994f,off(.50f),.56f*k,.035f*k,rail_(BAND));
    if(p.look.gilt>.05f){const Skin g{0xdcad65,13};strake(.004f,.994f,off(.21f),.055f*k,.075f*k,g);strake(.004f,.994f,off(.80f),.055f*k,.075f*k,g);if(p.look.gilt>.45f&&!far)studs(g);}
    inside();
  }
  void studs(Skin g){for(float side:{-1.f,1.f})for(int i=0;i<int(p.hull.length*.8f);i++){const float t=.03f+.94f*(i+.5f)/int(p.hull.length*.8f),y=s.top(t)-.5f*k;V3 c=s.at(t,y,side,.06f*k),n=s.normal(t,y,side),x=norm(V3{1,0,-n.x/std::max(.2f,std::fabs(n.z))*side}),u=norm(cross(x,n));if(u.y<0)u=u*-1;const float r=.15f*k;V3 tip=c+n*(.06f*k);V3 e[4]={c+x*r*1.35f,c+u*r,c-x*r*1.35f,c-u*r};for(int j=0;j<4;j++)tri(tip,e[j],e[(j+1)%4],g);}}
  void inside(){                                                            // 甲板、舷墙里侧、上沿
    const int n=far?26:56;const Skin d=board(DECK),in=board(HULL),r=rail_(RAIL);const float thick=.16f*k;
    for(int i=0;i<n;i++){const float a=.004f+.990f*i/n,b=.004f+.990f*(i+1)/n;const float ya=s.deck(a),yb=s.deck(b),za=std::max(.02f,s.half(a,ya)-thick*.7f),zb=std::max(.02f,s.half(b,yb)-thick*.7f);V3 A=s.at(a,ya,1),B=s.at(b,yb,1);
      for(int j=0;j<4;j++){const float u=-1+.5f*j,w=u+.5f;auto hump=[&](float f){return .10f*k*(1-f*f);};quad({A.x,ya+hump(u),u*za},{B.x,yb+hump(u),u*zb},{B.x,yb+hump(w),w*zb},{A.x,ya+hump(w),w*za},d);}
      for(float side:{-1.f,1.f}){auto I=[&](float t,float y){V3 q=s.at(t,y,side);q.z=side*std::max(.02f,std::fabs(q.z)-thick);return q;};quad(I(a,ya-.05f),I(b,yb-.05f),I(b,s.top(b)),I(a,s.top(a)),in);}}
    for(float side:{-1.f,1.f}){V3 was[4];for(int i=0;i<=n;i++){const float t=.002f+.994f*i/n,y=s.top(t);V3 o=s.at(t,y,side);const float z=std::fabs(o.z);V3 now[4]={{o.x,y-.03f*k,side*(z+.09f*k)},{o.x,y+.11f*k,side*(z+.09f*k)},{o.x,y+.11f*k,side*std::max(0.f,z-.27f*k)},{o.x,y-.03f*k,side*std::max(0.f,z-.27f*k)}};if(i)for(int j=0;j<3;j++)quad(was[j],now[j],now[j+1],was[j+1],{tint(r.c,j==1?1.1f:.85f),r.m});std::copy(now,now+4,was);}}
  }
  // 双体、三体两边的窄船，和连着的横梁
  void floats(){
    const auto &w2=p.hull.twin;if(!w2.kind)return;const float G=s.apart(),W=s.slim(),deep=p.hull.depth*k*(w2.kind==1?.85f:.5f)*std::min(1.2f,w2.size),y1=w2.kind==1?s.keel+.16f*(s.top(.5f)-s.keel):.34f*s.top(.5f)*std::min(1.25f,w2.size);const float len=w2.kind==1?17.2f:10.5f*std::min(1.35f,.6f+.4f*w2.size),mid=w2.kind==1?-.2f:-.8f;
    const Skin up=board(HULL),low=board(BOTTOM),deck=board(DECK),edge=rail_(WALE);const int n=far?14:36,m=far?5:12;const float line=.05f*k;
    auto top=[&](float t){const float q=2*t-1;return y1+(w2.kind==1?.40f:q>0?.95f:.45f)*k*std::pow(std::fabs(q),3.f)*w2.size;};auto wide=[&](float t){const float q=std::fabs(2*t-1);return std::max(.03f,W*std::pow(std::max(0.f,1-std::pow(q,2.5f)),.62f));};
    auto low0=[&](float t){return -deep*(1-.55f*std::pow(std::fabs(2*t-1),4.f));};const int wet=int(m*.45f);auto V=[&](float t,int j){const float w=std::clamp((line-low0(t))/(top(t)-low0(t)),.08f,.92f);return j<=wet?w*j/wet:lerp(w,1.f,float(j-wet)/(m-wet));};      // 有一排正好排到水线，漆的分界是平的
    for(float e:{-1.f,1.f}){auto P=[&](float t,float v,float side){const float q=2*t-1,y=lerp(low0(t),top(t),v);return V3{mid+q*len+(q>0?1.1f:.4f)*k*v*std::pow(std::fabs(q),6.f),y,e*G+side*wide(t)*std::pow(std::sin(PI/2*std::min(1.f,.06f+v*1.35f)),.8f)};};
      for(float side:{-1.f,1.f})for(int i=0;i<n;i++)for(int j=0;j<m;j++){const float a=float(i)/n,b=float(i+1)/n;V3 A=P(a,V(a,j),side),B=P(b,V(b,j),side),C=P(b,V(b,j+1),side),D=P(a,V(a,j+1),side);const Skin &z=j<wet?low:up;V3 o=norm(cross(B-A,D-A));if(o.z*side<0)o=o*-1;const V3 N[4]={o,o,o,o};quad(A,B,C,D,z,0,0,0,z.m>=20?N:nullptr);}
      for(int i=0;i<n;i++){const float a=float(i)/n,b=float(i+1)/n;V3 A=P(a,1,-1),B=P(b,1,-1),C=P(b,1,1),D=P(a,1,1);const V3 dn{0,-.10f*k,0};quad(A+dn,B+dn,C+dn,D+dn,deck);}
      for(float side:{-1.f,1.f}){std::vector<V3> L;for(int i=0;i<=n;i++)L.push_back(P(float(i)/n,1,side));path(L,.10f*k,edge,far?3:5);}
      std::vector<V3> K;for(int i=0;i<=n;i++)K.push_back(P(float(i)/n,0,1)*1.f+V3{0,-.05f*k,0});for(auto &q:K)q.z=e*G;path(K,.13f*k,rail_(BOTTOM),4);
      {const V3 a=P(0,.15f,1),b=P(0,.95f,1);for(float z:{-1.f,1.f}){V3 d{0,0,z*.07f*k};V3 A{a.x,a.y,e*G},B{b.x,b.y,e*G},C{b.x-.7f*k,b.y,e*G},D{a.x-1.1f*k,a.y,e*G};quad(A+d,D+d,C+d,B+d,rail_(BOTTOM));}}      // 各有一片舵
      if(w2.kind==2){const int beams=3;std::vector<V3> last;for(int i=0;i<beams;i++){const float x=mid+len*(-.62f+.62f*i),t=s.tOf(x,s.deck(.5f)),y=s.deck(t)+.35f*k,z=s.half(t,s.deck(t));std::vector<V3> L;for(int j=0;j<=(far?4:12);j++){const float f=j/(far?4.f:12.f);L.push_back({x,lerp(y,y1+.05f*k,f*f)+std::sin(PI*f)*.9f*k,e*lerp(z*.35f,G,f)});}path(L,.17f*k,rail_(SPAR),far?4:8);rod({x,y1+.35f*k,e*(G-W*.8f)},{x,y1+.35f*k,e*(G+W*.8f)},.09f*k,.09f*k,edge,5);
          if(last.size()&&!far)for(size_t j=3;j+1<L.size();j++){const int q=int(L.size())-1;(void)q;rope(last[j],L[j],.02f);}if(last.size()&&!far)for(int a=1;a<9;a++){const float f=a/9.f;for(size_t j=3;j+2<L.size();j++)rope(mix(last[j],L[j],f),mix(last[j+1],L[j+1],f),.014f);}last=L;}}
      else for(float x:{-9.f,-3.f,3.f,9.f}){const float yb=s.keel+.12f*k;box({x,yb,e*G*.5f},{.28f*k,.24f*k,G*.5f},rail_(WALE));}}
  }
  void rudder(){
    if(p.hull.depth<.8f||p.hull.twin.kind==1)return;const Skin w=rail_(HULL);const float a=s.keel,b=s.top(0)*.72f;const int n=8;V3 was[2];
    for(int i=0;i<=n;i++){const float y=lerp(a,b,i/float(n)),x=s.stern(y)-.16f*k,c=lerp(1.35f,.5f,std::pow(i/float(n),.8f))*k;V3 now[2]={{x,y,0},{x-c,y+.05f,0}};
      if(i)for(float z:{-1.f,1.f}){V3 d{0,0,z*.11f*k};quad(was[0]+d,now[0]+d,now[1]+d,was[1]+d,y<0?rail_(BOTTOM):w,6);if(z>0)quad(was[1]-d,now[1]-d,now[1]+d,was[1]+d,w,6);}was[0]=now[0];was[1]=now[1];}
    if(!far)for(float f:{.18f,.45f,.72f,.93f}){const float y=lerp(a,b,f),x=s.stern(y);rod({x-.17f*k,y-.14f*k,0},{x-.17f*k,y+.14f*k,0},.13f*k,.13f*k,{0x40494a,2},6,0,0,0,true);}
  }

  // —— 舱：两侧、前后墙，顶上甲板或屋顶 ——
  struct Face{std::function<V3(float,float,float)> at;float wide,high;};      // 一面墙：u 横、v 竖、往外多少
  void wall(const Face &f,int n,int rows,Skin q){if(far)n=std::max(1,n/2),rows=std::max(1,rows/3);const float lot[]={1.f,.93f,1.06f,.9f};for(int j=0;j<rows;j++)for(int i=0;i<n;i++){const float a=float(i)/n,b=float(i+1)/n,c=float(j)/rows,d=float(j+1)/rows;quad(f.at(a,c,0),f.at(b,c,0),f.at(b,d,0),f.at(a,d,0),{tint(q.c,q.m==1||q.m==0?lot[(j*3+i/2)%4]:1),q.m});}}
  void trimLine(const Face &f,float v,float r,Skin q,float o=.04f,int n=10){if(far)n/=2;std::vector<V3> L;for(int i=0;i<=n;i++)L.push_back(f.at(float(i)/n,v,o*k));path(L,r*k,q,far?3:5);}
  void window(const Face &f,float u,float v,float w,float h,Skin frame,bool lit=true){       // w、h 半宽半高，单位是格
    const float du=w/f.wide,dv=h/f.high;auto P=[&](float x,float y,float o){return f.at(u+du*x,v+dv*y,o*k);};const Skin g{lit?GLASS:HOLE,13};const int n=far?2:6;
    auto top=[](float x){return .45f+.55f*std::sqrt(std::max(0.f,1-x*x));};
    for(int i=0;i<n;i++){const float a=-1+2.f*i/n,b=a+2.f/n;quad(P(a,-1,.03f),P(b,-1,.03f),P(b,top(b),.03f),P(a,top(a),.03f),g);}
    if(tiny)return;std::vector<V3> L{P(-1,-1,.06f)};for(int i=0;i<=n;i++)L.push_back(P(-1+2.f*i/n,top(-1+2.f*i/n),.06f));L.push_back(P(1,-1,.06f));path(L,.05f*k,frame,far?3:5);rod(P(-1.2f,-1.04f,.09f),P(1.2f,-1.04f,.09f),.065f*k,.065f*k,frame,far?3:5);
    if(!far){rod(P(0,-1,.05f),P(0,1,.05f),.02f*k,.02f*k,frame,3);for(float y:{-.35f,.25f})rod(P(-1,y,.05f),P(1,y,.05f),.018f*k,.018f*k,frame,3);}}
  void railing(const std::vector<V3> &L,Skin q,float h=.95f){                 // 沿一串点的栏杆，柱子照实际间距排
    if(L.size()<2)return;std::vector<V3> up,mid;for(V3 a:L)up.push_back(a+V3{0,h*k,0}),mid.push_back(a+V3{0,.10f*k,0});path(up,.065f*k,q,far?3:5);if(!tiny)path(mid,.045f*k,q,3);
    const float gap=(tiny?5.f:far?1.7f:.42f)*k;float left=0;int c=0;for(size_t i=1;i<L.size();i++){const float d=len(L[i]-L[i-1]);float x=left;for(;x<=d;x+=gap){V3 a=mix(L[i-1],L[i],x/std::max(1e-4f,d));const bool post=far||c++%5==0;if(post)rod(a,a+V3{0,(h+.12f)*k,0},.07f*k,.07f*k,q,4,0,0,0,true);else{V3 b=a+V3{0,h*.45f*k,0};rod(a+V3{0,.1f*k,0},b,.024f*k,.055f*k,q,4);rod(b,a+V3{0,h*k,0},.055f*k,.024f*k,q,4);}}left=x-d;}}
  uint32_t lampInk()const{uint32_t o=0;for(int s=0;s<24;s+=8)o|=uint32_t(150*.35f+(p.look.glow>>s&255)*.65f)<<s;return o;}      // 白天看玻璃：灯色掺点白
  void lantern(V3 a,float z,Skin g){
    rod(a,a+V3{0,.6f*z,0},.05f*z,.04f*z,g,6);V3 c=a+V3{0,.6f*z,0};const int n=6;auto R=[&](float h,float r,int i){return c+V3{r*z*std::cos(2*PI*i/n),h*z,r*z*std::sin(2*PI*i/n)};};
    for(int i=0;i<n;i++){quad(R(.05f,.2f,i),R(.05f,.2f,i+1),R(.65f,.32f,i+1),R(.65f,.32f,i),{lampInk(),13});quad(R(.65f,.35f,i),R(.65f,.35f,i+1),R(.92f,.08f,i+1),R(.92f,.08f,i),g);quad(R(.05f,.2f,i),R(.05f,.2f,i+1),R(-.05f,.02f,i+1),R(-.05f,.02f,i),g);if(!far)rod(R(.05f,.21f,i),R(.65f,.33f,i),.026f*z,.026f*z,g,4);}ball(c+V3{0,1.f*z,0},.09f*z,g,6);}
  struct Deckhand{float x0,x1,y,z;};std::vector<Deckhand> roofs;                // 舱顶甲板：桅脚、人、楼梯要用
  float stern_=0,sternTop=0;V3 lampAt{};float lampWide=0;bool lampRoof=false;
  void cabin(const Cabin &c){
    const int no=int(&c-p.cabins.data());const Skin wallS=board(HOUSE0+no),rim=rail_(TRIM0+no),deck=board(DECK);const bool aft=c.t0<.16f,fore=c.t1>.84f,flush=c.wide>.93f;const float H=c.rise*k;
    const float span=c.t1-c.t0;const int n=far?6:16;
    struct Ring{float x,z;};auto lay=[&](int l){                               // 第 l 层的平面：船尾到船头一串 (x, 半宽)
      float a=c.t0,b=c.t1;const float back=span*.30f*l;if(aft)b-=back;else if(fore)a+=back;else a+=back*.5f,b-=back*.5f;b=std::max(b,a+.05f);
      std::vector<Ring> R;for(int i=0;i<=n;i++){const float t=lerp(a,b,float(i)/n),y=flush?s.top(t):s.deck(t);R.push_back({s.at(t,y,1).x,(flush?s.half(t,y):s.half(t,y)-.35f*k)*c.wide});}
      const float r=c.reach*k*(l+1)/c.levels;if(aft&&r>0){for(int i=0;i<=n;i++){const float f=1-float(i)/n;R[i].x-=r*f*f;}for(auto &q:R)q.z=std::max(q.z,.22f*k);}if(fore&&r>0)for(int i=0;i<=n;i++){const float f=float(i)/n;R[i].x+=r*f*f;R[i].z=std::max(R[i].z,s.half(.93f,s.top(.93f))*c.wide*(1-.42f*f*f));}
      return R;};
    auto floor=[&](float x){const float t=s.tOf(x,s.top(.5f));return flush?s.top(t)+.06f*k:s.deck(t);};float lean=0;
    for(int l=0;l<c.levels;l++){
      const auto R=lay(l);const float y0=l*H,y1=y0+H;const float w0=1+c.lean*lean/3,w1=1+c.lean*(lean+c.rise)/3;lean+=c.rise;
      auto pick=[&](float u){u=sat(u)*n;const int i=std::min(n-1,int(u));const float f=u-i;return Ring{lerp(R[i].x,R[i+1].x,f),lerp(R[i].z,R[i+1].z,f)};};
      auto side=[&](float e){return Face{[=](float u,float v,float o){const Ring r=pick(u);const float f=sat(v);V3 q{r.x,floor(r.x)+lerp(y0,y1,v),e*r.z*lerp(w0,w1,f)};const Ring a=pick(u-.02f),b=pick(u+.02f);V3 t=norm(V3{b.x-a.x,0,e*(b.z-a.z)}),m=norm(cross(t,V3{0,1,0}));if(m.z*e<0)m=m*-1;return q+m*o;},std::fabs(R[n].x-R[0].x),H};};
      auto end=[&](bool front){const Ring r=front?R[n]:R[0];return Face{[=](float u,float v,float o){return V3{r.x+(front?o:-o)*1.f,floor(r.x)+lerp(y0,y1,v),(2*u-1)*r.z*lerp(w0,w1,sat(v))};},2*r.z*(w0+w1)/2,H};};
      Face S[2]={side(-1),side(1)},E[2]={end(false),end(true)};
      for(auto &f:S)wall(f,n,8,wallS);for(auto &f:E)wall(f,4,8,wallS);
      if(!l&&flush&&c.reach>.05f&&(aft||fore))counter(S,E[fore?1:0],aft?0.f:1.f,wallS,rim);else if(l){for(int i=0;i<n;i++){const float a=float(i)/n,b=float(i+1)/n;quad(S[0].at(a,0,0),S[0].at(b,0,0),S[1].at(b,0,0),S[1].at(a,0,0),{tint(wallS.c,.55f),wallS.m});}}
      // 上下两道线脚
      for(auto *g:{&S[0],&S[1],&E[0],&E[1]}){trimLine(*g,.985f,.085f,rim,.05f,n);trimLine(*g,.04f,.06f,rim,.045f,n);if(!far&&p.look.gilt>.3f)trimLine(*g,.80f,.03f,{0xdcad65,13},.03f,n);}
      if(!far)for(float u:{0.f,1.f})for(auto &f:S)rod(f.at(u,0,.02f*k),f.at(u,1,.02f*k),.12f*k,.12f*k,rim,6);
      if(c.windows){const float w=.36f*k,h=std::min(.52f*k,H*.27f);const float gap=(c.windows==2?1.25f:1.9f)*k;for(auto &f:S){const int m=std::max(0,int((f.wide-.7f*k)/gap));for(int i=0;i<m;i++)window(f,(i+.5f)/m,.47f,w,h,rim);}
        if(aft){const int m=std::max(1,int((E[0].wide-.3f*k)/(1.0f*k)));for(int i=0;i<m;i++)window(E[0],(i+.5f)/m,.50f,std::min(w,.36f*E[0].wide/m),h*1.1f,rim);if(!far)for(int i=0;i<=m;i++){const float u=std::clamp(i/float(m),.02f,.98f);rod(E[0].at(u,.06f,.05f*k),E[0].at(u,.95f,.05f*k),.06f*k,.06f*k,p.look.gilt>.3f?Skin{0xdcad65,13}:rim,5);}}
        if(!fore&&E[1].wide>2.6f*k){window(E[1],.5f,.40f,.42f*k,H*.36f,rim,false);if(E[1].wide>4.4f*k)for(float u:{.22f,.78f})window(E[1],u,.52f,w,h,rim);}
        if(fore&&E[0].wide>2.6f*k)window(E[0],.5f,.40f,.42f*k,H*.36f,rim,false);}
      // 顶：下一层坐上去的地方也铺
      const bool last=l==c.levels-1;auto T=[&](float u,float v){const Ring r=pick(u);return V3{r.x,floor(r.x)+y1+.08f*k*(1-v*v),v*r.z*w1};};
      if(!last||c.roof==0){for(int i=0;i<n;i++)for(int j=0;j<4;j++){const float a=float(i)/n,b=float(i+1)/n,q=-1+.5f*j;quad(T(a,q),T(b,q),T(b,q+.5f),T(a,q+.5f),deck);}
        // 栏杆只装在露着的那一截
        const auto up=last?std::vector<Ring>{}:lay(l+1);const float ua=last?1e9f:up.front().x,ub=last?-1e9f:up.back().x;const Skin rs=rail_(RAIL);
        for(float e:{-1.f,1.f}){std::vector<V3> L;for(int i=0;i<=n;i++){const Ring r=R[i];if(r.x>=ua-.01f&&r.x<=ub+.01f){railing(L,rs);L.clear();continue;}L.push_back({r.x,floor(r.x)+y1,e*(r.z*w1-.10f*k)});}railing(L,rs);}
        for(int e=0;e<2;e++){const Ring r=e?R[n]:R[0];if(r.x>=ua-.01f&&r.x<=ub+.01f)continue;if(r.z<.5f*k)continue;std::vector<V3> a,b;const float gapz=(e&&aft)||(!e&&fore)?std::min(.8f*k,r.z*.35f):0;const float x=r.x+(e?-.10f:.10f)*k,y=floor(r.x)+y1;if(gapz>0){railing({{x,y,-r.z*w1+.1f*k},{x,y,-gapz}},rs);railing({{x,y,gapz},{x,y,r.z*w1-.1f*k}},rs);}else railing({{x,y,-r.z*w1+.1f*k},{x,y,r.z*w1-.1f*k}},rs);}
        roofs.push_back({R[0].x,R[n].x,floor((R[0].x+R[n].x)/2)+y1,std::min(pick(.3f).z,pick(.7f).z)*w1});}
      else roof(c,[&](float u){const Ring r=pick(u);return V3{r.x,floor(r.x)+y1,r.z*w1};},c.roof,rim);
      if(aft&&last){lampAt={R[0].x-.12f*k,floor(R[0].x)+y1+(c.roof?.2f:.9f)*k,0};lampWide=R[0].z*w1*.82f;lampRoof=c.roof>0;}
      if(!far&&(aft||fore)&&l<2){                                            // 从下面一层上来的梯子
        const float x=(aft?R[n].x:R[0].x),d=aft?1.f:-1.f,y=floor(x)+y1,base=l?floor(x)+y0:s.deck(s.tOf(x+d*H*.6f,0));for(float e:{-1.f,1.f}){const float z=e*std::min(.55f*std::fabs(R[aft?n:0].z),2.2f*k);if(std::fabs(z)<.9f*k)continue;V3 A{x+d*(y-base)*.62f,base,z},B{x+d*.06f*k,y,z};const int m=std::max(3,int((y-base)/(.27f*k)));for(int i=1;i<m;i++)box(mix(A,B,float(i)/m),{.15f*k,.03f*k,.36f*k},loose(PINE));for(float q:{-1.f,1.f}){V3 o{0,0,q*.38f*k};rod(A+o,B+o,.05f*k,.05f*k,rail_(WALE),4);rod(A+o+V3{0,.8f*k,0},B+o+V3{0,.85f*k,0},.035f*k,.035f*k,rim,4);}}}
    }
  }
  void counter(const Face *S,const Face &E,float e,Skin q,Skin rim){           // e：0 船尾 1 船头。从舱的下沿收回到船身上，越往下越贴着船
    const int n=far?5:14,m=far?3:8;auto dir=e>0?-1.f:1.f;const float up=s.top(e),drop=std::min(2.1f*k,(up-s.keel)*.36f);
    auto P=[&](float u,float v){V3 a=E.at(u,0,0);const float y=lerp(up,up-drop,v),w=s.half(e,y);V3 b{e>0?s.bow(y):s.stern(y),y,(2*u-1)*w};const float f=1-std::pow(1-v,1.9f);return V3{lerp(a.x,b.x,f),lerp(a.y,b.y,v),lerp(a.z,b.z,ease(0,1,v))};};
    for(int j=0;j<m;j++)for(int i=0;i<n;i++)quad(P(float(i)/n,float(j)/m),P(float(i+1)/n,float(j)/m),P(float(i+1)/n,float(j+1)/m),P(float(i)/n,float(j+1)/m),{tint(q.c,j%2?.92f:1.f),q.m});
    for(int g=0;g<2;g++){V3 was=S[g].at(e,0,0),low=P(g,0);const float z=g?1.f:-1.f;for(int i=1;i<=10;i++){const float t=e+dir*.030f*i;V3 now=s.at(sat(t),s.top(sat(t))-.02f,z);const float f=i/10.f;V3 a=S[g].at(sat(e+dir*f*.42f),0,0);quad(was,a,now,low,{tint(q.c,.95f),q.m});was=a;low=now;}
      for(int j=0;j<m;j++){V3 a=P(g,float(j)/m),b=P(g,float(j+1)/m),c=s.at(sat(e+dir*.004f),lerp(up,up-drop,float(j)/m),z),d=s.at(sat(e+dir*.004f),lerp(up,up-drop,float(j+1)/m),z);quad(a,b,d,c,{tint(q.c,.85f),q.m});}}
    if(!far)for(int i=0;i<=5;i++){std::vector<V3> L;for(int j=0;j<=6;j++){V3 a=P(i/5.f,j/6.f);a.x-=dir*.05f*k;L.push_back(a);}path(L,.07f*k,rim,5);}
  }
  void roof(const Cabin &own,const std::function<V3(float)> &edge,int kind,Skin rim){                // 坡顶：檐挑出去，瓦一垄垄；翘檐的四角扬起来
    const int n=far?8:26,m=far?2:5;const float over=.38f*k,rise=(kind==2?1.25f:.95f)*k;Skin tile{kind==2?0x3b4146u:0x7a3b26u,13};if(stuff(own.mat)>=0||own.mat==PAINT)tile=rail_(HOUSE0+int(&own-p.cabins.data()));else tile.c|=uint32_t(HOUSE0+int(&own-p.cabins.data())+1)<<24;
    auto P=[&](float u,float v,float side){V3 e=edge(u);const float end=std::fabs(2*u-1),x=e.x+(2*u-1)*over;const float c=kind==2?std::pow(end,4.f)*std::pow(1-v,3.f)*.75f*k:0;const float z=(e.z+over)*(1-v),h=rise*(kind==2?std::pow(v,1.45f):v)*std::min(1.f,(e.z+over)/(2.f*k));const float cut=kind==2?.55f:.0f;return V3{lerp(x,lerp(edge(0).x,edge(1).x,.5f),v*cut*end*.6f),e.y+h+c-.05f*k,side*z};};
    for(float side:{-1.f,1.f}){for(int i=0;i<n;i++)for(int j=0;j<m;j++){const float a=float(i)/n,b=float(i+1)/n,c=float(j)/m,d=float(j+1)/m;V3 A=P(a,c,side),B=P(b,c,side),C=P(b,d,side),D=P(a,d,side);quad(A,B,C,D,{tint(tile.c,.62f),tile.m});
        if(!far){const V3 l{0,.09f*k,0};V3 E=P(lerp(a,b,.5f),c,side)+l,F=P(lerp(a,b,.5f),d,side)+l,A1=P(lerp(a,b,.18f),c,side),B1=P(lerp(a,b,.82f),c,side),C1=P(lerp(a,b,.82f),d,side),D1=P(lerp(a,b,.18f),d,side);quad(A1,E,F,D1,tile);quad(E,B1,C1,F,{tint(tile.c,.86f),tile.m});}}
      std::vector<V3> L;for(int i=0;i<=n;i++)L.push_back(P(float(i)/n,0,side));path(L,.07f*k,rim,far?3:5);for(float u:{0.f,1.f}){L.clear();for(int j=0;j<=m;j++)L.push_back(P(u,float(j)/m,side)+V3{0,.05f*k,0});path(L,.085f*k,rim,far?3:5);}
      for(int i=0;i<n;i++){const float a=float(i)/n,b=float(i+1)/n;V3 e=edge(a),f=edge(b);quad(P(a,0,side)-V3{0,.06f*k,0},P(b,0,side)-V3{0,.06f*k,0},{f.x,f.y-.02f*k,side*f.z*.7f},{e.x,e.y-.02f*k,side*e.z*.7f},{0x4a2f20,13});}}
    for(float u:{0.f,1.f}){V3 r=P(u,1,1);r.z=0;tri(P(u,0,-1),P(u,0,1),r,{tint(rim.c,.8f),rim.m});ball(r+V3{0,.16f*k,0},.15f*k,rim);}
    std::vector<V3> L;for(int i=0;i<=n;i++){V3 r=P(float(i)/n,1,1);r.z=0;L.push_back(r+V3{0,.06f*k,0});}path(L,.13f*k,rim,far?3:6);
  }

  // —— 炮口 ——
  struct Gate{V3 c,n;};
  Gate gate(const Port &q)const{const float lo=s.low();
    if(!q.face)return {};const float e=q.face==1?1.f:0.f;const float y=lerp(lo,s.top(e)-.75f*k,q.v);
    if(q.face==1){const float w=std::max(s.half(.90f,y),.6f*k)*.92f,z=q.t*w;float t=1;if(s.half(1,y)<std::fabs(z)){float a=.6f,b=1;for(int i=0;i<18;i++){const float m=(a+b)/2;(s.half(m,y)>std::fabs(z)?a:b)=m;}t=a;}V3 c=s.at(t,y,z<0?-1:1);if(t==1)c.z=z;V3 n=t==1?V3{1,0,0}:norm(s.normal(t,y,z<0?-1:1)*.45f+V3{.9f,0,0});return {c+n*(.05f*k),n};}
    const float w=s.half(0,y)*.86f;return {{s.stern(y)-.02f*k,y,q.t*w},{-1,0,0}};}
  void port(V3 c,V3 n,int size){
    const float r=(size==0?.30f:size==1?.40f:.50f)*k;V3 x=norm(cross(V3{0,1,0},n)),u=cross(n,x);const Skin f=(p.look.gilt>.6f&&stuff(p.look.wale)<0?Skin{0xdcad65,13}:rail_(WALE)),lid=rail_(BAND),iron=rail_(GUN);auto P=[&](float a,float b,float o){return c+x*(r*a)+u*(r*b)+n*(o*k);};
    quad(P(-1,-1,.035f),P(1,-1,.035f),P(1,1,.035f),P(-1,1,.035f),{HOLE,13});if(far){rod(P(0,-.1f,-.1f),P(0,-.1f,.8f),.12f*k,.10f*k,iron,4);return;}
    for(int e=0;e<4;e++){const float a[4][4]={{-1,-1,1,-1},{1,-1,1,1},{1,1,-1,1},{-1,1,-1,-1}};V3 A=P(a[e][0]*1.08f,a[e][1]*1.08f,.05f),B=P(a[e][2]*1.08f,a[e][3]*1.08f,.05f);box((A+B)*.5f,{len(B-A)/2+.05f*k,.06f*k,.06f*k},f,norm(B-A),n);}
    // 掀起来的炮窗盖
    V3 h=P(0,1.16f,.10f),d=norm(n*.93f+V3{0,.36f,0});V3 hn=norm(cross(x,d));box(h+d*(r*1.0f),{r*1.04f,.045f*k,r},lid,x,hn);for(float e:{-.6f,.6f}){box(h+x*(r*e)+d*(r*.8f),{.045f*k,.065f*k,r*.8f},iron,x,hn);rope(P(e,1.9f,.02f),h+x*(r*e)+d*(r*1.9f),.012f);}
    const float g=(size==0?.095f:size==1?.13f:.17f)*k,l=(size==0?.75f:size==1?1.f:1.25f);const Skin b=iron;V3 A=P(0,-.12f,-.2f),B=P(0,-.12f,l);rod(A,B,g*1.15f,g*.86f,b,10);rod(P(0,-.12f,l-.10f),B,g*1.05f,g*1.2f,b,10,0,0,0,true);rod(P(0,-.12f,l+.002f),P(0,-.12f,l+.006f),g*.62f,g*.62f,{HOLE,13},8,0,0,0,true);rod(P(0,-.12f,l*.45f),P(0,-.12f,l*.52f),g*1.16f,g*1.16f,b,10);}
  void guns(){for(auto &q:p.ports){if(q.face){Gate g=gate(q);port(g.c,g.n,q.size);out.muzzles.push_back({g.c+g.n*(.9f*k),g.n,q.face});continue;}for(float side:{-1.f,1.f}){const float y=lerp(s.low(),s.top(q.t)-.62f*k,q.v);port(s.at(q.t,y,side),s.normal(q.t,y,side),q.size);out.muzzles.push_back({s.at(q.t,y,side)+s.normal(q.t,y,side)*(.9f*k),s.normal(q.t,y,side),0});}}}

  // —— 桅、帆、索 ——
  std::vector<Sheet> sheets;std::vector<int> sheetAt;
  Built::Owner mine;int bare_=0;                                            // 眼下张的是谁的帆、那根桅哪几层不画徽。不画的在表头记个 1（ship.metal.inc）
  int sheet(const Sheet &q,float pivot,float belly,float brace,float order){      // 记一张布：四个角、绕哪儿转、鼓多深。着色器照它转、鼓、收
    const int id=int(table.size())/4;table.push_back({q.a.x,q.a.y,q.a.z,mine.mast>-2&&bare_>>mine.tier&1?1u:0u,pivot,belly});out.sails.resize(id+1);out.sails[id]=mine;table.push_back({q.b.x,q.b.y,q.b.z,0,float(q.kind),brace});table.push_back({q.c.x,q.c.y,q.c.z,0,q.e1,q.e2});table.push_back({q.d.x,q.d.y,q.d.z,0,order+8.f*float(stick+1),float(id)*1.7f});if(int(sheets.size())<=id)sheets.resize(id+1);sheets[id]=q;return id;}
  int sail(V3 a,V3 b,V3 c,V3 d,float pivot,float belly,int kind,float brace,int order,float tiers=1){return sheet({a,b,c,d,kind,0,tiers},pivot,belly,brace,float(order));}
  void canvas(int id,uint8_t who=SAIL,int n=18,int m=16){
    to=&cloth;if(far)n=(n+1)/2,m=(m+1)/2;const Sheet &S=sheets[id];const auto &l=p.look;const bool own=who==SKINP;
    auto put=[&](float u,float v){uint32_t col=own?p.works.skin:l.sail;V3 q=S.flat(u,v);to->who.push_back(who);to->v.push_back({q.x,q.y,q.z,col|uint32_t(S.kind?5:6)<<24|1u<<28,u,v+8*id});};
    for(int i=0;i<n;i++)for(int j=0;j<m;j++){const float x=float(i)/n,X=float(i+1)/n,y=float(j)/m,Y=float(j+1)/m;const size_t at=to->v.size();put(x,y);put(X,y);put(X,Y);put(X,Y);put(x,Y);put(x,y);
      if(!own&&l.stripes>0&&(S.kind&&S.kind<4?int(y*l.stripes):int(x*l.stripes))%2)for(size_t e=at;e<to->v.size();e++)to->v[e].shade=(to->v[e].shade&0xff000000u)|l.stripe;}
    to=&solid;}
  // 钉在布上的一根骨：跟着布收放、鼓动
  void bone_(int id,float u0,float v0,float u1,float v1,float r0,float r1,Skin q,int n=5,int cuts=6){
    if(far)n=3,cuts=std::max(1,cuts/2);const Sheet &S=sheets[id];auto P=[&](float t){return S.flat(lerp(u0,u1,t),lerp(v0,v1,t));};std::vector<V3> was;for(int i=0;i<=cuts;i++){const float t=float(i)/cuts;V3 c=P(t),d=norm(P(std::min(1.f,t+.02f))-P(std::max(0.f,t-.02f))),e=norm(cross(d,std::fabs(d.x)<.8f?V3{1,0,0}:V3{0,1,0})),f=cross(d,e);const float R=lerp(r0,r1,t);std::vector<V3> now;for(int j=0;j<=n;j++){const float a=2*PI*j/n;now.push_back(c+e*(R*std::cos(a))+f*(R*std::sin(a)));}
      if(i){const float s0=float(i-1)/cuts;auto pin=[&](V3 a,float t){vert(a,q,7,lerp(u0,u1,t),lerp(v0,v1,t)+8*id);};for(int j=0;j<n;j++){pin(was[j],s0);pin(was[j+1],s0);pin(now[j+1],t);pin(now[j+1],t);pin(now[j],t);pin(was[j],s0);}}was=now;}}
  void line(int id,int corner,V3 moving,V3 fixed,float r=.022f){const Skin q{HEMP,3};V3 d=norm(moving-fixed),e=norm(cross(d,V3{.3f,1,.2f})),f=cross(d,e);const int n=far?1:3;V3 w[3];      // 一头跟着帆角走的索
    for(int i=0;i<=n;i++){const float t=float(i)/n;V3 c=mix(fixed,moving,t);V3 now[3];for(int j=0;j<3;j++)now[j]=c+e*(r*k*std::cos(j*2*PI/3))+f*(r*k*std::sin(j*2*PI/3));if(i)for(int j=0;j<3;j++){const int o=(j+1)%3;const float a=float(i-1)/n;for(auto [pt,tt]:{std::pair{w[j],a},{w[o],a},{now[o],t},{now[o],t},{now[j],t},{w[j],a}})vert(pt,q,3,tt,float(id*4+corner));}std::copy(now,now+3,w);}}
  float standing(float x)const{float y=s.deck(s.tOf(x,s.deck(.5f)));for(auto &r:roofs)if(x>r.x0&&x<r.x1)y=std::max(y,r.y);return y;}
  void flag(V3 top,float l,float h){const int id=int(table.size())/4;table.push_back({top.x,top.y,top.z,0,l,h});table.push_back({float(stick+1),poles.empty()?0:poles.back().x,0,0,0,0});for(int i=0;i<2;i++)table.push_back({});to=&cloth;const int n=far?6:16,m=4;for(int i=0;i<n;i++)for(int j=0;j<m;j++)for(auto [a,b]:{std::pair{i,j},{i+1,j},{i+1,j+1},{i+1,j+1},{i,j+1},{i,j}})to->who.push_back(FLAG),to->v.push_back({top.x-l*a/n,top.y-h*b/m,0,p.look.flag|4u<<24|5u<<28,float(a)/n,float(b)/m+8*id});to=&solid;}
  struct Pole{float x,deck,top,head;V3 up(float y)const{return {x+(y-deck)*lean,y,0};}float lean;int g=-1;};std::vector<Pole> poles;
  // 桅和桅、桅和船身之间的索：两头各跟着自己那组桅倒。-1 是钉在船身上的
  void stay(V3 a,V3 b,float r,int ga,int gb){const int keep=stick;const size_t n=solid.v.size();stick=std::max(0,ga);rope(a,b,r,TAR);stick=keep;for(size_t i=n;i<solid.v.size();i++){auto &v=solid.v[i];const V3 q{v.x,v.y,v.z};const int g=len(q-a)<len(q-b)?ga:gb;v.u=g<0?-2.f:float(g);}}
  int group(const Mast &m)const{const float x=lerp(s.stern(s.deck(m.t)),s.bow(s.deck(m.t)),m.t);return x>5?0:x<-5?2:1;}
  void mast(const Mast &m){
    mine={short(&m-p.masts.data()),0};bare_=m.bare;struct Off{Built::Owner &o;~Off(){o={};}} off{mine};
    const float x=lerp(s.stern(s.deck(m.t)),s.bow(s.deck(m.t)),m.t),y0=standing(x),H=m.height*k,lean=std::tan(m.rake*PI/180)*-1;const Pole q{x,s.deck(m.t),s.deck(m.t)+H,s.deck(m.t)+H*.62f,lean,stick};poles.push_back(q);out.masts.push_back({q.x,q.deck,q.top});
    const float r=(.10f+m.height*.0088f)*k;const Skin w=rail_(SPAR),dark{TAR,0},ir=rail_(GUN);
    auto cut=[&](float a,float b,float ra,float rb){rod(q.up(q.deck+H*a),q.up(q.deck+H*b),ra,rb,w,far?5:12);};
    cut(-.02f,.56f,r,r*.80f);cut(.50f,.84f,r*.66f,r*.48f);cut(.79f,1.f,r*.42f,r*.24f);
    for(int i=0;i<(far?2:9);i++){const float f=.05f+.055f*i;rod(q.up(q.deck+H*f),q.up(q.deck+H*f+.13f*k),r*1.06f,r*1.06f,i%2?dark:ir,far?4:10);}
    rod(q.up(y0-.02f),q.up(y0+.24f*k),r*1.75f,r*1.35f,rail_(WALE),8,0,0,0,true);
    // 桅盘
    if(m.height>15){const float y=q.deck+H*.55f,R=(.55f+m.height*.022f)*k;V3 c=q.up(y);rod(c-V3{0,.45f*k,0},c,r*.9f,R,rail_(WALE),far?6:14);rod(c,c+V3{0,.10f*k,0},R*1.05f,R*1.05f,rail_(RAIL),far?6:14,0,0,0,true);if(!far){for(int i=0;i<14;i++){const float a=2*PI*i/14;V3 e=c+V3{R*std::cos(a),.1f*k,R*std::sin(a)};rod(e,e+V3{0,.62f*k,0},.03f*k,.03f*k,w,4);}std::vector<V3> L;for(int i=0;i<=14;i++)L.push_back(c+V3{R*std::cos(2*PI*i/14),.72f*k,R*std::sin(2*PI*i/14)});path(L,.045f*k,rail_(RAIL),4);}}
    if(m.height>20&&!far){const float y=q.deck+H*.815f;V3 c=q.up(y);rod(c-V3{0,.12f*k,0},c+V3{0,.06f*k,0},.45f*k,.62f*k,rail_(WALE),8,0,0,0,true);}
    // 侧支索和绳梯
    const V3 head=q.up(q.deck+H*.545f);const int rows=far?3:5;const Deckhand *high=nullptr;for(auto &o:roofs)if(x>o.x0&&x<o.x1&&o.z>.9f*k&&(!high||o.y>high->y))high=&o;      // 立在舱顶上的桅，绳梯系在舱顶的栏杆边
    for(float e:{-1.f,1.f}){std::vector<V3> F;for(int i=0;i<rows;i++){const float t=sat(m.t-(.55f+i*.85f)/p.hull.length-.004f),ty=s.top(t);V3 f=s.at(t,ty-.32f*k,e,.40f*k);if(high)f={std::max(high->x0+.2f*k,x-(.5f+.7f*i)*k),high->y+.12f*k,e*(high->z-.05f*k)};F.push_back(f);V3 g=head+V3{0,-.2f*k,e*r};rope(f,g,.026f,TAR);if(!far){rod(f-V3{0,.10f*k,0},f+V3{0,.12f*k,0},.09f*k,.09f*k,dark,6,0,0,0,true);if(!high){V3 b=s.at(t,ty-1.25f*k,e,.05f*k);rod(f-V3{0,.1f*k,0},b,.022f*k,.022f*k,ir,3);}}}
      if(!high){V3 a=(F.front()+F.back())*.5f-V3{0,.13f*k,0};const float t=s.tOf(a.x,a.y);V3 n=s.normal(t,a.y,e);box(a-n*(.18f*k),{(F.front().x-F.back().x)/2+.3f*k,.05f*k,.24f*k},rail_(WALE),norm(F.front()-F.back()),{0,1,0});}
      if(!far)for(int j=1;j<26;j++){const float f=j/28.f;V3 a=mix(F.front(),head,f),b=mix(F.back(),head,f);if(len(a-b)<.25f*k)break;rope(a,b,.011f);}}
    const float foot=std::max(y0+2.0f*k,q.deck+H*.10f);
    if(m.rig==0){
        static const float part[4][5]={{0,1},{0,.60f,1},{0,.46f,.80f,1},{0,.38f,.67f,.87f,1}};const float topY=q.deck+H*(m.tiers==1?.66f:m.tiers==2?.80f:.95f),W=m.height*.30f*m.wide*k;
        for(int i=0;i<m.tiers;i++){mine.tier=short(i);const float a=lerp(foot,topY,part[m.tiers-1][i]),b=lerp(foot,topY,part[m.tiers-1][i+1])-.35f*k;const float tp=m.tiers==1?m.taper/.76f:m.taper,wb=W*std::pow(tp,m.tiers==1?1.f:float(i)),wa=i?W*std::pow(tp,float(i)-1)*.96f:W*.94f,f=r*1.15f+.22f*k;V3 c0=q.up(a),c1=q.up(b);
          V3 A{c1.x+f,b,-wb*.95f},B{c1.x+f,b,wb*.95f},C{c0.x+f+.15f*k,a+(i?.35f:.10f)*k,-wa},D=C;D.z=wa;const int id=sail(A,B,C,D,c1.x,.30f*(b-a),0,1.f-.07f*i,i,m.tiers);
          const float yr=(.075f+wb*.013f/k)*k;for(float e:{-1.f,1.f}){V3 z{c1.x+f,b+yr,0},t=z+V3{0,0,e*wb*1.06f};rod(z,t,yr,yr*.52f,w,far?4:8,2,float(id),0,true);}
          if(!far)rod({c1.x-r*.2f,b+yr,0},{c1.x+f,b+yr,0},.10f*k,.10f*k,dark,6);
          if(p.sails)canvas(id);
          if(!far)for(int e=0;e<2;e++){const float z=e?1.f:-1.f;if(p.sails){const float back=s.tOf(x-(2+2*i)*k,s.top(m.t));line(id,2+e,e?D:C,i?V3{q.up(a).x+f,a-.1f*k,z*wa*.92f}:s.at(back,s.top(back),z,.05f*k));if(!i)line(id,2+e,e?D:C,s.at(sat(m.t+.13f),s.top(sat(m.t+.13f)),z,.05f*k));}line(id,e,e?B:A,q.up(std::min(q.top-.3f*k,b+(i+1<m.tiers?.22f:.16f)*H)),.016f);const float bt=sat(m.t-(3.2f+1.5f*i)/p.hull.length);line(id,e,e?B:A,s.at(bt,s.top(bt),z,-.02f),.014f);}}
      }else if(m.rig==2){                                                    // 硬帆：一根根竹骨撑着，落下来一折一折
        const float T=q.deck+H*.93f,W=m.height*.52f*m.wide*k,z=r+.16f*k,h=T-foot;const float back=std::max(x-.76f*W,s.x0-6.f*k);const int n=std::clamp(int(m.height*.32f),5,10);
        Sheet S{{x+.17f*W,T-.20f*h*std::min(1.f,m.wide),z},{lerp(x,back,.80f*m.taper/.76f),T,z},{x+.24f*W,foot,z},{back,foot+.05f*h,z},3,float(n),0};const int id=sheet(S,x,.10f*W,.9f,0);
        for(int i=0;i<=n;i++)bone_(id,0,float(i)/n,1,float(i)/n,(i==0||i==n?.10f:.055f)*k*(1+m.height*.012f),(i==0||i==n?.07f:.045f)*k,w,6,8);if(p.sails)canvas(id,SAIL,14,n*3);
        if(p.sails&&!far){const float t=s.tOf(std::max(back,s.x0+.5f*k),s.top(.1f));for(int i=0;i<2;i++)line(id,3,S.d,s.at(t,s.top(t),i?1.f:-1.f,-.05f));}rope(q.up(q.deck+H*.97f),mix(S.a,S.b,.45f),.03f);
      }else if(m.rig>2){                                                     // 扇帆、蝠翼帆：从桅脚往上张开
        const bool bat=m.rig==4;const float cy=q.deck+H*.20f,R=std::min(q.deck+H*.96f-cy,H*.80f)*(bat?1.08f:1.f),A=std::clamp((bat?1.32f:1.08f)*m.wide,.5f,1.62f);const int n=bat?6:10;const V3 c0=q.up(std::max(cy,y0+1.2f*k))+V3{r*1.1f+.22f*k,0,0};
        const int id=sheet({c0,{R,A,float(n)},{0,0,0},{0,0,0},4,bat?.26f:.05f,bat?.42f:0.f},c0.x,.16f*R,.8f,0);for(int i=0;i<=n;i++){const float u=float(i)/n;bone_(id,u,1,u,-.015f,.085f*k*(1+m.height*.010f),.035f*k,w,5,8);}if(p.sails)canvas(id,SAIL,n*4,14);
        rod(c0-V3{.25f*k,0,0},c0+V3{.22f*k,0,0},.42f*k,.36f*k,ir,10,0,0,0,true);
      }else{
        const float yy=q.deck+H*.80f,LL=m.height*1.12f*m.wide*k,ang=52*PI/180;V3 c=q.up(yy)+V3{0,0,(r+.16f*k)};V3 d{-std::cos(ang),std::sin(ang),0};V3 A=c-d*(LL*.50f),B=c+d*(LL*.50f);const float low=std::max(foot-.6f*k,standing(std::clamp(A.x,-16.f,16.f))+1.2f*k);if(A.y<low)A=mix(A,B,(low-A.y)/(B.y-A.y));V3 C{x-LL*.40f,foot,c.z};C.x=std::max(C.x,s.x0-3.5f*k);C.y=std::max(C.y,standing(std::clamp(C.x,-17.f,17.f))+1.9f*k);
        const int id=sail(A,B,C,C,x,.13f*LL,1,.9f,0);const float yr=(.08f+m.height*.0042f)*k;const int n=far?3:8;for(int i=0;i<n;i++){const float a=-.02f+1.04f*i/n,b=-.02f+1.04f*(i+1)/n;auto R=[&](float t){return yr*(1-.55f*std::pow(std::fabs(2*t-1),1.8f));};rod(mix(A,B,a),mix(A,B,b),R(a),R(b),w,far?4:7,2,float(id),0);if(!far)rod(mix(A,B,b)-d*(.12f*k),mix(A,B,b),R(b)*1.25f,R(b)*1.25f,{HEMP,3},6,2,float(id),0);}
        if(p.sails){canvas(id);{const float ct=std::max(.02f,s.tOf(C.x-1.f*k,s.top(.1f)));V3 hold=s.at(ct,s.top(ct),1,-.1f);hold.y=std::max(hold.y,standing(std::clamp(hold.x,-16.9f,16.9f))+.1f*k);line(id,2,C,hold);}}line(id,0,A,{A.x+1.2f*k,standing(std::clamp(A.x+1.2f*k,-16.f,16.f)),0});rope(c,q.up(q.deck+H*.95f),.03f);}
    V3 t=q.up(q.top);rod(t,t+V3{0,1.5f*k,0},r*.24f,r*.16f,w,6);ball(t+V3{0,1.55f*k,0},.11f*k,{0xdcad65,13},8);flag(t+V3{0,1.45f*k,0},(1.4f+m.height*.085f)*k,(.6f+m.height*.030f)*k);
  }
  void sprit(){
    if(p.sprit.length<1)return;const float a=p.sprit.angle*PI/180,L=p.sprit.length*k;V3 base=s.at(.90f,s.deck(.90f)+.75f*k,1);base.z=0;V3 d{std::cos(a),std::sin(a),0};const float in=(s.bow(s.top(1))-base.x)/std::max(.3f,d.x);if((base+d*in).y<s.top(1)+.30f*k)base.y+=s.top(1)+.30f*k-(base+d*in).y;V3 tip=base+d*(in+L);const float r=(.13f+p.sprit.length*.009f)*k;const Skin w=rail_(SPAR);
    rod(base,tip,r,r*.5f,w,far?5:10,0,0,0,true);if(!far)for(float f:{.0f,.05f})rod(base+d*(in+L*f),base+d*(in+L*f+.35f*k),r*1.12f,r*1.12f,{HEMP,3},8);
    V3 foot{s.bow(.9f*k)+.1f*k,.9f*k,0};rope(foot,mix(base+d*in,tip,.93f),.034f,TAR);if(!far)for(float z:{-1.f,1.f})rope(s.at(.95f,s.top(.95f)-.6f*k,z),mix(base+d*in,tip,.85f),.022f,TAR);
    if(!poles.empty()){const Pole *f=&poles[0];for(auto &q:poles)if(q.x>f->x)f=&q;if(f->x<2)return;const float H=f->top-f->deck;V3 out=base+d*in;
      const int n=p.sprit.jibs;for(int i=0;i<std::max(1,n);i++){const float t=n<2?.92f:.55f+.40f*i/(n-1);V3 low=mix(out,tip,t),up=f->up(f->deck+H*(n<2?.60f:.55f+.36f*i/(n-1)));stay(low,up,.03f,-1,f->g);stick=f->g;
        if(i>=n){stick=-1;break;}V3 A=mix(low,up,.05f),B=mix(low,up,.90f),C{lerp(low.x,f->x,.60f),std::max(low.y,s.top(.9f))+1.3f*k,0};mine={-1,short(i)};bare_=p.sprit.bare;const int id=sail(A,B,C,C,low.x,.10f*len(B-A),2,.30f,0);mine={};if(p.sails)canvas(id);if(p.sails&&!far){const float jt=s.tOf(C.x-.6f*k,s.top(.9f));line(id,2,C,s.at(jt,s.top(jt),i%2?1.f:-1.f));};stick=-1;}}
  }
  void stays(){auto q=poles;std::sort(q.begin(),q.end(),[](auto&a,auto&b){return a.x<b.x;});for(size_t i=0;i<q.size();i++){const float H=q[i].top-q[i].deck;if(i+1<q.size()){stay(q[i].up(q[i].deck+H*.58f),q[i+1].up(q[i+1].deck+1.2f*k+.03f*H),.034f,q[i].g,-1);if(H>16*k)stay(q[i].up(q[i].deck+H*.84f),q[i+1].up(q[i+1].deck+(q[i+1].top-q[i+1].deck)*.55f),.024f,q[i].g,q[i+1].g);}
      if(!far)for(float z:{-1.f,1.f}){const float t=sat(s.tOf(q[i].x-H*.26f,s.top(.5f)));stay(q[i].up(q[i].deck+H*.80f),s.at(t,s.top(t),z,-.02f),.018f,q[i].g,-1);}}}
  // —— 烟囱、明轮、翅膀、火光 ——
  void stack(const Stack &c){
    const float x=lerp(s.stern(s.deck(c.t)),s.bow(s.deck(c.t)),c.t),y=standing(x)-.03f,H=c.height*k,r=c.wide*k;const Skin q=rail_(STACKP),dark{0x14100e,13};V3 d=norm(V3{-std::tan(c.rake*PI/180),1,0}),a{x,y,0};const int n=far?6:20;auto P=[&](float f){return a+d*(H*f);};
    rod(a-d*(.2f*k),P(.05f),r*1.45f,r*1.30f,q,n,0,0,0,true);rod(P(.05f),P(.90f),r,r*.92f,q,n);rod(P(.90f),P(1),r*.92f,r*1.22f,q,n);rod(P(1),P(.97f),r*1.10f,r*.9f,dark,n);rod(P(.968f),P(.97f),r*.92f,r*.92f,dark,n,0,0,0,true);
    for(float f:{.10f,.36f,.62f,.885f})rod(P(f),P(f)+d*(.13f*k),r*1.10f,r*1.10f,rail_(LAMP),n,0,0,0,true);if(!far)for(int i=0;i<4;i++){const float g=PI/4+PI/2*i;V3 g0=P(.80f)+V3{std::cos(g),0,std::sin(g)}*r,e{x+std::cos(g)*(r+H*.42f),0,std::sin(g)*std::min(r+H*.34f,s.half(c.t,s.deck(c.t))*.85f)};e.y=standing(e.x);rope(g0,e,.018f,TAR);}
    out.puffs.push_back({P(1.02f),d,2,std::max(.5f,c.wide*1.5f),0x4a4642});}
  void wheel(){
    const auto &w=p.wheel;if(!w.kind)return;const float R=w.size*k,W=(w.kind==1?.34f:0)*R,cy=R*.52f;const Skin q=rail_(WHEELP),hub=rail_(GUN);const int n=far?8:14;
    auto spin=[&](V3 c,float z0,float z1){auto P=[&](float a,float r,float z){return V3{c.x+r*std::cos(a),c.y+r*std::sin(a),z};};rod({c.x,c.y,z0-.1f*k},{c.x,c.y,z1+.1f*k},.14f*R,.14f*R,hub,far?5:10,8,c.x,c.y,true);const int rings=std::fabs(z1-z0)>3*k?3:2;
      for(int g=0;g<rings;g++){const float z=lerp(z0,z1,float(g)/(rings-1));for(int i=0;i<n;i++){const float a=2*PI*i/n,b=2*PI*(i+1)/n;for(float f:{.95f,.66f})if(!far||f>.9f)rod(P(a,R*f,z),P(b,R*f,z),.045f*R,.045f*R,q,4,8,c.x,c.y);if(!far||i%2)rod(P(a,.1f*R,z),P(a,R,z),.040f*R,.032f*R,q,4,8,c.x,c.y);}}
      for(int i=0;i<n;i++){const float a=2*PI*i/n;V3 t{-std::sin(a)*.03f*R,std::cos(a)*.03f*R,0};V3 A=P(a,R*.72f,z0),B=P(a,R*.72f,z1),C=P(a,R*1.02f,z1),D=P(a,R*1.02f,z0);for(float e:{-1.f,1.f})quad(A+t*e,B+t*e,C+t*e,D+t*e,{tint(q.c,e>0?1.f:.8f),q.m},8,c.x,c.y);}};
    if(w.kind==2){const float x=s.stern(0)-1.9f*k-R,z=std::max(1.6f*k,s.half(.03f,s.top(0))*.92f);spin({x,cy,0},-z,z);for(float e:{-1.f,1.f}){const V3 a{x,cy,e*(z+.35f*k)},b=s.at(.02f,s.top(0)*.72f,e),b2{b.x+.4f*k,b.y,e*(z+.35f*k)};rod(a,b2,.16f*k,.2f*k,rail_(WALE),5,0,0,0,true);rod(a+V3{0,-.02f*k,0},{b2.x,cy*.75f,e*(z+.35f*k)},.12f*k,.16f*k,rail_(WALE),5,0,0,0,true);}return;}
    const float x=lerp(s.stern(cy),s.bow(cy),w.t);float z0=0;for(int i=0;i<=8;i++)for(float u:{-.8f,0.f,.8f})z0=std::max(z0,s.half(s.tOf(x+u*R,i/8.f*2*cy),std::min(s.top(w.t),i/8.f*2*cy)));z0+=.18f*k;const float z1=z0+W;
    for(float e:{-1.f,1.f}){spin({x,cy,0},e*z0,e*z1);
      // 罩子：顶上一圈板，外面半个圆，辐条一样的木条
      const Skin b=board(HULL),rim=rail_(BAND);const int m=far?8:24;const float O=R*1.13f,zi=z0-.5f*k,zo=z1+.22f*k;auto P=[&](float a,float r,float z){return V3{x+r*std::cos(a),cy+.10f*R+r*std::sin(a),e*z};};
      for(int i=0;i<m;i++){const float a=PI*i/m,c=PI*(i+1)/m;const V3 up=norm(V3{std::cos((a+c)/2),std::sin((a+c)/2),0}),N[4]={up,up,up,up};quad(P(a,O,zi),P(c,O,zi),P(c,O,zo),P(a,O,zo),b,0,0,0,b.m>=20?N:nullptr);quad(P(a,O*.55f,zo),P(c,O*.55f,zo),P(c,O,zo),P(a,O,zo),b);quad(P(a,O*.02f,zo),P(c,O*.02f,zo),P(c,O*.24f,zo),P(a,O*.24f,zo),b);if(!(i%2))rod(P(a+PI/m/2,O*.22f,zo),P(a+PI/m/2,O*.57f,zo),.035f*R,.035f*R,rim,4);}
      for(float f:{1.f,.55f,.24f}){std::vector<V3> L;for(int i=0;i<=m;i++)L.push_back(P(PI*i/m,O*f,zo+.03f*k));path(L,(f==1?.12f:.07f)*k,rim,far?3:5);}rod(P(0,-O,zo),P(0,O,zo),.12f*k,.12f*k,rail_(WALE),5,0,0,0,true);for(float u:{-1.f,1.f})rod(P(0,u*O,zo),P(0,u*O,zi),.12f*k,.12f*k,rail_(WALE),5);}
  }
  void wing(const Wing &w){
    const Skin b=rail_(BONEP);const bool fin=w.kind==1;for(float e:{-1.f,1.f}){const Sheet W=wingSheet(s,w,e);const V3 a=W.a;const float R=w.span*k;
      const int id=sheet(W,a.x,(fin?.02f:.07f)*R,fin?.10f:.34f,0);
      for(int i=0;i<=5;i++){const float u=i/5.f;bone_(id,u,1,u,-.02f,(i?.022f:.034f)*R*.6f+.05f*k,.02f*k+.004f*R,b,far?3:6,10);}ball(a,.030f*R+.10f*k,b,far?5:10);canvas(id,SKINP,30,12);}
  }
  // —— 桨 ——
  void oars(){const auto &o=p.oars;if(!o.banks)return;const Skin w=rail_(OARP);for(int b=0;b<o.banks;b++)for(int i=0;i<o.pairs;i++)for(float e:{-1.f,1.f}){const float t=lerp(o.t0,o.t1,(i+.5f*(b&1)+.25f)/o.pairs),y=std::min(s.top(t)-.45f*k,s.low()+(.60f+.85f*b)*k);V3 c=s.at(t,y,e),n=s.normal(t,y,e);
      V3 x=norm(cross(V3{0,1,0},n)),u=cross(n,x);const float r=.17f*k;auto P=[&](float a,float q){return c+x*(r*std::cos(a))*1.25f+u*(r*std::sin(a))+n*(q*k);};const int m=far?4:8;for(int j=0;j<m;j++){const float a=2*PI*j/m,z=2*PI*(j+1)/m;tri(c+n*(.035f*k),P(a,.035f),P(z,.035f),{HOLE,13});if(!far)rod(P(a,.05f),P(z,.05f),.045f*k,.045f*k,rail_(WALE),4);}
      const float L=(5.2f+1.5f*b+.5f*p.hull.half[3])*k;V3 d=norm(V3{0,-(y+.25f*k)/L*1.15f,e});V3 A=c-d*(.5f*k),B=c+d*(L*.72f),C=c+d*L;const float jx=c.x,jy=std::round(std::fabs(c.z)*64)+(c.y+8)/32;
      rod(A,B,.062f*k,.05f*k,w,far?3:5,4,jx,jy);V3 side{1,0,0};for(float q:{-1.f,1.f}){V3 z=norm(cross(side,d))*(q*.022f*k);quad(B-side*(.05f*k)+z,B+side*(.05f*k)+z,C+side*(.17f*k)+z,C-side*(.17f*k)+z,{tint(w.c,.92f),w.m},4,jx,jy);}}}
  // —— 零碎 ——
  void fittings(){
    const Skin g=rail_(LAMP);if(lampWide>.4f*k){const float z=std::clamp(p.hull.length*.034f,.8f,1.7f)*k;const int n=p.hull.length>36?3:p.hull.length>20?2:1;for(int i=0;i<n;i++){const float w=n==1?0:lerp(-1.f,1.f,float(i)/(n-1));const float up=n==3&&i==1?.35f*k:0;V3 a{lampAt.x,lampAt.y+up,w*lampWide};rod(a-V3{-.05f*k,up+(lampRoof?.35f:1.05f)*k,0},a+V3{0,.02f,0},.07f*k,.05f*k,g,6);lantern(a,z*(up>0?1.25f:1),g);}}
    if(far)return;
    // 锚：挂在船头两侧
    for(float e:{-1.f,1.f}){const float t=.885f,y=s.top(t)-.55f*k,d=.17f*k;const float L=std::clamp(p.hull.length*.052f,1.1f,2.4f)*k;auto at=[&](float dx,float dy,float o){return s.at(sat(t+dx/(s.x1-s.x0)),y-dy,e,o);};const Skin ir=rail_(GUN);
      box(s.at(t,s.top(t)-.02f*k,e,.25f*k),{.14f*k,.14f*k,.5f*k},rail_(WALE));rod(at(0,-.1f*k,d+.2f*k),at(0,L,d),.075f*k,.09f*k,ir,6);rod(at(-.62f*k,.18f*k,d+.08f*k),at(.62f*k,.18f*k,d+.08f*k),.10f*k,.10f*k,loose(TEAK,.8f),5,0,0,0,true);for(float q:{-1.f,1.f}){rod(at(0,L,d),at(q*L*.22f,L*.93f,d),.09f*k,.08f*k,ir,5);rod(at(q*L*.22f,L*.93f,d),at(q*L*.40f,L*.70f,d+.03f*k),.08f*k,.04f*k,ir,5);tri(at(q*L*.44f,L*.62f,d+.03f*k),at(q*L*.50f,L*.80f,d+.05f*k),at(q*L*.27f,L*.76f,d+.05f*k),ir);}}
    // 舱口格栅、绞盘、木桶，避开桅脚和舱
    std::vector<std::pair<float,float>> used;auto clear=[&](float x,float w){for(auto [u,r]:used)if(std::fabs(u-x)<w+r)return false;for(auto &q:poles)if(std::fabs(q.x-x)<w+.5f*k)return false;for(auto &c:p.cabins){const float a=lerp(s.x0,s.x1,c.t0)-w-.6f*k,b=lerp(s.x0,s.x1,c.t1)+w+2.f*k;if(x>a&&x<b)return false;}used.push_back({x,w});return true;};
    for(float t:{.38f,.62f,.72f}){const float x=lerp(s.x0,s.x1,t),y=s.deck(t)+.10f*k;const float w=std::min(1.2f*k,s.half(t,y)*.42f);if(!clear(x,1.4f*k))continue;box({x,y+.10f*k,0},{1.35f*k,.14f*k,w},rail_(WALE));for(int i=0;i<9;i++)box({x+(-1.08f+.27f*i)*k,y+.26f*k,0},{.045f*k,.03f*k,w*.88f},loose(PINE));for(int i=0;i<5;i++)box({x,y+.255f*k,w*(-.8f+.4f*i)},{1.2f*k,.028f*k,.04f*k},loose(PINE,.9f));}
    for(float t:{.545f,.33f,.66f}){const float x=lerp(s.x0,s.x1,t);if(!clear(x,.9f*k))continue;const float y=s.deck(t)+.1f*k;lathe({x,y,0},{{0,.55f*k},{.2f*k,.36f*k},{.85f*k,.34f*k},{.9f*k,.5f*k},{1.15f*k,.48f*k},{1.2f*k,0.02f}},loose(TEAK),10);for(int i=0;i<3;i++){const float a=PI*i/3+.3f;V3 d{std::cos(a),0,std::sin(a)};rod(V3{x,y+1.02f*k,0}-d*(1.35f*k),V3{x,y+1.02f*k,0}+d*(1.35f*k),.045f*k,.045f*k,loose(PINE),5);}break;}
    used.clear();for(auto [t,z]:{std::pair{.43f,.72f},{.455f,-.70f},{.64f,.70f},{.665f,-.66f},{.35f,-.72f}}){const float x=lerp(s.x0,s.x1,t);if(!clear(x,.1f*k))continue;const float y=s.deck(t)+.03f*k,w=s.half(t,y)*z;lathe({x,y,w},{{0,.30f*k},{.2f*k,.37f*k},{.5f*k,.38f*k},{.8f*k,.30f*k},{.8f*k,.01f}},loose(TEAK),9);for(float h:{.16f,.62f})rod({x,y+h*k,w},{x,y+(h+.06f)*k,w},.375f*k,.375f*k,rail_(GUN),9);}
  }
  float claySize=1;
  void clay(){for(auto &L:together(p.clay)){const Clay &c=*L[0];ClayMesh m=knead(L,s.metre,(tiny?.27f:far?.45f:1.f/std::max(1.f,std::sqrt(p.clay.size()/4.f)))*claySize);const int kind=stuff(c.mat)>=0?stuff(c.mat):c.mat==WHITE||c.mat==RED||c.mat==GREEN||c.mat==NAVY||c.mat==PITCH?11:12;const uint8_t me=uint8_t(CLAY0+std::min<ptrdiff_t>(11,&c-p.clay.data()));const uint32_t col=c.mat==PAINT?c.ink:dye(c.mat);const int n=c.mirror?2:1;for(int e=0;e<n;e++){const float z=e?-1.f:1.f;for(size_t i=0;i<m.index.size();i++){const auto &a=m.points[m.index[i]];
        const float o=std::clamp(a.open,0.f,1.f)*255;solid.who.push_back(me);solid.v.push_back({a.x,a.y,a.z*z,col|13u<<24,pack({a.nx,a.ny,a.nz*z}),kind<0?-9000.f-o:-10200.f-600.f*kind-o});}}}}

  // —— 收尾 ——
  void weld(bool shade_){                                                    // 一样的点并成一个
    auto &o=out;o.v=table;o.table=int(table.size());struct Key{uint64_t a,b,c;bool operator==(const Key&k)const{return a==k.a&&b==k.b&&c==k.c;}};struct Hash{size_t operator()(const Key &k)const{uint64_t h=k.a*0x9E3779B97F4A7C15ull^(k.b*0xC2B2AE3D27D4EB4Full+(k.a>>31))^(k.c*0x165667B19E3779F9ull);h^=h>>29;h*=0xBF58476D1CE4E5B9ull;return size_t(h^(h>>32));}};
    std::unordered_map<Key,uint32_t,Hash> seen;const size_t all=bone.v.size()+shell.v.size()+solid.v.size()+cloth.v.size();seen.reserve(all/2);o.i.reserve(all);
    auto pour=[&](Heap &h){Range r{int(o.i.size()),0};for(auto &v:h.v){Key q;std::memcpy(&q,&v,24);auto [it,fresh]=seen.try_emplace(q,uint32_t(o.v.size()));if(fresh)o.v.push_back(v);o.i.push_back(it->second);}for(size_t i=0;i<h.who.size();i+=3)o.who.push_back(h.who[i]);r.count=int(o.i.size())-r.start;return r;};
    const auto rich=[&](Heap &h){                                              // 换了料的挪到后头。木板一块块蒙上去的那一步要照次序，不挪
      if(!sorted)return pour(h);Heap a[3];for(size_t i=0;i<h.v.size();i+=3){const auto &v=h.v[i];const uint32_t m=v.shade>>24&15,j=v.shade>>28;const int kind=!j&&v.v<-10199.5f?int((-10200-v.v)/600):j&&m==12?int(v.shade&15):-1;Heap &to_=a[kind<0?0:kind<5||kind>10?1:2];to_.v.insert(to_.v.end(),h.v.begin()+i,h.v.begin()+i+3);for(int q=0;q<3;q++)to_.who.push_back(h.who[i+q]);}
      Range r=pour(a[0]);const Range s=pour(a[1]),g=pour(a[2]);r.stuff=s.count;r.gem=g.count;r.count+=s.count+g.count;return r;};
    o.bones=pour(bone);o.shell=rich(shell);{Heap still,live;for(size_t i=0;i<solid.v.size();i+=3){auto &h=solid.v[i].shade>>28?live:still;h.v.insert(h.v.end(),solid.v.begin()+i,solid.v.begin()+i+3);h.who.insert(h.who.end(),solid.who.begin()+i,solid.who.begin()+i+3);}o.solid=rich(still);o.live=rich(live);}o.cloth=pour(cloth);o.triangles=int(o.i.size()/3);if(shade_)hide();if(sorted&&!far)people();}
  // 哪几站站得住人：两舷都要有脚下的甲板，齐身高那块地方没有舱、泥、炮占着。一人宽的地方切成小格数，占去三分之一才算站不下（船舷内壁自己就占两成）；绳子、杆子细，擦过去不算
  void people(){
    const float m=k,cell=.2f*m;std::array<std::array<std::array<uint8_t,6*7*5>,2>,37> full{};const auto &o=out;
    for(int j=0;j<37;j++){const float x=j-18.f;if(x<s.x0+.8f*m||x>s.x1-1.2f*m)continue;const float t=s.tOf(x,s.deck(.5f)),y=s.deck(t),wide=s.half(t,y)-.45f*m;if(wide<.95f*m||y<.25f*m)continue;out.stand[j]={short(y*100),short(wide*100),short(std::max(s.top(t),y+.1f*m)*100)};}
    const auto look=[&](Range r){for(int i=r.start;i+2<r.start+r.count;i+=3){const Vertex *q[3]={&o.v[o.i[i]],&o.v[o.i[i+1]],&o.v[o.i[i+2]]};if(q[0]->shade>>28&&q[0]->shade>>28!=9)continue;V3 t[3];for(int c=0;c<3;c++)t[c]={q[c]->x,q[c]->y,q[c]->z};const int n=std::clamp(int(std::ceil(std::max({len(t[1]-t[0]),len(t[2]-t[1]),len(t[0]-t[2])})/(.7f*cell))),1,90);
        for(int u=0;u<=n;u++)for(int w=0;w<=n-u;w++){const V3 c=t[0]+(t[1]-t[0])*(float(u)/n)+(t[2]-t[0])*(float(w)/n);const int a=int(std::floor(c.x+18-.6f*m)),b=int(std::ceil(c.x+18+.6f*m));for(int j=std::max(0,a);j<=std::min(36,b);j++){if(!out.stand[j][0])continue;
          const int X=int(std::floor((c.x-(j-18)+.6f*m)/cell)),Y=int(std::floor((c.y-out.stand[j][0]*.01f-.3f*m)/cell)),Z=int(std::floor((out.stand[j][1]*.01f-.1f*m-std::fabs(c.z))/cell));if(X>=0&&X<6&&Y>=0&&Y<7&&Z>=0&&Z<5)full[j][c.z>0][(X*7+Y)*5+Z]=1;}}}};
    look(o.solid);look(o.live);for(int j=0;j<37;j++)for(auto &side:full[j]){int n=0;for(auto c:side)n+=c;if(n>70)out.stand[j]={};}
  }
  void hide(){                                                               // 遮挡图：同 model/legend.py 的 shade()。先把钉死的面点进格子，再糊两遍
    constexpr int X=256,Y=128,Z=96;std::vector<float> a(X*Y*Z);const auto &o=out;auto mark=[&](Range r){for(int i=r.start;i<r.start+r.count;i+=3){const Vertex *q[3]={&o.v[o.i[i]],&o.v[o.i[i+1]],&o.v[o.i[i+2]]};if(q[0]->shade>>28||(q[0]->shade>>24&15)==3)continue;V3 t[3];for(int j=0;j<3;j++)t[j]={(q[j]->x+22)/.1875f,(q[j]->y+4)/.1875f,(q[j]->z+9)/.1875f};const int m=std::clamp(int(std::ceil(std::max({len(t[1]-t[0]),len(t[2]-t[1]),len(t[0]-t[2])}))),1,200);
        for(int u=0;u<=m;u++)for(int w=0;w<=m-u;w++){V3 c=t[0]+(t[1]-t[0])*(float(u)/m)+(t[2]-t[0])*(float(w)/m);const int x=int(std::floor(c.x)),y=int(std::floor(c.y)),z=int(std::floor(c.z));if(x>=0&&x<X&&y>=0&&y<Y&&z>=0&&z<Z)a[(size_t(z)*Y+y)*X+x]=1;}}};
    if(o.shell.count)mark(o.shell);else mark(o.bones);mark(o.solid);
    auto blur=[&](std::vector<float> b,int r,int times){std::vector<float> t(256);auto run=[&](float *p,int n,int step){float sum=0;for(int i=0;i<n;i++)t[i]=p[i*step];for(int i=0;i<=r&&i<n;i++)sum+=t[i];const float w=1.f/(2*r+1);for(int i=0;i<n;i++){p[i*step]=sum*w;if(i+r+1<n)sum+=t[i+r+1];if(i-r>=0)sum-=t[i-r];}};for(int k=0;k<times;k++){for(int z=0;z<Z;z++)for(int y=0;y<Y;y++)run(&b[(size_t(z)*Y+y)*X],X,1);for(int z=0;z<Z;z++)for(int x=0;x<X;x++)run(&b[size_t(z)*Y*X+x],Y,X);for(int y=0;y<Y;y++)for(int x=0;x<X;x++)run(&b[size_t(y)*X+x],Z,X*Y);}return b;};
    const auto f=blur(a,1,2),g=blur(a,3,3);out.shade.resize(a.size());for(int z=0;z<Z;z++)for(int y=0;y<Y;y++)for(int x=0;x<X;x++){auto at=[&](const std::vector<float> &v,int d){return y+d<Y?v[(size_t(z)*Y+y+d)*X+x]:0.f;};out.shade[(size_t(z)*Y+y)*X+x]=uint8_t(std::lround(255*sat((at(f,1)*.62f+at(g,2)*.67f)*1.38f)));}
  }
  void float_(bool whole){                                                   // 按真船的道理算：排水多少、沉多深、稳不稳。单位换回米和吨
    const auto &h=p.hull;const float dx=h.length/60,m=s.metre;auto under=[&](float y,float &area,float &I,float &KB,float &lcb){float V=0;area=I=KB=lcb=0;for(int i=0;i<60;i++){const float t=(i+.5f)/60;for(int j=0;j<14;j++){const float yy=lerp(s.keel,y,(j+.5f)/14);const float w=2*s.half(t,yy)*m,dy=(y-s.keel)*m/14,v=w*dy*dx*(s.bow(yy)-s.stern(yy))/35;V+=v;KB+=v*(yy-s.keel)*m;lcb+=v*(lerp(s.stern(yy),s.bow(yy),t))*m;}const float w=s.half(t,y)*m;area+=2*w*dx;I+=2/3.f*w*w*w*dx;}KB/=std::max(1e-3f,V);lcb/=std::max(1e-3f,V);return V;};
    float A,I,KB,X;const float V0=under(0,A,I,KB,X);auto dense=[](Mat m){switch(m){case GOLD:return 1.9f;case SILVER:return 1.55f;case STEEL:case IRON:case COPPER:return 1.35f;case JADE:case LAVA:return 1.3f;case ICE:case BONE:return .9f;default:return 1.f;}};const float dens=dense(p.look.hull)*.7f+dense(p.look.bottom)*.3f+(p.look.plate?.25f:0);float W=0,KG=0,G=0;auto load=[&](float w,float y,float x){W+=w;KG+=w*(y+h.depth);G+=w*x;};const float beam=2*h.half[3],D=h.depth+h.top[3];
    load(.62f*V0,-h.depth*.55f,X);                                           // 压舱、货、给养照设计排水量带
    load(.085f*h.length*(beam+2*D)*.9f*dens,(h.top[3]-h.depth)*.35f,0);
    if(whole){auto heavy=[&](Mat k){return 1+(dense(k)-1)*2.4f;};for(auto &c:p.cabins){const float l=(c.t1-c.t0)*h.length,x=((c.t0+c.t1)/2-.5f)*h.length,t=(c.t0+c.t1)/2;for(int i=0;i<c.levels;i++)load(.13f*heavy(c.mat)*l*(beam*c.wide*.5f+c.rise)*(1-.25f*i),s.top(t)*m+c.rise*(i+.5f),x);}
      for(auto &a:p.masts)load(.0016f*std::pow(a.height,2.f)*(1+.2f*a.tiers)+.012f*a.height,s.deck(a.t)*m+a.height*.42f,(a.t-.5f)*h.length);
      for(auto &q:p.ports)load((q.size==0?.6f:q.size==1?1.6f:2.8f)*(q.face?1:2),lerp(.35f,s.top(q.face==1?1:q.face==2?0:q.t)*m-.6f,q.v),q.face==1?h.length*.42f:q.face==2?-h.length*.45f:(q.t-.5f)*h.length);
      for(auto &c:p.clay)for(auto &l:c.at)load(l.r*l.r*l.r*4*heavy(c.mat)*(c.mirror?2:1)*.4f,l.y,l.x);}
    KG/=W;G/=W;float y=0;for(int i=0;i<24;i++){const float V=under(y,A,I,KB,X);y+=std::clamp((W-V)/std::max(4.f,A),-.5f,.5f)/m*.8f;y=std::clamp(y,s.keel*.7f,s.top(.5f)*.9f);}
    const float V=under(y,A,I,KB,X),GM=KB+I/std::max(1.f,V)-KG,GML=A*h.length*h.length*.062f/std::max(1.f,V);
    if(h.twin.kind==1){out.sink=std::clamp((dens-1)*.5f,0.f,.6f);out.trim=out.heel=0;out.gm=9;out.tons=W;return;}      // 两条船撑着，稳得很
    out.sink=std::clamp(y,-1.2f,s.top(.5f)*.8f);out.trim=std::clamp((G-X)/std::max(6.f,GML),-.085f,.085f);out.gm=GM;out.heel=GM>.45f||h.twin.kind?0:std::min(.42f,std::sqrt(std::max(0.f,.45f-GM))*.36f);out.tons=W;}
  void tableOut(){                                                           // 船形表：水面、船身着色器从这儿查。36 站，格式见 forge.metal
    auto &f=out.form;const float y=out.sink;const float a=s.stern(y),b=s.bow(y);f[0]=a;f[1]=b;f[2]=out.sink;f[3]=out.trim;f[4]=p.hull.twin.kind==1?-p.hull.depth*k*.85f*std::min(1.2f,p.hull.twin.size):s.keel;f[5]=out.heel;f[6]=s.metre;f[7]=1;f[8]=s.x0;f[9]=s.x1;f[10]=lampWide;f[11]=lampAt.x;f[12]=lampAt.y;f[13]=s.stern(0)-s.stern(1);f[14]=p.hull.twin.kind==1?s.apart():0;f[15]=0;f[196]=p.art.marks.empty()?0:1+p.art.mode;f[197]=p.art.flag;f[198]=p.look.rag;f[199]=1;for(int i=0;i<3;i++)f[200+i]=float(p.look.glow>>(16-8*i)&255)/255;const float hull2=s.apart()+s.slim()*.9f;
    for(int i=0;i<36;i++){const float t=i/35.f;f[16+i]=s.half(t,y);f[52+i]=s.half(t,y+1.5f*k);if(p.hull.twin.kind==1){const float q=std::fabs(2*t-1);f[16+i]=f[52+i]=hull2*std::pow(std::max(0.f,1-std::pow(q,5.f)),.6f)+.05f;}const float x=lerp(s.x0,s.x1,t),d=s.tOf(x,s.deck(t));f[88+i]=s.deck(d);f[124+i]=std::max(.3f,s.half(d,s.deck(d))-.2f*k);f[160+i]=s.top(d);}
    for(int j=0;j<37;j++){const float y=std::clamp(-4+.25f*j,s.keel+.01f,s.top(.5f));float *r=&out.rows[j*99];r[0]=s.stern(y);r[1]=s.bow(y);for(int i=0;i<97;i++)r[2+i]=p.hull.twin.kind==1&&y<s.keel+.05f?hull2*std::pow(std::max(0.f,1-std::pow(std::fabs(i/48.f-1),5.f)),.6f)+.05f:s.half(i/96.f,y);}
    float B=p.oars.banks?10.2f:0;for(int i=16;i<88;i++)B=std::max(B,f[i]);if(p.hull.twin.kind)B=std::max(B,s.apart()+s.slim());for(auto &c:p.clay)for(auto &l:c.at)if((l.y-l.r)*k<s.top(.5f)+1)B=std::max(B,(std::fabs(l.z)+l.r)*k);out.broad=B;      // 占多宽：船身、边上的窄船、伸到舷外的捏塑、桨。翅膀和帆在高处，不算
    float H=s.top(.5f)+4;for(auto &q:poles)H=std::max(H,q.top+1.5f*k);for(auto &q:out.puffs)if(q.kind==2)H=std::max(H,q.at.y+1.2f*k);if(poles.empty())for(auto &w:p.wings)if(!w.kind)H=std::max(H,s.top(w.t)+w.span*k*.72f);out.height=H;
    float X=16.5f,Z=6.5f;for(auto &c:p.clay)for(auto &l:c.at)X=std::max(X,std::fabs(l.x)*k-5);if(p.hull.twin.kind)Z=std::max(Z,s.apart()+s.slim()+1);for(auto &w:p.wings)if(!w.kind)Z=std::max(Z,w.span*k*.85f+2);if(p.wheel.kind==2)X=std::max(X,17.5f+2*p.wheel.size*k-3);out.longest=X;out.widest=Z;float C=s.top(.5f);for(float t:{0.f,.1f,.9f,1.f})C=std::max(C,s.top(t));for(auto &r:roofs)C=std::max(C,r.y+1.4f*k);if(lampWide>0)C=std::max(C,lampAt.y+1.2f*k);for(auto &c:p.clay)for(auto &l:c.at)C=std::max(C,(l.y+l.r)*k);out.crown=C;}      // 船身连舱带捏的，最高到哪儿：镜头照它退
};
Sheet wingSheet(const Shape &s,const Wing &w,float e){const float k=1/s.metre;const bool fin=w.kind==1;const float y=std::max(lerp(fin?-.6f*k:s.low(),s.top(w.t)-.1f*k,w.v),s.keel+.2f*k);return {s.at(w.t,y,e,-.06f*k),{w.span*k,w.sweep,e},{0,0,0},{0,0,0},5,fin?.10f:.24f,fin?-.10f:.52f};}
Built build(const Plan &in,Step stage,int far,bool shade){
  Plan p=in;tidy(p);Yard y(p,far);y.out.metre=y.s.metre;
  if(stage==BONES)y.bones();else{y.planks();y.oars();if(stage==PLANKED&&!far)y.bones();}
  y.sorted=stage==WHOLE;
  if(stage==WHOLE){for(auto &c:p.cabins)y.cabin(c);y.guns();for(auto &m:p.masts)y.stick=y.group(m),y.mast(m);y.stick=-1;y.sprit();y.stays();for(auto &c:p.stacks)y.stack(c);y.wheel();for(auto &w:p.wings)y.wing(w);y.fittings();const float k=y.k;for(auto &f:p.flares)y.out.puffs.push_back({V3{f.x,f.y,f.z}*k,{f.dx,f.dy,f.dz},f.kind,f.size,f.ink});}
  if(stage!=BONES){                                                         // 点数有顶（照新船：近看 21.7 万，远看 6.4 万）：先造别的，剩多少给泥，不够就把泥切粗
    const size_t had=y.solid.v.size(),room=(far?64000:214000)*size_t(3),rest=had+y.shell.v.size()+y.cloth.v.size()+y.bone.v.size();for(int k=0;k<4;k++){y.clay();const size_t clay=y.solid.v.size()-had;if(rest+clay<=room||k==3)break;y.claySize*=.9f*std::sqrt(std::max(.02f,(float(room)-float(rest))/float(clay)));y.solid.v.resize(had);y.solid.who.resize(had);}}
  y.float_(stage==WHOLE);y.tableOut();while(y.table.size()%4)y.table.push_back({});y.weld(shade);auto &o=y.out;o.peak=o.height;for(int i=0;i<o.table;i++)o.peak=std::max(o.peak,o.v[i].y);return std::move(o);
}
}
