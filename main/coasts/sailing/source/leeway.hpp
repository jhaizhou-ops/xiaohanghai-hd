#pragma once
// 玩家自己掌舵才走得进去的那圈近岸的水。拦船用的海图是方格子，画面上的岸往里收了、河口画成了水，照海图拦就像撞上空气墙（内测 某位玩家）。
// leeway.bin 是离线量出来的（main/qa/空气墙/扫.sh）：离画出来的岸和露头的礁石都有 14、原版那一点也走得动、又连着外海。
// 文件：几格 u32，格号由小到大 u32×几格，然后每格 M×M 个字节，12 一点，右边和下边也带上。离走不过去的地方多远，走得动处 ≥14
#include <cmath>
#include <cstdint>
struct Leeway{
    static constexpr int N=8,M=N+1;
    static uint8_t pack(float r){r=r+12;return uint8_t(r<0?0:r>47?47:r);}      // −12 到 35，一档一个单位，往小里取
    static float room(uint8_t v){return v-12.f;}
    const uint32_t *id=nullptr;const uint8_t *at=nullptr;uint32_t n=0;
    const uint8_t *cell(uint32_t k)const{uint32_t a=0,b=n;while(a<b){const uint32_t m=(a+b)/2;if(id[m]<k)a=m+1;else b=m;}return a<n&&id[a]==k?at+size_t(a)*M*M:nullptr;}
    // 没存的格子回 −12：那儿不是陆地就是海图自己答得一样好。一格把四边上的点都带着，跟没存的邻格接得上
    double read(double x,double y,int W)const{
        if(!n||!(y>=0))return -12;x/=96;y/=96;const double i=std::floor(x),j=std::floor(y);const uint8_t *c=cell(uint32_t(j)*W+uint32_t((long(i)%W+W)%W));if(!c)return -12;
        const double u=(x-i)*N,v=(y-j)*N;const int p=u<N-1?int(u):N-1,q=v<N-1?int(v):N-1;const double a=u-p,b=v-q;c+=q*M+p;return (1-b)*((1-a)*room(c[0])+a*room(c[1]))+b*((1-a)*room(c[M])+a*room(c[M+1]));
    }
};
