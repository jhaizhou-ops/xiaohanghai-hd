// 按时刻表走路的行人。规则：不许半路出现或消失——每条路的两端都在遮挡物后面或画面外；
// 人在画面上走的方向和距离由片段里踩地那只脚决定（crowd/gait.h），所以脚钉在地上。
// 路线和遮挡都标在 rig/paint/scenes.py；时刻表 CYCLE 秒一轮，由 timetable.py 排出并逐帧查过不相撞。
#pragma once
#include "crowd/gait.h"
enum { CYCLE=240, WALKER=90 };                          // 层号 90 以上＝走路的人，着色器走 parader()
typedef struct { float x,y,ex,ey; int layer; float light[9]; int bends; float via[10][2]; } Way;   // 绘图坐标；朝哪边走由端点次序决定；via=中途折点；layer 只用来选标尺
typedef struct { short role,way; float start; } Turn;
typedef struct { const Way *way; const Turn *turn; int turns,atlas; } Parade;
// 某人走某条路。朝向按地面真实角度比（画面上横 73、纵 25 都是一米多的同一段路），镜不镜像取差得少的那边。
// 横着走的：角度差由腿部随地面倾斜补足（lean）；朝纵深走的：两脚左右几乎不分，不倾斜，差的几度靠选人控制。
typedef struct { float flip,lean,rate,skew,step; int deep; } Tread;
static float heading(float dx,float dy){return atan2f(dy/25,dx/73);}
static float turnBy(float a,float b){float d=remainderf(a-b,6.2831853f);return d*57.29578f;}
static const float *wayPoint(const Way *w,int i){return i==0?&w->x:i>w->bends?&w->ex:w->via[i-1];}
// 路上某一段的朝向差；fraction 返回这段占全程多长
static float bendSkew(const Way *w,int i,const float *g,int flip,float *fraction){
    const float *a=wayPoint(w,i),*b=wayPoint(w,i+1);float all=0;
    for(int k=0;k<=w->bends;k++){const float *m=wayPoint(w,k),*n=wayPoint(w,k+1);all+=hypotf(n[0]-m[0],n[1]-m[1]);}
    *fraction=hypotf(b[0]-a[0],b[1]-a[1])/all;return turnBy(heading(b[0]-a[0],b[1]-a[1]),heading(flip*g[0],g[1]));
}
static Tread tread(const float (*gait)[2],int role,const Way *w){
    float dx=w->ex-w->x,dy=w->ey-w->y,mx=gait[role][0],my=gait[role][1],best[2]={0,0};
    // 折线取最差的一段；不到全程 15% 的小弯不算
    for(int m=0;m<2;m++)for(int i=0;i<=w->bends;i++){float f,d=bendSkew(w,i,gait[role],m?-1:1,&f);if(f>.15f&&fabsf(d)>fabsf(best[m]))best[m]=d;}
    Tread k={.flip=fabsf(best[1])<fabsf(best[0])?-1:1,.deep=fabsf(my)>.9f*fabsf(mx)};
    k.skew=best[k.flip<0];
    k.lean=k.deep?0:dy/dx*k.flip-my/mx;                   // 片段坐标里 y+=lean*x
    k.step=k.deep?fabsf(my):fabsf(mx);                    // 每周期走多少：横走看横移，纵深看纵移
    float metres=1.304f*hypotf(mx/73,(my+k.lean*mx)/25);
    // 真人闲走：每分钟约 96 步（每秒 .80 个周期），各人上下差 5%；步子大的放慢，不超过 1.15 米/秒。
    // 步幅由脚决定，不许拿步频去凑速度：小步快走像赶路，真人走得慢时步频也低
    float cadence=.80f*(1+.05f*sinf(2.4f*role+.7f*w->x));
    k.rate=fmaxf(.70f,fminf(cadence,1.15f/metres));return k;
}
static float parade_span(const StreetCue *q,const Way *w,const Tread *k,float seconds,float *px,float *py,float *size,float *cycles,float *slope){
    enum { FINE=64 };
    const Ground *g=groundOf(q,w->layer,w->x);
    float at=k->rate*seconds,sum=0;
    for(int s=0;s<=w->bends;s++){
        const float *a=wayPoint(w,s),*b=wayPoint(w,s+1);int fine=w->bends?24:FINE;
        float go=fabsf(k->deep?b[1]-a[1]:b[0]-a[0]);
        for(int i=0;i<fine;i++){
            float u=(i+.5f)/fine,h=bodyScale(g,a[1]+u*(b[1]-a[1]));
            float d=go/fine/(k->step*h);
            if(sum+d>=at){
                u=(i+(at-sum)/d)/fine;
                *px=a[0]+u*(b[0]-a[0]);*py=a[1]+u*(b[1]-a[1]);*size=bodyScale(g,*py);*cycles=at;
                if(slope){                                // 拐弯处前后各半米内渐变，倾角不跳
                    float t=(b[1]-a[1])/(b[0]-a[0]),r=30**size;
                    float before=hypotf(*px-a[0],*py-a[1]),after=hypotf(b[0]-*px,b[1]-*py);
                    if(s>0&&before<r){const float *z=wayPoint(w,s-1);t+=(1-before/r)*.5f*((a[1]-z[1])/(a[0]-z[0])-t);}
                    if(s<w->bends&&after<r){const float *z=wayPoint(w,s+2);t+=(1-after/r)*.5f*((z[1]-b[1])/(z[0]-b[0])-t);}
                    *slope=t;
                }
                return -1;
            }
            sum+=d;
        }
    }
    return sum/k->rate;                                   // 已走完：返回全程用时
}
// 拐弯镜头：路的一头接一段在实景里拍好的片子（rig/paint/turn.py），走路的人和片子在同一处、同一个步态相位上换手。
// first=1 片子在前（从街口走出来），0 片子在后（拐进街口）；row 是图集行，x,y 是换手处脚的位置。
typedef struct { short scene,way,role,row,first,frames; float seconds,x,y; } Bend;
#include "crowd/bends.h"
static const Bend *bendOf(int scene,int way,int role){
    for(const Bend *b=BENDS;b->row;b++)if(b->scene==scene&&b->way==way&&b->role==role)return b;
    return 0;
}
// age 秒时的样子：-1 在走，-2 在片子里（*cycles 是片子进度），>=0 已离开，值是全程用时
static float parade_at(const StreetCue *q,const Way *w,const Tread *k,const Bend *b,float age,float *px,float *py,float *size,float *cycles,float *slope){
    if(!b)return parade_span(q,w,k,age,px,py,size,cycles,slope);
    float walk=parade_span(q,w,k,1e6f,px,py,size,cycles,0),shot=b->first?age:age-walk,on=b->first?age-b->seconds:age;
    if(shot>=0&&shot<b->seconds){
        *px=b->x;*py=b->y;*size=bodyScale(groundOf(q,w->layer,w->x),b->y);*cycles=shot/b->seconds*(b->frames-1)/b->frames;if(slope)*slope=0;return -2;
    }
    if(age>=walk+b->seconds)return walk+b->seconds;
    float r=parade_span(q,w,k,on,px,py,size,cycles,slope);
    if(!b->first){float all=k->rate*walk;*cycles+=ceilf(all)-all;}      // 走到换手处正好是片子第一帧的姿势
    return r<0?r:-1;
}
#include "cities/ways.h"
#include "crowd/timetable.h"
static void parade(StreetCue *q,int scene){
    const Parade *a=PARADE+scene;
    float now=fmodf(q->seconds,CYCLE);
    for(int i=0;i<a->turns;i++){
        const Way *w=a->way+a->turn[i].way;
        Tread k=tread(GAITS[a->atlas],a->turn[i].role,w);
        const Bend *b=bendOf(scene,a->turn[i].way,a->turn[i].role);
        float age=now-a->turn[i].start,x,y,h,phase,slope,r;const float *g=GAITS[a->atlas][a->turn[i].role];
        if(age<0)age+=CYCLE;
        if((r=parade_at(q,w,&k,b,age,&x,&y,&h,&phase,&slope))>=0)continue;
        if(r==-2){stage_ped(q,(Pedestrian){x,y,h,phase,b->row,1,1,WALKER+10.5f});continue;}      // 片子自带遮挡，不再遮一次
        if(w->bends&&!k.deep)k.lean=slope*k.flip-g[1]/g[0];
        float u=8*hypotf(x-w->x,y-w->y)/hypotf(w->ex-w->x,w->ey-w->y);int j=u<7?(int)u:7;
        float light=w->light[j]+(u-j)*(w->light[j+1]-w->light[j]);
        // 层号的小数带着倾角，绘制时取回（folkActor）
        stage_ped(q,(Pedestrian){x,y,h,phase,a->turn[i].role,k.flip,light,WALKER+.5f+.5f*fminf(.9f,fmaxf(-.9f,k.lean))});
    }
}
