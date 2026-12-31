// 过河 2b60：每个人是子按钮 0 起，对象 +0x160 在哪边、+0x164 船上第几位（-1 不在）、+0x180 类别；+0x1a8 是船，它的 +0xd0 坐了几个、+0xd4 靠哪边。+0x1b0 开船后数拍子，数到零查犯规和胜负；+0x1b8 渡了几回
static int ferryHero(void){return *(int*)(*AT(uint8_t**,0x549698)+0x7c);}
void ferry_read(FerryState *s){
    const int hero=ferryHero();const uint8_t *b=*(uint8_t**)(denView+0x1a8);s->set=hero==4?0:hero==6?2:1;s->n=s->set==1?6:4;s->load=*(int*)(b+0xd0);s->boat=*(int*)(b+0xd4);s->busy=*(int*)(denView+0x1b0)>=0;s->trips=*(int*)(denView+0x1b8);int kind[6],first=-1,old=0;
    for(int i=0;i<s->n;i++){const uint8_t *c=denOf(denChild(i));s->side[i]=*(int*)(c+0x160);s->seat[i]=*(int*)(c+0x164);kind[i]=*(int*)(c+0x180);if(s->seat[i]>=0){first=kind[i];old|=kind[i]==2;}}
    for(int i=0;i<s->n;i++)s->can[i]=!s->busy&&(s->seat[i]>=0||(s->side[i]==s->boat&&(s->load==0||(s->load==1&&(s->set||(first==2&&kind[i]==2))))));      // 谁能上船：照原程序把哪些按钮按灰了
    s->go=!s->busy&&s->load>0&&(s->set!=2||old);                                                                                                                  // 蒂雅那局只有老人会划
}
// 原来各人自己的拍子（b20，跟着显示表走，撤下来就不走了）里和规则有关的只有一件：渡完把“在船上”清掉。+0x16c 还剩几拍，+0x168 是不是在渡
void ferry_tick(void){for(int i=0,n=ferryHero()==5?6:4;i<n;i++){uint8_t *c=denOf(denChild(i));int *left=(int*)(c+0x16c);if(*left>0)--*left;else if(!*left){*left=-1;if(c[0x168]){c[0x168]=0;*(int*)(c+0x164)=-1;}}}}
void ferry_sail(void){den_do(0x16,-1);*(int*)(denView+0x1b0)=208;}   // 原来 50 拍（不到一秒）就到；放慢到船真靠了岸再查，查的还是同一回
static void ferryShow(uint8_t *v){(void)v;denBeat=0x1b0;}
enum{FR_BANK,FR_COME,FR_ABOARD,FR_SEAT,FR_LEAVE,FR_ASHORE,FR_AWAY};
// 每人的格子都从连续片段里来（界面/小游戏/动.py），朝左：走一整圈、掉头、坐下、拿桨、往后拉、往前送。后三段已经去掉船帮以下的腿，画在船帮前面
enum{FG_WALK,FG_TURN=48,FG_SIT=68,FG_TAKE=92,FG_PULL=112,FG_REACH=134,FG_ALL=154};
static const float FR_SLOT[6][2]={{1800,795},{1915,822},{2035,848},{1985,760},{2105,778},{2155,872}},FR_DOCK=1745,FR_WATER=930,FR_SEAT_X[2]={-133,147};   // 右岸站哪；船停在右岸时的正中；水线；两个座位：先上的坐里头（船头），后上的坐船尾，谁也不用从谁身上跨过去
static const float FR_PACE=.85f,FR_CROSS=3.3f,FR_GRAB=.55f,FR_PULL=.72f,FR_REACH=.58f;      // 一秒走几圈（一圈两步）；渡河几秒；拿桨、拉、送各几秒，正好划两下
static struct{float x,y,d,down,spin,grab;int st,slot,seat,face,turn,wait,cell,old,was;double swap;}frP[6];static int frTurn;   // d 走了几圈；down 坐下去几成；spin 掉头几成；grab 桨拿起来几成；turn 上下船的先后；wait 前头有人，站着等；cell、old、was 眼下的格子、刚才的格子和它朝哪边
static struct{float x,from;double at;int side,moving;}frB;static int frSet;
static float frTall(float y){return 245+(fminf(y,880)-770)*.36f;}
static float frSide(float x,int side){return side?2560-x:x;}
static int frFace(int i,int to,float dt){                   // 朝那边转过去，转好了返回 1
    typeof(frP[0]) *p=frP+i;if(p->face==to&&p->spin<=0)return 1;p->spin+=dt/.62f;if(p->spin<1)return 0;p->spin=0;p->face=!p->face;p->cell=FG_SIT;return p->face==to;
}
static int frWalk(int i,float x,float y,float dt){          // 往一处走一步，到了返回 1。快慢由各人的步幅定，步频一样，脚不滑
    typeof(frP[0]) *p=frP+i;const float dx=x-p->x,dy=y-p->y,d=hypotf(dx,dy);if(d>.5f&&fabsf(dx)>6&&!frFace(i,dx>0,dt))return 0;
    if(p->cell>=FG_TURN)p->d=floorf(p->d)+1+FERRY_REST[frSet][i]/48.f;      // 站着的样子和这一格最像，从这儿迈步
    const float lap=FERRY_STEP[frSet][i]*(p->y>880?285:frTall(p->y))/300,v=FR_PACE*lap*dt;if(d<=v){p->x=x;p->y=y;p->d+=d/lap;return 1;}p->x+=dx/d*v;p->y+=dy/d*v;p->d+=v/lap;return 0;
}
void ferry_spot(int i,float *x,float *y,float *w,float *h){const float t=frP[i].st>=FR_ABOARD&&frP[i].st<=FR_LEAVE?285:frTall(frP[i].y);*x=frP[i].x;*h=t/2;*w=t*.20f;*y=frP[i].y-t*(frP[i].st==FR_SEAT?.50f:.52f);}
static int frBlock(int i){                                  // 同一条路上，前头那位还没走开一步，就等着
    for(int j=0;j<6;j++)if(j!=i&&frP[j].st!=FR_BANK&&frP[j].st!=FR_AWAY&&frP[j].turn<frP[i].turn&&hypotf(frP[j].x-frP[i].x,frP[j].y-frP[i].y)<118)return 1;return 0;
}
int ferry_still(void){int n=!frB.moving;for(int i=0;i<6;i++)n&=(frP[i].st==FR_BANK&&frP[i].spin<=0)||(frP[i].st==FR_SEAT&&frP[i].down>=1&&frP[i].grab<=0);return n;}
static void frMan(const DenCell *c,int flip,float x,float foot,float z,float turn,float cut,float dark,float alpha){   // 一个姿势摆在脚底这一点；cut 以下不画（在水里），再补一份倒影
    const float fx=flip?c->w-c->fx:c->fx,y0=foot-c->fy*z,all=c->h*z,h=cut>0?fminf(all,cut-y0):all;if(h<=0||c->w<=0)return;
    if(cut>0)den.card[den.cards++]=(DenCard){.x=x-fx*z,.y=FR_WATER-2,.w=c->w*z,.h=fminf(h,FR_WATER-6-y0)*.92f,.u=c->u,.v=c->v,.uw=flip?-c->w:c->w,.vh=fminf(h,FR_WATER-6-y0)/z,.how=CARD_POOL,.alpha=.62f*alpha};
    den.card[den.cards++]=(DenCard){.x=x-fx*z,.y=y0,.w=c->w*z,.h=h,.u=c->u,.v=c->v,.uw=flip?-c->w:c->w,.vh=h/z,.alpha=alpha,.dark=dark,.turn=turn};
}
static int frRows(int i,int n,int set){                     // 谁划桨：蒂雅那局只有老人会；别的局坐船尾的划，一个人就自己划
    if(set==2)return i==0;if(frP[i].seat)return 1;for(int j=0;j<n;j++)if(j!=i&&frP[j].st==FR_SEAT&&frP[j].seat)return 0;return 1;
}
static int frCell(int i,int n,int set,double now){          // 这一刻是哪一格
    typeof(frP[0]) *p=frP+i;const float t=now-frB.at;
    #define PART(at,k) ((at)+(int)(fmaxf(0,fminf(.999f,k))*(at##_N)))
    enum{FG_TURN_N=20,FG_SIT_N=24,FG_TAKE_N=20,FG_PULL_N=22,FG_REACH_N=20};
    if(p->grab>=1&&frB.moving&&t<FR_GRAB+2*(FR_PULL+FR_REACH)){const float q=fmodf(fmaxf(0,t-FR_GRAB),FR_PULL+FR_REACH);return q<FR_PULL?PART(FG_PULL,q/FR_PULL):PART(FG_REACH,(q-FR_PULL)/FR_REACH);}
    if(p->grab>0)return PART(FG_TAKE,p->grab);if(p->spin>0)return PART(FG_TURN,p->spin);if(p->down>0)return PART(FG_SIT,den_ease(p->down));(void)n;(void)set;
    if(p->st!=FR_BANK&&p->st!=FR_SEAT&&!p->wait){const float q=p->d-floorf(p->d);return FG_WALK+(int)(q*47.999f);}return FG_SIT;
}
static void ferryFrame(double now,float dt){
    static int fresh,set,n,stroke;static float veil;FerryState s;
    if(denView){ferry_read(&s);frSet=set=s.set;n=s.n;
        int back=!fresh;if(s.trips==0&&fresh)for(int i=0;i<n;i++)back|=!s.side[i]&&(frP[i].st==FR_BANK||frP[i].st==FR_ASHORE)&&frP[i].x<1280;back|=fresh&&!s.boat&&frB.side&&!s.trips;
        if(back){if(fresh&&veil>0&&veil<=1){veil-=dt/.22f;if(veil>0)goto draw;}for(int i=0;i<6;i++){memset(frP+i,0,sizeof frP[i]);frP[i].slot=i;frP[i].seat=-1;frP[i].x=FR_SLOT[i][0];frP[i].y=FR_SLOT[i][1];frP[i].cell=frP[i].old=FG_SIT;}frB.x=FR_DOCK;frB.side=frB.moving=0;fresh=1;veil=.01f;}   // 重摆：淡出去，再淡回来
        veil=fminf(1,veil+dt/.3f);
    }else{if(!den.solo){fresh=0;return;}for(int i=0;i<n;i++){s.side[i]=1;s.seat[i]=-1;}s.boat=1;}
    if(s.boat!=frB.side&&!frB.moving){frB.moving=1;frB.at=now;frB.from=frB.x;frB.side=s.boat;stroke=-1;}
    if(frB.moving){const float t=now-frB.at,u=fmaxf(0,fminf(1,(t-FR_GRAB-.05f)/(FR_CROSS-FR_GRAB-.05f))),e=u<.18f?u*u/.36f/.82f:u>.82f?1-(1-u)*(1-u)/.36f/.82f:(u-.09f)/.82f,to=frSide(FR_DOCK,frB.side),x=frB.from+(to-frB.from)*e;   // 桨下了水船才动
        for(int i=0;i<n;i++)if(frP[i].st==FR_SEAT)frP[i].x+=x-frB.x;frB.x=x;const float q=(t-FR_GRAB)/(FR_PULL+FR_REACH);if(q>=0&&q<2&&stroke!=(int)q){stroke=q;den_sound(SND_OAR,.55f,(x-1280)/1200);}if(t>=FR_CROSS)frB.moving=0;}
    const int home=frB.side;int gone=1;
    for(int i=0;i<n;i++){typeof(frP[0]) *p=frP+i;const int want=s.seat[i]>=0;const float gx=frSide(1968,home),gy=862,bx=frSide(1930,home),by=944;
        if(!frB.moving&&denView){
            if(want&&(p->st==FR_BANK||p->st==FR_ASHORE)){p->st=FR_COME;int used=0;for(int k=0;k<n;k++)if(k!=i&&frP[k].seat>=0)used|=1<<frP[k].seat;p->seat=used&1;p->turn=++frTurn;}
            if(want&&p->st==FR_LEAVE)p->st=FR_ABOARD;if(!want&&p->st==FR_COME)p->st=FR_ASHORE;}
        if(!want&&!frB.moving&&(p->st==FR_SEAT||p->st==FR_ABOARD)){p->st=FR_LEAVE;p->turn=frTurn+1+p->seat;}                                       // 靠岸的是船头，坐船头的先下
        const int row=p->st==FR_SEAT&&frB.moving&&frRows(i,n,set);p->grab=fmaxf(0,fminf(1,p->grab+(row?dt/FR_GRAB:-dt/.5f)));                     // 拿起桨；靠了岸放下
        if(p->st==FR_SEAT)p->down=fminf(1,p->down+dt/.95f);else if(p->down>0){if(p->grab<=0)p->down=fmaxf(0,p->down-dt/.85f);gone=0;continue;}      // 坐下去；站起来再走
        p->wait=p->st>FR_BANK&&p->st<FR_AWAY&&p->st!=FR_SEAT&&p->spin<=0&&frBlock(i);if(p->wait){gone=0;continue;}
        switch(p->st){
            case FR_BANK:frFace(i,p->x<1280,dt);if(den.solo&&den.end==1&&!frB.moving){int all=1;for(int j=0;j<n;j++)all&=frP[j].st==FR_BANK||frP[j].st==FR_AWAY;if(all)p->st=FR_AWAY;}break;
            case FR_COME:if(frWalk(i,gx,gy,dt))p->st=FR_ABOARD;break;
            case FR_ABOARD:{const float sx=frB.x+(home?-1:1)*FR_SEAT_X[p->seat];if(p->y<by-1){if(frWalk(i,bx,by,dt))p->y=by;}else if(frWalk(i,sx,by,dt)&&frFace(i,home,dt)){p->st=FR_SEAT;den_sound(SND_THUD,.18f,(p->x-1280)/1200);}}break;
            case FR_SEAT:break;
            case FR_LEAVE:if(p->y>by-1&&fabsf(p->x-bx)>2){frWalk(i,bx,by,dt);}else if(frWalk(i,gx,gy,dt)){p->st=FR_ASHORE;p->seat=-1;int used=0;for(int k=0;k<n;k++)if(k!=i&&frP[k].st!=FR_SEAT&&(frP[k].x<1280)==home&&(frP[k].st==FR_BANK||frP[k].st==FR_ASHORE))used|=1<<frP[k].slot;p->slot=0;while(p->slot<5&&used>>p->slot&1)p->slot++;}break;
            case FR_ASHORE:if(frWalk(i,frSide(FR_SLOT[p->slot][0],home),FR_SLOT[p->slot][1],dt))p->st=FR_BANK;break;
            case FR_AWAY:if(p->x>30)frWalk(i,30,p->y-30*dt,dt);break;}
        gone&=p->st==FR_AWAY&&p->x<=40;}   // 都走出画面了
    if(den.solo&&den.end==1&&gone)den.done=1;
draw:;
    const DenCell (*M)[FG_ALL]=FERRY_GO[set];const DenCell *hull=FERRY_BOAT[set];int row_[6];for(int i=0;i<n;i++)row_[i]=i;for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(frP[row_[j]].y<frP[row_[i]].y){const int t=row_[i];row_[i]=row_[j];row_[j]=t;}
    const float bob=2.2f*sinf(now*1.7f)+(frB.moving?1.6f*sinf(now*5):0),top=FR_WATER-hull[0].h*.80f+bob;
    #define HULL(k) den.card[den.cards++]=(DenCard){.x=frB.x-350,.y=top,.w=700,.h=FR_WATER-top,.u=hull[k].u,.v=hull[k].v,.uw=hull[k].w,.vh=FR_WATER-top,.alpha=1}
    den.card[den.cards++]=(DenCard){.x=frB.x-350,.y=FR_WATER+1,.w=700,.h=hull[0].h*.86f,.u=hull[0].u,.v=hull[0].v,.uw=hull[0].w,.vh=hull[0].h*.80f,.how=CARD_POOL,.alpha=.85f};
    for(int pass=0;pass<3;pass++){if(pass==1)HULL(0);if(pass==2)HULL(1);                                                                              // 岸上的人；船；船里的人；近处船帮；划着桨的人
        for(int k=0;k<n;k++){const int i=row_[k];typeof(frP[0]) *p=frP+i;const int in=p->st>=FR_ABOARD&&p->st<=FR_LEAVE&&p->y>880,oar=in&&p->grab>0;if((oar?2:in)!=pass)continue;
            const float tall=in?285:frTall(p->y),z=tall/300,dark=den.focus==i&&denView?-.32f-.08f*sinf(now*3):0,cut=oar?FR_WATER+5:in?FR_WATER-6:0;const int c=frCell(i,n,set,now);
            if((c<FG_TURN)!=(p->cell<FG_TURN)){p->old=p->cell;p->was=p->face;p->swap=now;}p->cell=c;const float mix=1-fminf(1,(now-p->swap)/.09f);                       // 起步、停步那一下化过去，别跳
            if(!in)den.card[den.cards++]=(DenCard){.x=p->x-tall*.24f+tall*.05f,.y=p->y-tall*.055f,.w=tall*.54f,.h=tall*.11f,.how=CARD_SHADE,.alpha=.62f*veil};
            const float idle=c==FG_SIT?.006f*sinf(now*(.8f+.13f*i)+i*2):0;frMan(M[i]+c,p->face,p->x,p->y+(in?bob:0),z,idle,cut,dark,veil);
            if(mix>0&&p->swap>0)frMan(M[i]+p->old,p->was,p->x,p->y+(in?bob:0),z,0,cut,dark,veil*mix);}}
    den.card[den.cards++]=(DenCard){.x=frB.x-360,.y=FR_WATER-13,.w=720,.h=30,.how=CARD_SHADE,.alpha=.55f};
}
