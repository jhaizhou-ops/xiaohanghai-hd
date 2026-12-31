// 小游戏的手势和字。桌上的东西由 scene.inc 画，这里只画页名和按键；画布透明，盖在场景上面。由 pages.m 包含一次。
#include "den.h"
#include "cells.h"
static int dnTurn(void){const int go=den_turn();if(resized()||seenHand!=hand_turns())dirty=1;return go;}      // 走一帧；屏幕或用手的法子变了就重画
static NSString *dnTitle;static void (*dnMore)(void);static int dnKeys;                 // dnKeys：1 平时 2 手里捏着东西 3 没有按键 4 可以说拿定 5 说定、放弃 6 只有放弃 7 能开船 0 什么都不写（收场）
static void dnDraw(void){
    surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());
    if(dnKeys){if(dnMore)dnMore();pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,20,700,76));lift(2,10,.95);for(int k=0;k<2;k++)text(dnTitle,52,82,BRUSH,54,GILT,L_);unpin();
        const CGRect r=whole();ramp(CGRectMake(r.origin.x,CGRectGetMaxY(r)-150,r.size.width,150),HEX(0x0c0502,0),HEX(0x0c0502,.62),0);
        CGFloat x=1868;if(dnKeys<3){{if(byTouch())backLeaf(MINUS);else PILL(@"−",@"放弃",MINUS)}KEY(@"+",@"重来",PLUS)}if(dnKeys==2)PILL(@"B",@"放回去",B_)if(dnKeys==4)KEY(@"X",@"拿定",X_)if(dnKeys==7){{if(byTouch())backLeaf(MINUS);else PILL(@"−",@"放弃",MINUS)}KEY(@"+",@"重来",PLUS)KEY(@"X",@"开船",X_)}if(dnKeys==5||dnKeys==6){if(byTouch())backLeaf(MINUS);else PILL(@"−",@"放弃",MINUS)}if(dnKeys==5)KEY(@"X",@"就是这五处",X_)}
    CGContextRestoreGState(cx);hand();
}
static unsigned dnPad(void){return lb_pad_as(dnKeys==2?B_:0);}      // 右键和 Esc 一样：手里捏着东西就放回去，别的不动。放弃要点页上的“放弃”：它不问一声就收局，解到一半误点一下就全没了
static void dnShow(int keys){dnKeys=keys;dispatch_sync(easel(),^{@autoreleasepool{dnDraw();}});}
static int dnTap(CGFloat x,CGFloat y){                     // 点中了哪个按键，0 没有。手指以内最近的算点中
    CGFloat best=canvas.tap/2+.01;int to=0;for(int i=0;i<nHit;i++){const CGRect r=hit[i].r;const CGFloat d=hypot(MAX(MAX(r.origin.x-x,x-CGRectGetMaxX(r)),0),MAX(MAX(r.origin.y-y,y-CGRectGetMaxY(r)),0));if(d<best){best=d;to=hit[i].arg;}}return to;
}
static void dnFloor(const DenView *v,CGFloat x,CGFloat y,float h,float *wx,float *wz){den_ground(v,x-960,y-540,h,wx,wz);}
static void dnBegin(int keys){dirty=1;lb_pad();dnShow(keys);atomic_store(&lbOpen,1);}
static CGPoint dnPlate(int game,CGFloat x,CGFloat y){float k,ox,oy;den_fit(game,canvas.w,canvas.h,&k,&ox,&oy);return CGPointMake((x-960-ox)/k+1280,(y-540-oy)/k+720);}   // 指头点在底图的哪里
static int dnWait(double t){const double at=now_();while(now_()-at<t){const int run=turnOver();if(dirty){dirty=0;dnShow(dnKeys);}if(!run)return 0;}return 1;}
int logbook_curtain(double least,double most){
    dnShow(0);atomic_store(&lbOpen,1);lb_pad();const double at=now_();float a,c;int run=1;lb_tap(&a,&c);
    while((run=turnOver())&&now_()-at<most){const int tap=lb_tap(&a,&c),go=lb_pad_as(0)&(A_|B_);if((now_()-at>least&&(tap||go))||den.done)break;}
    atomic_store(&lbOpen,0);dirty=1;return run;
}
// ---- 移硬币 ----
#define PICK .62f                                          // 捏起来离桌面多高，一格一个单位
static float cnHome(int slot){return slot-2;}
static int cnOk(const CoinState *s,int i){                 // 这一对能不能拿：紧挨着、一正一反、旁边还有别的可跨
    if(i<0||i>3||s->slot[i]+1!=s->slot[i+1]||(s->id[i]-s->id[i+1])%2==0)return 0;return (i>0&&s->slot[i-1]==s->slot[i]-1)||(i<3&&s->slot[i+2]==s->slot[i]+2);
}
static int cnNear(const CoinState *s,float x){              // 离指头最近、能拿的那一对
    int to=-1;float best=1.15f;for(int i=0;i<4;i++)if(cnOk(s,i)){const float d=fabsf(cnHome(s->slot[i])+.5f-x);if(d<best){best=d;to=i;}}return to;
}
static void cnGhost(const CoinState *s,int on){            // 两边各能落在哪：淡淡两枚
    DEN_EDIT{den.n=5+4;for(int k=0;k<4;k++){DenPiece *p=den.p+5+k;const int side=k/2,n=side?s->right:s->left,i=s->pair+k%2;p->alpha=0;
        if(on&&s->pair>=0&&n){p->skin=s->id[i]&1?SKIN_SILVER:SKIN_GOLD;p->alpha=.30f;den_go(5+k,GO_STAY,cnHome(s->slot[i]+(side?n+2:-n-2)),0,0,0,0);}}}
}
static void cnPut(const CoinState *s,int pair,float dx,float up){DEN_EDIT for(int i=pair;i<pair+2;i++)den_go(s->id[i],GO_HELD,cnHome(s->slot[i])+dx,up,0,0,0);}
static void cnSettle(const CoinState *s,unsigned held,float slow){   // 照规则算出来的格子摆好：held 是手里那一对（按币记，走完一步次序会变），它们落下去，别的顺着桌面让开；出了边的滑下去
    DEN_EDIT for(int i=0;i<5;i++){const int hop=held>>s->id[i]&1,off=s->slot[i]<-4||s->slot[i]>8;den_go(s->id[i],off?GO_FALL:hop?GO_HOP:GO_SLIDE,cnHome(s->slot[i])+(off?s->slot[i]<0?-3.1f:3.1f:0),0,0,off?.05f:hop?0:.04f*fabsf(cnHome(s->slot[i])),off?.26f:slow);}
}
static void cnPour(void){                                   // 赢了：他把钱袋倒过来，一袋钱滚得满桌都是，谁也不压着谁
    enum{N=26};float q[N][2];for(int i=0;i<N;i++){q[i][0]=2.2f+(den_rnd(i,7)-.5f)*8.6f;q[i][1]=1.1f+(den_rnd(i,8)-.5f)*3.6f;}
    for(int k=0;k<120;k++)for(int i=0;i<N;i++){
        for(int j=0;j<N+5;j++){if(j==i)continue;const float ox=j<N?q[j][0]:den.p[j-N].x,oz=j<N?q[j][1]:den.p[j-N].z,x=q[i][0]-ox,z=q[i][1]-oz,d=hypotf(x,z)+1e-4f,m=.99f+.12f*den_rnd(i,j);if(d<m){q[i][0]+=x/d*(m-d)*.5f;q[i][1]+=z/d*(m-d)*.5f;}}
        q[i][0]=fmaxf(-6.2f,fminf(7.2f,q[i][0]));q[i][1]=fmaxf(-2.3f,fminf(2.3f,q[i][1]));}
    DEN_EDIT{den.mood=1;den.moods++;den.n=5+N;for(int i=0;i<N;i++){DenPiece *p=den.p+5+i;p->alpha=1;p->skin=den_rnd(i,9)<.3f?SKIN_SILVER:SKIN_GOLD;den_go(5+i,GO_POUR,q[i][0],0,q[i][1],.55f+i*.055f+den_rnd(i,10)*.05f,.85f+.05f*hypotf(q[i][0]-DEN_MOUTH[0],q[i][1]-DEN_MOUTH[2]));}}
}
static void playCoins(void){
    CoinState s;const DenView *v=&DEN_TABLE;dnTitle=@"移硬币";dnBegin(1);
    coin_read(&s);cnSettle(&s,0,.3f);
    int focus=-1,grab=-1,was=0,moved=0,busy=0,keys=1;float gx=0,dx=0;
    while(dnTurn()){
        float x,y,wx,wz;if(resized())dirty=1;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});
        if(den_over())break;const int waiting=busy;coin_read(&s);busy=s.busy;
        if(waiting&&!busy){DEN_EDIT{if(den.mood){den.mood=0;den.moods++;}}cnSettle(&s,0,.3f);}       // 掉下去、说完话、重新摆好
        dnFloor(v,x,y,0,&wx,&wz);int cmd=-1;
        if(down&&!was){const int k=dnTap(x,y);if(k)b|=k;}
        if(!busy){
            const int on=fabsf(wz)<.95f;
            if(down&&!was&&on&&grab<0){
                const int i=cnNear(&s,wx);
                if(s.pair>=0){                             // 手里已经捏着一对：点哪边就放到哪边，点回原处算放下
                    const float off=wx-cnHome(s.slot[s.pair])-.5f;if(fabsf(off)<.98f){grab=s.pair;gx=wx;moved=0;}
                    else if(off<0&&s.left)cmd=COIN_LEFT;else if(off>0&&s.right)cmd=COIN_RIGHT;else cmd=COIN_DROP;
                }else if(i>=0){den_do(i,-1);coin_read(&s);grab=i;gx=wx;moved=0;keys=2;lb_sound(SE_MOVE);den_sound(2,.35f,wx/8);cnPut(&s,i,0,PICK);cnGhost(&s,1);focus=i;}
            }else if(down&&grab>=0){
                dnFloor(v,x,y,PICK,&wx,&wz);dx=wx-gx;if(fabsf(dx)>.18f)moved=1;
                if(moved)cnPut(&s,s.pair,dx,PICK);
            }else if(!down&&was&&grab>=0){                 // 松手：过了半程就放到那一边
                if(moved){if(dx<-.7f*(1+s.left*.5f)&&s.left)cmd=COIN_LEFT;else if(dx>.7f*(1+s.right*.5f)&&s.right)cmd=COIN_RIGHT;else cmd=COIN_DROP;}
                else if(keys==2&&focus==-2)cmd=COIN_DROP;
                grab=-1;dx=0;if(cmd<0)focus=-2;            // 点一下只是拿起来，再点它一下放回
            }
            if(b&(LEFT|RIGHT)){
                const int d=b&LEFT?-1:1;if(s.pair>=0)cmd=d<0&&s.left?COIN_LEFT:d>0&&s.right?COIN_RIGHT:-1;
                else{int i=focus<0?(d<0?4:-1):focus;do i+=d;while(i>=0&&i<4&&!cnOk(&s,i));if(i>=0&&i<4){focus=i;cnSettle(&s,0,.1f);cnPut(&s,i,0,.16f);lb_sound(SE_MOVE);}}
            }
            if(b&A_&&s.pair<0&&cnOk(&s,focus)){den_do(focus,-1);coin_read(&s);keys=2;lb_sound(SE_OK);cnPut(&s,focus,0,PICK);cnGhost(&s,1);}
            if(b&(B_|A_)&&s.pair>=0&&cmd<0&&b&B_)cmd=COIN_DROP;
        }
        if(b&PLUS&&!busy)cmd=COIN_RESET;if(b&MINUS)cmd=COIN_QUIT;
        if(cmd>=0){
            const unsigned held=s.pair<0?0:1u<<s.id[s.pair]|1u<<s.id[s.pair+1];grab=-1;focus=-1;
            if(cmd==COIN_RESET||cmd==COIN_DROP||cmd==COIN_QUIT)lb_sound(SE_BACK);
            den_do(cmd,-1);if(cmd==COIN_QUIT)break;coin_read(&s);busy=s.busy;cnGhost(&s,0);cnSettle(&s,held,cmd==COIN_DROP?.22f:.5f);keys=1;
            if(s.slot[0]<-4||s.slot[4]>8)DEN_EDIT{den.mood=2;den.moods++;}
        }
        was=down;if(keys!=dnKeys||dirty){dirty=0;dnShow(keys);}
    }
    if(den_over()&&s.slot[4]-s.slot[0]==4&&(s.id[0]-s.id[1])%2==0&&(s.id[3]-s.id[4])%2==0){dnShow(0);if(dnWait(.25)){cnPour();logbook_curtain(1.6,5.8);}}
}
// ---- 拿硬币 ----
static void playNim(void){
    NimState s;const DenView *v=&DEN_TABLE;dnTitle=@"拿硬币";dnBegin(3);int was=1,focus=-1;
    while(dnTurn()&&!den_over()){
        float x,y,wx,wz;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});nim_read(&s);int got=0,cmd=-1;for(int i=0;i<s.n;i++)got+=s.state[i]==2;
        if(down&&!was){
            const int k=dnTap(x,y);if(k)b|=k;else{
                dnFloor(v,x,y,0,&wx,&wz);float best=.72f;int at=-1,hand=0;
                for(int i=0;i<s.n;i++)if(s.state[i]==1||s.state[i]==2){const int h=s.state[i]==2?hand++:0;const float d=s.state[i]==1?hypotf(s.x[i]-wx,(s.z[i]-wz)*.9f):hypotf(-1.05f+h*1.05f-wx,-2.05f-wz);if(d<best){best=d;at=i;}}
                if(at>=0){cmd=at;focus=-1;}
            }
        }
        if(b&(LEFT|RIGHT|UP|DOWN)){                          // 手柄：往那个方向最近的一枚
            const float px=focus<0?-9:s.x[focus],pz=focus<0?.5f:s.z[focus],ux=b&LEFT?-1:b&RIGHT?1:0,uz=b&UP?1:b&DOWN?-1:0;float best=99;int at=-1;
            for(int i=0;i<s.n;i++)if(i!=focus&&s.state[i]<3){const float dx=s.x[i]-px,dz=s.z[i]-pz,on=focus<0?dx:dx*ux+dz*uz,off=focus<0?fabsf(dz):fabsf(dx*uz)+fabsf(dz*ux);if(on>.2f&&on+off*2.2f<best){best=on+off*2.2f;at=i;}}
            if(at>=0){focus=at;lb_sound(SE_MOVE);}
        }
        if(b&A_&&focus>=0)cmd=focus;
        if(cmd>=0&&(s.state[cmd]==2||got<3)){den_sound(s.state[cmd]==2?0:1,.3f,s.x[cmd]/9);den_do(cmd,-1);}
        if(b&X_){lb_sound(SE_OK);den_say(NIM_TAKE);}
        DEN_EDIT den.focus=focus;was=down;const int keys=got?4:3;if(keys!=dnKeys||dirty){dirty=0;dnShow(keys);}
    }
}
// ---- 追人 ----
static void playClock(void){                               // 点亮着的格子，或者捏着木偶往那边拖；手柄按方向就走
    ClockState s;dnTitle=@"机关时钟";dnBegin(1);int was=1,grab=0;CGPoint from={0};
    while(dnTurn()&&!den_over()){
        float x,y;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});clock_read(&s);int cmd=-1;const CGPoint p=dnPlate(DEN_CLOCK,x,y);float px,py,k;
        if(down&&!was){const int q=dnTap(x,y);if(q)b|=q;else if(!s.busy){
            grab=1;from=p;float best=1e9;for(int c=0,i,j;c<4;c++)if(clock_free(&s,c,&i,&j)){clock_spot(i+.5f,j+.5f,&px,&py,&k);const float d=hypotf(p.x-px,(p.y-py)*1.25f);if(d<k*.72f&&d<best){best=d;cmd=c;}}}
        }else if(down&&grab&&!s.busy){const float dx=p.x-from.x,dy=(p.y-from.y)*1.25f;if(hypotf(dx,dy)>70)cmd=fabsf(dx)>fabsf(dy)?dx<0?CLOCK_LEFT:CLOCK_RIGHT:dy<0?CLOCK_UP:CLOCK_DOWN;}
        if(!down)grab=0;if(b&LEFT)cmd=CLOCK_LEFT;if(b&RIGHT)cmd=CLOCK_RIGHT;if(b&UP)cmd=CLOCK_UP;if(b&DOWN)cmd=CLOCK_DOWN;
        int i,j;if(cmd>=0&&!s.busy&&clock_free(&s,cmd,&i,&j)){grab=0;den_do(cmd,-1);}
        if(b&PLUS&&!s.busy){lb_sound(SE_BACK);den_do(CLOCK_RESET,-1);}if(b&MINUS){lb_sound(SE_BACK);den_do(CLOCK_QUIT,-1);}
        was=down;if(dirty){dirty=0;dnShow(1);}
    }
}
// ---- 量水 ----
static JugState jgS;
static void jugWords(void){                                // 杯子跟前的小牌：现在多少，一共装多少
    float k,ox,oy;den_fit(DEN_JUGS,canvas.w,canvas.h,&k,&ox,&oy);static const float X[3]={770,1290,1745};
    for(int i=0;i<3;i++){const CGFloat x=960+(X[i]-1280)*k+ox,y=540+(1172-720)*k+oy,w=132*Z,h=52*Z;const CGRect r=CGRectMake(x-w/2,y-h/2,w,h);slip(r,jgS.held==i);text(F(@"%d",jgS.now[i]),x-12*Z,y+11*Z,NUM,32*Z,INK,R_);text(F(@"/ %d",jgS.most[i]),x-4*Z,y+10*Z,NUM,24*Z,SEPIA,L_);}
}
static void playJugs(void){                                // 拿起一只，放到另一只上头就倒；点两下也行
    static const float X[3]={770,1290,1745};JugState s;jug_read(&s);jgS=s;dnTitle=@"分圣水";dnMore=jugWords;dnBegin(1);int was=1,grab=0,focus=-1;unsigned late=0;CGPoint from={0};   // late：倒着水时按的重来、放弃，倒完再办
    while(dnTurn()&&!den_over()){
        float x,y;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});DEN_EDIT jug_read(&s);const CGPoint p=dnPlate(DEN_JUGS,x,y);int at=-1,pick=-1;float best=230;
        for(int i=0;i<3;i++)if(p.y>620&&p.y<1230&&fabs(p.x-X[i])<best){best=fabs(p.x-X[i]);at=i;}
        if(down&&!was){const int q=dnTap(x,y);if(q)b|=q;else if(!s.busy&&at>=0){if(s.held<0){if(s.now[at]){pick=at;grab=1;from=p;}}else pick=at;}}
        else if(down&&grab&&s.held>=0){if(hypot(p.x-from.x,p.y-from.y)>26)grab=2;if(grab==2)DEN_EDIT{den.dragX=p.x;den.dragY=MIN(1064,p.y+170);}}
        else if(!down&&grab){if(grab==2&&s.held>=0)pick=at>=0?at:s.held;grab=0;DEN_EDIT den.dragX=0;}
        if(b&(LEFT|RIGHT)){focus=focus<0?0:MAX(0,MIN(2,focus+(b&LEFT?-1:1)));lb_sound(SE_MOVE);}if(b&A_&&focus>=0&&!s.busy)pick=focus;if(b&B_&&s.held>=0)pick=s.held;
        if(pick>=0&&!s.busy&&(s.held>=0||s.now[pick])){lb_sound(s.held<0?SE_MOVE:SE_OK);den_do(0,pick);DEN_EDIT den.dragX=0;}
        late|=b&(PLUS|MINUS);if(s.busy)b&=~(PLUS|MINUS);else b|=late,late=0;
        if(b&PLUS){lb_sound(SE_BACK);den_do(JUG_RESET,-1);}
        else if(b&MINUS){lb_sound(SE_BACK);if(s.teacher)den_say(JUG_QUIT);else den_do(JUG_QUIT,-1);}
        DEN_EDIT{den.focus=focus;jug_read(&s);}was=down;if(dirty||(!s.busy&&memcmp(&s,&jgS,sizeof s))){if(!s.busy)jgS=s;dirty=0;dnShow(1);}
    }
    dnMore=NULL;
}
static int dnStep(int from,int n,void(^at)(int,float*,float*),unsigned b){   // 手柄：往这个方向最近的下一处
    if(from<0)return 0;float x,y;at(from,&x,&y);const float dx=(b&RIGHT?1:0)-(b&LEFT?1:0),dy=(b&DOWN?1:0)-(b&UP?1:0);int to=from;float best=1e9;
    for(int i=0;i<n;i++){float u,v;if(i==from)continue;at(i,&u,&v);const float go=(u-x)*dx+(v-y)*dy,off=fabsf((u-x)*dy)+fabsf((v-y)*dx);if(go>8&&off<go*2.2f+30){const float d=go+off*1.6f;if(d<best){best=d;to=i;}}}return to;
}
// ---- 过河 ----
static void playFerry(void){                               // 点人上船下船，点船（或者把船往对岸一拨）开船
    FerryState s;ferry_read(&s);dnTitle=@"渡河";dnBegin(1);int was=1,focus=-1,sail=0,grab=0,keys=1;unsigned late=0;CGPoint from={0};void(^at)(int,float*,float*)=^(int i,float *x,float *y){float w,h;ferry_spot(i,x,y,&w,&h);};
    while(dnTurn()&&!den_over()){
        float x,y;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});DEN_EDIT{ferry_tick();ferry_read(&s);}const CGPoint p=dnPlate(DEN_FERRY,x,y);int pick=-1;const float boat=s.boat?815:1745;
        if(down&&!was){const int q=dnTap(x,y);if(q)b|=q;else if(!s.busy){
            float best=1.25f;focus=-1;DEN_EDIT for(int i=0;i<s.n;i++){float u,v,w,h;ferry_spot(i,&u,&v,&w,&h);const float d=fmaxf(fabs(p.x-u)/w,fabs(p.y-v)/h);if(s.can[i]&&d<best&&!(s.seat[i]>=0&&p.y>890)){best=d;pick=i;}}
            if(pick<0&&fabs(p.x-boat)<390&&p.y>800&&p.y<1010){grab=1;from=p;}}}
        else if(!down&&grab){if(hypot(p.x-from.x,p.y-from.y)<40||(p.x-from.x)*(s.boat?1:-1)>40)sail=s.go;grab=0;}
        if(b&(LEFT|RIGHT|UP|DOWN)){int to=focus;DEN_EDIT to=dnStep(focus,s.n,at,b);focus=to;lb_sound(SE_MOVE);}if(b&A_&&focus>=0&&s.can[focus])pick=focus;if(b&X_&&s.go)sail=1;
        if(pick>=0&&!s.busy){lb_sound(SE_OK);sail=0;den_do(0,pick);DEN_EDIT ferry_read(&s);}
        int still;DEN_EDIT still=ferry_still();if(sail&&s.go&&still){sail=0;lb_sound(SE_OK);ferry_sail();}
        late|=b&(PLUS|MINUS);b=s.busy||!still?0:late;if(b)late=0;                                  // 走着、划着时按的重来、放弃，停稳了再办
        if(b&PLUS){lb_sound(SE_BACK);sail=0;den_do(FERRY_RESET,-1);}else if(b&MINUS){lb_sound(SE_BACK);den_do(FERRY_QUIT,-1);}
        DEN_EDIT den.focus=focus;was=down;const int k=s.go?7:1;if(dirty||k!=keys){keys=k;dirty=0;dnShow(k);}
    }
}
// ---- 教堂五处 ----
static void playChurch(void){                              // 点哪里圈哪里，再点擦掉；左边那张是唯一的提示
    dnTitle=@"教堂平面图";dnBegin(5);int was=1,focus=-1;void(^at)(int,float*,float*)=^(int i,float *x,float *y){*x=CHURCH_SPOT[i][0];*y=CHURCH_SPOT[i][1];};
    while(dnTurn()&&!den_over()){
        float x,y;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});const CGPoint p=dnPlate(DEN_CHURCH,x,y);int pick=-1;
        if(down&&!was){const int q=dnTap(x,y);if(q)b|=q;else{float best=62;for(int i=0;i<CHURCH_SPOTS;i++){const float *s=CHURCH_SPOT[i],d=hypotf(fmaxf(0,fabs(p.x-s[0])-s[2]),fmaxf(0,fabs(p.y-s[1])-s[3]))+.02f*hypotf(p.x-s[0],p.y-s[1]);if(d<best){best=d;pick=i;}}focus=-1;}}
        if(b&(LEFT|RIGHT|UP|DOWN)){focus=dnStep(focus,CHURCH_SPOTS,at,b);lb_sound(SE_MOVE);}if(b&A_&&focus>=0)pick=focus;
        if(pick>=0){lb_sound(SE_MOVE);church_mark(pick);}DEN_EDIT den.focus=focus;
        if(b&X_){lb_sound(SE_OK);den_say(CHURCH_SAY);}else if(b&MINUS){lb_sound(SE_BACK);den_do(CHURCH_QUIT,-1);}
        was=down;if(dirty){dirty=0;dnShow(5);}
    }
}
// ---- 石墙 ----
static void playWall(void){                                // 点一块就抽出来，再点就放回去。拿错了没有重来
    dnTitle=@"石壁";dnBegin(6);int was=1,focus=-1;double at=0;void(^spot)(int,float*,float*)=^(int i,float *x,float *y){float w,h;wall_spot(i,x,y,&w,&h);};
    while(dnTurn()&&!den_over()){
        float x,y;unsigned b=dnPad();const int down=pen(&x,&y);lb_tap(&(float){0},&(float){0});const CGPoint p=dnPlate(DEN_WALL,x,y);int pick=-1;
        if(down&&!was){const int q=dnTap(x,y);if(q)b|=q;else{DEN_EDIT pick=wall_near(p.x,p.y);focus=-1;}}
        if(b&(LEFT|RIGHT|UP|DOWN)){focus=dnStep(focus<0?-1:focus,9,spot,b);lb_sound(SE_MOVE);}if(b&A_&&focus>=0)pick=focus;
        if(pick>=0&&now_()-at>.45){at=now_();den_do(pick,pick);}DEN_EDIT den.focus=focus;
        if(b&MINUS&&!den_over()){lb_sound(SE_BACK);den_do(WALL_QUIT,-1);}
        was=down;if(dirty){dirty=0;dnShow(6);}
    }
}
void logbook_den(int game){
    switch(game){case DEN_COINS:playCoins();break;case DEN_NIM:playNim();break;case DEN_CLOCK:playClock();break;case DEN_JUGS:playJugs();break;case DEN_FERRY:playFerry();break;case DEN_CHURCH:playChurch();break;case DEN_WALL:playWall();break;}
    atomic_store(&lbOpen,0);dirty=1;
}
