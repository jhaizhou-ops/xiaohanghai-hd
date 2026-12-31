// 广场上走动的人：过路的四位、原程序派来搭话的路人，和跟他动手时的陆上单挑。
// 什么时候来人、说什么、打不打、输赢都由原程序定（ui/logbook/brawl.h），这里只管他从哪走到哪，打的时候请白刃战播放器（melee/street.h）画在广场上。
#include "../../melee/street.h"
extern void lb_passer(LBPasser *p,int serial,float along);
extern int lb_play(void);
extern void lb_played(void);
typedef struct{float x,y,size,role,phase,alpha;}Walker;      // 和 plaza.metal 的 walkers 对应
enum{WALKERS=6};
typedef struct{float x,phase,alpha;int role;BOOL live;}Figure;
static struct{
    int serial;Figure star,tail;                            // star 是能搭话的那位；tail 是上一位，正走出画面
    BOOL meeting,brawl,watch;                                // 主角正跟他说话；正在打；主角站在旁边看
    float hero,depth,alpha,spot;int side;                    // 主角该站哪、往前站出几分、浓淡；两人正中；主角脸朝哪边（1 右）
    float mark,native;int step,waited;                                         // 眼下这一样演到第几步、等了几帧
    Street *street;float gone[4];BOOL off[4],known;
}ring;
enum{GAP=212};
static BOOL ringTalk(void){return ring.meeting;}
// 站住时停在两脚并拢的那一格，不停在半步上。9 是朝左走的女子，8、23 是朝右走的男子（每半步一次，所以再加半圈也行）
static float standPhase(const char *sheet,int role){
    static const struct{const char *sheet;float at[3];}still[]={{"northPlaza",{.73,.38,.10}},{"iberiaPlaza",{.19,.21,0}},{"soukPlaza",{.58,.08,.56}},{"capePlaza",{.54,.33,.81}},{"konkanPlaza",{.90,.25,.15}},
        {"straitPlaza",{.19,.19,.08}},{"indiesPlaza",{.25,.52,.62}},{"hanPlaza",{.98,.81,.33}},{"minPlaza",{.17,.02,.56}},{"waPlaza",{.77,.50,.62}}};
    for(unsigned i=0;i<sizeof still/sizeof*still;i++)if(!strcmp(still[i].sheet,sheet))return still[i].at[role==9?0:role==8?1:2];
    return 0;
}
static BOOL roleIn(id<MTLTexture> sheet,int role){unsigned char v[4];pack_cell(sheet,6,role,v);return v[0]||v[1];}
static void ringClose(void){if(ring.street)street_close(ring.street);ring.street=nil;ring.brawl=ring.watch=NO;}
static void ringReset(void){
    ringClose();LBPasser p;lb_passer(&p,-1,0);while(lb_play())lb_played();
    memset(&ring,0,sizeof ring);ring.alpha=1;ring.serial=p.serial;                // 进广场以前的那位不算
}
static float nearer(float a,float b,float k){return a+fmaxf(-k,fminf(k,b-a));}
// 原程序走到哪一步，画面跟着演；演完才放它往下走
static void ringPlay(const LBPasser *p,float step,float lo,float hi,float foot){
    const int what=lb_play();Figure *s=&ring.star;const BOOL mine=p->fighter==p->hero;BOOL done=NO;enum{TALK=210};           // 说话隔一米半；对打时两人各离正中 GAP，一米半
    ring.waited=what?ring.waited+1:0;
    if(what==LB_MEET&&!s->live)done=YES;
    else if(what==LB_MEET){
        if(!ring.step){ring.step=1;ring.meeting=YES;ring.side=s->role==9;ring.hero=s->x+(s->role==9?-150:TALK);}
        done=fabsf(foot-ring.hero)<1&&ring.waited>12;
    }else if(what==LB_BYE){ring.meeting=NO;done=YES;}
    else if(what==LB_OPEN){
        char real[PATH_MAX];NSString *root=@(realpath("../../towns/..",real)?:"../..");      // main 目录：素材都按 ../../towns/ 找，它的上一层
        if(!ring.street)ring.street=street_open(g_dev,root,p->fighter,p->hero,(unsigned)p->serial*2654435761u);
        ring.spot=s->x+GAP;ring.hero=ring.spot+GAP;ring.brawl=ring.street!=nil;done=YES;
    }else if(what&&!ring.street)done=YES;
    else if(!what){}
    else if(what==LB_SHUT){ringClose();done=YES;}
    else if(what==LB_STAY)done=street_idle(ring.street);
    else if(what==LB_COME&&!mine&&!ring.step){               // 换航海士上：主角先让到旁边
        ring.watch=YES;ring.hero=fminf(ring.spot+GAP+260,hi-110);if(fabsf(foot-ring.hero)<1){street_step(ring.street,STREET_COME);ring.step=2;}
    }else if(!ring.step){
        if(street_idle(ring.street)){                         // 素材读好了，前一样也演完了
            if(what==LB_WON||what==LB_LOST)street_round(ring.street,what==LB_WON);
            else street_step(ring.street,what==LB_FOE?STREET_FOE:what==LB_COME?STREET_COME:STREET_LEAVE);
            ring.step=1;
        }
    }else if(ring.waited>2){
        done=street_idle(ring.street)&&(what!=LB_FOE||fabsf(foot-ring.hero)<1);   // 主角也要退到对打的距离
    }
    if(done){lb_played();ring.step=ring.waited=0;}
    // 换成能打的样子、换回来：街上的人和打架的人此消彼长
    s->alpha=ring.street?1-street_shown(ring.street,0):1;ring.alpha=ring.street&&mine?1-street_shown(ring.street,1):1;
}
// 走一步。city、elapsed 定过路人的时刻表；lane 是朝左、朝右两条道的 y 和身材比例，后两个是搭话的人走的那条；lo、hi 是看得见的左右边。写出这一帧的人（按远近排好），返回几个
static int ringWalk(Town *town,Walker *out,int city,float elapsed,const float lane[6],float step,float lo,float hi,float foot){
    static const int who[4]={9,10,8,23};int n=0;id<MTLTexture> sheet=town->folk;
    // 过路的四位，各走各的道：朝左的在主角身前一步，朝右的再靠前一步。位移按这个人自己的步幅算，约 96 步/分；48 秒一轮，12 分钟计时归零时正好接上
    for(int i=0;i<4;i++){
        const int role=who[i];const BOOL left=i<2;if(!roleIn(sheet,role)){ring.off[i]=YES;continue;}
        const float size=lane[left?2:3],stride=strideOf(sheet,role,size),pace=.77f+.06f*fmodf(.618f*(city*4+i),1),at=left?i*.5f:(i-2)*.5f+.25f;
        const float g=fmodf(elapsed+48*(at+.1f*fmodf(.37f*(city+3*i),1)+fmodf(.7361f*city,1)),48);
        if(!ring.known||g<ring.gone[i])                      // 轮到他进场：同样打扮的人还在，或正要动手，这一轮就不来
            ring.off[i]=ring.known&&(ring.meeting||ring.brawl||(ring.star.live&&ring.star.role==role)||(ring.tail.live&&ring.tail.role==role));
        ring.gone[i]=g;const float x=left?2090-g*pace*stride:-170+g*pace*stride;
        if(x<-170||x>2090)continue;
        if(!ring.off[i])out[n++]=(Walker){x,lane[left?0:1],size,role,g*pace,1};
    }
    ring.known=YES;
    #define ONWAY(r) ({BOOL y=NO;for(int j=0;j<n;j++)y|=out[j].role==(r);y||(ring.tail.live&&ring.tail.role==(r));})
    LBPasser p;Figure *s=&ring.star;const float from=s->role==9?2090:-170,to=s->role==9?lo+300:hi-2*GAP-200;   // 走过 to 就不再搭话：那边没有主角站的地方
    // 报他走完了几成。画面上没有这个人（进广场以前就来了、或已经走出去），就让原程序那边也走完
    const float gone=s->live?fminf(1,fmaxf(0,(s->x-from)/(to-from))):1;ring.native=s->role==9?1212-1324*gone:1324*gone-112;
    lb_passer(&p,ring.serial,gone);
    if(p.on&&p.serial!=ring.serial&&!ring.tail.live){
        const int pick=p.woman?9:roleIn(sheet,8)&&!ONWAY(8)&&!(s->live&&s->role==8)?8:23;
        if(roleIn(sheet,pick)&&!ONWAY(pick)&&!(s->live&&s->role==pick)){
            if(s->live)ring.tail=*s;
            *s=(Figure){pick==9?2090:-170,0,1,pick,YES};ring.serial=p.serial;MLOG("[square] passer %d role %d",p.serial,pick);
        }
    }
    ringPlay(&p,step,lo,hi,foot);
    const float size=lane[5],still=standPhase(town->folkName,s->role);
    Figure *both[2]={&ring.tail,s};
    for(int i=0;i<2;i++){
        Figure *f=both[i];if(!f->live)continue;
        const float stride=strideOf(sheet,f->role,size),go=.8f/60*step;
        BOOL walk=YES;
        if(f==s&&(ring.meeting||ring.brawl)){float d=still-f->phase;d-=floorf(d*2)*.5f;walk=NO;if(d>go&&d<.499f)walk=YES;else f->phase=still;}      // 走到两脚并拢再站住
        if(walk){f->phase+=go;f->x+=(f->role==9?-1:1)*go*stride;}
        if(f->x<-180||f->x>2100){f->live=NO;continue;}
        if(f->alpha>0)out[n++]=(Walker){f->x,lane[4],size,f->role,f->phase,f->alpha};
    }
    ring.depth=nearer(ring.depth,ring.meeting&&!ring.watch?1:0,.012f*step);
    for(int i=1;i<n;i++)for(int j=i;j&&out[j].y<out[j-1].y;j--){const Walker w=out[j];out[j]=out[j-1];out[j-1]=w;}
    return n;
}
// 选中路人时他头上的菱形标记，和店招上的同一枚：浓淡、横竖坐标
static void ringPoint(float *s,float y,float size,BOOL on,float step){
    const Figure *f=&ring.star;ring.mark=nearer(ring.mark,on&&f->live&&!ring.meeting?1:0,.09f*step);
    s[0]=ring.mark;s[1]=f->x;s[2]=y-238*size;
}
// 打的那两人画在这一帧的广场上；店招和对话框还在他们上面。edge：画面右边沿，代打的人从那里跑进来。
// 里斯本右边是近处的房子（wall），人从墙后出来：先留一份底，画完把墙重新盖上
static void ringFight(Town *town,id<MTLTexture> square,float foot,float metre,float edge,BOOL wall,float step){
    if(!ring.street)return;
    static id<MTLComputePipelineState> back;enum{X=1000,Y=600,W=1920-X,H=1080-Y};
    if(wall&&!back){NSError *e=nil;back=town_pipe(town_lib("plaza",&e),@"wallBack",&e);if(!back)MLOG("[square] wall %s",e.description.UTF8String);}
    if(wall&&back&&!town->wall)town->wall=air_texture(town,W,H,MTLPixelFormatRGBA8Unorm,NULL);
    id<MTLCommandBuffer> cb=gate_page();wall=wall&&back&&town->wall;
    if(wall){id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder];[b copyFromTexture:square sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(X,Y,0) sourceSize:MTLSizeMake(W,H,1) toTexture:town->wall destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];[b endEncoding];}
    street_draw(ring.street,cb,square,(StreetSpot){ring.spot,foot,metre,edge},step/60,coreAir.loud/1000.f);
    if(wall){id<MTLComputeCommandEncoder> e=[cb computeCommandEncoder];[e setComputePipelineState:back];[e setTexture:town->wall atIndex:0];[e setTexture:square atIndex:1];
        [e dispatchThreads:MTLSizeMake(W,H,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[e endEncoding];}
}
