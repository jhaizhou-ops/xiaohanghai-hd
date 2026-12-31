// 石墙 1330e0：九块石头是编号 0–8 的子按钮，+0x148 对了几步。原来的塌落、开门两段效果（132ae0）换成这里的
static const int WALL_ORDER[9]={4,7,6,4,0,3,1,5,2};
int wall_step(void){return *(int*)(denView+0x148);}
int wall_out(int i,int step){int n=0;for(int k=0;k<step;k++)n^=WALL_ORDER[k]==i;return n;}   // 第几步以后，这块在不在外头
static const float WALL_LEDGE[8][2]={{770,1150},{1790,1150},{560,1154},{2005,1154},{668,1088},{1895,1088},{455,1096},{2100,1096}};   // 拿下来的搁在石凳上，脚在哪；越后头的越靠里
static float wallAt_[9][2];
void wall_spot(int i,float *x,float *y,float *w,float *h){const DenCell *c=WALL_STONE+i;*w=c->w/2;*h=c->h/2;*x=WALL_AT[i][0]+*w;*y=WALL_AT[i][1]+*h;}
int wall_near(float x,float y){                            // 点的是哪一块：墙上的位置，或者搁在凳上的那块
    int to=-1;float best=1.35f;const int step=wall_step();for(int i=0;i<9;i++){float a,b,w,h;wall_spot(i,&a,&b,&w,&h);float d=fmaxf(fabsf(x-a)/w,fabsf(y-b)/h);if(wall_out(i,step))d=fminf(d,fmaxf(fabsf(x-wallAt_[i][0])/(w*.8f),fabsf(y-wallAt_[i][1]+h*.8f)/(h*.8f)));if(d<best){best=d;to=i;}}return to;
}
static void wallCard(const DenCell *c,float x,float y,float z,float dark,float turn,float alpha){den.card[den.cards++]=(DenCard){.x=x-c->w*z/2,.y=y-c->h*z,.w=c->w*z,.h=c->h*z,.u=c->u,.v=c->v,.uw=c->w,.vh=c->h,.alpha=alpha,.dark=dark,.turn=turn};}
static void wallFrame(double now,float dt){
    static struct{float t;int out,slot,set;}q[9];static int fresh,said;static double over;static int bad;(void)dt;
    if(denView){const int step=wall_step();over=0;said=0;if(!fresh){memset(q,0,sizeof q);for(int i=0;i<9;i++)q[i].slot=-1;fresh=1;}
        for(int i=0;i<9;i++){const int o=wall_out(i,step);if(o!=q[i].out){q[i].out=o;q[i].set=0;den_sound(SND_STONE,.7f,(WALL_AT[i][0]-1180)/1200);if(o){int used=0;for(int k=0;k<9;k++)if(k!=i&&q[k].slot>=0)used|=1<<q[k].slot;int s=0;while(s<7&&used>>s&1)s++;q[i].slot=s;}}}
        bad=den.last;
    }else{fresh=0;if(!over){over=now;if(den.end==1){q[2].out=1;q[2].set=0;q[2].slot=0;int used=0;for(int k=0;k<9;k++)if(k!=2&&q[k].slot>=0&&q[k].out)used|=1<<q[k].slot;while(used>>q[2].slot&1)q[2].slot++;}}}
    const float t=over?now-over:0;const int open=den.end==1&&!denView,fall=den.end==2&&!denView;const float sink=open?den_ease((t-1.25f)/2.3f):0;
    if(open){                                              // 顺序对了：中间这一整块沉进石凳后头
        const DenCell *c=WALL_SLAB;const float d=sink*c->h;if(d<c->h-2)den.card[den.cards++]=(DenCard){.x=WALL_DOOR[0]+(sink>0&&sink<1?1.6f*sinf(now*61):0),.y=WALL_DOOR[1]+d,.w=c->w,.h=c->h-d,.u=c->u,.v=c->v,.uw=c->w,.vh=c->h-d,.alpha=1};
        if(t>1.2f&&said<1){said=1;den_sound(SND_RUMBLE,.75f,0);}den.shake=.28f*(sink>0&&sink<1);
        for(int k=0;k<7;k++){const float a=fminf(1,fmaxf(0,(t-1.3f)/.5f))*(1-den_ease((t-3.2f)/1.5f));if(a>0)den.card[den.cards++]=(DenCard){.x=760+k*150-170,.y=880-60*sinf(k*2.1f)-26*(t-1.3f),.w=420,.h=250,.how=CARD_DUST,.alpha=.62f*a,.a=k*3.7f,.b=k*1.3f};}
    }
    int row[9],n=0;static const int BACK[8]={6,7,4,5,2,3,0,1};
    for(int i=0;i<9;i++){q[i].t+=(q[i].out?1:-1)*dt/.85f;q[i].t=fmaxf(0,fminf(1,q[i].t));if(q[i].t<=0&&!q[i].out)q[i].slot=-1;
        const float k=q[i].t;if((k>0||(fall&&i==bad))&&!open){const DenCell *c=WALL_HOLE+i;den.card[den.cards++]=(DenCard){.x=WALL_HOLE_AT[i][0],.y=WALL_HOLE_AT[i][1],.w=c->w,.h=c->h,.u=c->u,.v=c->v,.uw=c->w,.vh=c->h,.alpha=1};}}
    for(int s=0;s<8;s++)for(int i=0;i<9;i++)if(q[i].slot==BACK[s]&&(q[i].t>0))row[n++]=i;
    for(int pass=0;pass<2;pass++)for(int j=0;j<n;j++){       // 先搁稳的，再飞着的
        const int i=row[j];const float k=q[i].t;if((k<1)!=pass)continue;const DenCell *c=WALL_STONE+i;const float x0=WALL_AT[i][0]+c->w/2,y0=WALL_AT[i][1]+c->h,pull=den_ease(k/.34f),go=den_ease((k-.26f)/.74f),*g=WALL_LEDGE[q[i].slot],lift=sinf(go*M_PI)*60,x=x0+(g[0]-x0)*go,y=y0+(g[1]-y0)*go-lift+10*pull*(1-go),z=(1+.09f*pull)*(1-go)+.80f*go;
        wallAt_[i][0]=x;wallAt_[i][1]=y;
        if(go<1)den.card[den.cards++]=(DenCard){.x=x-c->w*z*.62f+34*pull*(1-go),.y=y-c->h*z*1.12f+44*pull*(1-go),.w=c->w*z*1.3f,.h=c->h*z*1.34f,.how=CARD_SHADE,.alpha=.75f*pull*(1-go)};
        if(go>.5f)den.card[den.cards++]=(DenCard){.x=x-c->w*z*.56f+16,.y=g[1]-c->h*z*.17f,.w=c->w*z*1.2f,.h=c->h*z*.30f,.how=CARD_SHADE,.alpha=1.f*(go-.5f)*2};
        wallCard(c,x,y,z,0,.05f*sinf(go*M_PI)*(g[0]<1280?-1:1)+(i%2?.02f:-.025f)*go,1);if(k>=1&&!q[i].set&&q[i].out){q[i].set=1;den_sound(SND_THUD,.8f,(x-1280)/1200);}
    }
    if(den.focus>=0&&denView){float x,y,w,h;wall_spot(den.focus,&x,&y,&w,&h);const int i=den.focus;if(q[i].t<=0)wallCard(WALL_STONE+i,x,y+h,1,-.34f-.10f*sinf(now*3),0,1);else den.card[den.cards++]=(DenCard){.x=x-w,.y=y-h,.w=2*w,.h=2*h,.how=CARD_LIGHT,.alpha=.5f,.a=x-w,.b=x+w,.c=x-w,.d=x+w};}
    if(fall){                                              // 拿错了：那块刚一动，上头就塌下来
        if(bad>=0&&bad<9&&!wall_out(bad,0)){const DenCell *c=WALL_STONE+bad;const float z=1+.10f*den_ease(t/.25f),x=WALL_AT[bad][0]+c->w/2+3*sinf(now*57)*(t<1),y=WALL_AT[bad][1]+c->h+(t>.7f?1500*(t-.7f)*(t-.7f):0);wallCard(c,x,y,z,0,t>.7f?(t-.7f)*.8f:0,1);}
        if(!said){said=1;den_sound(SND_RUMBLE,1,0);}den.shake=1.1f*den_ease(t/.3f)*(1-den_ease((t-1.9f)/1.1f));
        for(int k=0;k<22;k++){const float a=t-.55f-.075f*k-.1f*den_rnd(k,3);if(a<0)continue;const DenCell *c=WALL_ROCK+k%8;const float z=(k<14?1.0f:1.5f)*(.75f+.7f*den_rnd(k,4)),x=560+1440*den_rnd(k,5)+(den_rnd(k,6)-.5f)*240*a,floor_=1120+210*den_rnd(k,7)*(k>6)+k*6,y0=20,land=sqrtf((floor_-y0)/1350.f),f=fminf(a,land);float y=y0+1350*f*f;if(a>land){const float b=a-land;y=floor_-fmaxf(0,150*b*(1-b*4));}
            wallCard(c,x,y,z,-.10f,(den_rnd(k,8)-.5f)*7*f+(den_rnd(k,9)-.5f),1);if(a>land)den.card[den.cards++]=(DenCard){.x=x-260,.y=floor_-190-60*(a-land),.w=520,.h=270,.how=CARD_DUST,.alpha=.8f*fminf(1,(a-land)/.12f)*(1-den_ease((a-land)/1.7f)),.a=k*2.7f,.b=k};}
        for(int k=0;k<6;k++)den.card[den.cards++]=(DenCard){.x=k*430-240,.y=420-40*t-(k%2)*160,.w=1000,.h=900,.how=CARD_DUST,.alpha=.95f*den_ease((t-.7f)/1.2f),.a=k*5.1f,.b=k*2.3f};
        den.gloom=.75f*den_ease((t-1.5f)/1.3f);}
}
static void wallEnd(uint8_t *v,int ok){(void)v;(void)ok;}
