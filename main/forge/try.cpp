// 自查：几条起手船各阶段造一遍，报点数、耗时、吃水，查坏数。
#include "build.h"
#include <chrono>
#include <cstdio>
using namespace forge;
extern "C" const char *forge_start(int type,int shell,int crest);
static int starts(){                                         // 四十七张起手图纸：都有、读得进、存了不走样、造得出、浮得稳
  static const int more[13][2]={{28,4},{28,5},{29,6},{29,7},{15,8},{8,9},{15,10},{4,11},{23,12},{22,13},{14,14},{25,15},{5,16}};int bad=0,most=0,n=0;std::string big;
  for(int k=0;k<47;k++){const int t=k<34?k:more[k-34][0],s=k<34?0:more[k-34][1];const char *x=forge_start(t,s,0);Plan p,q;if(!x||!read(x,p)||!read(write(p),q)||write(q)!=write(p)||(s&&x==forge_start(t,0,0))){printf("RED 起手图纸 %d_%d\n",t,s);bad++;continue;}
    for(int far=0;far<2;far++){Built b=build(p,WHOLE,far,false);int nan=0;for(size_t i=b.table;i<b.v.size();i++)nan+=!(std::isfinite(b.v[i].x)&&std::isfinite(b.v[i].y)&&std::isfinite(b.v[i].z));if(nan||b.gm<.35f||std::fabs(b.heel)>.02f){printf("RED %d_%d %s 坏数 %d 稳 %.2f 歪 %.3f\n",t,s,p.name.c_str(),nan,b.gm,b.heel);bad++;}if(!far&&b.triangles>most)most=b.triangles,big=p.name;}n++;}
  if(forge_start(99,0,0)||forge_start(15,2,0)!=forge_start(15,0,0)||std::string(forge_start(15,0,1)).find("\nart")!=std::string::npos)puts("RED 没配过的该回空、不认得的壳该回底船"),bad++;printf("起手图纸 %d 张，三角最多 %d（%s），坏 %d\n",n,most,big.c_str(),bad);return bad;}
int main(){int bad=starts();for(int k=0;k<STARTERS;k++)for(int st=0;st<3;st++)for(int far=0;far<2;far++){Plan p=starter(k),q;if(!read(write(p),q)||write(q)!=write(p)){puts("RED 图纸存取不一样");bad++;}
  auto t=std::chrono::steady_clock::now();Built b=build(p,Step(st),far,true);const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();int nan=0,oob=0;for(size_t i=b.table;i<b.v.size();i++)nan+=!(std::isfinite(b.v[i].x)&&std::isfinite(b.v[i].y)&&std::isfinite(b.v[i].z));for(auto i:b.i)oob+=i>=b.v.size();bad+=nan+oob;
  printf("%-14s 阶段%d %s 三角 %7d 点 %7zu %6.1f 毫秒  沉 %.2f 斜 %.3f 歪 %.3f 吨 %.0f 稳 %.2f 坏 %d\n",p.name.c_str(),st,far?"远":"近",b.triangles,b.v.size(),ms,b.sink*b.metre,b.trim,b.heel,b.tons,b.gm,nan+oob);}  Plan g=starter(2);for(int fine=0;fine<3;fine++){auto t=std::chrono::steady_clock::now();build(g,WHOLE,false,fine==2);printf("盖伦 %s %.1f 毫秒\n",fine==0?"头一回，不烤遮挡":fine==1?"再来，泥没动":"烤遮挡",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());}return bad>0;}
