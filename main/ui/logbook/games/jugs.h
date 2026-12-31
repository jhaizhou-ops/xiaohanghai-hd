// 量水 174b50：三个子按钮就是三只杯子，每个 +0x60 现在多少、+0x68 装多少（100、70、30 制）。+0x258 拿着哪只，+0x278 会示范的人，+0x280 示范过几回，+0x284 步数，+0x248 动作还剩几拍
static int *jugAt(int i){return (int*)(denOf(denChild(i))+0x60);}
void jug_read(JugState *s){for(int i=0;i<3;i++){const int *j=jugAt(i);s->now[i]=j[0]/10;s->most[i]=j[2]/10;}const uint8_t *h=*(uint8_t**)(denView+0x258);s->held=-1;for(int i=0;i<3;i++)if(h&&h==denOf(denChild(i)))s->held=i;s->busy=*(int*)(denView+0x248)>=0||den.wet;s->teacher=*(void**)(denView+0x278)!=NULL;}
static void jugBeat(void *m){int *left=(int*)(denView+0x248);if(den.wet&&*left<2)*left=2;CALL(void,0x171a00,void*)(m);}   // 同伴示范：原来半秒倒一步，等画面上这一步倒完再下一步
static void jugShow(uint8_t *v){(void)v;denBeat=0x248;}
// 杯子的样子：里侧多宽是从画上量的（cells.h 的 CUP_R），积起来就知道装几成水有多高。装满停在金口下沿
#include "cells.h"
#define CUP_DEEP .732f
#define CUP_FULL .905f
static float cupWide(float t){const float k=sqrtf(fmaxf(0,fminf(1,t)))*32;const int i=k<31?(int)k:31;return CUP_R[i]+(CUP_R[i+1]-CUP_R[i])*(k-i);}
static float cupLevel(float f){static float sum[201];if(!sum[200])for(int i=1;i<=200;i++){const float r=cupWide((i-.5f)/200);sum[i]=sum[i-1]+r*r;}const float v=f*sum[(int)(CUP_FULL*200)];int i=0;while(i<199&&sum[i+1]<v)i++;return f<=0?0:(i+(v-sum[i])/(sum[i+1]-sum[i]))/200;}
static const float CUP_SIZE[3]={1,.888f,.669f},CUP_X[3]={770,1290,1745},CUP_Y=1064,CUP_TALL=410;   // 按 10∶7∶3 的容积；底图上站在哪
static void jugsFrame(double now,float dt){
    static float level[3],x[3],y[3],lean[3],wave[3];static struct{int from,to;float a0,a1,b0,b1;}queue[12];static int in,out,was[3],fresh;static double at;static int running_;
    if(!denView){if(!den.solo)fresh=0;else if(fresh){den.cups=3;for(int i=0;i<3;i++)den.cup[i].alpha=fmaxf(0,den.cup[i].alpha-dt*2.2f);}return;}
    JugState s;for(int i=0;i<3;i++){const int *j=jugAt(i);s.now[i]=j[0];s.most[i]=j[2];}const uint8_t *h=*(uint8_t**)(denView+0x258);int held=-1;for(int i=0;i<3;i++)if(h&&h==denOf(denChild(i)))held=i;
    if(!fresh){fresh=1;in=out=0;running_=0;for(int i=0;i<3;i++){level[i]=(float)s.now[i]/s.most[i];was[i]=s.now[i];x[i]=CUP_X[i];y[i]=CUP_Y;lean[i]=wave[i]=0;}}
    int from=-1,to=-1,moved=0;for(int i=0;i<3;i++)if(s.now[i]!=was[i]){moved++;if(s.now[i]<was[i])from=i;else to=i;}
    if(moved==2&&from>=0&&to>=0&&in-out<12){typeof(queue[0]) *q=queue+in++%12;q->from=from;q->to=to;q->a0=(float)was[from]/s.most[from];q->a1=(float)s.now[from]/s.most[from];q->b0=(float)was[to]/s.most[to];q->b1=(float)s.now[to]/s.most[to];}
    else if(moved){in=out=running_=0;for(int i=0;i<3;i++)level[i]=(float)s.now[i]/s.most[i];}                        // 重来：水回到大杯
    for(int i=0;i<3;i++)was[i]=s.now[i];
    float tx[3],ty[3],tl[3];for(int i=0;i<3;i++){tx[i]=CUP_X[i];ty[i]=CUP_Y-(held==i&&!running_?46+4*sinf(now*2.4):0);tl[i]=0;}
    den.stream[0]=0;den.wet=in!=out;
    if(held>=0&&!running_&&den.dragX>0){tx[held]=den.dragX;ty[held]=den.dragY;}
    if(in!=out){typeof(queue[0]) *q=queue+out%12;const float hurry=in-out>1?2.f:1.f;if(!running_){running_=1;at=0;}at+=dt*hurry;
        const int f=q->from,t=q->to,side=CUP_X[f]<CUP_X[t]?1:-1;const float go=.42f,run=.40f+.55f*fabsf(q->a0-q->a1)*CUP_SIZE[f],back=.40f,T=at;
        const float k=T<go?0:T<go+run?den_ease((T-go)/run)*.35f+(T-go)/run*.65f:1;level[f]=q->a0+(q->a1-q->a0)*k;level[t]=q->b0+(q->b1-q->b0)*k;
        const float R=cupWide(1)+.012f,spill=fminf(1.38f,atan2f((1-cupLevel(level[f]))*CUP_DEEP,R)+.05f),up=T<go?den_ease(T/go):T<go+run?1:1-den_ease((T-go-run)/back),a=side*spill*(T<go?den_ease((T-go*.45f)/(go*.55f)):T<go+run?1:1-den_ease((T-go-run)/(back*.5f)));
        const float S=CUP_TALL*CUP_SIZE[f],D=CUP_TALL*CUP_SIZE[t],lipx=CUP_X[t]-side*D*R*.18f,lipy=CUP_Y-D-46;        // 杯口沿悬在那只杯子上方
        const float c=cosf(a),n=sinf(a),rx=side*S*R,ry=-S;const float ox=lipx-(rx*c-ry*n),oy=lipy-(rx*n+ry*c);     // 杯脚转到哪，口沿才在那一点
        tx[f]=CUP_X[f]+(ox-CUP_X[f])*up;ty[f]=CUP_Y+(oy-CUP_Y)*up-60*sinf(up*M_PI);tl[f]=a;x[f]=tx[f];y[f]=ty[f];lean[f]=tl[f];
        if(T>go-.03f&&T<go+run){const float d=cupLevel(level[t]);den.stream[0]=lipx;den.stream[1]=lipy;den.stream[2]=lipx+side*9;den.stream[5]=CUP_Y-D*.955f;den.stream[3]=CUP_Y-D*(1-CUP_DEEP+CUP_DEEP*d);den.stream[4]=fminf(1,fminf((T-go+.03f)/.12f,(go+run-T)/.10f))*(5+7*fabsf(q->a0-q->a1));wave[t]=fminf(1,wave[t]+dt*6);if(!den.pour)den_sound(SND_POUR,.7f,(CUP_X[t]-1280)/1100);den.pour=1;}else den.pour=0;
        if(T>=go+run+back){out++;running_=0;level[f]=q->a1;level[t]=q->b1;den_sound(SND_CUP,.4f,(CUP_X[f]-1280)/1100);}
    }else den.pour=0;
    den.cups=3;const float g=1-expf(-dt*16);
    for(int i=0;i<3;i++){if(!(running_&&queue[out%12].from==i)){const float ox=x[i];x[i]+=(tx[i]-x[i])*g;y[i]+=(ty[i]-y[i])*g;lean[i]+=(tl[i]+fmaxf(-.22f,fminf(.22f,(x[i]-ox)*.012f))-lean[i])*g;wave[i]+=fabsf(x[i]-ox)*.01f;}wave[i]=fminf(1,wave[i])*expf(-dt*2.2f);
        const float S=CUP_TALL*CUP_SIZE[i];den.cup[i]=(DenCup){x[i],y[i],S,lean[i],cupLevel(level[i]),level[i],wave[i],s.most[i]/10,1,held==i||den.focus==i};for(int m=0;m<10;m++)den.cup[i].mark[m]=cupLevel(fminf(1,10.f*(m+1)/s.most[i]));
        const float up=fminf(1,(CUP_Y-y[i])/260);den.card[den.cards++]=(DenCard){.x=x[i]-S*.42f+10,.y=CUP_Y-S*.085f,.w=S*.9f,.h=S*.17f,.how=CARD_SHADE,.alpha=.62f*(1-.75f*up)};}
    den.top=running_?queue[out%12].from:held>=0?held:-1;
}
