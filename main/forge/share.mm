#include "share.h"
#include "qr.h"
#include "squeeze.h"
#include <compression.h>
#include <functional>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#include <map>
namespace forge {
static const char *const T=qr::Alnum;      // 二维码里最省地方的四十五个字：两个字节写成三个
static std::string wrap(const std::string &d){std::string s;auto *b=(const uint8_t*)d.data();for(size_t i=0;i<d.size();i+=2){const bool two=i+1<d.size();int v=two?b[i]*256+b[i+1]:b[i];for(int k=0;k<(two?3:2);k++)s+=T[v%45],v/=45;}return s;}
static bool open(const std::string &s,std::string &o){o.clear();for(size_t i=0;i+1<s.size();i+=3){const int n=int(std::min<size_t>(3,s.size()-i));int v=0,m=1;for(int k=0;k<n;k++,m*=45){const char *p=strchr(T,s[i+k]);if(!p||!*p)return false;v+=int(p-T)*m;}if(v>65535)return false;if(n==3)o+=char(v>>8);o+=char(v&255);}return true;}
// 图纸里的数太细，存进码里四位就够（四十米的船，差不到一厘米）
static std::string brief(const Plan &p){std::string s=write(p),o;size_t i=0;while(i<s.size()){const size_t e=std::min(s.find('\n',i),s.size());std::string l=s.substr(i,e-i);i=e+1;if(l.rfind("name",0)&&l.rfind("mark",0)){std::string q;size_t a=0;while(a<=l.size()){const size_t b=std::min(l.find(' ',a),l.size());std::string w=l.substr(a,b-a);if(w.find('.')!=std::string::npos){char t[32];snprintf(t,32,"%.4g",atof(w.c_str()));w=t;}q+=w;if(b<l.size())q+=' ';a=b+1;}l=q;}o+=l+'\n';}return o;}
// 一段字切成几块码，每块开头：谁的（XCC 船，XCW 纹章）、第几块、共几块、五位对暗号。能摊到四块就摊到四块：一块里字少，格子就大，聊天软件把图压小了也认得出
static std::vector<std::string> deal(const std::string &s,const char *who,size_t most,size_t full=600){const size_t K=std::clamp<size_t>((s.size()+3)/4,200,full);const size_t n=(s.size()+K-1)/K;if(n>most)return {};uint32_t id=2166136261u;for(char c:s)id=(id^uint8_t(c))*16777619u;std::vector<std::string> a;for(size_t i=0;i<n;i++){char h[16];snprintf(h,16,"%s%c%c%05X:",who,T[i],T[n],id&0xfffff);a.push_back(h+s.substr(i*K,K));}return a;}
// 帆上的笔画存粗一档：弯得不到 e 的点不留（画布是 1 见方，细笔宽 .018），位置落到第 step 个小格上，同样的字多了压得更小。写法没变，老版本照样收得了
static Plan rough(Plan p,float e,int step){
  for(auto &m:p.art.marks)if(m.kind<2){auto &a=m.at;if(a.size()>2){std::vector<char> keep(a.size());keep.front()=keep.back()=1;std::vector<std::pair<size_t,size_t>> todo{{0,a.size()-1}};
      while(todo.size()){const auto [i,j]=todo.back();todo.pop_back();const float x=a[j].first-a[i].first,y=a[j].second-a[i].second,l2=x*x+y*y;float far=e;size_t at=0;for(size_t k=i+1;k<j;k++){const float u=a[k].first-a[i].first,v=a[k].second-a[i].second,t=l2>0?std::clamp((u*x+v*y)/l2,0.f,1.f):0,d=hypotf(u-t*x,v-t*y);if(d>far)far=d,at=k;}if(at)keep[at]=1,todo.push_back({i,at}),todo.push_back({at,j});}
      size_t n=0;for(size_t i=0;i<a.size();i++)if(keep[i])a[n++]=a[i];a.resize(n);}
    for(auto &q:a)for(float *v:{&q.first,&q.second})*v=std::clamp(std::lround((*v+.1f)/1.2f*4095/step)*step,0l,4095l/step*step)/4095.f*1.2f-.1f;}
  return p;}
std::vector<std::string> pack(const Plan &p,int *over){
  static const struct{float e;int step;size_t most;}way[]={{0,1,8},{.0015f,4,8},{.003f,8,8},{.003f,8,CODES},{.0045f,8,CODES}};size_t full=0;      // 先一点不动；装不下就抹粗，再不行才多印几块
  for(auto &w:way){const std::string s=wrap(squeeze::pack(brief(w.e>0?rough(p,w.e,w.step):p)));auto a=deal(s,"XCC",w.most);if(a.size())return a;full=s.size();}
  if(over){Plan bare=p;bare.art.marks.clear();const size_t rest=wrap(squeeze::pack(brief(bare))).size(),room=CODES*600;*over=rest<room&&full>rest?std::clamp(int(100-100*(room-rest)/(full-rest))+1,1,99):100;}
  return {};}
using Got=std::map<std::string,std::map<char,std::string>>;using Take=std::function<bool(char who,const std::string&)>;      // who：C 船，W 纹章
static bool join(const std::vector<std::string> &got,Got &all,const Take &take){
  for(auto &s:got)if(s.size()>=12&&!s.rfind("XC",0)&&s[10]==':')all[s.substr(4,6)+s[2]][s[3]]=s.substr(11);
  for(auto &[id,m]:all)if(T[m.size()]==id[0]){std::string s,z;for(size_t i=0;i<m.size();i++){auto f=m.find(T[i]);if(f!=m.end())s+=f->second;}if(!open(s,z))continue;std::string t(1<<20,0);const size_t n=compression_decode_buffer((uint8_t*)t.data(),t.size(),(const uint8_t*)z.data(),z.size(),nullptr,COMPRESSION_ZLIB);if(n&&n<t.size()&&take(id[6],t.substr(0,n)))return true;}return false;}
static bool look(CGImageRef im,const Take &take,bool *some=nullptr){      // some：认出过几块纹章的码，可是凑不齐
  Got all;const size_t w=CGImageGetWidth(im),h=CGImageGetHeight(im);if(!w||!h)return false;
  for(float z:{1.f,2.f,3.f,.5f}){size_t W=size_t(w*z),H=size_t(h*z);if(W*H>24000000||W<200)continue;      // 被压小的放大两三倍再认，太大的缩一半
    std::vector<uint8_t> p(W*H*4),g(W*H);CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(p.data(),W,H,8,W*4,cs,(CGBitmapInfo)kCGImageAlphaNoneSkipLast);CGColorSpaceRelease(cs);if(!c)continue;CGContextSetRGBFillColor(c,1,1,1,1);CGContextFillRect(c,CGRectMake(0,0,W,H));CGContextSetInterpolationQuality(c,kCGInterpolationHigh);CGContextDrawImage(c,CGRectMake(0,0,W,H),im);CGContextRelease(c);
    for(size_t i=0;i<W*H;i++)g[i]=uint8_t((p[4*i]*77+p[4*i+1]*150+p[4*i+2]*29)>>8);if(join(qr::find(g.data(),int(W),int(H)),all,take))return true;if(some)for(auto &q:all)*some|=q.first[6]=='W';}
  return false;}
bool scan(CGImageRef im,Plan &out){return look(im,[&](char who,const std::string &t){return who=='C'&&read(t,out);});}
CGImageRef code(const std::string &s){const auto g=qr::write(s);const int n=g.n+2;CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(nullptr,n,n,8,0,cs,(CGBitmapInfo)kCGImageAlphaNoneSkipLast);CGColorSpaceRelease(cs);CGContextSetRGBFillColor(c,1,1,1,1);CGContextFillRect(c,CGRectMake(0,0,n,n));CGContextSetRGBFillColor(c,0,0,0,1);for(int y=0;y<g.n;y++)for(int x=0;x<g.n;x++)if(g.at(x,y))CGContextFillRect(c,CGRectMake(x+1,n-2-y,1,1));CGImageRef i=CGBitmapContextCreateImage(c);CGContextRelease(c);return i;}
}
// 纹章走同一套码（play/crest/old.inc），那边是 Objective-C，从这两个门进
extern "C" int share_codes(const void *d,size_t n,CGImageRef *to,int most){
  std::string s((const char*)d,n),z=squeeze::pack(s);if(z.size()>n+5&&n<65536){const char h[5]={1,char(n&255),char(n>>8),char(~n&255),char(~n>>8&255)};z=std::string(h,5)+s;}      // 压过的再压反而长：原样装一整块
  const auto a=forge::deal(forge::wrap(z),"XCW",size_t(most),960);for(size_t i=0;i<a.size();i++)to[i]=forge::code(a[i]);return int(a.size());}
extern "C" int share_read(const char *path,void (^take)(NSData *d,int *ok)){@autoreleasepool{NSData *f=path?[NSData dataWithContentsOfFile:@(path)]:nil;CGImageSourceRef s=f.length?CGImageSourceCreateWithData((__bridge CFDataRef)f,nullptr):nullptr;CGImageRef i=s?CGImageSourceCreateImageAtIndex(s,0,nullptr):nullptr;if(s)CFRelease(s);if(!i)return 0;
  int r=0;bool some=false;forge::look(i,[&](char who,const std::string &t){if(who!='W'){r=2;return true;}int ok=0;take([NSData dataWithBytes:t.data() length:t.size()],&ok);r=ok!=0;return ok!=0;},&some);if(!r&&some)r=3;CGImageRelease(i);return r;}}
