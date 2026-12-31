// 满屏自适应的画布和三个算式。规则见 交接/满屏.md。纯 C，不依赖任何系统，安卓也用这一份。
// 画布随屏幕变，永远包住中间一块 1920×1080，原点在左上角，y 向下。所有场景、界面、输入都用画布坐标。
#pragma once
#include <math.h>
#include <stdio.h>
#include <string.h>
#define MIDDLE_W 1920.f                                    // 中间那块的设计尺寸，不是屏幕尺寸
#define MIDDLE_H 1080.f
typedef struct{float x,y,w,h;}ScreenBox;
enum{EDGE_LEFT=1,EDGE_RIGHT=2,EDGE_TOP=4,EDGE_BOTTOM=8};
typedef struct{
    float w,h;                                             // 画布宽高，一边正好等于中间那块，另一边只多不少
    float left,top,right,bottom;                           // 安全边距：刘海、圆角、手势条占掉多少，画布单位
    float ui,tap;                                          // 界面倍数，Mac 是 1；能点的东西至少多宽多高，画布单位，用鼠标的机器是 0
    int pxW,pxH;                                           // 屏幕实际像素
    int strip;                                             // 系统的时间、信号、电量竖着排在右上角，没收起来（折叠机展开，用 LiveContainer 这类壳子装的）
}Screen;
// 屏幕多少像素、多少点，安全边距几点，是不是用手指。只有外壳调
static inline Screen screen_make(int pxW,int pxH,float ptW,float ptH,float left,float top,float right,float bottom,int finger){
    Screen s={.pxW=pxW,.pxH=pxH};const float k=fmaxf(MIDDLE_W/ptW,MIDDLE_H/ptH);   // 一点等于几个画布单位
    s.w=ptW*k;s.h=ptH*k;s.left=left*k;s.top=top*k;s.right=right*k;s.bottom=bottom*k;
    // 折叠机展开（952 点宽，合着才 678）本来右边不用让；让出一条，就是系统那几样露着。只问状态栏不行，这面屏上它露着也报“收了”（内测 某位玩家，模拟器上一样）。合着那面横拿，系统不画它
    if(finger&&right>=40&&left<40&&ptW>=800&&ptW<1.9f*ptH)s.strip=1;
    s.ui=finger?fmaxf(1,.6f*k):1;s.tap=finger?44*k:0;return s;   // 一个设计单位在手机上不小于 0.6 点，相当于 11 英寸 iPad 上看到的大小
}
// 出图和自检指定屏幕：“宽x高”是 Mac 的样子，“宽x高@点数”是手机、平板的样子，点数是画面有多少点宽。例如 2368x1088@874、1920x1440@1366。
// 安全边距不照常见的来，就在后面写明左上右下几点，例如 iPhone Duo 合着是 2034x1398@678,0,0,84,20，转半圈 2034x1398@678,84,0,0,20；系统那一条露着的，末尾再加一个 1：2669x1878@952,0,0,84,34,1
static inline Screen screen_named(const char *t){
    int w=1920,h=1080;float pt=0;if(t)sscanf(t,"%dx%d@%f",&w,&h,&pt);if(pt<=0)return screen_make(w,h,w,h,0,0,0,0,0);
    const char *m=strchr(t,',');if(m){float e[4]={0};int strip=0;sscanf(m,",%f,%f,%f,%f,%d",e,e+1,e+2,e+3,&strip);Screen s=screen_make(w,h,pt,pt*h/w,e[0],e[1],e[2],e[3],1);s.strip|=strip;return s;}
    const int tall=w>h*1.9f,home=!tall&&w>h*1.7f;const float side=tall?62:0;return screen_make(w,h,pt,pt*h/w,side,tall||home?0:24,side,home?0:20,1);      // home：带主屏幕键的老手机（iPhone SE），16:9，四边都不用让
}
// 横拿的手机左右两边有开孔（灵动岛、刘海）时，挂在边上的东西能放在哪：lo 以上、hi 以下，再让开圆角 corner。没有开孔还回 0。
// 系统不说开孔多大，照安全边距认：两边都让 55 点以上的是灵动岛，长 126 点；45 点上下的是刘海，从 172 点（13 以后、16e）到 240 点（11、XR）都有，系统也不说是哪种，按最长的算（长度量自模拟器带的开孔图）
typedef struct{float lo,hi,corner;}ScreenHole;
static inline int screen_hole(const Screen *s,ScreenHole *o){
    const float k=s->tap/44,in=k>0?s->left/k:0;if(in<40||s->right<40*k||s->w<1.9f*s->h)return 0;
    const float half=in>=55?69:120;o->lo=s->h/2-half*k;o->hi=s->h/2+half*k;
    o->corner=(in-sqrtf(in*in-(in-3)*(in-3)))*k;return 1;             // 圆角半径和让开的边距差不多；边上被切掉不到 3 点的地方算起
}
// 开孔在一个角上的屏（iPhone Duo 合着横拿）：孔在右下角，转半圈就在左上角。系统把有孔那一整条边都划成不能放，让出 84 点；别的边一点不让。
// 其实只有那个角碰得着：离两边 29 到 67 点，这里留到 72 点（量自模拟器截图）。还回孔在哪个角，0 是没有；reach：从那两条边往里多远以内别放东西
static inline int screen_nook(const Screen *s,float *reach){
    const float k=s->tap/44;if(reach)*reach=72*k;if(k<=0||s->w>=1.9f*s->h)return 0;
    return s->right>=40*k&&s->left<40*k?EDGE_RIGHT|EDGE_BOTTOM:s->left>=40*k&&s->right<40*k?EDGE_LEFT|EDGE_TOP:0;
}
// 贴这条边、这个角（EDGE_* 的写法，0 是正中）的东西照哪块屏幕排：碰不着那个孔的，不用跟着让
static inline Screen screen_clear(const Screen *s,int edge){
    Screen o=*s;const int at=screen_nook(s,0);if(s->strip&&edge&EDGE_RIGHT)return o;      // 右上角压着系统的时间和信号：贴右边的整条都让
    if(at&EDGE_BOTTOM&&!(edge&EDGE_BOTTOM)&&edge!=EDGE_RIGHT)o.right=o.left;if(at&EDGE_TOP&&(!(edge&(EDGE_TOP|EDGE_LEFT))||edge&(EDGE_RIGHT|EDGE_BOTTOM)))o.left=o.right;return o;
}
// 中间那块在画布上的位置。原程序排版的页面摆在这里
static inline ScreenBox screen_middle(const Screen *s){ScreenBox b={(s->w-MIDDLE_W)/2,(s->h-MIDDLE_H)/2,MIDDLE_W,MIDDLE_H};return b;}
// 贴边：横竖各给一条边，没给的那个方向居中。dx、dy 从安全边距往里量，居中时是往右、往下；尺寸和偏移都按设计单位给，倍数已经乘好
static inline ScreenBox screen_pin(const Screen *on,int edge,float dx,float dy,float w,float h){
    const Screen clear=screen_clear(on,edge),*const s=&clear;ScreenBox b={0,0,w*s->ui,h*s->ui};dx*=s->ui;dy*=s->ui;
    b.x=edge&EDGE_LEFT?s->left+dx:edge&EDGE_RIGHT?s->w-s->right-dx-b.w:(s->left+s->w-s->right-b.w)/2+dx;
    b.y=edge&EDGE_TOP?s->top+dy:edge&EDGE_BOTTOM?s->h-s->bottom-dy-b.h:(s->top+s->h-s->bottom-b.h)/2+dy;
    return b;
}
// 底图铺满：等比放大到盖满，多的裁掉，焦点尽量靠画面正中，但不露边。画布上的点＝底图上的点×k＋(x,y)，行人和动态物用同一个
typedef struct{float k,x,y;}ScreenCover;
static inline ScreenCover screen_cover(const Screen *s,float w,float h,float fx,float fy){   // 底图宽高；焦点 0–1，默认 .5,.5
    ScreenCover c;c.k=fmaxf(s->w/w,s->h/h);
    c.x=fminf(0,fmaxf(s->w-w*c.k,s->w/2-fx*w*c.k));c.y=fminf(0,fmaxf(s->h-h*c.k,s->h/2-fy*h*c.k));return c;
}
