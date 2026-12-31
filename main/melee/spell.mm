#include <Accelerate/Accelerate.h>
#include <compression.h>
#include <cmath>
#include <map>
#include <mutex>
#include "spell.h"
using namespace std;
namespace spell{
namespace{
constexpr int S=1500;                                        // 乱流表的边长
constexpr float WIDE=1760,TALL=900,K=2;                      // 贴图窗口多大（世界像素），图是它的两倍
struct Rand{uint64_t s;explicit Rand(uint64_t a,uint64_t b=0){s=a*0x9e3779b97f4a7c15ull^(b+1)*0xd1b54a32d192ed03ull;}uint64_t next(){uint64_t z=(s+=0x9e3779b97f4a7c15ull);z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;return z^(z>>31);}
 float unit(){return ((next()>>40)+.5f)*0x1p-24f;}double real(double a,double b){return a+(b-a)*((next()>>11)*0x1p-53);}};
// ———— 乱流表 ————
// 一个方向上抹匀：窗宽 r 的滑动平均走三遍，和高斯差不出来；r 很小的直接照高斯加权。两头接上
typedef vector<float,Pages<float>> Row;
void smooth(Row&v,double sigma,bool down){
 Row o(v.size());auto P=v.data();auto Q=o.data();
 if(sigma<4){int r=int(4*sigma+.5);vector<float> w(2*r+1);float s=0;for(int i=-r;i<=r;i++)s+=w[i+r]=exp(-.5*i*i/sigma/sigma);for(auto&q:w)q/=s;
  dispatch_apply(S,DISPATCH_APPLY_AUTO,^(size_t y){float*q=Q+y*S;for(int i=-r;i<=r;i++){const float k=w[i+r];if(down){const float*p=P+(y+i+S)%S*S;for(int x=0;x<S;x++)q[x]+=k*p[x];}else{const float*p=P+y*S;for(int x=0;x<S;x++)q[x]+=k*p[(x+i+S)%S];}}});v.swap(o);return;}
 const int r=min((S-1)/2,int(nearbyint((sqrt(4*sigma*sigma+1)-1)/2)));
 for(int pass=0;pass<3;pass++){
  const float*p=pass%2?Q:P;float*q=pass%2?P:Q;constexpr int BAND=50;
  if(!down)dispatch_apply(S,DISPATCH_APPLY_AUTO,^(size_t y){const float*a=p+y*S;float*b=q+y*S;double s=0;for(int i=-r;i<=r;i++)s+=a[(i+S)%S];for(int x=0;x<S;x++){b[x]=s/(2*r+1);s+=a[(x+r+1)%S]-a[(x-r+S)%S];}});
  else dispatch_apply(S/BAND,DISPATCH_APPLY_AUTO,^(size_t c){double s[BAND]={};const size_t x0=c*BAND;for(int i=-r;i<=r;i++)for(int x=0;x<BAND;x++)s[x]+=p[(i+S)%S*S+x0+x];for(int y=0;y<S;y++){const float*in=p+size_t(y+r+1)%S*S+x0,*out=p+size_t(y-r+S)%S*S+x0;for(int x=0;x<BAND;x++){q[y*S+x0+x]=s[x]/(2*r+1);s[x]+=in[x]-out[x];}}});}
 v.swap(o);}
Grain grow(int seed,double sy,double sx){
 Row v(S*S);Rand r(seed,7);for(auto&q:v)q=r.unit();smooth(v,sy,true);smooth(v,sx,false);
 float lo,hi;vDSP_minv(v.data(),1,&lo,v.size());vDSP_maxv(v.data(),1,&hi,v.size());constexpr int N=1<<16;vector<uint32_t> n(N);const float k=(N-1)/max(hi-lo,1e-20f);Grain b(v.size());for(size_t i=0;i<v.size();i++)n[b[i]=uint16_t((v[i]-lo)*k)]++;      // 按名次铺匀
 vector<uint16_t> rank(N);double s=0;for(int i=0;i<N;i++)rank[i]=uint16_t((s+n[i]*.5)/v.size()*65535),s+=n[i];for(auto&q:b)q=rank[q];return b;}
// 一场奥义要反复用的乱流表由它那本编排拿着，编排放掉就一起还
struct Shelf{mutex g;map<const void*,shared_ptr<const void>> held;void keep(shared_ptr<const void> p){lock_guard<mutex> l(g);held.emplace(p.get(),p);}};
thread_local Shelf*shelf=nullptr;
template<class T>shared_ptr<const T> kept(map<array<int,3>,weak_ptr<const T>>&m,mutex&g,array<int,3> k,T(^make)()){      // 几条线同时要同一张，只算一遍；没人用了就还掉
 static map<const void*,map<array<int,3>,shared_ptr<mutex>>> gates;static mutex door;shared_ptr<mutex> one;{lock_guard<mutex> l(door);auto&q=gates[&m][k];if(!q)q=make_shared<mutex>();one=q;}lock_guard<mutex> l(*one);
 {lock_guard<mutex> h(g);if(auto p=m[k].lock()){if(shelf)shelf->keep(p);return p;}}auto p=make_shared<const T>(make());if(shelf)shelf->keep(p);lock_guard<mutex> h(g);m[k]=p;return p;}
// 无散的乱流：乱流表的坡度转九十度，平均长度是 1。坡很缓，隔一格存一个就够
typedef vector<_Float16,Pages<_Float16>> Half;struct Swirl{Half x,y;};
constexpr int H=S/2;
shared_ptr<const Swirl> swirl(int seed,int s){
 static map<array<int,3>,weak_ptr<const Swirl>> m;static mutex g;return kept<Swirl>(m,g,{seed,s,0},^{Shelf*was=shelf;shelf=nullptr;auto n=noise(seed,s,s);shelf=was;auto&v=*n;Swirl w{Half(H*H),Half(H*H)};Row a(H*H),b(H*H);double sum=0;
  for(int j=0;j<H;j++)for(int i=0;i<H;i++){const int y=j*2,x=i*2;const float gx=(float(v[y*S+(x+2)%S])-v[y*S+(x+S-2)%S]),gy=(float(v[(y+2)%S*S+x])-v[(y+S-2)%S*S+x]);a[j*H+i]=gy;b[j*H+i]=-gx;sum+=hypot(gx,gy);}
  const float k=H*H/sum;for(int i=0;i<H*H;i++)w.x[i]=a[i]*k,w.y[i]=b[i]*k;return w;});}
int fold(float v){int i=int(v)%S;return i<0?i+S:i;}
struct Curl{shared_ptr<const Swirl> w;float drift;           // spark.curl：t 越大花纹越往上走
 Curl(int seed,int s,float drift=0):w(swirl(seed,s)),drift(drift){}
 void operator()(float x,float y,float t,float&u,float&v)const{const int i=((fold(x)+700)%S)/2,j=((fold(y+t*2)+300)%S)/2;u=w->x[j*H+i];v=w->y[j*H+i];}};
// ———— 一批数 ————
struct Heap{vector<Row> free;Row take(size_t n){Row r;if(!free.empty()){r=std::move(free.back());free.pop_back();}r.resize(n);return r;}void give(Row&&r){if(r.capacity())free.push_back(std::move(r));}};
void normals(float*o,int n,Rand&r){
 constexpr int B=512;float a[B],b[B],s[B],c[B];
 for(int i=0;i<n;i+=2*B){const int m=min(B,(n-i+1)/2);for(int j=0;j<m;j++)a[j]=r.unit(),b[j]=r.unit()*float(2*M_PI);vvlogf(a,a,&m);for(int j=0;j<m;j++)a[j]=sqrtf(-2*a[j]);vvsincosf(s,c,b,&m);for(int j=0;j<m;j++){o[i+j]=a[j]*c[j];if(i+m+j<n)o[i+m+j]=a[j]*s[j];}}}
void units(float*o,int n,Rand&r){for(int i=0;i<n;i++)o[i]=r.unit();}
float normal(Rand&r){return sqrtf(-2*logf(r.unit()))*cosf(r.unit()*float(2*M_PI));}
float gammas(float a,Rand&r){                                // Marsaglia–Tsang
 if(a<1)return gammas(a+1,r)*powf(r.unit(),1/a);const float d=a-1/3.f,c=1/sqrtf(9*d);for(;;){const float x=normal(r),v=1+c*x;if(v<=0)continue;const float w=v*v*v;if(logf(r.unit())<.5f*x*x+d-d*w+d*logf(w))return d*w;}}
// ———— 光点 ————
// 一张收光点的纸：坐标是世界像素，存成贴图像素；出了窗口、暗得看不见的不要
struct Paper{Dots d;
 void put(float x,float y,float r,float g,float b,float e){const float X=(WIDE/2+x)*K,Y=(TALL-167-y)*K;if(!(X>=0&&Y>=0&&X<WIDE*K-1&&Y<TALL*K-1&&e>1e-4f))return;const float m=max(max(1.f,r),max(g,b)),l=max(0.f,min(2047.f,(log2f(e*m)+14)*(2047/20.f)+.5f)),k=127/m;auto of=[&](float c){return uint32_t(max(0.f,c)*k+.5f);};d.push_back({uint16_t(X*16),uint16_t(Y*16),of(r)|of(g)<<7|of(b)<<14|uint32_t(l)<<21});}};
struct Heat{float c[3];Heat(const float*rgb):c{rgb[0],rgb[1],rgb[2]}{}void operator()(float u,float*o)const{float w=max(0.f,min(1.f,1-u*4.5f));w*=sqrtf(w);static const float H[]={1,.97f,.9f};for(int i=0;i<3;i++)o[i]=c[i]*(1-w)+H[i]*w;}};      // spark.hot：刚出来白热，凉下去才是本色
void sparks(Paper&G,const float*q){                         // spark.sparks，参数按 Python 里的次序排
 const float x=q[0],y=q[1],k=q[2],*rgb=q+5,*speed=q+8,*aim=q+10,*life=q+12,grav=q[14],drag=q[15],turb=q[16],e=q[17],*born=q+18,spread=q[20],trail=q[21],floor=q[22],bias=q[24];const int seed=int(q[3]),n=int(q[4]),steps=int(q[23]);const bool heat=q[25]!=0;
 if(!(born[0]-1<=k&&k<born[1]+life[1]))return;Rand r(seed,11);vector<float> z(4*n);normals(z.data(),4*n,r);const Curl curl(seed%3+101,46);const Heat hot(rgb);const float rad=float(M_PI/180);
 for(int j=0;j<n;j++){
  const float b=born[0]+(born[1]-born[0])*r.unit(),l=(life[0]+(life[1]-life[0])*r.unit())*(.5f+.5f*r.unit()),fast=r.unit(),low=r.unit(),t=k-b;if(!(t>0&&t<l))continue;
  const float a=rad*(aim[0]+aim[1]*.5f*z[4*j]),v=speed[0]+(speed[1]-speed[0])*powf(fast,bias),x0=x+spread*z[4*j+1],y0=y+spread*z[4*j+2],deep=floor-95*low,s=1-t/l,w=expf(-.5f+.75f*z[4*j+3])*e*powf(s,1.4f)*min(t,1.f)*(.75f+.25f*sinf(t*2.1f+a*9));float c[3];if(heat)hot(t/l,c);else copy(rgb,rgb+3,c);
  const float ca=cosf(a)*v,sa=sinf(a)*v,back=trail/steps*min(1.f,t/2+.3f);
  for(int i=0;i<steps;i++){const float p=max(t-i*back,0.f),f=(1-expf(-drag*p))/drag;float X=x0+ca*f,Y=y0+sa*f-.5f*grav*p*p;if(turb){float u,o;curl(X,Y,p,u,o);const float m=turb*powf(min(p/14,1.f),1.3f);X+=u*m;Y+=o*m;}if(Y<deep)Y=deep+(deep-Y)*.22f*expf(-(deep-Y)/60);G.put(X,Y,c[0],c[1],c[2],w*(1-float(i)/steps)*1.6f/steps);}}}
void slash(Paper&G,const float*q){                          // spark.slash
 const float k=q[0],*A=q+1,*B=q+3,*C=q+5,wide=q[9],*rgb=q+10,e=q[13],hold=q[14],span=q[15],sag=q[16];const int seed=int(q[7]),n=int(q[8]);if(!(0<=k&&k<hold*3+span))return;
 Rand r(seed,12);vector<float> z(3*n);normals(z.data(),3*n,r);const Curl curl(seed%2+121,30);const float hi=min(1.f,(k+1)/span),s=max(0.f,k-span+1),push=30*powf(min(s/hold,3.f),1.3f),fade=expf(-s/hold*.7f);
 for(int j=0;j<n;j++){
  const float u=hi*sqrtf(r.unit()),v=1-u;float px=A[0]*v*v+2*B[0]*u*v+C[0]*u*u,py=A[1]*v*v+2*B[1]*u*v+C[1]*u*u,tx=2*v*(B[0]-A[0])+2*u*(C[0]-B[0]),ty=2*v*(B[1]-A[1])+2*u*(C[1]-B[1]);const float l=hypotf(tx,ty)+1e-6f;tx/=l;ty/=l;
  const float g=gammas(1.25f,r)*.30f,b=g*(r.unit()<.86f?-1:.25f)*sag*(hi<1?sqrtf(max(0.f,1-powf(u/hi,4))):1),out=b*wide*powf(max(0.f,sinf(float(M_PI)*min(1.f,u*.94f+.05f))),.8f);px-=ty*out;py+=tx*out;
  const float age=max(0.f,s/hold/1.9f-.55f*(1-u));if(push>0){float cx,cy;curl(px,py,k,cx,cy);const float m=r.unit(),f=1.2f*m*m,d=1.4f*r.unit();px+=(cx*f+.42f*z[3*j]+tx*d)*push;py+=(cy*f+.42f*z[3*j+1]+ty*d)*push;}
  float h=max(0.f,min(1.f,1-fabsf(b)*2.6f-s*.16f));h*=sqrtf(h);G.put(px,py,rgb[0]*(1-h)+h,rgb[1]*(1-h)+h,rgb[2]*(1-h)+h,expf(-.7f+.6f*z[3*j+2])*e*hi*expf(-2.6f*age)*(r.unit()<fade?1:.25f));}}
void shell(Paper&G,const float*q){                          // spark.shell
 const float x=q[0],y=q[1],k=q[2],*rgb=q+5,pace=q[8],life=q[9],flat=q[10],e=q[11],thick=q[12];const int seed=int(q[3]),n=int(q[4]);if(!(0<k&&k<life))return;
 Rand r(seed,13);vector<float> z(2*n);normals(z.data(),2*n,r);auto t=noise(seed&1,3,18);const uint16_t*row=t->data()+5*S;const Curl curl(103,46);float c[3];Heat(rgb).operator()(k/life,c);const float go=1-expf(-k/10),slow=pace*expf(-k/10)*.16f,dim=e*min(1.f,k/4)*powf(1-k/life,1.5f)*.22f;
 for(int j=0;j<n;j++){const float a=r.unit()*float(2*M_PI),d=row[int(a/float(2*M_PI)*1499)]/65535.f,lag=-logf(r.unit())*thick,m=r.unit(),w=expf(-.6f+.8f*z[2*j])*(.35f+d);float R=130+pace*10*go*(1-min(lag,.9f))*(.86f+.28f*d);R*=1+.13f*z[2*j+1]*min(1.f,k/10);const float ca=cosf(a),sa=sinf(a)*flat;
  for(int i=0;i<8;i++){const float p=R-(i+m)*slow,X=x+ca*p,Y=y+sa*p;float u,v;curl(X,Y,k,u,v);G.put(X+u*k*.9f,Y+v*k*.9f,c[0],c[1],c[2],w*dim*(R/420)*(1-i/8.f));}}}
enum Code{CONST,LINE,BLOB,UNIFORM,NORMAL,GAMMA,BETA,EXPONENTIAL,INTEGERS,ADD,SUB,MUL,DIV,POW,MOD,MIN,MAX,ATAN2,HYPOT,LT,LE,GT,GE,EQ,NE,AND,OR,NEG,ABS,SQRT,EXP,SIN,COS,LOG,FLOOR,TRUNC,SIGN,NOT,WHERE,PICK,ROW,CURLX,CURLY,TABLE,INTERP,OUT,SPARKS,SLASH,SHELL};      // 和 tools/trace.py 的 OPS 一个次序
}
shared_ptr<const Grain> noise(int seed,double sy,double sx){static map<array<int,3>,weak_ptr<const Grain>> m;static mutex g;return kept<Grain>(m,g,{seed,int(sy*100+.5),int(sx*100+.5)},^{return grow(seed,sy,sx);});}
struct Book{mutable Shelf shelf;NSData*d;const uint8_t*body;NSDictionary*head;Rule rule;vector<Pic> pics;struct Lump{int n;double lo,hi;long at,z,raw;};vector<Lump> lumps;vector<array<long,3>> swarms;struct Shot{array<long,3> lens;vector<array<long,3>> frame;}shot[2][2];array<double,13> base[2]{};      // 表是在哪种站距下录的，左右各一份

 vector<uint8_t> read(long at,long z,long raw)const{vector<uint8_t> o(raw);compression_decode_buffer(o.data(),raw,body+at,z,nullptr,COMPRESSION_ZLIB);return o;}
 Row lump(int i)const{auto&l=lumps[i];auto b=read(l.at,l.z,l.raw);auto p=(const uint16_t*)b.data();Row r(l.n);const float k=(l.hi-l.lo)/65535;for(int j=0;j<l.n;j++)r[j]=float(l.lo)+p[j]*k;return r;}};
namespace{
// 一格拆开：说明、骨架、数（已经换到眼下的站距）
struct Page{string note;vector<int32_t> code;vector<double> num;};
Page turn(const Book&b,int side,const array<long,3>&at,const Tune&t){
 auto raw=b.read(at[0],at[1],at[2]);auto h=(const uint32_t*)raw.data();const size_t words=h[1]/4;Page p;p.note.assign((const char*)raw.data()+8,h[0]);const uint8_t*z=raw.data()+8+h[0];vector<uint32_t> w(words);for(size_t i=0;i<words;i++)w[i]=z[i]|z[words+i]<<8|z[2*words+i]<<16|uint32_t(z[3*words+i])<<24;
 const uint32_t ni=w[0],nv=w[1],ns=w[2];const uint32_t*q=w.data()+3+2*ns;p.code.assign(q,q+ni);q+=ni;auto f=(const float*)q;p.num.assign(f,f+nv);q+=nv;double d[13]={t.gap,t.sky,t.at};copy(t.limb.begin(),t.limb.end(),d+3);for(int i=0;i<13;i++)d[i]-=b.base[side][i];
 for(uint32_t s=0;s<ns;s++){const uint32_t which=w[3+2*s],n=w[4+2*s];auto k=(const float*)(q+n);for(uint32_t i=0;i<n;i++)p.num[q[i]]+=k[i]*d[which];q+=2*n;}return p;}
NSDictionary*tell(Page&p){                                   // 说明里的数写成 null，按先后填回去
 string s;size_t n=0;bool in=false;for(size_t i=0;i<p.note.size();i++){const char c=p.note[i];if(in){s+=c;if(c=='\\')s+=p.note[++i];else if(c=='"')in=false;}else if(c=='n'){char b[32];snprintf(b,sizeof b,"%.9g",p.num[n++]);s+=b;i+=3;}else{s+=c;in=c=='"';}}
 return [NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:s.data() length:s.size()] options:0 error:nil];}
size_t blanks(const string&s){size_t n=0;bool in=false;for(size_t i=0;i<s.size();i++){const char c=s[i];if(in){if(c=='\\')i++;else if(c=='"')in=false;}else if(c=='n')n++,i+=3;else in=c=='"';}return n;}
const array<long,3>&seek(const Book&b,int side,bool last,int k){return b.shot[side][last].frame[k];}
// 照带子重算：一步一步把整批数算出来，用完就还
struct Tape{
 struct Arg{int ref=-1;float c=0;const double*few=nullptr;int n=0,lump=-1;};struct Step{int op;vector<Arg> a;};struct Val{Row v;};
 const Book&b;vector<Step> steps;vector<int> dies;map<int,Paper>&out;Heap heap;
 Tape(const Book&b,const int32_t*&i,const double*&f,map<int,Paper>&out):b(b),out(out){
  const int n=*i++;steps.resize(n);dies.assign(n,-1);for(int s=0;s<n;s++){auto&q=steps[s];q.op=*i++;q.a.resize(*i++);for(auto&a:q.a){const int c=*i++;if(c>=0)a.ref=c,dies[c]=s;else if(c==-1)a.c=float(*f++);else if(c==-2)a.n=*i++,a.few=f,f+=a.n;else a.lump=*i++;}}}
 void run(){
  vector<Row> V(steps.size());
  for(size_t s=0;s<steps.size();s++){
   auto&q=steps[s];auto&A=q.a;auto&o=V[s];size_t n=0;for(auto&a:A)if(a.ref>=0)n=max(n,V[a.ref].size());if(q.op>=LINE&&q.op<=INTEGERS)n=size_t(nearbyint(A.back().c));
   auto at=[&](int i){return A[i].ref>=0?V[A[i].ref].data():nullptr;};auto make=[&](size_t m){o=heap.take(m);return o.data();};
   auto two=[&](auto f){const float*a=at(0),*b=at(1),x=A[0].c,y=A[1].c;float*r=make(n);if(a&&b)for(size_t i=0;i<n;i++)r[i]=f(a[i],b[i]);else if(a)for(size_t i=0;i<n;i++)r[i]=f(a[i],y);else for(size_t i=0;i<n;i++)r[i]=f(x,b[i]);};
   auto one=[&](auto f){const float*a=at(0);float*r=make(n);for(size_t i=0;i<n;i++)r[i]=f(a[i]);};auto whole=[&](void(*f)(float*,const float*,const int*)){const int m=int(n);f(make(n),at(0),&m);};
   auto dice=[&](int salt){return Rand(uint64_t(int64_t(A[0].c)),uint64_t(A[1].c)*31+salt);};auto each=[&](int i,size_t j){return A[i].ref>=0?V[A[i].ref][j]:A[i].c;};
   auto list=[&](const Arg&a){if(a.lump>=0)return b.lump(a.lump);return Row(a.few,a.few+a.n);};
   switch(q.op){
    case LINE:{float*r=make(n);const double a=A[0].c,d=A[1].c;for(size_t i=0;i<n;i++)r[i]=float(a+d*i);break;}
    case BLOB:o=list(A[0]);break;
    case UNIFORM:{auto r=dice(1);float*w=make(n);units(w,int(n),r);for(size_t i=0;i<n;i++){const float a=each(2,i),c=each(3,i);w[i]=a+(c-a)*w[i];}break;}
    case NORMAL:{auto r=dice(2);float*w=make(n);normals(w,int(n),r);for(size_t i=0;i<n;i++)w[i]=each(2,i)+each(3,i)*w[i];break;}
    case GAMMA:{auto r=dice(3);float*w=make(n);for(size_t i=0;i<n;i++)w[i]=gammas(each(2,i),r)*each(3,i);break;}
    case BETA:{auto r=dice(4);float*w=make(n);for(size_t i=0;i<n;i++){const float a=gammas(each(2,i),r),c=gammas(each(3,i),r);w[i]=a/(a+c);}break;}
    case EXPONENTIAL:{auto r=dice(5);float*w=make(n);for(size_t i=0;i<n;i++)w[i]=-logf(r.unit())*each(2,i);break;}
    case INTEGERS:{auto r=dice(6);float*w=make(n);for(size_t i=0;i<n;i++){const float a=each(2,i),c=each(3,i);w[i]=min(c-1,floorf(a+(c-a)*r.unit()));}break;}
    case ADD:two([](float a,float b){return a+b;});break;case SUB:two([](float a,float b){return a-b;});break;case MUL:two([](float a,float b){return a*b;});break;case DIV:two([](float a,float b){return a/b;});break;
    case POW:if(A[1].ref>=0)two([](float a,float b){return powf(a,b);});else if(A[1].c==2)one([](float a){return a*a;});else if(A[1].c==1.5f)one([](float a){return a*sqrtf(a);});else if(A[1].c==3)one([](float a){return a*a*a;});else two([](float a,float b){return powf(a,b);});break;
    case MOD:two([](float a,float b){return a-b*floorf(a/b);});break;case MIN:two([](float a,float b){return a<b?a:b;});break;case MAX:two([](float a,float b){return a>b?a:b;});break;case ATAN2:two([](float a,float b){return atan2f(a,b);});break;case HYPOT:two([](float a,float b){return sqrtf(a*a+b*b);});break;
    case LT:two([](float a,float b){return float(a<b);});break;case LE:two([](float a,float b){return float(a<=b);});break;case GT:two([](float a,float b){return float(a>b);});break;case GE:two([](float a,float b){return float(a>=b);});break;case EQ:two([](float a,float b){return float(a==b);});break;case NE:two([](float a,float b){return float(a!=b);});break;
    case AND:two([](float a,float b){return float(a!=0&&b!=0);});break;case OR:two([](float a,float b){return float(a!=0||b!=0);});break;
    case NEG:one([](float a){return -a;});break;case ABS:one([](float a){return fabsf(a);});break;case SQRT:one([](float a){return sqrtf(a);});break;case FLOOR:one([](float a){return floorf(a);});break;case TRUNC:one([](float a){return truncf(a);});break;case SIGN:one([](float a){return float((a>0)-(a<0));});break;case NOT:one([](float a){return float(a==0);});break;
    case EXP:whole(vvexpf);break;case SIN:whole(vvsinf);break;case COS:whole(vvcosf);break;case LOG:whole(vvlogf);break;
    case WHERE:{float*r=make(n);for(size_t i=0;i<n;i++)r[i]=each(0,i)!=0?each(1,i):each(2,i);break;}
    case PICK:{float*r=make(n);size_t m=0;for(size_t i=0;i<n;i++)if(each(1,i)!=0)r[m++]=each(0,i);o.resize(m);break;}
    case ROW:{const Row t=list(A[1]);const float*a=at(0);float*r=make(n);const int m=int(t.size());for(size_t i=0;i<n;i++){const int j=int(a[i]);r[i]=t[min(m-1,max(0,j<0?j+m:j))];}break;}
    case CURLX:case CURLY:{const Curl c(int(A[2].c),int(A[3].c));float*r=make(n);const bool up=q.op==CURLY;for(size_t i=0;i<n;i++){float u,v;c(each(0,i),each(1,i),0,u,v);r[i]=up?v:u;}break;}
    case TABLE:{auto t=noise(int(A[0].c)&1,A[1].c,A[2].c);const float*a=at(3),*c=at(4);float*r=make(n);for(size_t i=0;i<n;i++)r[i]=(*t)[size_t(fold(a[i]))*S+fold(c[i])]/65535.f;break;}
    case INTERP:{const Row t=list(A[1]);const int m=int(t.size()/2);const float*a=at(0),*x=t.data(),*y=x+m;float*r=make(n);for(size_t i=0;i<n;i++){const int j=int(upper_bound(x,x+m,a[i])-x);r[i]=j<=0?y[0]:j>=m?y[m-1]:y[j-1]+(y[j]-y[j-1])*(a[i]-x[j-1])/max(1e-12f,x[j]-x[j-1]);}break;}
    case OUT:{auto&P=out[int(A[0].c)];for(size_t i=0;i<n;i++)P.put(each(1,i),each(2,i),each(3,i),each(4,i),each(5,i),each(6,i));break;}
    case SPARKS:case SLASH:case SHELL:{Row v;for(size_t i=1;i<A.size();i++)v.push_back(A[i].c);auto&P=out[int(A[0].c)];(q.op==SPARKS?sparks:q.op==SLASH?slash:shell)(P,v.data());break;}
   }
   for(auto&a:A)if(a.ref>=0&&dies[a.ref]==int(s)&&V[a.ref].capacity()){heap.give(std::move(V[a.ref]));V[a.ref]=Row();}}}
};
}
const Rule&rule(const Book&b){return b.rule;}
const vector<Pic>&pics(const Book&b){return b.pics;}
NSDictionary*lens(const Book&b,int side,bool last,const Tune&t){auto p=turn(b,side,b.shot[side][last].lens,t);return tell(p);}
NSDictionary*note(const Book&b,int side,bool last,int k,const Tune&t){auto p=turn(b,side,seek(b,side,last,k),t);return tell(p);}
vector<int> uses(const Book&b,int side,bool last,int k){
 auto p=turn(b,side,seek(b,side,last,k),{});vector<int> r;const int32_t*i=p.code.data();int n=*i++;while(n--){for(int j:{3,4})if(i[j]>=0)r.push_back(i[j]);const int f=i[5];i+=6+(f>>5&1);i+=1+*i;}return r;}
Sheet paint(const Book&B,int side,bool last,int k,const Tune&t){
 auto p=turn(B,side,seek(B,side,last,k),t);const int32_t*i=p.code.data();const double*f=p.num.data()+blanks(p.note);Sheet s;vector<int> from;int n=*i++;
 while(n--){
  Op o{};o.layer=i[0];o.kind=i[1];const int buffer=i[2];o.tex=i[3];o.tex2=i[4];const int has=i[5];i+=6;const int np=has>>5&1?*i++:0;fill(o.tint,o.tint+4,1);o.uv[2]=o.uv[3]=1;auto take=[&](int bit,float*to,int m){if(has>>bit&1)for(int j=0;j<m;j++)to[j]=float(*f++);};
  take(0,o.c,2);take(1,o.a,2);take(2,o.b,2);take(3,o.uv,4);take(4,o.tint,4);take(5,o.p,np);bool shy=false;if(has>>6&1){shy=fabs(f[0])<f[1];f+=2;}
  if(const int m=*i++){o.first=uint32_t(s.tri.size());o.count=m;for(int j=0;j<m;j++){Tri q{float(f[j]),float(f[m+j]),{}};memcpy(q.c,i+j,4);s.tri.push_back(q);}i+=m;f+=2*m;}
  const bool many=o.kind==SWARM;if(many){auto b=B.read(B.swarms[buffer][0],B.swarms[buffer][1],B.swarms[buffer][2]);const size_t m=b.size()/sizeof(Mote);o.first=uint32_t(s.mote.size());o.count=uint32_t(m);s.mote.resize(o.first+m);auto q=(uint8_t*)&s.mote[o.first];for(size_t j=0;j<m;j++)for(size_t z=0;z<sizeof(Mote);z++)q[j*sizeof(Mote)+z]=b[z*m+j];}
  if(!shy)s.op.push_back(o),from.push_back(many?-1:buffer);}
 map<int,Paper> out;shelf=&B.shelf;Tape tape(B,i,f,out);tape.run();shelf=nullptr;map<int,array<uint32_t,2>> where;for(auto&[j,q]:out){where[j]={uint32_t(s.dot.size()),uint32_t(q.d.size())};if(s.dot.empty())s.dot=std::move(q.d);else s.dot.insert(s.dot.end(),q.d.begin(),q.d.end());Dots().swap(q.d);}
 for(size_t j=0;j<s.op.size();j++)if(from[j]>=0){auto w=where.find(from[j]);if(w!=where.end())s.op[j].first=w->second[0],s.op[j].count=w->second[1];}return s;}
shared_ptr<const Book> open(NSString*root,const string&who,string*why){
 NSString*path=[root stringByAppendingFormat:@"/melee/spell/%s.spell",who.c_str()];NSData*d=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];auto bad=[&](const char*s){if(why)*why=string(s)+path.UTF8String;return nullptr;};if(d.length<4)return bad("没有奥义的编排：");
 auto B=make_shared<Book>();auto&b=*B;b.d=d;const uint32_t n=*(const uint32_t*)d.bytes;b.body=(const uint8_t*)d.bytes+4+n;NSDictionary*h=b.head=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytesNoCopy:(void*)((const uint8_t*)d.bytes+4) length:n freeWhenDone:NO] options:0 error:nil];if(!h)return bad("奥义的编排读不出来：");
 auto num=[&](NSString*k,double z=0){id v=h[k];return v&&v!=NSNull.null?[v doubleValue]:z;};auto&r=b.rule;r.land=num(@"LAND");r.room=num(@"ROOM");r.reach=num(@"REACH",20);r.end=num(@"END");r.stop=num(@"STOP");r.calm=num(@"CALM");r.kneel=num(@"KNEEL");r.cut=num(@"CUT");r.roam=h[@"ROAM"]!=nil;r.limbs=who=="angelo";
 if([h[@"MEET"] isKindOfClass:NSArray.class])for(id v in h[@"MEET"])r.meet.push_back([v intValue]);else r.meet.push_back(int(num(@"MEET")));
 for(NSDictionary*q in h[@"pics"]){Pic p;p.w=[q[@"w"] intValue];p.h=[q[@"h"] intValue];if(NSString*f=q[@"file"])p.kind=Pic::FILE,p.name=f.UTF8String;else if(NSString*f=q[@"body"]){p.kind=Pic::BODY;p.name=f.UTF8String;p.n=[q[@"n"] intValue];p.own=[q[@"own"] boolValue];for(int i=0;i<4;i++)p.box[i]=[q[@"box"][i] intValue];}
  else if(NSArray*a=q[@"noise"]){p.kind=Pic::NOISE;for(NSArray*v in a)p.noise.push_back({[v[0] doubleValue],[v[1] doubleValue],[v[2] doubleValue]});}else if(q[@"rays"])p.kind=Pic::RAYS,p.n=[q[@"rays"] intValue];else if(q[@"rise"])p.kind=Pic::RISE;else p.kind=Pic::EACH,p.name=[q[@"each"] UTF8String],p.n=[q[@"side"] intValue];b.pics.push_back(std::move(p));}
 auto at=[](NSArray*v){return array<long,3>{[v[0] longValue],[v[1] longValue],[v[2] longValue]};};for(NSDictionary*q in h[@"blobs"]){auto a=at(q[@"at"]);b.lumps.push_back({[q[@"n"] intValue],[q[@"lo"] doubleValue],[q[@"hi"] doubleValue],a[0],a[1],a[2]});}
 for(NSArray*q in h[@"swarms"])b.swarms.push_back(at(q));
 for(int s=0;s<2;s++){int i=0;for(NSNumber*v in h[@"base"][s])b.base[s][i++]=v.doubleValue;}
 for(int s=0;s<2;s++)for(int l=0;l<2;l++){NSDictionary*q=h[@"shots"][s][l];auto&o=b.shot[s][l];o.lens=at(q[@"lens"]);for(NSArray*v in q[@"frames"])o.frame.push_back(at(v));}return B;}
}
