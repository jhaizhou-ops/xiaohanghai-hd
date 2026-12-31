// 二维码，自己编、自己认，不靠哪家系统：晒船图上的码五个平台都要能出、能收。只做晒船用得着的：纠错 M 级，字母数字；认的时候数字、字母数字、按字节三种段都认，所以苹果出的也收得了
// 认的是一张存下来的图，不是相机拍的：正着、可以缩小、可以压糊，不管歪斜
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace qr {
inline constexpr int8_t Check[41]={0,10,16,26,18,24,16,18,22,22,26,30,22,22,24,24,28,28,26,26,26,26,28,28,28,28,28,28,28,28,28,28,28,28,28,28,28,28,28,28,28},      // M 级，每块几个校验字
 Blocks[41]={0,1,1,1,2,2,4,4,4,5,5,5,8,9,9,10,10,11,13,14,16,17,17,18,20,21,23,25,26,28,29,31,33,35,37,38,40,43,45,47,49};                                     // 分几块
inline constexpr char Alnum[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
inline int bitsOf(int v){int r=(16*v+128)*v+64;if(v>1){const int a=v/7+2;r-=(25*a-10)*a-55;if(v>6)r-=36;}return r;}      // 除去定位图案还剩多少格
inline std::vector<int> ties(int v){std::vector<int> o;if(v<2)return o;const int n=v/7+2,step=v==32?26:(v*4+n*2+1)/(2*n-2)*2;for(int i=0,p=4*v+10;i<n-1;i++,p-=step)o.insert(o.begin(),p);o.insert(o.begin(),6);return o;}
struct Field{uint8_t e[512],l[256];Field(){int x=1;for(int i=0;i<255;i++){e[i]=uint8_t(x);l[x]=uint8_t(i);x<<=1;if(x&256)x^=0x11d;}for(int i=255;i<512;i++)e[i]=e[i-255];l[0]=0;}uint8_t mul(int a,int b)const{return a&&b?e[l[a]+l[b]]:0;}uint8_t inv(int a)const{return e[255-l[a]];}};
inline const Field &gf(){static const Field f;return f;}
struct Grid{int n=0;std::vector<uint8_t> on,set;      // set：这一格归定位图案，不装字
  explicit Grid(int v=0):n(v?4*v+17:0),on(size_t(n)*n),set(size_t(n)*n){}
  uint8_t &at(int x,int y){return on[size_t(y)*n+x];}uint8_t at(int x,int y)const{return on[size_t(y)*n+x];}bool taken(int x,int y)const{return set[size_t(y)*n+x];}
  void put(int x,int y,bool b){if(x<0||y<0||x>=n||y>=n)return;at(x,y)=b;set[size_t(y)*n+x]=1;}};
inline bool veil(int m,int x,int y){switch(m){case 0:return (x+y)%2==0;case 1:return y%2==0;case 2:return x%3==0;case 3:return (x+y)%3==0;case 4:return (x/3+y/2)%2==0;case 5:return x*y%2+x*y%3==0;case 6:return (x*y%2+x*y%3)%2==0;default:return ((x+y)%2+x*y%3)%2==0;}}
inline int formOf(int mask){int d=mask,r=d;for(int i=0;i<10;i++)r=(r<<1)^((r>>9)*0x537);return (d<<10|r)^0x5412;}      // M 级的级别号正好是 0
inline void formAt(int n,int i,int at[4]){      // 第 i 位写在哪两格
  at[0]=i<8?8:i==8?7:14-i;at[1]=i<6?i:i<8?i+1:8;at[2]=i<8?n-1-i:8;at[3]=i<8?8:n-15+i;}
inline Grid frame(int v){      // 定位、对齐、计数、版本号这几样，和写什么没关系
  Grid g(v);const int n=g.n;for(int i=0;i<n;i++)g.put(6,i,i%2==0),g.put(i,6,i%2==0);
  for(auto c:{std::pair<int,int>{3,3},{n-4,3},{3,n-4}})for(int y=-4;y<5;y++)for(int x=-4;x<5;x++){const int d=std::max(std::abs(x),std::abs(y));g.put(c.first+x,c.second+y,d!=2&&d!=4);}
  const auto t=ties(v);const int k=int(t.size());for(int i=0;i<k;i++)for(int j=0;j<k;j++)if(!((i==0&&j==0)||(i==0&&j==k-1)||(i==k-1&&j==0)))for(int y=-2;y<3;y++)for(int x=-2;x<3;x++)g.put(t[i]+x,t[j]+y,std::max(std::abs(x),std::abs(y))!=1);
  for(int i=0;i<15;i++){int a[4];formAt(n,i,a);g.put(a[0],a[1],0);g.put(a[2],a[3],0);}g.put(8,n-8,1);
  if(v>6){int r=v;for(int i=0;i<12;i++)r=(r<<1)^((r>>11)*0x1f25);const long b=long(v)<<12|r;for(int i=0;i<18;i++){const bool q=b>>i&1;const int x=n-11+i%3,y=i/3;g.put(x,y,q);g.put(y,x,q);}}
  return g;
}
template<class F> void walk(const Grid &g,F f){bool up=true;for(int r=g.n-1;r>0;r-=2){if(r==6)r=5;for(int i=0;i<g.n;i++){const int y=up?g.n-1-i:i;for(int x:{r,r-1})if(!g.taken(x,y))f(x,y);}up=!up;}}      // 装字的次序：两列两列，蛇行
inline std::vector<uint8_t> guard(int n){std::vector<uint8_t> p(size_t(n),0);p[n-1]=1;int root=1;for(int i=0;i<n;i++){for(int j=0;j<n;j++){p[j]=gf().mul(p[j],root);if(j+1<n)p[j]^=p[j+1];}root=gf().mul(root,2);}return p;}
// ---------- 编 ----------
inline Grid write(const std::string &s){
  int v=1;const size_t len=11*(s.size()/2)+6*(s.size()%2);auto room=[](int v){return bitsOf(v)/8-Check[v]*Blocks[v];};auto count=[](int v){return v<10?9:v<27?11:13;};while(v<=40&&4+count(v)+len>size_t(room(v))*8)v++;if(v>40)return Grid();
  std::vector<bool> b;auto put=[&](unsigned x,int n){while(n--)b.push_back(x>>n&1);};put(2,4);put(unsigned(s.size()),count(v));for(size_t i=0;i<s.size();i+=2){const char *p=strchr(Alnum,s[i]);const char *q=i+1<s.size()?strchr(Alnum,s[i+1]):nullptr;if(!p||(i+1<s.size()&&!q))return Grid();if(q)put(unsigned(p-Alnum)*45+unsigned(q-Alnum),11);else put(unsigned(p-Alnum),6);}
  const int R=room(v);for(int i=0;i<4&&int(b.size())<R*8;i++)b.push_back(0);while(b.size()%8)b.push_back(0);std::vector<uint8_t> d;for(size_t i=0;i<b.size();i+=8){int x=0;for(int k=0;k<8;k++)x=x*2+b[i+k];d.push_back(uint8_t(x));}for(int k=0;int(d.size())<R;k++)d.push_back(k%2?0x11:0xec);
  const int B=Blocks[v],C=Check[v],all=bitsOf(v)/8,small=B-all%B,shortOne=all/B-C;const auto g=guard(C);std::vector<std::vector<uint8_t>> D,E;size_t at=0;
  for(int i=0;i<B;i++){const int n=shortOne+(i>=small);std::vector<uint8_t> q(d.begin()+long(at),d.begin()+long(at)+n),e(size_t(C),0);at+=size_t(n);for(auto x:q){const int f=x^e[0];e.erase(e.begin());e.push_back(0);for(int k=0;k<C;k++)e[k]^=gf().mul(g[k],f);}D.push_back(q);E.push_back(e);}
  std::vector<uint8_t> o;for(int i=0;i<=shortOne;i++)for(auto &q:D)if(i<int(q.size()))o.push_back(q[i]);for(int i=0;i<C;i++)for(auto &e:E)o.push_back(e[i]);
  Grid best;long long least=1LL<<60;      // 不能用 long：Windows 上只有 32 位，移过了头是垃圾数，碰巧比谁都小就交回一张空表，图上那块码是白的
  for(int m=0;m<8;m++){Grid q=frame(v);size_t k=0;walk(q,[&](int x,int y){const bool bit=k<o.size()*8&&(o[k/8]>>(7-k%8)&1);k++;q.at(x,y)=bit^veil(m,x,y);});const int f=formOf(m);for(int i=0;i<15;i++){int a[4];formAt(q.n,i,a);q.at(a[0],a[1])=q.at(a[2],a[3])=f>>i&1;}
    long long bad=0;int dark=0;for(int t=0;t<2;t++)for(int y=0;y<q.n;y++){int run=0,last=-1;for(int x=0;x<q.n;x++){const int c=t?q.at(y,x):q.at(x,y);if(!t)dark+=c;if(c==last){if(++run==5)bad+=3;else if(run>5)bad++;}else last=c,run=1;}}      // 四条罚分里最要紧的三条：长条、方块、黑白不匀
    for(int y=0;y+1<q.n;y++)for(int x=0;x+1<q.n;x++)if(q.at(x,y)==q.at(x+1,y)&&q.at(x,y)==q.at(x,y+1)&&q.at(x,y)==q.at(x+1,y+1))bad+=3;bad+=10*(std::abs(dark*20-q.n*q.n*10)/(q.n*q.n));if(bad<least)least=bad,best=q;}
  return best;
}
// ---------- 认 ----------
inline bool mend(std::vector<uint8_t> &w,int C){      // 一块里改错，最多改 C/2 个字
  const auto &F=gf();const int N=int(w.size());std::vector<int> S(size_t(C),0);bool ok=true;for(int i=0;i<C;i++){int s=0;for(auto x:w)s=F.mul(s,F.e[i])^x;S[i]=s;ok&=!s;}if(ok)return true;
  std::vector<int> L(size_t(C)+1,0),P=L;L[0]=P[0]=1;int deg=0,m=1,b=1;for(int i=0;i<C;i++){int d=S[i];for(int k=1;k<=deg;k++)d^=F.mul(L[k],S[i-k]);if(!d){m++;continue;}auto T=L;const int q=F.mul(d,F.inv(b));for(int k=0;k+m<=C;k++)L[k+m]^=F.mul(q,P[k]);if(2*deg<=i)deg=i+1-deg,P=T,b=d,m=1;else m++;}
  if(deg*2>C)return false;int found=0;for(int i=0;i<N;i++){const int x=(255-i)%255;int v=0;for(int k=0;k<=deg;k++)v^=F.mul(L[k],F.e[x*k%255]);if(v)continue;      // i 是从后往前数第几个字
    int top=0;for(int j=0;j<C;j++){int o=0;for(int k=0;k<=std::min(j,deg);k++)o^=F.mul(L[k],S[j-k]);top^=F.mul(o,F.e[x*j%255]);}int down=0;for(int k=1;k<=deg;k+=2)down^=F.mul(L[k],F.e[x*(k-1)%255]);if(!down)return false;w[size_t(N-1-i)]^=F.mul(F.mul(top,F.inv(down)),F.e[i%255]);found++;}
  if(found!=deg)return false;for(int i=0;i<C;i++){int s=0;for(auto x:w)s=F.mul(s,F.e[i])^x;if(s)return false;}return true;
}
inline bool read(const Grid &g,std::string &out){
  const int n=g.n,v=(n-17)/4;int f[2]={0,0};for(int i=0;i<15;i++){int a[4];formAt(n,i,a);f[0]|=g.at(a[0],a[1])<<i;f[1]|=g.at(a[2],a[3])<<i;}int mask=-1,least=4;for(int m=0;m<8;m++)for(int k:f)if(const int d=__builtin_popcount(unsigned(k^formOf(m)));d<least)least=d,mask=m;if(mask<0)return false;
  std::vector<uint8_t> o(size_t(bitsOf(v)/8),0);size_t k=0;walk(frame(v),[&](int x,int y){if(k<o.size()*8&&(g.at(x,y)^veil(mask,x,y)))o[k/8]|=uint8_t(128>>k%8);k++;});
  const int B=Blocks[v],C=Check[v],all=int(o.size()),small=B-all%B,shortOne=all/B-C;std::vector<std::vector<uint8_t>> D;D.resize(size_t(B));size_t at=0;for(int i=0;i<=shortOne;i++)for(int j=0;j<B;j++)if(i<shortOne||j>=small)D[j].push_back(o[at++]);for(int i=0;i<C;i++)for(auto &d:D)d.push_back(o[at++]);
  std::vector<uint8_t> d;for(auto &q:D){if(!mend(q,C))return false;d.insert(d.end(),q.begin(),q.end()-C);}
  size_t p=0;auto get=[&](int b){int x=0;while(b--){x=x*2+(p<d.size()*8?d[p/8]>>(7-p%8)&1:0);p++;}return x;};out.clear();
  while(p+4<=d.size()*8){const int kind=get(4);if(!kind)break;const int z=v<10?0:v<27?1:2;
    if(kind==2){int c=get(9+2*z);for(;c>1;c-=2){const int x=get(11);if(x>=2025)return false;out+=Alnum[x/45];out+=Alnum[x%45];}if(c){const int x=get(6);if(x>=45)return false;out+=Alnum[x];}}
    else if(kind==4){for(int c=get(z?16:8);c>0&&p<d.size()*8;c--)out+=char(get(8));}
    else if(kind==1){int c=get(10+2*z);while(c>0){const int m=std::min(c,3),x=get(m*3+1);char t[8];snprintf(t,8,"%0*d",m,x);out+=t;c-=m;}}else return false;}
  return !out.empty();
}
// 图里有几块认几块。g：灰度，0 黑 255 白
inline std::vector<std::string> find(const uint8_t *g,int w,int h){
  std::vector<std::string> got;if(w<21||h<21)return got;std::vector<uint32_t> sum(size_t(w+1)*(h+1),0);for(int y=0;y<h;y++){uint32_t r=0;for(int x=0;x<w;x++)r+=g[size_t(y)*w+x],sum[size_t(y+1)*(w+1)+x+1]=sum[size_t(y)*(w+1)+x+1]+r;}
  const int R=std::clamp(std::min(w,h)/40,8,40);auto mean=[&](int x,int y){const int a=std::max(0,x-R),b=std::min(w,x+R+1),c=std::max(0,y-R),d=std::min(h,y+R+1);return float(sum[size_t(d)*(w+1)+b]-sum[size_t(c)*(w+1)+b]-sum[size_t(d)*(w+1)+a]+sum[size_t(c)*(w+1)+a])/float((b-a)*(d-c));};
  std::vector<uint8_t> k(size_t(w)*h);for(int y=0;y<h;y++)for(int x=0;x<w;x++)k[size_t(y)*w+x]=g[size_t(y)*w+x]<mean(x,y)-3;
  auto tone=[&](float x,float y){x=std::clamp(x-.5f,0.f,float(w)-1.001f);y=std::clamp(y-.5f,0.f,float(h)-1.001f);const int i=int(x),j=int(y);const float a=x-i,b=y-j;const uint8_t *q=g+size_t(j)*w+i;return (q[0]*(1-a)+q[1]*a)*(1-b)+(q[w]*(1-a)+q[w+1]*a)*b;};
  // 找三个角上的回字：黑白黑白黑，1:1:3:1:1。横着找到一处，竖着、再横着各核一遍，中心取到小数
  struct Eye{float x,y,m;int hits;};std::vector<Eye> eyes;auto five=[](const float r[5],float &m){float t=0;for(int i=0;i<5;i++)t+=r[i];m=t/7;if(m<1)return false;const float e=std::max(.75f,m*.55f);return std::fabs(r[0]-m)<e&&std::fabs(r[1]-m)<e&&std::fabs(r[2]-3*m)<1.6f*e&&std::fabs(r[3]-m)<e&&std::fabs(r[4]-m)<e;};
  auto cross=[&](int x,int y,bool down,float &c,float &m){auto is=[&](int i){const int a=down?x:i,b=down?i:y;return a>=0&&b>=0&&a<w&&b<h?int(k[size_t(b)*w+a]):-1;};const int o=down?y:x;if(is(o)!=1)return false;int a=o,b=o;while(is(a-1)==1)a--;while(is(b+1)==1)b++;float r[5]={0,0,float(b-a+1),0,0};int p=a-1,q=b+1;while(is(p)==0)r[1]++,p--;while(is(p)==1)r[0]++,p--;while(is(q)==0)r[3]++,q++;while(is(q)==1)r[4]++,q++;c=(a+b+1)*.5f;return five(r,m);};
  for(int y=0;y<h;y++){int from[6],n=0,last=-1;for(int x=0;x<=w;x++){const int c=x<w?k[size_t(y)*w+x]:2;if(c==last)continue;if(n==6){for(int i=0;i<5;i++)from[i]=from[i+1];n=5;}from[n++]=x;last=c;if(n<6||c==1)continue;      // 刚走完一段黑
      float r[5],m;for(int i=0;i<5;i++)r[i]=float(from[i+1]-from[i]);if(!five(r,m))continue;const int mid=(from[2]+from[3])/2;float cy,cx,m1,m2;if(!cross(mid,y,true,cy,m1)||!cross(mid,int(cy),false,cx,m2)||!cross(int(cx),int(cy),true,cy,m1)||m1>1.5f*m2||m2>1.5f*m1)continue;
      const float mm=(m1+m2)*.5f;bool old=false;for(auto &e:eyes)if(std::hypot(e.x-cx,e.y-cy)<2.5f*mm){e.x=(e.x*e.hits+cx)/(e.hits+1);e.y=(e.y*e.hits+cy)/(e.hits+1);e.m=(e.m*e.hits+mm)/(e.hits+1);e.hits++;old=true;break;}if(!old&&eyes.size()<400)eyes.push_back({cx,cy,mm,1});}}
  std::vector<char> used(eyes.size(),0);
  // 数黑白格只准到半个像素，码密的时候摊到对角就差出半格：拿回字的样子在原图上挪着比，挑最合的那处
  auto fine=[&](Eye q,float U,float V){float top=-1e9f;Eye o=q;for(int i=-8;i<=8;i++)for(int j=-8;j<=8;j++){const float x0=q.x+i*.08f*U,y0=q.y+j*.08f*V;float t=0;for(int y=-4;y<5;y++)for(int x=-4;x<5;x++){const int d=std::max(std::abs(x),std::abs(y));const float g=tone(x0+x*U,y0+y*V);t+=d==4?g/32:d==2?g/16:-g/(d==3?24:9);}if(t>top)top=t,o.x=x0,o.y=y0;}return o;};
  for(size_t a=0;a<eyes.size();a++)for(size_t b=0;b<eyes.size()&&!used[a];b++)for(size_t c=0;c<eyes.size()&&!used[a];c++){if(a==b||a==c||b==c||used[b]||used[c])continue;Eye A=eyes[a],B=eyes[b],C=eyes[c];float d=B.x-A.x,e=C.y-A.y;const float m=(A.m+B.m+C.m)/3;
    if(d<14*m*.8f||std::fabs(d-e)>.04f*d||std::fabs(B.y-A.y)>.04f*d||std::fabs(C.x-A.x)>.04f*d||std::max({A.m,B.m,C.m})>1.4f*std::min({A.m,B.m,C.m}))continue;
    {const float n0=std::round((d/m-10)/4)*4+10;A=fine(A,d/n0,e/n0);B=fine(B,d/n0,e/n0);C=fine(C,d/n0,e/n0);d=B.x-A.x;e=C.y-A.y;}
    const int near=int(std::lround((d/m+7-17)/4));std::string s;bool ok=false;for(int j=0;j<11&&!ok;j++){const int v=near+(j+1)/2*(j%2?1:-1);if(v<1||v>40)continue;const int n=4*v+17;const float U=(d)/(n-7),V=e/(n-7),ux=(B.y-A.y)/(n-7),vx=(C.x-A.x)/(n-7);
      auto place=[&](float x,float y,float bx,float by,float &X,float &Y){const float q=v>1?(x-3.5f)*(y-3.5f)/float((n-10)*(n-10)):0;X=A.x+(x-3.5f)*U+(y-3.5f)*vx+bx*q;Y=A.y+(y-3.5f)*V+(x-3.5f)*ux+by*q;};
      float bx=0,by=0;if(v>1){float top=-1e9f;for(int i=-8;i<=8;i++)for(int j=-8;j<=8;j++){const float px=i*.15f*U,py=j*.15f*V;float t=0;for(int y=-2;y<3;y++)for(int x=-2;x<3;x++){float X,Y;place(n-7+x+.5f,n-7+y+.5f,px,py,X,Y);const float q=tone(X,Y);t+=std::max(std::abs(x),std::abs(y))==1?q/16:-q/9;}t-=.6f*float(i*i+j*j)/16;if(t>top)top=t,bx=px,by=py;}}      // 右下角没有回字，靠那块小的对齐图案把它找准
      for(int k=0;k<(v>1?10:1)&&!ok;k++){static const float D[10][2]={{0,0},{0,0},{.3f,0},{-.3f,0},{0,.3f},{0,-.3f},{.3f,.3f},{-.3f,-.3f},{.3f,-.3f},{-.3f,.3f}};const float px=k==1?0:bx+D[k][0]*U,py=k==1?0:by+D[k][1]*V;Grid q(v);for(int y=0;y<n;y++)for(int x=0;x<n;x++){float X,Y;place(x+.5f,y+.5f,px,py,X,Y);q.at(x,y)=tone(X,Y)<mean(int(X),int(Y));}ok=read(q,s);}}      // 没对上就在那附近再挪几处试
    if(ok)used[a]=used[b]=used[c]=1,got.push_back(s);}
  return got;
}
}
