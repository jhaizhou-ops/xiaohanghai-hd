#include <CoreGraphics/CoreGraphics.h>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <random>
using namespace std;
constexpr int n=4,W=360*n,H=270*n;
static unsigned char pixels[H][W][4];
CGContextRef c;
void color(unsigned hex){
    double r=(hex>>16)/255.,g=((hex>>8)&255)/255.,b=(hex&255)/255.;
    CGContextSetRGBFillColor(c,r,g,b,1); CGContextSetRGBStrokeColor(c,r,g,b,1);
}
void rect(float x,float y,float w,float h,unsigned col){
    color(col);CGContextFillRect(c,CGRectMake(x,y,w,h));
}
void dot(float x,float y,float r,unsigned col){
    color(col);CGContextFillEllipseInRect(c,CGRectMake(x-r,y-r,2*r,2*r));
}
void shield(float x,float y,float w,float h,unsigned col){
    color(col);CGContextBeginPath(c);CGContextMoveToPoint(c,x-w,y);
    CGContextAddLineToPoint(c,x+w,y);CGContextAddLineToPoint(c,x+w,y+h*.57);
    CGContextAddCurveToPoint(c,x+w,y+h*.83,x+w*.55,y+h,x,y+h);
    CGContextAddCurveToPoint(c,x-w*.55,y+h,x-w,y+h*.83,x-w,y+h*.57);
    CGContextClosePath(c);CGContextFillPath(c);
}
void castle(float x,float y){
   rect(x-6,y-1,12,6,0x613b24);
   for(int i=-1;i<=1;i++)rect(x+4*i-1.6,y-6+2*abs(i),3.2,7,0x673716);
   for(int i=-1;i<=1;i++)rect(x+4*i-1.3,y-5.5+2*abs(i),2.6,6,0xffda75);
   rect(x-5.4,y-1,10.8,5,0xf3be52);rect(x-1.1,y+1,2.2,3,0x804820);
}
int main(){
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    c=CGBitmapContextCreate(pixels,W,H,8,4*W,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGContextScaleCTM(c,n,n);CGContextTranslateCTM(c,0,270); CGContextScaleCTM(c,1,-1);
    rect(0,0,360,270,0xe6dfc9);
    rect(0,0,10,270,0xb4a389);rect(10,0,3,270,0xf2e9cd);
    for(int y:{1,264})rect(0,y,360,4,0xbeb59f);
    rect(355,0,5,270,0xb6a993);
    for(int x=0;x<360;x+=7)for(int y:{5,264})rect(x,y,3.7,1.4,0x91826e);
    for(int y=0;y<270;y+=7)rect(14,y,1.5,4,0x998c73);
    // Castilian towers on the red bordure, five quinas with five bezants apiece.
    shield(180,80,71,151,0x593825);
    shield(180,82,68.5,146,0x9a3025);
    shield(180,102,48.5,107,0x69291c);
    shield(180,104,46.5,103,0xf3ebd8);
    for(auto xy:{pair{180,108},pair{152,141},pair{180,141},pair{208,141},pair{180,174}}){
        int x=xy.first,y=xy.second;
        shield(x,y,11.4,26,0x1c3e62);
        for(int k=-1;k<=1;k+=2)for(int j=-1;j<=1;j+=2)dot(x+k*5,y+12+j*6,1.81,0xf9f3dd);
        dot(x,y+12,1.9,0xf9f3dd);
    }
    for(auto xy:{pair{122,92},pair{180,92},pair{238,92},pair{122,146},pair{238,146},pair{142,199},pair{218,199}}){
        CGContextSaveGState(c);CGContextTranslateCTM(c,xy.first,xy.second);CGContextScaleCTM(c,1.43,1.48);castle(0,0);CGContextRestoreGState(c);
    }
    // Gold open crown, with no arches above the leaves.
    for(int pass=0;pass<2;++pass){
      float g=pass?0:2.25;unsigned brass=pass?0xd6a346:0x5c4025;
      for(int i=-2;i<=2;i++){
        float x=180+27*i, y=49+(abs(i)==1?6:0);
        rect(x-3-g,y,6+2*g,21+2*g,brass);
        dot(x,y-4,6+g,brass);dot(x-6,y+3,4+g,brass);dot(x+6,y+3,4+g,brass);
        if(pass)dot(x,y-5,2.6,0xfbed9d);
        if(i<2)dot(x+13.5,y+13,7+g,brass);
      }
      rect(123-g,64-g,114+2*g,11+2*g,brass);
    }
    rect(123,67,114,2.6,0xffda82);rect(122,75,116,2,0xecca6d);
    for(int i=-2;i<=2;i++)dot(180+i*23,70,2.7,i%2?0x204766:0x8b3327);
    CGContextRelease(c);
    mt19937 rng(446);
    auto noise=[&](){return uniform_real_distribution<float>(-1,1)(rng);};
    float warp[360],weft[270];
    for(float &v:warp)v=4*noise();
    for(float &v:weft)v=4*noise();
    FILE *f=fopen("assets/pavilion.rgba","wb");
    for(int j=0;j<270;j++)for(int i=0;i<360;i++){
        float grain=warp[i]+weft[j]+9*noise()+3*sin(.117*i+.17*j)+2.2*sin(.05*i-.11*j);
        for(int ch=0;ch<3;ch++){
            int sum=0;for(int a=0;a<n;a++)for(int b=0;b<n;b++)sum+=pixels[j*n+a][i*n+b][ch];
            fputc(clamp((int)(sum/float(n*n)+grain),0,255),f);
        }fputc(255,f);
    }
    fclose(f);CGColorSpaceRelease(space);
}
