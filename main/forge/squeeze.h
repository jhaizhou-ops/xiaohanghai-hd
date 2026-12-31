// 压一小段字（裸的 deflate，一整块，自带码表）。解开用系统的 COMPRESSION_ZLIB，五个平台都有；压只有苹果有，所以自己来
#pragma once
#include <algorithm>
#include <cstdint>
#include <queue>
#include <string>
#include <vector>
namespace squeeze {
inline std::vector<uint8_t> lengths(std::vector<uint32_t> f,int most){      // 按出现几次定每个字的码长，最长不过 most
  for(;;){std::vector<uint8_t> o(f.size(),0);struct Node{uint64_t w;int a,b;};std::vector<Node> t;auto less=[&](int x,int y){return t[x].w>t[y].w||(t[x].w==t[y].w&&x>y);};std::priority_queue<int,std::vector<int>,decltype(less)> q(less);
    for(size_t i=0;i<f.size();i++)if(f[i])t.push_back({f[i],-1,int(i)}),q.push(int(t.size())-1);if(q.empty())return o;if(q.size()==1){o[size_t(t[0].b)]=1;return o;}
    while(q.size()>1){const int a=q.top();q.pop();const int b=q.top();q.pop();t.push_back({t[a].w+t[b].w,a,b});q.push(int(t.size())-1);}
    int top=0;std::vector<std::pair<int,int>> s{{q.top(),0}};while(s.size()){auto [n,d]=s.back();s.pop_back();if(t[n].a<0)o[size_t(t[n].b)]=uint8_t(std::min(d,255)),top=std::max(top,d);else s.push_back({t[n].a,d+1}),s.push_back({t[n].b,d+1});}
    if(top<=most)return o;for(auto &x:f)if(x)x=x/2+1;}}
inline std::vector<uint16_t> codes(const std::vector<uint8_t> &l){std::vector<uint16_t> c(l.size(),0);int n[16]={},next[16]={};for(auto x:l)n[x]++;n[0]=0;for(int i=1,k=0;i<16;i++)next[i]=k=(k+n[i-1])*2;for(size_t i=0;i<l.size();i++)if(l[i]){int v=next[l[i]]++,r=0;for(int k=0;k<l[i];k++)r=r*2+(v>>k&1);c[i]=uint16_t(r);}return c;}      // 倒着写进去，先倒好
inline std::string pack(const std::string &s){
  static const int LB[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},LX[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0},DB[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577},DX[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
  struct Tok{int len,at;};std::vector<Tok> t;const int n=int(s.size());std::vector<int> head(1<<15,-1),prev(size_t(n)+1,-1);auto key=[&](int i){return ((uint8_t(s[i])<<10)^(uint8_t(s[i+1])<<5)^uint8_t(s[i+2]))&32767;};auto note=[&](int i){if(i+2<n){const int k=key(i);prev[i]=head[k];head[k]=i;}};
  auto match=[&](int i,int &at){int best=0;if(i+2>=n)return 0;int tries=512;for(int p=head[key(i)];p>=0&&i-p<=32768&&tries--;p=prev[p]){int l=0;while(l<258&&i+l<n&&s[p+l]==s[i+l])l++;if(l>best)best=l,at=i-p;}return best<3?0:best;};
  for(int i=0;i<n;){int at=0,l=match(i,at);note(i);if(l&&l<64){int b=0;const int m=match(i+1,b);if(m>l)l=0;}if(!l){t.push_back({uint8_t(s[i]),0});i++;continue;}t.push_back({l,at});for(int k=1;k<l;k++)note(i+k);i+=l;}      // 下一个字起头能更长，这个字就单写
  auto ls=[&](int l){int k=28;while(LB[k]>l)k--;return k;};auto ds=[&](int d){int k=29;while(DB[k]>d)k--;return k;};std::vector<uint32_t> F(286,0),D(30,0);F[256]=1;for(auto &q:t)if(q.at)F[size_t(257+ls(q.len))]++,D[size_t(ds(q.at))]++;else F[size_t(q.len)]++;if(!std::count_if(D.begin(),D.end(),[](uint32_t x){return x>0;}))D[0]=1;
  auto L=lengths(F,15),E=lengths(D,15);const auto lc=codes(L),dc=codes(E);int hl=286,hd=30;while(hl>257&&!L[size_t(hl-1)])hl--;while(hd>1&&!E[size_t(hd-1)])hd--;std::vector<uint8_t> a(L.begin(),L.begin()+hl);a.insert(a.end(),E.begin(),E.begin()+hd);
  struct Run{int s,x,b;};std::vector<Run> r;for(size_t i=0;i<a.size();){size_t k=i;while(k<a.size()&&a[k]==a[i])k++;int c=int(k-i);const int v=a[i];if(!v){while(c>=11){const int m=std::min(c,138);r.push_back({18,m-11,7});c-=m;}if(c>=3)r.push_back({17,c-3,3}),c=0;}else{r.push_back({v,0,0});c--;while(c>=3){const int m=std::min(c,6);r.push_back({16,m-3,2});c-=m;}}while(c-->0)r.push_back({v,0,0});i=k;}
  std::vector<uint32_t> C(19,0);for(auto &q:r)C[size_t(q.s)]++;const auto cl=lengths(C,7);const auto cc=codes(cl);static const int O[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};int hc=19;while(hc>4&&!cl[size_t(O[hc-1])])hc--;
  std::string o;uint32_t acc=0;int have=0;auto put=[&](uint32_t v,int b){acc|=v<<have;have+=b;while(have>=8)o+=char(acc&255),acc>>=8,have-=8;};put(1,1);put(2,2);put(uint32_t(hl-257),5);put(uint32_t(hd-1),5);put(uint32_t(hc-4),4);for(int i=0;i<hc;i++)put(cl[size_t(O[i])],3);for(auto &q:r){put(cc[size_t(q.s)],cl[size_t(q.s)]);if(q.b)put(uint32_t(q.x),q.b);}
  for(auto &q:t){if(!q.at){put(lc[size_t(q.len)],L[size_t(q.len)]);continue;}const int l=ls(q.len),d=ds(q.at);put(lc[size_t(257+l)],L[size_t(257+l)]);if(LX[l])put(uint32_t(q.len-LB[l]),LX[l]);put(dc[size_t(d)],E[size_t(d)]);if(DX[d])put(uint32_t(q.at-DB[d]),DX[d]);}put(lc[256],L[256]);if(have)put(0,8-have);return o;
}
}
