#include "build.h"
#include "clay.h"
#include <algorithm>
#include <list>
#include <mutex>
#include <string>
namespace forge {
namespace {
struct Field{
  struct Bead{V3 p;float r,along;};std::vector<Bead> b;float k,relief;int pattern;
  // 泥条顺成光滑曲线再切细，走到哪儿算多长记在 along，花纹顺着它排
  explicit Field(const Batch &L):k(.06f+.5f*L[0]->blend),relief(L[0]->relief),pattern(L[0]->pattern){for(auto *c:L)lay(*c);few=all;}
  void lay(const Clay &c){
    const auto &a=c.at;const int n=int(a.size()),from=int(b.size());auto P=[&](int i){const auto &q=a[std::clamp(i,0,n-1)];return Bead{{q.x,q.y,q.z},q.r,0};};if(n==1){b.push_back(P(0));b.push_back(P(0));all.push_back(from);return;}float s=0;
    for(int i=0;i+1<n;i++){const auto p0=P(i-1),p1=P(i),p2=P(i+1),p3=P(i+2);const int m=n>16?2:n>9?3:5;for(int j=0;j<m;j++){const float t=float(j)/m,t2=t*t,t3=t2*t;auto f=[&](float a,float b,float c,float d){return .5f*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t2+(3*b-a-3*c+d)*t3);};Bead q{{f(p0.p.x,p1.p.x,p2.p.x,p3.p.x),f(p0.p.y,p1.p.y,p2.p.y,p3.p.y),f(p0.p.z,p1.p.z,p2.p.z,p3.p.z)},std::max(.05f,f(p0.r,p1.r,p2.r,p3.r)),0};if(int(b.size())>from)s+=len(q.p-b.back().p);q.along=s;b.push_back(q);}}
    auto q=P(n-1);s+=len(q.p-b.back().p);q.along=s;b.push_back(q);for(int i=from;i+1<int(b.size());i++)all.push_back(i);}
  struct Hit{float d;V3 c;float r,along;V3 dir;};
  std::vector<int> all;mutable std::vector<int> few;                        // few：这一块地附近的几节，别的远得碰不着，不用问
  void focus(V3 c,float r)const{few.clear();float best=1e9f;std::vector<float> v(b.size());for(int i:all){const auto &A=b[i],&B=b[std::min(size_t(i)+1,b.size()-1)];V3 d=B.p-A.p;const float l=dot(d,d),t=l>1e-9f?std::clamp(dot(c-A.p,d)/l,0.f,1.f):0;v[i]=len(c-A.p-d*t)-(A.r+(B.r-A.r)*t);best=std::min(best,v[i]);}for(int i:all)if(v[i]<best+2*r+k)few.push_back(i);}
  Hit near(V3 p)const{Hit h{1e9f,{},1,0,{1,0,0}};float soft=1e9f;for(int i:few){const auto &A=b[i],&B=b[std::min(size_t(i)+1,b.size()-1)];V3 d=B.p-A.p;const float l=dot(d,d),t=l>1e-9f?std::clamp(dot(p-A.p,d)/l,0.f,1.f):0;V3 c=A.p+d*t;const float r=A.r+(B.r-A.r)*t,v=len(p-c)-r;if(v<h.d)h={v,c,r,A.along+(B.along-A.along)*t,l>1e-9f?norm(d):V3{1,0,0}};
      const float w=k*.5f*std::min(1.f,r*2.2f),e=std::clamp(.5f+.5f*(soft-v)/w,0.f,1.f);soft=soft>1e8f?v:soft+(v-soft)*e-w*e*(1-e);}h.d=soft;return h;}
  float plain(V3 p)const{return near(p).d;}float bump(V3 p)const{return pattern?near(p).r*relief*.42f:0;}
  float operator()(V3 p,float *dent=nullptr)const{Hit h=near(p);float g=0;if(pattern&&std::fabs(h.d)<h.r*.6f+.1f){V3 o=p-h.c;V3 side=norm(cross(h.dir,std::fabs(h.dir.y)<.9f?V3{0,1,0}:V3{1,0,0})),up=cross(side,h.dir);const float a=std::atan2(dot(o,up),dot(o,side))/6.2831853f+.5f,u=h.along/std::max(.12f,h.r);
      if(pattern==1){const float n=10;float x=a*n,y=u*2.1f;const int row=int(std::floor(y));float best=0;for(int r=row-1;r<=row+1;r++){const float ox=x+(r&1?.5f:0);const float fx=ox-std::floor(ox)-.5f,fy=y-r;if(fy<0||fy>1.75f)continue;const float e=1-std::min(1.f,(fx*fx*3.6f+(fy-.55f)*(fy-.55f)*.62f));best=std::max(best,e*(1-.35f*fy));}g=(best-.45f)*.17f;}
      else if(pattern==2)g=(std::fabs(std::sin(a*3.14159f*9))-.5f)*.17f;else{const float t=std::fabs(std::sin(3.14159f*(a*3+u*.62f)));g=(std::pow(t,.7f)-.55f)*.24f;}
      g*=h.r*relief*1.6f;}if(dent)*dent=g/std::max(.02f,h.r);return h.d-g;}
};
}
std::vector<Batch> together(const std::vector<Clay> &c){
  const int n=int(c.size());std::vector<int> g(n);for(int i=0;i<n;i++)g[i]=i;auto root=[&](int i){while(g[i]!=i)i=g[i];return i;};
  auto touch=[&](const Clay &a,const Clay &b){for(size_t i=0;i<a.at.size();i++)for(size_t j=0;j<b.at.size();j++)for(int u=0;u<4;u++)for(int w=0;w<4;w++){auto on=[](const Clay &c,size_t i,float t){const auto &p=c.at[i],&q=c.at[std::min(i+1,c.at.size()-1)];return Lump{p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,p.z+(q.z-p.z)*t,p.r+(q.r-p.r)*t};};const Lump p=on(a,i,u*.25f),q=on(b,j,w*.25f);if(len(V3{p.x-q.x,p.y-q.y,p.z-q.z})<p.r+q.r+.1f)return true;}return false;};
  for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(root(i)!=root(j)&&c[i].mat==c[j].mat&&(c[i].mat!=PAINT||c[i].ink==c[j].ink)&&c[i].pattern==c[j].pattern&&c[i].mirror==c[j].mirror&&c[i].at.size()&&c[j].at.size()&&touch(c[i],c[j]))g[root(j)]=root(i);
  std::vector<Batch> o;for(int i=0;i<n;i++)if(root(i)==i&&c[i].at.size()){Batch b;for(int j=0;j<n;j++)if(root(j)==i)b.push_back(&c[j]);o.push_back(b);}return o;}
static ClayMesh knead_(const Batch &L,float fine);
ClayMesh knead(const Batch &L,float metre,float fine){                      // 没动过的泥不重捏：拖船身、换桅的时候省下这一份
  static std::mutex gate;static std::list<std::pair<std::string,ClayMesh>> kept;std::string key;for(auto *c:L){key.append((const char*)c->at.data(),c->at.size()*sizeof(Lump));const float more[]={float(c->pattern),c->relief,float(c->mirror),c->blend,fine};key.append((const char*)more,sizeof more);}
  auto size=[&](ClayMesh m){for(auto &p:m.points)p.x/=metre,p.y/=metre,p.z/=metre;return m;};{std::lock_guard<std::mutex> l(gate);for(auto i=kept.begin();i!=kept.end();i++)if(i->first==key){kept.splice(kept.begin(),kept,i);return size(kept.front().second);}}
  ClayMesh m=knead_(L,fine);{std::lock_guard<std::mutex> l(gate);kept.emplace_front(key,m);if(kept.size()>40)kept.pop_back();}return size(m);}
static ClayMesh knead_(const Batch &L,float fine){
  const Clay &c=*L[0];ClayMesh m;Field f(L);V3 lo{1e9f,1e9f,1e9f},hi=lo*-1;float thin=1e9f;for(auto &q:f.b){const float r=q.r*1.35f+.15f;lo={std::min(lo.x,q.p.x-r),std::min(lo.y,q.p.y-r),std::min(lo.z,q.p.z-r)};hi={std::max(hi.x,q.p.x+r),std::max(hi.y,q.p.y+r),std::max(hi.z,q.p.z+r)};thin=std::min(thin,q.r);}
  if(c.mirror)lo.z=std::max(lo.z,-.06f-0.f);                              // 对称的只捏右半边，跨过中线的那点由另一半接上
  V3 s=hi-lo;float area=0;for(int i:f.all)area+=3.14159f*(f.b[i].r+f.b[i+1].r)*len(f.b[i+1].p-f.b[i].p);area+=12*f.b[0].r*f.b[0].r;      // 格子多细照面积定，一条泥的三角数有个顶
  const float most=(c.pattern?11000.f:4200.f)*fine*fine*std::sqrt(float(L.size()));float g=std::max({std::sqrt(2.1f*area*(c.mirror&&lo.z>-.07f&&hi.z<2*thin+.4f?.5f:1.f)/most),.016f});g=std::max({std::min(g,std::max(.05f,thin*.8f)),std::sqrt(2.1f*area/(1.6f*most)),std::cbrt(s.x*s.y*s.z/1.6e6f)});      // 细尖要切细，但总格数有顶，再长的泥也只要几十毫秒
  const int X=int(s.x/g)+3,Y=int(s.y/g)+3,Z=int(s.z/g)+3;
  std::vector<float> d(size_t(X)*Y*Z);auto at=[&](int x,int y,int z)->size_t{return (size_t(z)*Y+y)*X+x;};auto P=[&](float x,float y,float z){return V3{lo.x+(x-1)*g,lo.y+(y-1)*g,lo.z+(z-1)*g};};
  constexpr int B=6;const float round_=B*.5f*g*1.7321f*1.3f+f.k*.12f;                        // 先六格一块地问：整块都离面远就不用一格格问
  for(int z=0;z<Z;z+=B)for(int y=0;y<Y;y+=B)for(int x=0;x<X;x+=B){V3 c=P(x+B*.5f-.5f,y+B*.5f-.5f,z+B*.5f-.5f);f.focus(c,B*g*.87f);const float v=f.plain(c);const int x1=std::min(X,x+B),y1=std::min(Y,y+B),z1=std::min(Z,z+B);const bool away=std::fabs(v)>round_+f.bump(c);
    for(int k=z;k<z1;k++)for(int j=y;j<y1;j++)for(int i=x;i<x1;i++)d[at(i,j,k)]=away?(v>0?g*3:-g*3):f(P(i,j,k));}
  f.few=f.all;std::vector<int> id(d.size(),-1);
  int bx=-1,by=-1,bz=-1;for(int z=0;z+1<Z;z++)for(int y=0;y+1<Y;y++)for(int x=0;x+1<X;x++){float v[8];int in=0;for(int i=0;i<8;i++){v[i]=d[at(x+(i&1),y+(i>>1&1),z+(i>>2))];in|=(v[i]<0)<<i;}if(!in||in==255)continue;V3 a{};int n=0;static const int E[12][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};for(auto &e:E){const int i=e[0],j=e[1];if((v[i]<0)==(v[j]<0))continue;const float t=v[i]/(v[i]-v[j]);V3 p{float(i&1),float(i>>1&1),float(i>>2)},q{float(j&1),float(j>>1&1),float(j>>2)};a=a+p+(q-p)*t;n++;}
    a=a*(1.f/n);V3 p=P(x+a.x,y+a.y,z+a.z);const float h=g*.6f;if(x/B!=bx||y/B!=by||z/B!=bz)bx=x/B,by=y/B,bz=z/B,f.focus(p,B*g*1.8f);V3 N=norm({f({p.x+h,p.y,p.z})-f({p.x-h,p.y,p.z}),f({p.x,p.y+h,p.z})-f({p.x,p.y-h,p.z}),f({p.x,p.y,p.z+h})-f({p.x,p.y,p.z-h})});float dent=0;f(p,&dent);id[at(x,y,z)]=int(m.points.size());m.points.push_back({p.x,p.y,p.z,N.x,N.y,N.z,std::clamp((c.pattern?.62f:.88f)+dent*3.2f,.05f,1.f)});}
  auto quad=[&](int a,int b,int c,int e,bool flip){if(a<0||b<0||c<0||e<0)return;if(flip)std::swap(b,e);for(int i:{a,b,c,c,e,a})m.index.push_back(uint32_t(i));};
  for(int z=1;z+1<Z;z++)for(int y=1;y+1<Y;y++)for(int x=1;x+1<X;x++){const bool a=d[at(x,y,z)]<0;if(a!=(d[at(x+1,y,z)]<0))quad(id[at(x,y-1,z-1)],id[at(x,y,z-1)],id[at(x,y,z)],id[at(x,y-1,z)],!a);if(a!=(d[at(x,y+1,z)]<0))quad(id[at(x-1,y,z-1)],id[at(x-1,y,z)],id[at(x,y,z)],id[at(x,y,z-1)],!a);if(a!=(d[at(x,y,z+1)]<0))quad(id[at(x-1,y-1,z)],id[at(x,y-1,z)],id[at(x,y,z)],id[at(x-1,y,z)],!a);}
  return m;
}
}
