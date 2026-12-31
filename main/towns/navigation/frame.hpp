#include <simd/simd.h>
#import <AppKit/AppKit.h>
#import <CoreText/CoreText.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace std;
struct Pix { unsigned char r,g,b,a; };
using Color=simd_float4;
static inline float sat(float x){return max(0.f,min(1.f,x));}
static inline Color over(Color a,Color b){return a+b*(1.f-a.w);}
static inline Color dye(float r,float g,float b,float a=1){return Color{r*a/255,g*a/255,b*a/255,a};}
struct Frame {
 int w,h;vector<Pix> pixels;
 Frame(int w,int h):w(w),h(h),pixels(w*h){}
 Frame(int w,int h,const char* path,bool keyed=false):Frame(w,h){
   FILE*f=fopen(path,"rb");if(!f||fread(pixels.data(),4,w*h,f)!=w*h)abort();fclose(f);
   for(auto &z:pixels) {
      float m=sat((float(z.a)-11)/241);
      float y=z.r*.26+z.g*.61+z.b*.13;
      z={(uint8_t)((.8*z.r+.2*y)*m+.5),(uint8_t)((.88*z.g+.12*y)*m+.5),(uint8_t)((.84*z.b+.16*y)*m+.5),(uint8_t)(m*255+.5)};
   }
 }
 Color get(int x,int y) const {
   if(x<0||y<0||x>=w||y>=h)return {};
   Pix z=pixels[x+y*w];return Color{float(z.r),float(z.g),float(z.b),float(z.a)}/255.f;
 }
 Color point(float x,float y) const{
    int i=floorf(x),j=floorf(y);float a=x-i,b=y-j;
    return (1-b)*((1-a)*get(i,j)+a*get(i+1,j))+b*((1-a)*get(i,j+1)+a*get(i+1,j+1));
 }
 void put(int x,int y,Color c){
   if(x>=w||y>=h||x<0||y<0)return;
   auto a=[](float q){return (uint8_t)(sat(q)*255+.5);};
   pixels[x+y*w]={a(c.x),a(c.y),a(c.z),a(c.w)};
 }
 void place(const Frame &src,float X,float Y,float W,float H,float l,float t,float r,float b, float tint=1, float opacity=1){
    int sa=max(2,min(8,int(ceilf(abs((r-l)/W))))), sb=max(2,min(8,int(ceilf(abs((b-t)/H)))));
    for(int j=max(0,int(Y));j<min(h,(int)ceil(Y+H));j++)for(int i=max(0,int(X));i<min(w,(int)ceil(X+W));i++){
       Color s={};
       for(int a=0;a<sa;a++)for(int q=0;q<sb;q++){
         float u=(i-X+(a+.5f)/sa)/W,v=(j-Y+(q+.5f)/sb)/H;
         if(u>=0&&u<1&&v>=0&&v<1)s+=src.point(l+(r-l)*u-.5f,t+(b-t)*v-.5f);
       }
       s*=opacity/(sa*sb);
       s.xyz*=tint;
       put(i,j,over(s,get(i,j)));
    }
 }
};
