#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
using namespace std;
struct V {float x,y,z,a,b,c,d,e,f,mask;};
inline float ed(V a, V b, V c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
extern "C" void draw(int w,int h,V *v,int *tri,int n,unsigned char *out0,unsigned char *out1,int S){
 vector<V> pix(w*h);
 for(int j=0;j<n;j++,tri+=3){
    V a=v[tri[0]],b=v[tri[1]],c=v[tri[2]];
    float area=ed(a,b,c);if(fabs(area)<.0001) continue;
    int xx=max(0,int(min({a.x,b.x,c.x}))),yy=max(0,int(min({a.y,b.y,c.y})));
    int X=min(w,int(max({a.x,b.x,c.x}))+1),Y=min(h,int(max({a.y,b.y,c.y}))+1);
    float ia=1/area;
    for (int y=yy;y<Y;y++) for(int x=xx;x<X;x++){
       V p={(float)x+.5f,(float)y+.5f};
       float u=ed(b,c,p)*ia,t=ed(c,a,p)*ia,s=1-u-t;
       if(min({u,t,s})<-.00001)continue;
       V& r=pix[y*w+x];float z=u*a.z+t*b.z+s*c.z;if(r.z>=z)continue;
       r.z=z; r.mask=a.mask;
       for(int i=3;i<9;i++) ((float*)&r)[i]=u*((float*)&a)[i]+t*((float*)&b)[i]+s*((float*)&c)[i];
    }
 }
 for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){
    int i=y*w+x;V r=pix[i];if(!r.mask)continue;
    float ink=0;
    for(int k:{-1,1,-w,w}){
      V f=pix[i+k];
      if(!f.mask)ink=1;
      else if(r.z-f.z>.055f || (r.mask!=f.mask && r.z>=f.z))ink=max(ink,.77f);
      if(S>3){
        V g=pix[i+2*k];if(!g.mask)ink=max(ink,.89f);
        else if(r.z-g.z>.07f)ink=max(ink,.65f);
      }
    }
    for(int j=0;j<3;j++){
       float B=(&r.a)[j],C=(&r.d)[j];
       out0[4*i+j]=clamp(B*(1-.55f*ink)+ink*(21-j),0.f,255.f);
       out1[4*i+j]=clamp(C*(1-.72f*ink)+ink*(27-j),0.f,255.f);
    }
    out0[4*i+3]=out1[4*i+3]=255;
 }
}
