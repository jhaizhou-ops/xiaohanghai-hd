// 三条底线：接触声的主能量在 200 Hz 以上（手机喇叭放得出来）；接触比前一刻明显响；脚步不带固定音高。
#import <Accelerate/Accelerate.h>
#import <AudioToolbox/AudioToolbox.h>
#import <Foundation/Foundation.h>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <map>
#include <mutex>
#include <random>
#include "foley.h"
__asm__(".linker_option \"-framework\", \"Accelerate\"\n.linker_option \"-framework\", \"AudioToolbox\"");      // 用到它的程序不用另写
using namespace std;
namespace foley{
namespace{
typedef vector<double> Wave;
map<string,Wave> SRC;
constexpr double FS=RATE;
double peak(const Wave&v){double m=0;for(double x:v)m=max(m,fabs(x));return m;}
double ramp(double x,initializer_list<double> X,initializer_list<double> Y,double out=NAN){auto a=X.begin();auto b=Y.begin();const size_t n=X.size();if(x<a[0])return isnan(out)?b[0]:out;if(x>a[n-1])return isnan(out)?b[n-1]:out;for(size_t i=1;i<n;i++)if(x<=a[i])return a[i]==a[i-1]?b[i]:b[i-1]+(b[i]-b[i-1])*(x-a[i-1])/(a[i]-a[i-1]);return b[n-1];}
// 二阶巴特沃斯：只给下限是高通，只给上限是低通，都给是带通
struct Two{double b0,b1,b2,a1,a2;void run(Wave&v)const{double z=0,w=0;for(double&x:v){const double y=b0*x+z;z=b1*x-a1*y+w;w=b2*x-a2*y;x=y;}}};
Wave band(Wave v,double lo,double hi){
 typedef complex<double> C;if(lo&&hi){
  const double a=2*FS*tan(M_PI*lo/FS),b=2*FS*tan(M_PI*hi/FS),bw=b-a,w0=sqrt(a*b);const C q=C(-M_SQRT1_2,M_SQRT1_2)*bw/2.,r=sqrt(q*q-w0*w0);Two s[2];int i=0;for(C p:{q+r,q-r}){const C z=(2*FS+p)/(2*FS-p);s[i++]={1,0,-1,-2*z.real(),norm(z)};}      // 每一节一对共轭极点、±1 两个零点
  const C e=polar(1.,-2*atan(w0/(2*FS)));double g=1;for(auto&k:s)g*=abs((1.-e*e)/(1.+k.a1*e+k.a2*e*e));s[0].b0/=g;s[0].b2/=g;for(auto&k:s)k.run(v);return v;}
 const double w=2*M_PI*(lo?lo:hi)/FS,c=cos(w),al=sin(w)*M_SQRT1_2,n=1+al,k=(lo?1+c:1-c)/2/n;Two{k,lo?-2*k:2*k,k,-2*c/n,(1-al)/n}.run(v);return v;}
Wave cut(const string&n,double a,double b,double pitch=1){   // 取一段录音并变速。pitch 大于 1 更高更短；b 为 0 取到底
 auto&s=SRC[n];const size_t i=min(s.size(),size_t(a*FS)),j=b?min(s.size(),size_t(b*FS)):s.size();Wave o;const double end=double(j)-i-1;for(size_t k=0;k*pitch<end;k++){const double x=k*pitch;const size_t q=size_t(x);o.push_back(s[i+q]+(s[i+q+1]-s[i+q])*(x-q));}return o;}
Wave unit(Wave v){const double m=peak(v)+1e-9;for(double&x:v)x/=m;return v;}
Wave fade(Wave v,double tau,double out,double into=.0005){const size_t n=v.size();for(size_t i=0;i<n;i++)v[i]*=min(1.,i/FS/into)*min(1.,(n-i)/(out*FS))*(tau?exp(-double(i)/FS/tau):1);return v;}
struct Mix{
 size_t n;Wave dry[2],clean[2];mt19937 dice,blade;Mix(size_t n,unsigned seed):n(n),dice(seed),blade(seed+7){for(int s=0;s<2;s++)dry[s].resize(n),clean[s].resize(n);}
 double rand(double a,double b){return a+(b-a)*(dice()/4294967296.);}int pick(int k){return int(dice()%unsigned(k));}
 Wave noise(double d){normal_distribution<double> g;Wave v(size_t(d*FS));for(double&x:v)x=g(dice);return v;}
 void add(const Wave&v,double when,double gain,double pan=0,bool pure=false){
  long k=long(when*FS),from=0;pan=clamp(pan,-1.,1.);if(k<0)from=-k,k=0;for(int s=0;s<2;s++){auto&b=(pure?clean:dry)[s];const double g=gain*sqrt((1+pan*(2*s-1))*.5);for(size_t i=from,j=k;i<v.size()&&j<n;i++,j++)b[j]+=v[i]*g;}}
 // 木甲板上的脚步：直接用真录音，尽量少加工。每次换一脚，轻重和音高散开
 void step(double t,double pan,double w){static const double S[5][2]={{.215,.40},{.47,.64},{.71,.86},{.975,1.12},{1.225,1.38}};auto&s=S[pick(5)];add(fade(unit(band(cut("steps",s[0],s[1],rand(.9,1.1)),70,0)),.13,.04,.001),t,.44*w*rand(.8,1.1),pan);add(fade(unit(band(noise(.08),900,4500)),.03,.03,.02),t-.03,.05*w,pan);}
 string plank(){return "plank"+to_string(pick(4));}
 void stomp(double t,double pan,double g){add(fade(unit(band(cut(plank(),0,.3,rand(.95,1.15)),110,1800)),.07,.06),t,.34*g,pan);}
 void drag(double t,double pan,double d=.17){auto v=band(noise(d),700,3600),e=band(noise(d),0,45);for(size_t i=0;i<v.size();i++)v[i]*=.4+.6*sqrt(fabs(e[i]));add(fade(unit(v),0,.07,.03),t,.12,pan);}      // 踉跄时脚底拖过木板
 // 破风声：音高先升后落的气流，最响处落在刀到位之前一点。没有砸击感，砸击留给接触
 void swing(double t,double pan,double power,bool miss){
  const double d=miss?.34:.24,top=.62;const size_t N=size_t(d*FS);auto x=noise(d);x.resize(N);Wave v(N);struct{double lo,hi;int k;}B[]={{350,900,0},{800,2100,1},{1900,4600,2}};
  for(auto&b:B){auto w=unit(band(x,b.lo,b.hi));for(size_t i=0;i<N;i++){const double u=double(i)/N,q=(u-top)/.24,c=exp(-q*q);v[i]+=w[i]*(b.k==0?1-c:b.k==1?.35+.5*c:pow(c,1.5));}}
  for(size_t i=0;i<N;i++){const double u=double(i)/N;v[i]*=u<top?pow(u/top,2.2):pow((1-u)/(1-top),1.6);}add(fade(v,0,.03,.01),t-top*d-(miss?0:.02),(miss?.62:.46)*power,pan);
  auto w=band(unit(cut("swish",.12,.75,1.7)),500,7000);double s=0,b=-1;size_t k=0;for(size_t i=0;i<w.size()+480;i++){if(i<w.size())s+=fabs(w[i]);if(i>=960)s-=fabs(w[i-960]);if(i>=480&&s>b)b=s,k=i-480;}add(fade(unit(w),0,.12,.10),t-k/FS-.01,(miss?.46:.30)*power,-pan);}
 // 刀砍进身体：一刀就是一条真录音，后面只垫一点湿声。走干净的一路，不过饱和，录音的细节才留得住
 void flesh(double t,double pan,char kind,double power,int turn){
  static const double W[5][2]={{0,.30},{.80,1.10},{1.36,1.66},{2.10,2.40},{2.70,3.00}};const double p=(kind=='A'?1.08:kind=='B'?.90:1)*(.97+.06*(blade()/4294967296.));auto put=[&](const Wave&v,double at,double g){add(v,t+at,g*power,pan,true);};
  put(fade(unit(band(cut("stab",0,0,p),170,0)),0,.05),-.045/p,1);auto&w=W[turn%5];put(fade(unit(band(cut("squelch",w[0],w[1],.62*p),300,9000)),.16,.08,.02),.045,.26);
  put(fade(unit(band(cut("thump",.05,.22,1.1*p),140,700)),.035,.05),0,.30);put(fade(unit(band(cut("swish",.12,.5,1.3*p),1200,9000)),.05,.05,.004),0,.24);}      // 身子挨的那一下比刀声低 10 dB，听得出重，听不出“砰”；衣料撕开
 // 钢刀相击：硬瞬态加几支不成倍数的刀身余振
 void metal(double t,double pan,double power,double ring,double pitch){
  auto put=[&](const Wave&v,double at,double g,double q=0){add(v,t+at,g*power,clamp(pan+q,-.9,.9),true);};put(fade(unit(band(noise(.03),3500,12000)),.003,.01),0,.30);put(fade(unit(band(cut("tick",0,.06,.8),1500,0)),.012,.02),0,.46);
  for(auto&r:initializer_list<array<double,4>>{{.63,.50,.20,0},{.871,.46,.28,-.35},{1.137,.36,.17,.35},{.47,.34,.12,.1}})put(fade(unit(band(cut("steel",0,.7,r[0]*pitch),900,13000)),r[2]*ring,.08),rand(0,.004),r[1],r[3]);
  put(fade(unit(band(cut("steel",0,.5,.30*pitch),260,1500)),.075,.06),0,.52);put(fade(unit(band(cut(plank(),0,.16,1.1),200,1100)),.04,.05),0,.26);put(fade(unit(band(cut("steel",.02,.4,1.62*pitch),4000,14000)),.05*ring,.05),.012,.20,-.2);}      // 刀身本身的分量；力道传到脚下的木板；火星迸开的尖亮
 // 刀架刀的咬磨：密集的真钢声碎粒叠成一条吱刮，越较劲越密越响。push 是 0 到 1 的较劲曲线
 void scrape(double a,double b,const vector<double>&push){
  const double d=b-a;const size_t N=size_t(d*FS);auto force=[&](double u){const double x=clamp(u,0.,1.)*(push.size()-1);const size_t i=min(size_t(x),push.size()-1),j=min(i+1,push.size()-1);return push[i]+(push[j]-push[i])*(x-i);};
  for(double t=a;t<b;){const double f=force((t-a)/d),s=rand(.02,.3);add(fade(unit(band(cut("steel",s,s+.12,rand(.4,.62)+.1*f),600,6000)),.02,.03,.006),t,(.10+.24*f)*rand(.3,1),rand(-.25,.25));t+=rand(.5,1.5)/(80+70*f);}
  auto slip=band(noise(d),0,12),v=band(noise(d),1500,7000);const double m=peak(slip);for(size_t i=0;i<N&&i<v.size();i++)v[i]*=(.2+fabs(slip[i])/m)*(.3+.7*force(double(i)/max<size_t>(1,N-1)));add(fade(unit(v),0,.05,.05),a,.26);}
 // 甲板上很短的近反射，让各种录音像在同一个地方
 void room(){
  const size_t L=size_t(.32*FS);int log=1;while((size_t(1)<<log)<n+L)log++;const size_t N=size_t(1)<<log,H=N/2;auto setup=vDSP_create_fftsetupD(log,kFFTRadix2);
  auto turn=[&](const Wave&v){Wave r(N);copy(v.begin(),v.end(),r.begin());vector<double> o(N);DSPDoubleSplitComplex z{o.data(),o.data()+H};vDSP_ctozD((const DSPDoubleComplex*)r.data(),2,&z,1,H);vDSP_fft_zripD(setup,&z,1,log,FFT_FORWARD);return o;};
  for(int s=0;s<2;s++){auto ir=noise(.32);for(size_t i=0;i<ir.size();i++)ir[i]*=exp(-double(i)/FS/.07);ir=band(ir,300,6000);double e=0;for(double x:ir)e+=x*x;for(double&x:ir)x/=sqrt(e);const auto f=turn(ir);
   for(auto*b:{&dry[s],&clean[s]}){auto o=turn(*b);const double r0=o[0]*f[0],rn=o[H]*f[H];for(size_t i=0;i<H;i++){const double a=o[i],c=o[H+i];o[i]=a*f[i]-c*f[H+i];o[H+i]=a*f[H+i]+c*f[i];}o[0]=r0;o[H]=rn;DSPDoubleSplitComplex z{o.data(),o.data()+H};vDSP_fft_zripD(setup,&z,1,log,FFT_INVERSE);Wave r(N);vDSP_ztocD(&z,1,(DSPDoubleComplex*)r.data(),2,H);for(size_t i=0;i<n;i++)(*b)[i]+=.16*r[i]/(4.*N);}}
  vDSP_destroy_fftsetupD(setup);}
};
// 提前 4 毫秒平滑压低峰值，峰值按 4 倍细采样算（只看采样点会漏掉两点之间的尖）：能放得更响，又不像 tanh 那样把录音磨毛
void limit(Wave*v,double top){
 const int k=int(.004*FS),n=int(v[0].size());static const vector<array<double,16>> taps=[]{vector<array<double,16>> t(4);for(int p=1;p<4;p++)for(int i=0;i<16;i++){const double x=i-7-p/4.,w=.5+.5*cos(M_PI*x/8.5);t[p][i]=sin(M_PI*x)/(M_PI*x)*w;}return t;}();Wave e(n),g(n);
 for(int s=0;s<2;s++)for(int i=0;i<n;i++){double m=fabs(v[s][i]);if(m*3>top)for(int p=1;p<4;p++){double y=0;for(int j=0;j<16;j++){const int q=i+j-7;if(q>=0&&q<n)y+=v[s][q]*taps[p][j];}m=max(m,fabs(y));}e[i]=max(e[i],m);}
 vector<int> q;size_t h=0;for(int i=0;i<n+k;i++){if(i<n){while(q.size()>h&&e[q.back()]<=e[i])q.pop_back();q.push_back(i);}const int c=i-k;if(c<0)continue;while(q[h]<c-k)h++;g[c]=min(1.,top/(e[q[h]]+1e-9));}
 double s=0;auto at=[&](int i){return g[clamp(i,0,n-1)];};for(int i=-k/2;i<k-k/2;i++)s+=at(i);for(int i=0;i<n;i++){const double z=s/k;for(int c=0;c<2;c++)v[c][i]*=z;s+=at(i+k-k/2)-at(i-k/2);}}
vector<float> decode(const string&path){                    // 双声道交错
 vector<float> o;ExtAudioFileRef f=nullptr;if(ExtAudioFileOpenURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(path.c_str())],&f)){NSLog(@"没有奥义的配音：%s",path.c_str());return o;}AudioStreamBasicDescription d{FS,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};ExtAudioFileSetProperty(f,kExtAudioFileProperty_ClientDataFormat,sizeof d,&d);
 for(;;){constexpr UInt32 M=1<<16;const size_t at=o.size();o.resize(at+M*2);UInt32 n=M;AudioBufferList b{1,{{2,M*8,o.data()+at}}};if(ExtAudioFileRead(f,&n,&b))n=0;o.resize(at+n*2);if(!n)break;}ExtAudioFileDispose(f);return o;}
}
bool open(const string&dir,string*why){
 static mutex gate;lock_guard<mutex> l(gate);static bool done=false;if(done)return true;      // 开战时后台先读，单挑开场、岸上比剑也会来读，可能撞在一起
 for(auto k:{"sea","steel","steps","thump","swish","tick","stab","squelch","plank0","plank1","plank2","plank3"}){
  NSData*d=[NSData dataWithContentsOfFile:@((dir+"/"+k+".wav").c_str())];auto b=(const uint8_t*)d.bytes;size_t at=12;while(d&&at+8<d.length&&memcmp(b+at,"data",4))at+=8+*(const uint32_t*)(b+at+4);if(!d||at+8>=d.length){if(why)*why="没有音效："+dir+"/"+k+".wav";return false;}
  const size_t n=min<size_t>(*(const uint32_t*)(b+at+4),d.length-at-8)/2;auto p=(const int16_t*)(b+at+8);Wave v(p,p+n);const double m=peak(v);for(double&x:v)x/=m;SRC[k]=std::move(v);}
 return done=true;}
// ———— 单挑现配：一件事一小条，响的时候现混 ————
namespace{
template<class F>vector<float> clip(double sec,unsigned seed,F f){
 Mix m(size_t(sec*FS),seed);f(m);m.room();Wave c[2]={m.clean[0],m.clean[1]};for(auto&w:c)for(double&x:w)x*=2.5;limit(c,.95);vector<float> o(m.n*2);for(int s=0;s<2;s++)for(size_t i=0;i<m.n;i++)o[2*i+s]=float((tanh(m.dry[s][i]*2.1)/tanh(2.1)*.85+c[s][i])*min(1.,(m.n-i)/FS/.05)*.7);return o;}
double strength(char k){return k=='A'?.95:k=='B'?1.12:1;}
}
vector<float> swing(char kind,double pan,bool miss,unsigned seed){return clip(.7,seed,[&](Mix&m){m.swing(PEAK,pan*.5,strength(kind),miss);});}
vector<float> hit(const char*what,char kind,double pan,int turn,unsigned seed){return clip(1.1,seed,[&](Mix&m){if(!strcmp(what,"recoil"))m.flesh(0,pan,kind,strength(kind),turn);else if(!strcmp(what,"clash"))m.metal(0,pan,1.05,1.15,1);else if(!strcmp(what,"bind"))m.metal(0,pan,.88,.9,1.1);});}
vector<float> foot(const string&base,double pan,bool soft,unsigned seed){const double w=soft?.5:1;const bool lunge=!base.compare(0,5,"lunge");return clip(.5,seed,[&](Mix&m){m.step(0,pan,w*(lunge?1.35:.95));if(lunge)m.stomp(0,pan,w);if(!soft&&(!base.compare(0,4,"hurt")||base=="clashfar"||base=="repelback"))m.drag(.03,pan);});}
vector<float> kneel(bool blade,double pan,unsigned seed){return clip(.6,seed,[&](Mix&m){if(blade)m.add(fade(band(unit(cut("tick",0,.12,.7)),500,9000),.04,.03),0,.30,pan);else m.step(0,pan,1.7),m.drag(.03,pan,.22);});}
vector<float> scrape(vector<double> push,double pan,unsigned seed){const double d=push.size()/24.,top=*max_element(push.begin(),push.end())+1e-6;for(double&x:push)x=clamp(x/top,.25,1.);return clip(d+.9,seed,[&](Mix&m){m.scrape(.09,d,push);m.add(fade(unit(band(cut("steel",0,.5,.8),1100,12000)),.18,.1,.012),d,.40,pan);m.swing(d+.06,0,.7,false);});}
vector<float> tick(unsigned seed){return clip(.2,seed,[](Mix&m){m.add(fade(unit(cut("tick",0,.12,1.4)),.05,.04),0,.22,0,true);});}
vector<float> song(const Stem&q){return clip([&]{size_t n=1;for(auto*p:{&q.dry,&q.clean})if(!p->empty())n=max(n,decode(*p).size()/2);return n/FS+.35;}(),1,[&](Mix&m){for(int b=0;b<2;b++)if(auto&path=b?q.clean:q.dry;!path.empty()){const auto v=decode(path);for(size_t i=0;2*i<v.size()&&i<m.n;i++)for(int s=0;s<2;s++)(b?m.clean:m.dry)[s][i]+=v[2*i+(s^int(q.swap))]*q.gain[b];}});}
vector<float> sea(){const auto v=band(SRC["sea"],110,5000);double e=0;for(double x:v)e+=x*x;e=.0122/sqrt(e/v.size());vector<float> o(v.size()*2);for(size_t i=0;i<v.size();i++)o[2*i]=float(v[i]*e),o[2*i+1]=float(v[i]*e*.86);return o;}
namespace{
// 该响的事一件件报出来。as 是哪一种声（同一种的几个变样可以互换），make 拿到种子才配
typedef vector<float>(^Cook)(unsigned seed);
void walk(const vector<bout::Frame>&F,const bout::Man*const man[2],int from,unsigned seed,const function<double(double,int)>&pan,const function<void(int,double,bool,string as,int ways,unsigned,Cook)>&add){
 const int N=int(F.size());int turn=0;auto grind=[&](int i){if(i>=0&&i<N)for(auto&a:F[i].actor)if(a.k->base=="grind"&&a.n>=56)return true;return false;};
 for(int n=from;n<N;n++){
  auto&f=F[n];const unsigned k=seed+n*31;
  if(!grind(n)||!grind(n-1))for(double x:f.dust){auto&w=fabs(f.actor[0].shade-x)<=fabs(f.actor[1].shade-x)?f.actor[0]:f.actor[1];const string m=w.k->base;const double q=pan(x,n);bool soon=false;for(int j=n+3;j<min(N,n+13);j++)soon|=F[j].event!=nullptr;const bool lunge=!m.compare(0,5,"lunge"),drag=!m.compare(0,4,"hurt")||m=="clashfar"||m=="repelback";add(n,0,false,string("脚")+(lunge?'1':'0')+(drag?'1':'0')+(soon?'1':'0'),6,k,^(unsigned k){return foot(m,q,soon,k);});}
  if(f.event&&strcmp(f.event,"ougi")){const char*w=f.event;const char a=f.attack;const double q=pan(f.x,n);const int t=turn+=!strcmp(w,"recoil"),e=max(from,n-4);add(e,max(0.,(n-e)/24.-PEAK),false,string("风")+a+(strcmp(w,"slip")?'0':'1'),4,k,^(unsigned k){return swing(a,q,!strcmp(w,"slip"),k);});add(n,0,true,string(w)+a+(strcmp(w,"recoil")?"":to_string(t%5)),strcmp(w,"recoil")?5:1,k+7,^(unsigned k){return hit(w,a,q,t,k);});}
  if(grind(n)&&!grind(n-1)){vector<double> push;for(int b=n;grind(b);b++)push.push_back(fabs(F[b].actor[0].lean-F[b].actor[1].lean));const double q=pan(f.actor[0].shade,n);add(n,0,false,"",0,k,^(unsigned k){return scrape(push,q,k);});}      // 角力：两把刀压着磨
  if(const int s=f.fell;s>=0){auto mark=bout::marks(*man[s]);const double q=pan(f.actor[s].shade,n);for(int j=0;j<2;j++)for(int z=n;z<N;z++)if(auto&c=F[z].actor[s];c.k->base=="felled"&&c.n>=mark[j]){add(z,0,false,string("跪")+char('0'+j),3,k+j,^(unsigned k){return kneel(j,q,k);});break;}}}}
}
void cues(const vector<bout::Frame>&F,const bout::Man*const man[2],int from,unsigned seed,const function<double(double,int)>&pan,const function<void(int,double,bool,Make)>&add){
 walk(F,man,from,seed,pan,[&](int n,double wait,bool hush,string,int,unsigned k,Cook cook){add(n,wait,hush,^{return cook(k);});});}
void stock(const vector<bout::Frame>&F,const bout::Man*const man[2],unsigned seed,const function<void(int,double,Ready)>&add){
 static mutex gate;static map<string,Ready> shelf;
 walk(F,man,0,seed,[](double,int){return 0.;},[&](int n,double wait,bool,string as,int ways,unsigned k,Cook cook){
  auto cut16=[&](unsigned k){const auto w=cook(k);auto o=make_shared<vector<int16_t>>(w.size());for(size_t i=0;i<w.size();i++)(*o)[i]=int16_t(lrintf(clamp(w[i],-1.f,1.f)*32767));return o;};
  if(!ways)return add(n,wait,cut16(k));
  const unsigned v=(k*2654435761u>>16)%ways;as+="/"+to_string(v);Ready r;{lock_guard<mutex> l(gate);r=shelf[as];}      // 两局不会同时配，撞上了也只是多配一份
  if(!r){r=cut16(unsigned(hash<string>()(as)));lock_guard<mutex> l(gate);shelf[as]=r;}add(n,wait,r);});}
}
