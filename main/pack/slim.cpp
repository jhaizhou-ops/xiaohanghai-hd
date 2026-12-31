// 船模打包时用的一小段，编译成动态库由 slim.py 调。
#include <cstdint>
#include <vector>
#include <simd/simd.h>
using namespace std;
struct V{float x,y,z;uint32_t m;float u,v;};
// 每个顶点朝哪边：1–6 是后前下上左右，0 都不是。和 sea.h 的 thin 从前在程序里算的是同一段，末位都要一样，所以不拿 numpy 算
extern "C" void ways(const V *v,int many,const uint32_t *id,int n,uint8_t *out){
    vector<simd_float3> lean(many,simd_float3{});const auto at3=[&](uint32_t i){const float *q=(const float*)(v+i);return simd_make_float3(q[0],q[1],q[2]);};
    for(int i=0;i+2<n;i+=3){const uint32_t *t=id+i;const auto n3=simd_cross(at3(t[1])-at3(t[0]),at3(t[2])-at3(t[0]));for(int k=0;k<3;k++)lean[t[k]]+=n3;}
    for(int i=0;i<many;i++){const auto n3=lean[i],a=simd_abs(n3);const float l=.8f*simd_length(n3);out[i]=0;if(l>0)for(int k=0;k<3;k++)if(a[k]>l)out[i]=uint8_t(2*k+(n3[k]>0)+1);}
}
