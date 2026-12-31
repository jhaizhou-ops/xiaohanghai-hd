// 航线图：一张大海图配一块说明牌。光标在标记之间跳，停在哪里右边就写哪里，不再一层层弹窗。
#include "marks.h"
typedef struct{int kind,at;}Pin;                           // kind：0 城市 1 舰队 2 补给村 3 海域
typedef struct{float x,y;int n;Pin pin[24];}Stop;          // 挤在一处的归成一站
enum{P_TOWN,P_SAIL,P_SITE,P_AREA};
static Stop stop_[140];static int nStop,cArea,cAt,cSeat,cSide,cHouse,cTop,cPick,cOut,cBar,cLast;static LBTown cTown;static LBVoyage cVoy;   // cPick：1 选一座城市 2 自动航行（出港后的选港）3 物价情报；cBar：光标在底部菜单的第几项
// 海图整屏一张（界面/海图/制图.py）。海域范围落在屏幕 (40,118) 起 1320×860 的一块里，四周接着画到边；两处算式要一致
// 放大缩小和海上那张航线图同一套（算式 canvas.h，手感的数 app/link.h）：图展开，字和记号不变大。cOver 是眼下的推拉，cWay 是海图 → 画布；cTurn 是世界图往东转了多少（原版世界坐标），左右是接着的
static float cZoom=1,cX,cY;static double cTurn;static CGAffineTransform cWay={1,0,0,1,0,0};
static const double *mapRect(void){return cArea!=7?ch.rect[cArea]:WHOLE;}
static const int SEAS[9]={0,1,2,3,4,5,6,8,7};              // 顶上那一排的次序：七片海、太平洋（8，原版没有的一张）、全世界（7）
static int seaNext(int a,int by){int k=0;while(k<8&&SEAS[k]!=a)k++;return SEAS[(k+by+9)%9];}
static NSString *seaWord(int a){return a==7?@"全世界":a==8?@"太平洋":zh(ch.areaName[a]);}
static int inSea(int a,double x,double y){const double *r=ch.rect[a];if(x<r[2]-40000)x+=40000;return x>=r[0]&&x<r[2]&&y>=r[1]&&y<r[3];}
static int cSlim;static double cMid=693;                     // 右边那张纸收着没有（只剩一条边）；看得见的那一块当中在哪儿，纸收着就往右挪
static CGPoint flatMap(float x,float y){                    // 没放大时落在哪
    return mapPoint(mapRect(),cArea==7?cTurn:0,(cMid-cX)/cZoom,x,y);
}
static double mapSpan(void){return cZoom/mapUnit(mapRect());}      // 一个世界坐标在图上多长
static CGPoint fogMap(float x,float y){const double *r=mapRect();return CGPointMake(700+(x-(r[0]+r[2])/2-(cArea==7?cTurn:0))/mapUnit(r),flatMap(WORLD_X,y).y);}      // 留白一整圈一整圈地铺，不找最近的那份
static CGPoint onMap(float x,float y){const CGPoint p=flatMap(x,y);return CGPointMake(p.x*cZoom+cX,p.y*cZoom+cY);}
static CGPoint offMap(CGPoint p){return CGPointMake((p.x-cX)/cZoom,(p.y-cY)/cZoom);}
static int insideMap(float x,float y){return cArea==7||CGRectContainsPoint(CGRectInset(MAP,6,6),flatMap(x,y));}
static int seenAt(CGPoint p,CGFloat out){return CGRectContainsPoint(CGRectInset(mapRoom,-out,-out),p);}      // 看得见的那一块里；out：外面多认一圈
static void addPin(int kind,int at,CGPoint p,CGFloat near_){
    for(int i=0;i<nStop;i++)if(hypot(stop_[i].x-p.x,stop_[i].y-p.y)<near_&&stop_[i].pin[0].kind!=P_AREA){if(stop_[i].n<24)stop_[i].pin[stop_[i].n++]=(Pin){kind,at};return;}
    if(nStop<140){Stop *s=&stop_[nStop++];s->x=p.x;s->y=p.y;s->n=1;s->pin[0]=(Pin){kind,at};}
}
static int cDot;static double cDotX,cDotY;                // 图上随手点了一处（内测 某位玩家）：写它的经纬度。点着它的时候，城和船都不算选中
static Pin pinWas(void){return cAt>=0&&cAt<nStop?stop_[cAt].pin[MIN(cSeat,stop_[cAt].n-1)]:(Pin){-1,0};}
static Pin pinNow(void){return cDot?(Pin){-1,0}:pinWas();}
enum{WARE_HIT=900};                                         // 特产第几格从这个号起：城市记号也是 HIT_SLOT，号是第几处
static int cGood;                                            // 点着特产的第几格，加一
static void chLook(void){cDot=0;Pin p=pinNow();if(p.kind==P_TOWN&&cTown.id!=ch.port[p.at].id){cGood=0;lb_town(ch.port[p.at].id,&cTown);if(cPick==2)lb_voyage(cTown.id,&cVoy);}dirty=1;}
static void chPins(void){                                  // 照眼下的大小把记号摆好
    const int a=cArea;nStop=0;
    if(a<7)for(int i=0;i<ch.nPorts;i++)if(ch.port[i].area==a)addPin(P_TOWN,i,onMap(ch.port[i].x,ch.port[i].y),1);
    for(int t=0,n=nStop;t<8;t++)for(int i=0;i<n;i++)for(int j=0;j<i;j++){              // 挨得太近的城标轻轻推开，免得互相盖住
        double x=stop_[i].x-stop_[j].x,y=stop_[i].y-stop_[j].y,d=hypot(x,y),k=(38-d)/4;if(k<=0||d<.1)continue;x*=k/d;y*=k/d;stop_[i].x+=x;stop_[i].y+=y;stop_[j].x-=x;stop_[j].y-=y;}
    if(cPick!=3&&(a!=7||cPick!=1))for(int i=0;i<24;i++)if(ch.site[i].known&&insideMap(ch.site[i].x,ch.site[i].y))addPin(P_SITE,i,onMap(ch.site[i].x,ch.site[i].y),1);
    if(cPick!=1&&cPick!=3)for(int i=0;i<ch.nSails;i++)if(insideMap(ch.sail[i].x,ch.sail[i].y))addPin(P_SAIL,i,onMap(ch.sail[i].x,ch.sail[i].y),20);
    if(a==7)for(int i=0;i<9;i++)if(i!=7){double *r=ch.rect[i];addPin(P_AREA,i,onMap((r[0]+r[2])/2,(r[1]+r[3])/2),0);}
}
static void chGo(int a,CGPoint from){                      // 换一片海，回到默认大小；from 是光标想停的地方，没放大时的坐标
    cArea=a;cSeat=cTop=0;cHouse=-1;cZoom=1;cX=cY=0;cTurn=0;if(a==7)for(int i=0;i<ch.nSails;i++)if(ch.sail[i].me&&(cTurn=worldTurn(0,ch.sail[i].x,0,0)))from=CGPointMake(700,from.y);chPins();      // 自家的船在太平洋当中，图就转过去
    cAt=0;double top=1e9;
    for(int i=0;i<nStop;i++){double d=hypot(stop_[i].x-from.x,stop_[i].y-from.y);if(cPick==1&&a<7&&stop_[i].pin[0].kind!=P_TOWN)d+=5e3;if(d<top){top=d;cAt=i;}}
    cTown.id=-1;chLook();
}
// 推拉以后重新摆一遍：分得开的自己散开，选着的还是那一样
static void chSpread(void){const Pin was=pinWas();chPins();for(int i=0;i<nStop;i++)for(int j=0;j<stop_[i].n;j++)if(stop_[i].pin[j].kind==was.kind&&stop_[i].pin[j].at==was.at){cAt=i;cSeat=j;}dirty=1;}
static CGRect boardAt(CGFloat y){return CGRectMake(PX-6,100,PW+12,MAX(300,y+14-100));}      // 右边说明纸占的地方
static CGFloat paperEdge(void){return cSlim?canvas.w-slimOf(Z,canvas.tap,canvas.right):paperLeft(boardAt(0));}      // 图露到画布上哪里为止
static CGRect clearMap(void){                              // 图上没被标题、说明纸、按键条压着的一块
    const CGFloat t=MAX(canvas.top,0)+94*Z+8,l=MAX(canvas.left,0)+10;return CGRectApplyAffineTransform(CGRectMake(l,t,paperEdge()-10-l,canvas.h-70*Z-t),CGAffineTransformInvert(cWay));
}
static void chShow(void){                                  // 放大着的时候，选中的那处出了当中，就挪回来；世界图是转过去
    if(cArea==7&&cZoom<=1&&cAt<nStop&&fabs(stop_[cAt].x-cMid)>cMid-53){cTurn=remainder(cTurn+(stop_[cAt].x-cMid)*WORLD_U,40000);chSpread();}
    if(cZoom<=1||cAt>=nStop)return;const Stop *s=&stop_[cAt];const CGRect r=clearMap(),in=CGRectInset(r,r.size.width*.08,r.size.height*.1);if(CGRectContainsPoint(in,CGPointMake(s->x,s->y)))return;
    cX+=CGRectGetMidX(in)-s->x;cY+=CGRectGetMidY(in)-s->y;chartHold(cWay,canvas.w,canvas.h,&cZoom,&cX,&cY);chSpread();
}
static void chMid(void){cMid=cSlim?CGRectGetMidX(clearMap()):693;}
static void chFold(int on){if(cSlim==on)return;cSlim=on;chMid();chSpread();}      // 收、放：图一动不动，只是露多少
static void chPull(const LBMap *m){                         // 手指、滚轮、摇杆来的推拉
    if(cSlim&&m->side&&m->dx<0){lb_spent();chFold(0);chShow();lb_sound(SE_PAGE);return;}      // 按住那条边往里拉：放出来，剩下那半截不再拖图
    const float z=cZoom,x=cX,y=cY;const double was=cTurn;if(cArea==7)cTurn=remainder(cTurn-m->dx*canvas.w/cWay.a/cZoom*WORLD_U,40000);if((m->dx||m->dy)&&cZoom>1)chartDrag(cWay,canvas.w,canvas.h,cArea==7?0:m->dx*canvas.w,m->dy*canvas.h,&cZoom,&cX,&cY);
    if(m->grow!=1){CGPoint p=CGPointMake(m->x*canvas.w,m->y*canvas.h);if(m->x<0){const CGPoint o=onMap(cDotX,cDotY);p=cDot&&seenAt(o,0)?CGPointApplyAffineTransform(o,cWay):cAt<nStop&&seenAt(CGPointMake(stop_[cAt].x,stop_[cAt].y),0)?CGPointApplyAffineTransform(CGPointMake(stop_[cAt].x,stop_[cAt].y),cWay):CGPointMake(canvas.w*.35,canvas.h/2);}chartGrow(cWay,canvas.w,canvas.h,p.x,p.y,m->grow,&cZoom,&cX,&cY);}
    if(cZoom!=z||cX!=x||cY!=y||cTurn!=was)chSpread();
}
static int chDot(CGPoint p){                                // 点在空处：p 是画布上的一点，得在图露着的那一块里
    p=CGPointApplyAffineTransform(p,CGAffineTransformInvert(cWay));if(!CGRectContainsPoint(clearMap(),p))return 0;p=offMap(p);
    const double *r=mapRect(),u=mapUnit(r);cDotX=(p.x-700)*u+(r[0]+r[2])/2+(cArea==7?cTurn:0);cDotX-=floor(cDotX/40000)*40000;cDotY=(p.y-548)*u+(r[1]+r[3])/2;return cDot=1;      // mapPoint 反过来
}
static void chMove(int dx,int dy){
    int best=-1;double top=1e9;Stop *o=&stop_[cAt];
    for(int i=0;i<nStop;i++){double x=stop_[i].x-o->x,y=stop_[i].y-o->y,a=x*dx+y*dy,s=fabs(dx?y:x);if(i==cAt||a<3||s>a*2.2)continue;double d=a+s*1.6;if(d<top){top=d;best=i;}}
    if(best>=0){cAt=best;cSeat=0;cTop=0;chShow();chLook();lb_sound(SE_MOVE);return;}
    if(cArea>6)return;                                     // 走到图边就翻到相邻的海域
    static const int W[4][3]={{0,0,0},{2,1,3},{4,4,4},{6,5,7}};const int *w=W[dy<0?0:dx>0?1:dy>0?2:3];
    for(int k=0;k<3;k++){int a=ch.next[cArea][w[k]];if(a<7){CGPoint p=offMap(CGPointMake(o->x,o->y));if(dx)p.x=dx>0?MAP.origin.x:CGRectGetMaxX(MAP);else p.y=dy>0?MAP.origin.y:CGRectGetMaxY(MAP);chGo(a,p);lb_sound(SE_PAGE);return;}}
}
static int litHouse(void){return cSide&&cHouse>=0&&cArea<7?ch.in[cArea][cHouse]:ch.me;}   // 现在点亮哪家商会的地盘
static unsigned lit(void){const int h=litHouse();return h<LB_HOUSES?1u<<h:0;}
static int toneOf(int h){return h==ch.me?T_OURS:h<LB_HOUSES&&ch.house[h].tie==4?T_FOE:T_NONE;}
static int litTone(void){const int t=toneOf(litHouse());return t?t:T_LIT;}
// 放大着的底图：整张在显卡上贴，跟手（ground.metal.h），处理器只画记号和字。自动航行那页要把画好的海留给原程序垫底，照旧自己画
static id<MTLTexture> cFloor;static NSString *cFloorOf;static int cLive,cPaper;      // cPaper：右边那张纸第几版，按了、点了、停着重画都换一版，推拉不换。cLive：正翻着能推拉的这一页。别的页也用这张图，那儿整张画在纸上
static void worldFloor(double turn){const double held=cTurn;cTurn=remainder(turn,40000);worldSheet(-cTurn/WORLD_U);seaFog(&ch,fogMap,ROUND,1);cTurn=held;}
static void seaSheet(void){image(art(F(@"chart/%d.jpg",cArea)),CHART);if(cArea==8)seaFog(&ch,fogMap,CHART,WORLD_U/mapUnit(mapRect()));}      // 原来七片海的细图照原版不盖；太平洋是我们加的，和世界图盖同一份
static void chFloor(unsigned seen){
    const CGAffineTransform t=CGAffineTransformConcat(CGAffineTransformMake(cZoom,0,0,cZoom,cX,cY),cWay);const CGRect all=cArea==7?ROUND:CHART;      // 世界图也只铺一张，转就是整张挪
    void (^sheet)(void)=^{if(cArea!=7){seaSheet();return;}worldFloor(cPick==2?cTurn:0);};
    if(cPick==2){CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformMake(cZoom,0,0,cZoom,cX,cY));const int was=rough;rough=1;sheet();rough=was;CGContextRestoreGState(cx);chartCorners();return;}
    NSString *k=F(@"%d %x",cArea,seen);if(![k isEqual:cFloorOf]){
        const size_t W=all.size.width,H=all.size.height;CGContextRef keep=cx;cx=freshPad(W,H);if(!cx){cx=keep;return;}CGContextTranslateCTM(cx,-all.origin.x,H+all.origin.y);CGContextScaleCTM(cx,1,-1);bakeOnce=1;sheet();bakeOnce=0;
        static id<MTLDevice> dev;if(!dev)dev=MTLCreateSystemDefaultDevice();MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:W height:H mipmapped:NO];d.usage=MTLTextureUsageShaderRead;
        cFloor=[dev newTextureWithDescriptor:d];[cFloor replaceRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0 withBytes:CGBitmapContextGetData(cx) bytesPerRow:W*4];CGContextRelease(cx);cx=keep;cFloorOf=k;}
    backdrop(@"海图的四角",^{CGContextClearRect(cx,whole());chartCorners();});
    groundNext.has[0]=1;groundNext.top[0]=1;groundNext.base[0]=((all.origin.x-(cArea==7?remainder(cTurn,40000)/WORLD_U:0))*t.a+t.tx)*dens;groundNext.base[1]=(all.origin.y*t.d+t.ty)*dens;groundNext.base[2]=t.a*dens;groundLend=^{lbGroundPic=cFloor;};
}
static void seaBase(unsigned me){                         // 整屏海图、没探明的地方、航线
    unsigned seen=0;if(cArea>6)for(int i=0;i<24;i++)seen|=(ch.site[i].known!=0)<<i;
    if(cZoom>1||(cArea==7&&cPick!=2&&cLive))chFloor(seen);else if(cArea==7)backdrop(F(@"海图 7 %x %.0f",seen,cTurn),^{worldFloor(cTurn);chartCorners();});else backdrop(F(@"海图 %d %x",cArea,seen),^{seaSheet();chartCorners();});if(cArea!=7)seaLanes(&ch,cArea,me,litTone(),mapSpan(),onMap);if(!cSide)seaTold(&ch,mapSpan(),onMap);
}
static CGRect berth(int i,CGFloat z){                      // 船停在城边空着的一侧：右、左、上、下，别压着邻近的港
    Stop *s=&stop_[i];CGRect c[4]={CGRectMake(s->x+15,s->y-z*.5,z,z),CGRectMake(s->x-15-z,s->y-z*.5,z,z),CGRectMake(s->x-z/2,s->y-30-z,z,z),CGRectMake(s->x-z/2,s->y+10,z,z)};
    for(int k=0;k<4;k++){int hit_=0;for(int j=0;j<nStop;j++)if(j!=i&&CGRectIntersectsRect(CGRectInset(c[k],4,6),CGRectMake(stop_[j].x-20,stop_[j].y-28,40,40)))hit_=1;if(!hit_&&CGRectContainsRect(mapRoom,c[k]))return c[k];}return c[0];
}
static void drawSea(void){
    mapRoom=cZoom>1?clearMap():MAP;if(cSlim&&cZoom<=1)mapRoom.size.width=CGRectGetMaxX(clearMap())-mapRoom.origin.x;unsigned me=lit();seaBase(me);Pin now=pinNow();
    if(cArea==7)for(int i=0;i<7;i++){double *r=ch.rect[i];const CGFloat w=(r[2]-r[0])/WORLD_U*cZoom;CGPoint a=onMap((r[0]+r[2])/2,r[1]),b=onMap((r[0]+r[2])/2,r[3]);CGRect q=CGRectMake(a.x-w/2,a.y,w,b.y-a.y);int on=now.kind==P_AREA&&now.at==i;seaFrame(q,on);
        int k=0;for(int j=0;j<nStop;j++)if(stop_[j].pin[0].kind==P_AREA&&stop_[j].pin[0].at==i)k=j;q=CGRectIntersection(q,mapRoom);if(!CGRectIsEmpty(q))spot(q,HIT_SLOT,k);}
    if(cPick==2&&cArea<7&&now.kind==P_TOWN&&cVoy.n>1){static CGPoint q[180];for(int i=0;i<cVoy.n;i++)q[i]=onMap(cVoy.p[i][0],cVoy.p[i][1]);mapJoin(q,cVoy.n,cVoy.n-1,mapSpan(),^double(int i){return cVoy.p[i][0];});track(q,cVoy.n,cVoy.code!=0);}
    nTaken=0;if(cArea==7)for(int i=0;i<9;i++)if(i!=7){double *r=ch.rect[i];CGPoint a=onMap((r[0]+r[2])/2,(r[1]+r[3])/2);int on=now.kind==P_AREA&&now.at==i;if(!seenAt(a,-40))continue;const CGRect q=seaName(seaWord(i),a,on);if(i==8)for(int j=0;j<nStop;j++)if(stop_[j].pin[0].kind==P_AREA&&stop_[j].pin[0].at==8)spot(q,HIT_SLOT,j);}      // 太平洋不画框，点它的名字
    for(int i=0;i<nStop;i++){Stop *s=&stop_[i];if(s->pin[0].kind!=P_AREA)taken[nTaken++]=CGRectMake(s->x-17,s->y-26,34,36);}
    if(cArea!=7)for(int i=0;i<ch.nPorts;i++)if(ch.port[i].area!=cArea&&(insideMap(ch.port[i].x,ch.port[i].y)||(cSlim&&seenAt(onMap(ch.port[i].x,ch.port[i].y),-6)))){CGPoint p=onMap(ch.port[i].x,ch.port[i].y);if(!seenAt(p,40))continue;city(p.x,p.y,.8,ch.port[i].big,0,1);if((!cPick||cPick==2)&&seenAt(p,0))spot(CGRectMake(p.x-22,p.y-26,44,44),HIT_ROW,ch.port[i].area);}   // 邻海的港口淡淡画出，点了就过去
    for(int pass=0;pass<2;pass++)for(int i=0;i<nStop;i++){   // 由北往南画，南边的压住北边的；选中的最后画
        Stop *s=&stop_[i];Pin p=s->pin[0];if(p.kind==P_AREA||(i==cAt&&!cDot)!=pass||!seenAt(CGPointMake(s->x,s->y),70))continue;if(seenAt(CGPointMake(s->x,s->y),0))spot(CGRectMake(s->x-26,s->y-32,52,52),HIT_SLOT,i);if(pass){CGPoint c=CGPointMake(s->x,s->y-5);if(now.kind==P_SAIL&&p.kind!=P_SAIL){const CGRect b=berth(i,ch.sail[now.at].me?66:42);c=CGPointMake(CGRectGetMidX(b),CGRectGetMidY(b));}halo(c.x,c.y,32);}      // 选中的是停在城边的船，圈就套在船上
        if(p.kind==P_TOWN){LBMark *m=&ch.port[p.at];int on=(m->who&me)!=0;city(s->x,s->y,m->big?1.0:.96,m->big,on?litTone():0,cSide&&!on);}
        if(p.kind==P_SITE)camp(s->x,s->y);
    }
    for(int i=0;i<nStop;i++){Stop *s=&stop_[i];int k=0,me_=-1,first=-1;for(int j=0;j<s->n;j++)if(s->pin[j].kind==P_SAIL){k++;if(first<0)first=s->pin[j].at;if(ch.sail[s->pin[j].at].me)me_=s->pin[j].at;}
        if(!k||!seenAt(CGPointMake(s->x,s->y),70))continue;int c=me_>=0?me_:first,sea=s->pin[0].kind==P_SAIL;LBSail *q=&ch.sail[c];CGFloat z=me_>=0?66:42;CGRect r=sea?CGRectMake(s->x-z/2,s->y-z*.62,z,z):berth(i,z);   // 在海上就画在原处
        CGContextSaveGState(cx);lift(3,8,.8);inside(art(shipArt(q->type[0])),r);CGContextRestoreGState(cx);if(nTaken<260)taken[nTaken++]=r;
        swatch(CGRectMake(CGRectGetMidX(r)-15,CGRectGetMaxY(r)-3,30,8),2.5,q->kind);if(!cSide&&seenAt(CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r)),0))spot(CGRectInset(r,-2,-4),HIT_SHIP,i);
        if(k>1){CGRect n=CGRectMake(CGRectGetMaxX(r)-9,r.origin.y-4,24,24);box(n,12,HULL);rim(n,12,HEX(0xe3bd7c,1),1.3);text(F(@"%d",k),CGRectGetMidX(n),n.origin.y+18,NUM,17,CREAM,C_);}
    }
    if(cDot){const CGPoint p=onMap(cDotX,cDotY),q[4]={{p.x,p.y-9},{p.x+9,p.y},{p.x,p.y+9},{p.x-9,p.y}};if(seenAt(p,0)){halo(p.x,p.y,28);shape(q,4,WINE,HEX(0xffe9b0,1),1);nameTag(geo(cDotX,cDotY),p.x,p.y,40,1);}}
    else if(cAt<nStop&&now.kind!=P_AREA&&seenAt(CGPointMake(stop_[cAt].x,stop_[cAt].y),0))nameTag(now.kind==P_TOWN?zh(ch.port[now.at].name):now.kind==P_SITE?zh(ch.site[now.at].name):zh(ch.sail[now.at].name),stop_[cAt].x,stop_[cAt].y,48,1);
    for(int big=1;big>=0;big--)for(int i=0;i<nStop;i++){Pin p=stop_[i].pin[0];if((i==cAt&&!cDot)||p.kind!=P_TOWN||ch.port[p.at].big!=big||!seenAt(CGPointMake(stop_[i].x,stop_[i].y),0))continue;nameTag(zh(ch.port[p.at].name),stop_[i].x,stop_[i].y,25,0);}
}
static CGFloat cardTown(CGFloat y){
    LBTown *t=&cTown;CGFloat x=PX+34,x2=PX+PW-34;fit(zh(t->name),x,y+46,BRUSH,50,INK,L_,x2-x-120);if(t->known)text(F(@"景气 %@",zh(t->mood)),x2,y+42,KAI,22,SEPIA,R_);text(zh(t->typeName),x,y+84,KAI,23,SEPIA,L_);for(int i=0;i<ch.nPorts;i++)if(ch.port[i].id==t->id)text(geo(ch.port[i].x,ch.port[i].y),x2,y+84,KAI,20,SEPIA,R_);y+=104;
    if(!t->known){pair(@"疲劳",F(@"%d",ch.tired),x,x2,y+22,INK);return para(@"还没去过，不清楚。",x,y+42,x2-x,100,22,32,SEPIA)+20;}      // 原版没发现的大港也只写这几样（14c5fc）
    CGFloat m=(x+x2)/2;pair(@"发展度",F(@"%d",t->dev),x,m-16,y+30,INK);pair(@"武装度",F(@"%d",t->arms),m+16,x2,y+30,INK);y+=88;
    head(@"占有率",x,y,x2);y+=16;int any=0;for(int k=0;k<3;k++)if(t->share[k]){any=1;y+=34;const Ink c=whose(t->tone[k],INK);fit(zh(t->who[k]),x,y,KAI,23,c,L_,210);meter(x+222,y-13,120,9,t->share[k]/100.,0,whose(t->tone[k],OCHRE),HEX(0x5b3a1e,.2));text(F(@"%d%%",t->share[k]),x2,y+1,NUM,24,c,R_);}
    if(!any){y+=34;text(@"还没有商会占有份额",x,y,KAI,21,SEPIA,L_);}y+=54;
    head(@"交易所卖的特产",x,y,x2);y+=18;const int n=wares(t,x-4,x2+4,y,74,cGood);for(int k=0;k<5;k++)if(!CGRectIsEmpty(wareBox[k]))spot(wareBox[k],HIT_SLOT,WARE_HIT+k);
    if(!n)text(@"眼下没有",x,y+28,KAI,22,SEPIA,L_);return y+(n?118:50);
}
static void cardHouse(LBHouse *h,CGFloat y){
    CGFloat x=PX+34,x2=PX+PW-34,a=x;if(h->known>0){faceOf(h->bust,CGRectMake(x,y+4,92,92));a=x+108;}
    fit(zh(h->name),a,y+44,BRUSH,40,INK,L_,x2-a);if(*h->base)text(F(@"根据地　%@",zh(h->base)),a,y+82,KAI,21,SEPIA,L_);y+=122;
    if(h->known<1){text(@"还不知道这家的底细",x,y+24,KAI,22,SEPIA,L_);return;}
    __block CGFloat at=y+18;void (^row)(NSString*,NSString*,Ink)=^(NSString *k,NSString *v,Ink c){pair(k,v,x,x2,at,c);at+=35;};
    row(cArea<7?F(@"%@势力",zh(ch.areaName[cArea])):@"势力",num(h->power[MIN(cArea,6)]),INK);row(@"综合势力",num(h->total),INK);row(@"舰队",F(@"%d 支",h->fleets),INK);row(@"金币",h->gold<0?@"不明":num(h->gold),INK);
    if(h->id!=ch.me){row(@"关系",zh(h->tieName),h->tie==4?FOES:h->tie==5?INK:LEAF);text(@"友好度",x,at,KAI,21,SEPIA,L_);meter(x+90,at-12,230,10,h->love/100.,0,HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));text(F(@"%d",h->love),x2,at+1,NUM,24,INK,R_);}
}
// 自动航行：能不能去、走哪几座城、粮水够几天；能走就给一个大按钮
static NSString *why(void){
    LBVoyage *v=&cVoy;NSString *to=zh(cTown.name);if(v->code==1&&!v->shareFrom)return F(@"%@还没有本商会的份额，从这里排不出航线。",zh(v->here));if(v->code==1&&!v->shareTo)return F(@"%@还没有本商会的份额，自动航行去不了。",to);
    if(v->code==1)return F(@"去%@的航线还没有连通：沿途的城市也要有本商会的份额。",to);if(v->code==2||v->code==3)return F(@"船上没有%@，自动航行要有人担这个职务。",zh(v->need));return @"舰队正在航行。";
}
static void press_(CGRect r,NSString *k,NSString *s,int bit){hrGroove(r,1);CGFloat w=MIN(widthOf(s,KAI,27),r.size.width-80),q=lead(44),x=CGRectGetMidX(r)-(w+q)/2;knob(k,x+16,CGRectGetMidY(r));fit(s,x+q,CGRectGetMidY(r)+10,KAI,27,WINE,L_,w+2);spot(r,HIT_KEY,bit);}
static CGFloat cardVoyage(CGFloat y){
    LBVoyage *v=&cVoy;CGFloat x=PX+34,x2=PX+PW-34;head(@"自动航行",x,y+20,x2);y+=34;
    if(v->to==v->from){text(@"船队就停在这座港里",x,y+26,KAI,22,INK,L_);press_(CGRectMake(x-6,y+44,x2-x+12,56),@"B",F(@"到%@港口去",zh(cTown.name)),B_);return y+112;}
    if(v->code){CGFloat z=para(why(),x,y+4,x2-x,100,22,32,WINE);return z+4;}
    NSMutableString *s=[NSMutableString stringWithString:v->nVia?@"途经 ":@"一路直达，中途不经别的城市"];for(int i=0;i<v->nVia;i++)[s appendFormat:@"%@%@",i?@"、":@"",zh(v->via[i])];fit(s,x,y+26,KAI,22,INK,L_,x2-x);
    int low=MIN(v->food,v->water)<=5;text(F(@"粮食约够 %d 天　水约够 %d 天",MIN(999,v->food),MIN(999,v->water)),x,y+58,KAI,21,low?WINE:SEPIA,L_);press_(CGRectMake(x-6,y+76,x2-x+12,56),@"A",F(@"自动航行去%@",zh(cTown.name)),A_);return y+144;
}
static int hRows=8;static CGFloat hH=49;
static CGFloat sideBody(CGFloat y){                        // 说明牌的内容，返回写到了哪里
    if(cDot){text(@"图上一处",PX+34,y+46,BRUSH,46,INK,L_);text(geo(cDotX,cDotY),PX+34,y+100,KAI,32,INK,L_);return para(@"在海上的航线图里点这一处，能设成方位标，照着它的方向走。",PX+34,y+122,PW-68,120,22,32,SEPIA)+6;}
    Pin now=pinNow();if(now.kind<0){text(cArea==8?@"太平洋上还没找到过村庄":@"这片海你还没去过",PX+PW/2,y+60,KAI,24,SEPIA,C_);return y+100;}
    Stop *s=&stop_[cAt];
    if(s->n>1){                                            // 一处不止一样东西：上面一排小签，换着看
        int rows=cPick==2?2:4;y+=12;cTop=keep(cSeat,cTop,s->n,rows);
        for(int i=cTop;i<s->n&&i<cTop+rows;i++){Pin q=s->pin[i];int on=i==cSeat;CGRect r=CGRectMake(PX+24,y+(i-cTop)*42,PW-54,38);if(on)hrGroove(r,1);else rule(r.origin.x+4,CGRectGetMaxY(r)+1,CGRectGetMaxX(r)-4,CGRectGetMaxY(r)+1,HEX(0x8a6030,.28),1);spot(r,HIT_TAB,i);
            NSString *t=q.kind==P_TOWN?zh(ch.port[q.at].name):q.kind==P_SAIL?zh(ch.sail[q.at].name):zh(ch.site[q.at].name);if(q.kind==P_SAIL)inside(art(shipArt(ch.sail[q.at].type[0])),CGRectMake(r.origin.x+7,r.origin.y+3,32,32));else if(q.kind==P_TOWN)city(r.origin.x+23,r.origin.y+27,.72,ch.port[q.at].big,ch.port[q.at].who&lit()?litTone():0,0);else camp(r.origin.x+23,r.origin.y+24);
            fit(t,r.origin.x+50,r.origin.y+27,KAI,22,on?WINE:INK,L_,r.size.width-80);if(q.kind==P_SAIL)swatch(CGRectMake(CGRectGetMaxX(r)-22,r.origin.y+13,12,12),2,ch.sail[q.at].kind);}
        slider(PX+PW-20,y,MIN(rows,s->n)*42-4,cTop,s->n,rows);y+=MIN(rows,s->n)*42+12;
    }
    if(now.kind==P_TOWN){y=cardTown(y);return cPick==2?cardVoyage(y):y;}
    if(now.kind==P_SAIL)return cardSail(&ch.sail[now.at],PX+34,PX+PW-34,s->n>1?y:y+14)+8;      // 单独一支：头像让开折角
    if(now.kind==P_SITE){text(zh(ch.site[now.at].name),PX+34,y+46,BRUSH,46,INK,L_);text(geo(ch.site[now.at].x,ch.site[now.at].y),PX+PW-34,y+44,KAI,20,SEPIA,R_);return para(@"寻访到的地方，出海时可以靠过去补给。",PX+34,y+66,PW-68,120,22,32,SEPIA)-8;}
    LBHouse *h;int a=now.at,towns=0,fleets=0;for(int i=0;i<ch.nPorts;i++)towns+=ch.port[i].area==a;for(int i=0;i<ch.nSails;i++)fleets+=inSea(a,ch.sail[i].x,ch.sail[i].y);if(a==8){int found=0;for(int i=0;i<24;i++)found+=ch.site[i].known&&inSea(8,ch.site[i].x,ch.site[i].y);text(seaWord(a),PX+34,y+52,BRUSH,56,INK,L_);pair(@"找到的村庄",F(@"%d 处",found),PX+34,PX+PW-34,y+110,INK);pair(@"看得见的舰队",F(@"%d 支",fleets),PX+34,PX+PW-34,y+152,INK);return y+166;}      // 太平洋上没有城市，也就没有势力排名
    CGFloat x=PX+34,x2=PX+PW-34;text(zh(ch.areaName[a]),x,y+52,BRUSH,56,INK,L_);pair(@"知道的城市",F(@"%d 座",towns),x,x2,y+110,INK);pair(@"看得见的舰队",F(@"%d 支",fleets),x,x2,y+152,INK);head(@"势力排名",x,y+214,x2);int i=0;
    for(;i<ch.nIn[a]&&i<8;i++){h=&ch.house[ch.in[a][i]];CGFloat q=y+254+i*42;text(F(@"%d",i+1),x+14,q,NUM,22,SEPIA,C_);fit(h->known||h->id==ch.me?zh(h->name):F(@"？　据 %@",zh(h->base)),x+40,q,KAI,23,whose(toneOf(h->id),INK),L_,250);text(h->known?F(@"%d",h->power[a]):@"？",x2,q,h->known?NUM:KAI,23,INK,R_);}
    if(!i){text(@"还没有商会落脚",x,y+254,KAI,22,SEPIA,L_);i=1;}return y+254+i*42;
}
static void board(CGFloat y){const CGRect r=boardAt(y);onPaper(r);vellum9(r);}   // 右边的说明纸，写到哪里长到哪里；写完 offPaper
static void boardEar(CGFloat y){                           // 能收的那一张：左上角折着，收着时整张往右推到只剩一条边
    const CGRect r=boardAt(y);onPaper(r);const CGFloat k=unitOf().a;if(cSlim)CGContextTranslateCTM(cx,(paperEdge()-paperLeft(r))/k,0);
    CGRect e=r;if(tightK<1)e.origin.y-=HEADROOM/tightK;earCut(e);vellum9(r);earFold(e,cSlim);
}
static void earSpot(CGFloat y){                             // 折角点得到的一块；收着时整条边都是
    const CGFloat k=unitOf().a,t=MAX(EAR+16,canvas.tap/k),h=tightK<1?HEADROOM/tightK:0;const CGRect r=boardAt(y);spot(cSlim?CGRectMake(r.origin.x-8,r.origin.y-h-8,slimOf(Z,canvas.tap,canvas.right)/k+8,r.size.height+h+16):CGRectMake(r.origin.x-(t-EAR)*.5,r.origin.y-h-(t-EAR)*.5,t,t/tightK),HIT_KEY,FOLD_);
}
static void drawSide(void){
    if(!cSlim)edgeShy(0,0,0,0);if(cSlim){                  // 只剩一条边：纸还是那么高
        CGFloat y=966;if(!cSide){const int k=nHit;onPaper(CGRectMake(PX-6,100,PW+12,10));CGContextClipToRect(cx,CGRectMake(-9,-9,1,1));y=sideBody(134);offPaper();nHit=k;}boardEar(y);earSpot(y);{const CGRect q=hit[nHit-1].r;edgeShy((q.origin.x+MX)/canvas.w,(q.origin.y+MY)/canvas.h,1,(CGRectGetMaxY(q)+MY)/canvas.h);}offPaper();return;
    }
    if(cSide){                                             // 看地盘：选一家，图上点亮它的城市和航线
        int n=ch.nIn[cArea];boardEar(966);text(F(@"%@的商会",zh(ch.areaName[cArea])),PX+48,phone?150:158,BRUSH,34,INK,L_);
        hRows=rowsOf(49,8,n,&hH);cTop=keep(cHouse,cTop,n,hRows);
        for(int i=cTop;i<n&&i<cTop+hRows;i++){LBHouse *h=&ch.house[ch.in[cArea][i]];int on=i==cHouse;CGRect r=CGRectMake(PX+20,168+(i-cTop)*hH+(hH-49)/2,PW-44,44);if(on)hrGroove(r,1);else rule(r.origin.x+4,CGRectGetMaxY(r)+2,CGRectGetMaxX(r)-4,CGRectGetMaxY(r)+2,HEX(0x8a6030,.25),1);spot(CGRectInset(r,0,(49-hH)/2),HIT_PICK,i);Ink a=on?WINE:INK;
            swatch(CGRectMake(r.origin.x+14,r.origin.y+15,14,14),3,h->id==ch.me?1:h->tie==1?5:h->tie==2?4:h->tie==3?3:h->tie==4?0:6);fit(h->known||h->id==ch.me?zh(h->name):F(@"？　据 %@",zh(h->base)),r.origin.x+42,r.origin.y+31,KAI,24,a,L_,260);text(h->known?F(@"%d",h->power[cArea]):@"？",CGRectGetMaxX(r)-14,r.origin.y+32,h->known?NUM:KAI,23,on?WINE:INK,R_);}
        slider(PX+PW-14,168,hRows*hH-6,cTop,n,hRows);if(!n)text(@"这里还没有商会落脚",PX+PW/2,332,KAI,23,SEPIA,C_);
        if(n){rule(PX+34,584,PX+PW-34,584,HEX(0x8a6030,.45),1);cardHouse(&ch.house[ch.in[cArea][cHouse]],614);}earSpot(966);offPaper();return;
    }
    int k=nHit;onPaper(CGRectMake(PX-6,100,PW+12,10));CGContextClipToRect(cx,CGRectMake(-9,-9,1,1));CGFloat y=sideBody(134);offPaper();nHit=k;   // 先空走一遍量高，牌有多少字就多高
    boardEar(y);sideBody(134);earSpot(y);offPaper();
}
static NSString *kbK[8],*kbW[8];static int kbB[8],nKb;
static void kb(NSString *k,NSString *w,int b){if(nKb<8){kbK[nKb]=k;kbW[nKb]=w;kbB[nKb++]=b;}}
static void kbDraw(void){                                   // 右下角按键条，先加的靠右
    if(!nKb)return;rail(1000);CGFloat x=1868;for(int i=0;i<nKb;i++)KEY(kbK[i],kbW[i],kbB[i])
    nKb=0;
}
static void bill(void){if(!toast)return;CGFloat w=widthOf(toast,KAI,24)+64;CGRect q=CGRectMake(52,926,w,52);pin(EDGE_BOTTOM|EDGE_LEFT,q);slip(q,1);text(toast,52+w/2,960,KAI,24,WINE,C_);unpin();}
static uint8_t *backPix;static int backW,backH;_Atomic int lbBackVer;              // 自动航行页中间那块另存一份当底层，原程序的对话和菜单压在它上面
static void backKeep(void){
    pthread_mutex_lock(&lbLock);const int w=pxOf(1920),h=pxOf(1080);if(backW!=w||backH!=h){free(backPix);backPix=malloc((size_t)w*h*4);backW=w;backH=h;}
    for(int j=0;j<h;j++)memcpy(backPix+(size_t)j*w*4,pix+((j+(int)(MY*dens))*(size_t)pixW+(int)(MX*dens))*4,(size_t)w*4);pthread_mutex_unlock(&lbLock);atomic_fetch_add(&lbBackVer,1);
}
void lb_back_lend(void (^use)(const void *px,int w,int h)){pthread_mutex_lock(&lbLock);if(backPix)use(backPix,backW,backH);pthread_mutex_unlock(&lbLock);}
static void chartNow(void){
    surface();nHit=0;CGContextSaveGState(cx);lowLine=cPick==2?0:1;{const CGFloat free=paperLeft(boardAt(0));cWay=chartFor(free);chMid();if(cZoom>1){const float x=cX,y=cY;chartHold(cWay,canvas.w,canvas.h,&cZoom,&cX,&cY);if(x!=cX||y!=cY)chSpread();}onChart(free);lb_map_room(paperEdge()/canvas.w);}drawSea();offStage();
    NSString *title=cPick==2?@"自动航行":cPick?@"选目的地":@"航线图";CGFloat tw=widthOf(title,BRUSH,42),x=52+26+tw+24+46,W=0,gap=30;for(int a=0;a<9;a++)W+=widthOf(seaWord(a),KAI,25)+gap;
    const CGFloat free=paperLeft(boardAt(0))-canvas.left-10-backRoom();const int lean=phone&&free<(x-40+W+48)*Z*.8;if(lean)W-=9*(gap-14),gap=14,x=52;      // 偏方的屏：放不下就不写页名、不画箭头，八片海直接点
    const CGRect bar=CGRectMake(40,26,x-40+W+(lean?12:48),60);const CGFloat kk=phone?MIN(Z,MIN(free/bar.size.width,(free+canvas.left)/(bar.size.width+40))):1;tagY=26*kk/Z;tagH=60*kk/Z;pinTo(EDGE_TOP|EDGE_LEFT,bar,kk,40,26);   // 八片海写一行，手机上不许伸到纸底下
    slip(bar,0);if(!lean){text(title,64,71,BRUSH,42,INK,L_);rule(64+tw+20,38,64+tw+20,74,HEX(0x8a6030,.45),1);knob(@"L",x-20,56);spot(CGRectMake(x-42,24,40,62),HIT_KEY,TL);}
    for(int k=0;k<9;k++){const int t=SEAS[k],on=t==cArea;NSString *s=seaWord(t);CGFloat w=widthOf(s,KAI,25)+gap;text(s,x+w/2,64,KAI,25,on?WINE:INK,C_);if(on)rule(x+gap/2,74,x+w-gap/2,74,WINE,2.4);spot(CGRectMake(x,24,w,62),HIT_ROW,t);x+=w;}
    if(!lean){knob(@"R",x+22,56);spot(CGRectMake(x,24,46,62),HIT_KEY,TR);}unpin();
    dated();{const CGFloat l=paperEdge()-24;const int was=moving;if(cArea==7||cZoom>1)moving=1;stayedIn(CGRectMake(l-MX,-MY,canvas.w-l,canvas.h),F(@"图边 %d%d",cPaper,cSlim),^{const int m=moving;moving=0;drawSide();moving=m;});moving=was;}Pin p=pinNow();      // 推拉着的时候右边这张纸不变。拖得动的图，停着时就烤好，起手头一格不用等
    nKb=0;const int hides=cSlim&&(cSide||p.kind==P_TOWN||p.kind==P_SAIL);int many=!cDot&&cAt<nStop&&stop_[cAt].n>1;
    if(cPick==2){                                          // 底部菜单：和海上同一条
        const CGRect r=CGRectMake(104,986,4*201+19,90);if(phone)pinTo(EDGE_BOTTOM|EDGE_LEFT,r,Z*.75,60,4);else pin(EDGE_BOTTOM|EDGE_LEFT,r);bed(r,2);rack(1,4,cBar,0);for(int k=0;k<4;k++)spot(rackAt(k),HIT_KEY,1<<(20+k));unpin();
        if(cBar){kb(@"B",@"回到海图",B_);kb(@"A",@"打开",A_);}
    }
    if(cSide){kb(@"B",@"返回海图",B_);if(ch.nIn[cArea]&&ch.house[ch.in[cArea][cHouse]].leader>=0)kb(@"A",hides?@"看说明":@"总司令资料",A_);if(!hides&&ch.nIn[cArea]&&ch.house[ch.in[cArea][cHouse]].tie==1)kb(@"Y",@"分占有率给他们",Y_);}
    else if(cPick==2&&!cBar){kb(@"B",@"到达港口",B_);kb(@"Y",cArea==7?@"看海域":@"全世界",Y_);if(cArea<7)kb(@"－",@"商会",MINUS);if(many)kb(@"ZR",F(@"换看 %d/%d",cSeat+1,stop_[cAt].n),ZR_);if(hides)kb(@"A",@"看说明",A_);else if(p.kind==P_SAIL)kb(@"A",@"舰队详细",A_);if(p.kind==P_AREA)kb(@"A",@"看这片海",A_);}
    else if(cPick!=2){kb(@"B",cPick?@"不选了":@"离开",B_);if(!cPick&&cArea<7)kb(@"－",@"商会地盘",MINUS);if(many)kb(@"X",F(@"这里还有（%d/%d）",cSeat+1,stop_[cAt].n),X_);
        if(hides)kb(@"A",@"看说明",A_);else if(p.kind==P_SAIL){if(ch.sail[p.at].order)kb(@"Y",@"变更命令",Y_);if(ch.sail[p.at].leader>=0)kb(@"A",@"提督资料",A_);}
        if(p.kind==P_AREA)kb(@"A",@"看这片海",A_);if(!hides&&p.kind==P_TOWN&&cPick)kb(@"A",F(@"就去%@",zh(ch.port[p.at].name)),A_);}
    if(!byTouch()&&!cBar)kb(U(hand_word(ACT_VIEW)),cSlim?@"放出右边的纸":@"收起右边的纸",FOLD_);kbDraw();bill();CGContextRestoreGState(cx);static int told=-1;if(told<0)told=getenv("HIT_LOG")!=NULL;if(told)fprintf(stderr,"CITYCHART 海=%d 选=%d:%d 倍=%.3f 挪=%.1f,%.1f 转=%.0f 点=%.0f,%.0f 收=%d 选处=%.0f 当中=%.0f\n",cArea,p.kind,p.kind==P_TOWN?ch.port[p.at].id:p.at,cZoom,cX,cY,cTurn,cDot?cDotX:-1,cDot?cDotY:-1,cSlim,cAt<nStop?stop_[cAt].x:-1,cMid);hand();      // 走查用
    if(cPick==2)backKeep();
}
static CGPoint where(void){return cAt<nStop?offMap(CGPointMake(stop_[cAt].x,stop_[cAt].y)):CGPointMake(CGRectGetMidX(MAP),CGRectGetMidY(MAP));}
static CGPoint home(void){for(int i=0;i<ch.nSails;i++)if(ch.sail[i].me)return flatMap(ch.sail[i].x,ch.sail[i].y);return CGPointMake(CGRectGetMidX(MAP),CGRectGetMidY(MAP));}
static void openArea(int a){if(a==cArea)return;int side=cSide;cArea=a;chGo(a,home());cSide=side&&a<7;if(cSide)cHouse=0;lb_sound(SE_PAGE);}
static int chartPress(unsigned b){                          // 1 离开 2 选定；自动航行页返回 SA_*
    if(!b)return 0;dirty=1;if(toast)toast=nil;Pin p=pinNow();
    if(cPick==2){for(int k=0;k<4;k++)if(b>>(20+k)&1){lb_sound(SE_OK);cBar=0;return SA_DECK+k;}
        if(cBar){if(b&LEFT)step(&cBar,-1,5);if(b&RIGHT)step(&cBar,1,5);if(cBar<1)cBar=b&LEFT?4:1;if(b&A_){int k=cBar;cBar=0;lb_sound(SE_OK);return SA_DECK+k-1;}if(b&(B_|PLUS|UP)){cBar=0;lb_sound(SE_BACK);}return 0;}
        if(b&PLUS){cSide=0;cBar=1;lb_sound(SE_MOVE);return 0;}}
    if(b&FOLD_){chFold(!cSlim);lb_sound(SE_PAGE);return 0;}
    if(cSlim&&((b&A_&&(cSide||p.kind==P_TOWN||p.kind==P_SAIL))||(b&Y_&&(cSide||(!cPick&&p.kind==P_SAIL))))){chFold(0);chShow();lb_sound(SE_PAGE);return 0;}      // 纸收着时按确定、按 Y（分占有率、变更命令）：对着谁办还看不见，先放出来看
    if(b&TL)openArea(seaNext(cArea,-1));if(b&TR)openArea(seaNext(cArea,1));if(b&(TL|TR))return 0;
    if(cSide){
        int n=ch.nIn[cArea];if(b&(B_|MINUS)){cSide=0;cTop=0;lb_sound(SE_BACK);return 0;}if(b&UP)step(&cHouse,-1,n);if(b&DOWN)step(&cHouse,1,n);
        if(b&A_&&n){int who=ch.house[ch.in[cArea][cHouse]].leader;if(who>=0){lb_sound(SE_OK);lb_card(who);}else say(@"还不知道这家的底细");}
        if(b&Y_&&n&&ch.house[ch.in[cArea][cHouse]].tie==1){const int h=ch.in[cArea][cHouse],a=cArea,to=cPick;lb_sound(SE_OK);cZoom=1;cX=cY=0;cTurn=0;lb_grant(h);lb_read();lb_chart_read();cPick=to;chGo(a,CGPointZero);cSide=1;for(int i=0;i<ch.nIn[a];i++)if(ch.in[a][i]==h)cHouse=i;lb_pad();return 0;}      // 麾下的才有：分占有率给他们
        return 0;
    }
    if(cPick==2){
        if(b&B_){lb_sound(SE_OK);return SA_PORT;}
        if(b&Y_){if(cArea!=7){cLast=cArea;openArea(7);}else openArea(cLast);return 0;}
        if(b&A_&&p.kind==P_SAIL){cOut=ch.sail[p.at].id;lb_sound(SE_OK);return SA_FLEET;}
        if(b&A_&&p.kind==P_TOWN){if(cVoy.to==cVoy.from){say(@"船队就停在这座港里");lb_sound(SE_BACK);return 0;}if(cVoy.code){say(why());lb_sound(SE_BACK);return 0;}cOut=ch.port[p.at].id;lb_sound(SE_OK);return SA_GO;}
    }
    if(b&B_){lb_sound(SE_BACK);return 1;}
    if(b&MINUS&&cPick!=1){if(cArea>6)say(cArea==8?@"太平洋上没有城市，哪家商会都没有地盘":@"先选一片海域，再看商会地盘");else{chFold(0);cDot=0;cSide=1;cHouse=cTop=0;for(int i=0;i<ch.nIn[cArea];i++)if(ch.in[cArea][i]==ch.me)cHouse=i;lb_sound(SE_OK);}return 0;}
    if(b&(cPick==2?ZR_:X_|ZR_)&&!cDot&&cAt<nStop&&stop_[cAt].n>1){cSeat=(cSeat+1)%stop_[cAt].n;chLook();lb_sound(SE_MOVE);return 0;}
    if(b&Y_&&!cPick&&p.kind==P_SAIL&&ch.sail[p.at].order){int f=ch.sail[p.at].id,a=cArea,at=cAt,seat=cSeat;lb_sound(SE_OK);atomic_store(&lbOpen,0);lb_order(f);lb_read();lb_chart_read();cPick=0;chGo(a,CGPointZero);cAt=MIN(at,MAX(0,nStop-1));cSeat=seat;chLook();atomic_store(&lbOpen,1);lb_pad();return 0;}
    if(b&A_){
        if(p.kind==P_AREA){openArea(p.at);return 0;}
        if(p.kind==P_SAIL&&ch.sail[p.at].leader>=0){lb_sound(SE_OK);lb_card(ch.sail[p.at].leader);return 0;}
        if(p.kind==P_TOWN&&cPick){cOut=ch.port[p.at].id;lb_sound(SE_OK);return 2;}
    }
    if(cDot&&b&(LEFT|RIGHT|UP|DOWN)){chLook();chShow();lb_sound(SE_MOVE);return 0;}      // 从随手点的一处回到原来选着的那座
    if(b&LEFT)chMove(-1,0);else if(b&RIGHT)chMove(1,0);else if(b&UP)chMove(0,-1);else if(b&DOWN)chMove(0,1);
    return 0;
}
static int chartRun(void){
    toast=nil;nHit=0;lb_pad();cLive=1;int go=0,k=0,soft=0;uint64_t still=0;dirty=1;      // soft：推拉着的那几格用快的缩放，停手补画一张细的
    do{
        lb_gesture((cSide!=0)|8|(cZoom>1||cArea==7?4:0),(int)(hH*Z));LBMap pull;if(lb_map_take(&pull)&&k){chPull(&pull);if(dirty)moving=soft=1,still=mach_absolute_time();}const int by_=lb_rolled();if(by_&&cSide){slide(by_,&cHouse,&cTop,ch.nIn[cArea],hRows);dirty=1;cPaper++;}
        float x,y;unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)cPaper++,go=chartPress(b);
            if(k&&!go&&tapOn(&x,&y)){int on=0;for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){   // 点标记就看；同一处再点一下，换看这里的下一样，选城市时等于按 A
                int w=hit[i].what,a=hit[i].arg;dirty=1;cPaper++;if(w!=HIT_KEY)cBar=0;if(w==HIT_KEY)go=chartPress(a);else if(w==HIT_ROW)openArea(a);
                else if(w==HIT_SHIP){Stop *s=&stop_[a];const int same=!cDot&&cAt==a&&pinNow().kind==P_SAIL;int j=same?cSeat+1:0;if(!same)for(int q=0;q<s->n;q++)if(s->pin[q].kind==P_SAIL&&ch.sail[s->pin[q].at].me)j=q;while(s->pin[j%s->n].kind!=P_SAIL)j++;cSide=0;cAt=a;cSeat=j%s->n;cTop=0;if(cSlim)chFold(0),chShow();chLook();lb_sound(SE_MOVE);}      // 点船就看这支舰队，再点换这里的下一支。原版每支舰队自己就是一个钮（134410）
                else if(w==HIT_SLOT&&a>=WARE_HIT){a-=WARE_HIT;cGood=cGood==a+1?0:a+1;lb_sound(SE_MOVE);}else if(w==HIT_TAB){cSeat=a;chLook();lb_sound(SE_MOVE);}else if(w==HIT_PICK){cHouse=a;lb_sound(SE_MOVE);}
                else{cSide=0;if(cAt==a&&!cDot&&(!cSlim||stop_[a].pin[0].kind==P_AREA)){int kind=stop_[a].pin[0].kind;go=chartPress(kind==P_AREA||cPick==1?A_:ZR_);}else{cAt=a;cSeat=cTop=0;if(stop_[a].pin[0].kind!=P_AREA)chFold(0);chShow();chLook();lb_sound(SE_MOVE);}}on=1;break;}
                if(!on&&!cSide&&chDot(CGPointMake(x+MX,y+MY))){dirty=1;cPaper++;cBar=0;lb_sound(SE_MOVE);}}      // 什么都没点着：写这一处的经纬度
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            const int calm=!dirty&&soft&&(mach_absolute_time()-still)/24e6>.12;      // 只是停了手：纸上没变，不用重烤
            if((dirty||calm)&&!go){dirty=0;if(!moving)soft=0,cPaper+=!calm;painted(!k,^{chartNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);atomic_store(&lbOpen,0);cLive=0;dirty=1;return go;
}
static void chShut(void){edgeShy(0,0,0,0);cSlim=0;cMid=693;cZoom=1;cX=cY=0;cTurn=0;mapRoom=MAP;cFloor=nil;cFloorOf=nil;}      // 别的页也用这张图的算式（records.h），出去时还原
int logbook_chart(int area,int pick){cPick=pick;cSide=cBar=0;cOut=-1;cArea=area;cTown.id=-1;cZoom=1;cX=cY=0;chGo(area,home());const int go=chartRun();chShut();return go==2?cOut:-1;}
int logbook_sail(int first,int *arg){                      // 自动航行：办完一件事回来，还停在原来那座城上
    static int area,seat;static CGPoint at;cPick=2;cSide=cBar=0;cOut=-1;cTown.id=-1;if(first){cArea=cLast=area=ch.start<7?ch.start:0;CGPoint to=CGPointZero;for(int k=0;k<ch.nPorts;k++)if(ch.port[k].id==ch.here){cArea=cLast=area=ch.port[k].area;to=flatMap(ch.port[k].x,ch.port[k].y);}chGo(area,to);}
    else{cArea=area;chGo(area,at);if(cAt<nStop&&seat<stop_[cAt].n){cSeat=seat;chLook();}}
    int go=chartRun();area=cArea;at=where();seat=cSeat;*arg=cOut;cPick=0;chShut();return go;
}
// ---- 人物页：和日志里同一张船长桌，只坐这一位 ----
static void cardNow(LBPerson *p){
    surface();nHit=0;CGContextSaveGState(cx);int f=focus;double g=glide[0];focus=0;glide[0]=0;crewStage(0,1,^LBPerson*(int i){return p;});gear(p,0);onPaper(PG);crewSheet(p,NULL,NULL);offPaper();focus=f;glide[0]=g;nHit=0;rail(1010);CGFloat x=1868;KEY(@"B",@"返回",B_)CGContextRestoreGState(cx);hand();
}
void logbook_card(LBPerson *p){
    int go=0,k=0;NSString *keepToast=toast;toast=nil;lb_pad();
    do{float x,y;unsigned b=lb_pad();if(k&&(b&(A_|B_)||tapOn(&x,&y))){go=1;lb_sound(SE_BACK);}
        if(!k)dispatch_sync(easel(),^{@autoreleasepool{cardNow(p);}});
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    atomic_store(&lbOpen,0);toast=keepToast;dirty=1;
}
