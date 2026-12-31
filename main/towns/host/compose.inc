extern _Atomic int lbPanelTall;                          // 情报牌的木框下沿：ui/logbook/panel.h
extern _Atomic int denOn;                                 // 剧情小游戏在演：ui/logbook/games/den.h
extern _Atomic int streetLit;                              // 名牌亮着的帧数（ui/logbook/sealink.m）：读档时等它，城真画出来了才放
// 上屏前的合成：底图、行人、招牌、底栏、名牌、情报牌全在这里按画布摆好，原程序只出一层带透明度的画（对话框、菜单）摆在中间。
// 画布可以是任意比例（app/screen.h）。底图和长在底图上的东西用同一个铺满算式，界面各贴各的边。
typedef struct{float dst[4],src[4],more[4];}Piece;           // 画布上的左上宽高；贴图里的左上宽高（0–1）；浓淡、画法、两个备用数
enum{PIECE_PLAIN,PIECE_GLEAM,PIECE_NAME,PIECE_BOARD,PIECE_SIGN};       // 照贴，备用数二是压暗多少；底栏按钮带一道流光；名牌垫一圈暗影；大牌和底栏，半透明的边再压深一点；挂着晃的招牌，src 里是怎么挂的，备用数一是选中没有
enum{PIECES=48};
typedef struct{Piece p[PIECES];__strong id<MTLTexture> t[PIECES],glow[PIECES],fittings;int n;}Pile;      // glow、fittings：招牌的描边光晕，和挂牌子的铁件
static struct{Pile q;Screen on;Town *town;uint64_t frame;struct{id<MTLTexture> t;float wide,a;}over[2];int n,shown,same;}laid;      // 摆好的一帧，还没画：没有别的要叠，就在送上屏幕那一趟里直接画，省一张整屏；over：压在最上面的整页（翻页时新旧两张），往外多取几分、几成浓；n：几张。只有页的那一帧（底下全盖着）q 不画；shown：屏幕上此刻只有这一页；same：这一帧和屏幕上的一模一样，不用送
static BOOL laidOnly;static void laidOver(id<MTLTexture> t,float wide,float a){if(laid.n<2){laid.over[laid.n].t=t;laid.over[laid.n].wide=wide;laid.over[laid.n++].a=a;}}
static void laidClear(void){while(laid.n)laid.over[--laid.n].t=nil;}
static void laidDrop(void){laid.q=(Pile){.n=0};laid.town=nil;laidClear();laid.frame=0;}      // 不留着：它攥着整座城
static id<MTLRenderPipelineState> pilePipe[2][2];             // 画成整张、直接上屏；平常的一块、挂着的招牌
static void pile(Pile *q,id<MTLTexture> t,ScreenBox b,const float *src,float alpha,int how,float a,float c){
    if(!t||q->n==PIECES||alpha<=0)return;
    static const float whole[4]={0,0,1,1};Piece *p=q->p+q->n;q->t[q->n++]=t;
    memcpy(p->dst,(float[4]){b.x,b.y,b.w,b.h},16);memcpy(p->src,src?:whole,16);memcpy(p->more,(float[4]){alpha,how,a,c},16);
}
// 招牌在原程序里的左上角，都是 180 见方；名牌中心离牌子中心多远。次序见 signRow。最后一个是情报牌下沿垂下来的遗迹、教堂、城门
static const float signAt[9][2]={{810,0},{0,196},{1218,196},{1218,426},{270,0},{0,426},{540,0},{0,656},{1536,628}};
static const float nameOff[9][2]={{-6,76},{-11,100},{-168,105},{-155,101},{-1,84},{-3,103},{0,96},{-6,104},{0,114}};
enum{SIGN_LEFT=1<<1|1<<5|1<<7,SIGN_TOP=1<<0|1<<4|1<<6,SIGN_RIGHT=1<<2|1<<3|1<<8};
static const float RACK[4]={85,964,1064,112},CARD[4]={1204,93,708,936},STRIP[4]={1206,17,700,88};
static int narrow(const Screen *s){return s->ui>1.25f;}      // 手机：放大以后照原样摆不下，另有一套排法
// 眼前这一屏各件摆在哪。画和点都用它
typedef struct{Screen on;int small;ScreenBox sign[9],rack,card,strip,leave;}Layout;   // small：情报牌用小的那一版（ui/logbook/tight.h），日期并在里面
enum{HAS_THIRD=1,HAS_NINTH=2};                              // 这一屏有没有左边第三块（号手）、第九块（遗迹、教堂、城门）
static void topRow(Layout *l,int in,int more){              // 别处挂不下的排到顶上那排的前头，一直排到情报牌跟前。more：HAS_* 里哪几块上来
    static const int row[5]={5,8,4,6,0};const float u=l->on.ui;const ScreenBox a=l->sign[4];const int both=more==(HAS_THIRD|HAS_NINTH);const float x=both?l->on.left+12*u:a.x,step=fminf(175*u,(l->card.x-10*u-a.w-x)/(both?4:3));
    for(int i=0,n=0;i<5;i++)if(i>1||more>>i&1)l->sign[row[i]]=(ScreenBox){x+n++*step,a.y-(i?0:(in>3?30:14)*a.h/180),a.w,a.h};      // 号手的横杆画在第 14 行（日式 30），提上去顶住屏幕上沿
    if(both)l->sign[1].y=fmaxf(l->sign[1].y,l->on.top+130*u);      // 五块从最左边排起，书本那块往下让
}
static int barIn(void){return townPack==PORT_JAPAN||townPack==PORT_OSAKA?13:3;}      // 横杆在牌子图里离左边多远
// 手机左边有开孔：横杆照旧贴死屏幕边，书本那块在开孔上面，床那块在开孔下面、底条上面。底条上面放不下就放到底条旁边，底条往右让。
// 有的城左边是三块，第三块（号手，横杆和顶上的一样）排到顶上那排的头一个，不挤成三小块
static void leanSigns(Layout *l,const ScreenHole *h){
    const float u=l->on.ui,in=barIn(),roof=l->rack.y+16*u;      // 牌子图 180 见方，书本画在 30～155 行，床画在 12～163 行，日式的也在里头
    const int beside=roof-h->hi<151*.75f*u;const float low=beside?l->on.h-8*u:roof;
    const float z=fmaxf(l->on.tap/180,fminf(.75f*u,fminf((h->lo-h->corner)/125,(low-h->hi)/151)));
    l->sign[1]=(ScreenBox){-in*z,fmaxf(h->corner-30*z,fminf(l->sign[1].y,h->lo-155*z)),180*z,180*z};
    l->sign[7]=(ScreenBox){-in*z,h->hi-12*z+fmaxf(0,low-h->hi-151*z)/2,180*z,180*z};
    if(beside)l->rack.x=fmaxf(l->rack.x,(162-in)*z+4*u);
}
static int hasOf(const TownShot *s){return (s->sign[5]?HAS_THIRD:0)|(s->sign[16]?HAS_NINTH:0);}
static Layout layoutOf(const Screen *s,int place,int has){
    Layout l={*s,narrow(s)};const float W=MIDDLE_W,H=MIDDLE_H;l.leave=screen_pin(s,EDGE_LEFT|EDGE_BOTTOM,0,0,274,150);
    if(l.small){                                           // 一屏约 1250×640 个设计单位：牌子缩到 0.75，情报牌换窄的一版，日期并进去
        const float z=135,step=barIn()>3?149:142;float reach;const int nook=screen_nook(s,&reach);      // nook：开孔在一个角上（iPhone Duo 合着）。在左上角，左边那排从孔底下挂起；在右下角，底条收窄一点停在孔前面
        const Screen free=nook?screen_clear(s,EDGE_LEFT|EDGE_BOTTOM):*s;const float roof=nook&EDGE_TOP?fmaxf(92,(reach-s->top)/s->ui+6):92;
        l.card=screen_pin(s,EDGE_RIGHT|EDGE_TOP,0,6,TIGHT_W,TIGHT_H);
        l.rack=screen_pin(s,EDGE_LEFT|EDGE_BOTTOM,0,4,RACK[2],RACK[3]);
        for(int i=0;i<3;i++){static const int left[3]={1,5,7},top[3]={4,6,0};
            l.sign[left[i]]=screen_pin(&free,EDGE_LEFT|EDGE_TOP,0,roof+i*step,z,z);
            l.sign[top[i]]=screen_pin(&free,EDGE_LEFT|EDGE_TOP,165+i*175,0,z,z);}
        for(int i=0;i<2;i++)l.sign[2+i]=screen_pin(s,EDGE_RIGHT|EDGE_TOP,TIGHT_W-4,150+i*165,z,z);
        const float ruin=fminf(z,((s->h-s->top)/s->ui-TIGHT_H-26)*180/204);l.sign[8]=screen_pin(s,EDGE_RIGHT|EDGE_TOP,20+(z-ruin)/2,TIGHT_H+2,ruin,ruin);      // 铁链挂在情报牌下沿上（牌子从 6 起，链子压进去 4）；矮屏上缩一点，名牌才不掉到屏幕外
        if(nook&EDGE_BOTTOM){const float k=fminf(1,(s->w-reach-6*s->ui-l.rack.x)/l.rack.w);l.rack.y+=l.rack.h*(1-k);l.rack.w*=k;l.rack.h*=k;}
        // 底条给系统的手势条让高了的（安卓横拿下边让 32 点，内测 某位玩家）：先把它自己那圈空边让回去，不顶着情报牌；两边的牌子连名牌都收在它上面
        const float u=s->ui;l.rack.y=fmaxf(l.rack.y,fminf(l.rack.y+14*u,l.card.y+l.card.h-26*u));
        ScreenHole h;const int hole=screen_hole(s,&h);const float last=l.rack.y-141*u;      // 最下面一块最低挂在哪儿：名牌看得见的下沿在牌子上沿底下 163，底条的木框从第 22 行画起。叠不叠用 qa/修这批/叠不叠.py 算
        const float over=l.sign[3].y-last;if(over>0)l.sign[3].y-=over,l.sign[2].y-=fmaxf(0,over-15*u);
        int up=0;
        if(hole)leanSigns(&l,&h),up=has&HAS_THIRD;
        else if(l.sign[7].y>last){                         // 三块竖着挂不下，第三块到顶上去
            l.sign[7].y=last;const float step=(last-l.sign[1].y)/2;if(step<(barIn()>3?146:125)*u)up=has&HAS_THIRD;else l.sign[5].y=l.sign[1].y+step;
        }
        if(l.rack.x+l.rack.w>l.sign[8].x+10*u&&l.rack.y<l.sign[8].y+140*u)up|=has&HAS_NINTH;      // 16:9 的小屏上底条伸到情报牌底下，第九块在那儿会被盖住
        if(up)topRow(&l,barIn(),up);
        return l;
    }
    const float room=s->w-s->left-s->right-(W-1212);         // 情报牌左边剩多宽；上面三块牌摆在这段正中，宽屏不挤在一头
    for(int i=0;i<9;i++){const float x=signAt[i][0],y=signAt[i][1];
        if(SIGN_LEFT>>i&1)l.sign[i]=screen_pin(s,EDGE_LEFT,x,y+90-H/2,180,180);
        else if(SIGN_TOP>>i&1)l.sign[i]=screen_pin(s,EDGE_LEFT|EDGE_TOP,x+roundf((room-1212)/2),y,180,180);
        else l.sign[i]=screen_pin(s,EDGE_RIGHT|EDGE_TOP,W-x-180,y,180,180);}
    l.rack=screen_pin(s,EDGE_LEFT|EDGE_BOTTOM,RACK[0],H-RACK[1]-RACK[3],RACK[2],RACK[3]);
    l.card=screen_pin(s,EDGE_RIGHT|EDGE_TOP,W-CARD[0]-CARD[2],CARD[1],CARD[2],CARD[3]);
    // 第九块的铁链压在情报牌下沿后头 6 行：牌子有长有短，写死一处就会被长的盖住，或者在短的底下脱空（内测 某位玩家）。底下连名牌要 204 行加 24，矮屏上挂不下就缩一点
    const int tall=atomic_load(&lbPanelTall);if(tall){const float u=s->ui,y=l.card.y+(tall-6)*u,z=fminf(180*u,(s->h-s->bottom-y-24*u)*180/204);l.sign[8]=(ScreenBox){l.sign[8].x+(180*u-z)/2,y,z,z};}
    if(place==9&&s->h>1.2f*MIDDLE_H){                       // iPad 的广场：底图放大以后右边两家店正好在大牌底下，换成小牌，让出店面
        l.small=1;l.card=screen_pin(s,EDGE_RIGHT|EDGE_TOP,16,8,TIGHT_W,TIGHT_H);
    }
    l.strip=screen_pin(s,EDGE_RIGHT|EDGE_TOP,W-STRIP[0]-STRIP[2],STRIP[1],STRIP[2],STRIP[3]);
    return l;
}
// 「离开广场」右边的两块：寻求支持、发放交易品。画和点都用它
static ScreenBox errandBox(const Layout *l,int i){const ScreenBox b=l->leave;const float k=b.w/274;return (ScreenBox){b.x+(270+i*250)*k,b.y+b.h-129*k,260*k,110*k};}
// 底图的焦点：默认正中。广场的店都在左边，过路的人在最下面，往那边靠
static ScreenCover coverOf(const Screen *s,int place){return screen_cover(s,MIDDLE_W,MIDDLE_H,place==9?.3f:.5f,place==9?.62f:.5f);}
static ScreenBox within(ScreenCover c,float x,float y,float w,float h){return (ScreenBox){x*c.k+c.x,y*c.k+c.y,w*c.k,h*c.k};}
static float fadeOf(const Town *town,const Layout *l,ScreenBox b,uint64_t now,int *old){   // 换场时界面先淡出、画面换完再淡入，靠右靠下的晚一点
    *old=0;if(!town->begin)return 1;
    const float t=(now-town->begin)*1.e-6f/PASS_MS,x=(b.x+b.w/2)/l->on.w,y=(b.y+b.h/2)/l->on.h;
    #define EASE(a,b,v) ({float q=fminf(1,fmaxf(0,((v)-(a))/((b)-(a))));q*q*(3-2*q);})
    if(t<.115f){*old=1;return 1-EASE(0,.113f,t);}
    const float late=.18f*EASE(.59f,.70f,x)+.06f*EASE(.86f,.94f,y);
    return t<.788f?0:EASE(.79f+.17f*late,.988f,t);
}
static float density(const Screen *s){return s->tap>0?fmaxf(1,s->pxW/s->w):display_fine()==LOOK_4K?fmaxf(1,fminf(2,s->pxW/s->w)):1;}   // 成品每个画布单位几个像素：手指设备按屏幕实际像素画，字才清楚；电脑上选了 4K 那一档也是
static id<MTLTexture> tightCard(Town *town,const Screen *s){
    const float k=s->ui*density(s);const int w=lroundf(TIGHT_W*k),h=lroundf(TIGHT_H*k);lb_tight(k);
    const int v=lb_tight_copy(town->tightVer,w,h,NULL);if(!v)return town->tight;
    void *b=malloc((size_t)w*h*4);const int got=lb_tight_copy(town->tightVer,w,h,b);
    if(got){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
        id<MTLTexture> t=[g_dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:b bytesPerRow:w*4];
        town_drop(town,town->tight);town_keep(town,town->tight=t);town->tightVer=got;}
    free(b);return town->tight;
}
// 每块牌子底下都挂店名（内测 某位玩家：不知道哪块是哪家）；画和点都用它，八块一个摆法：挂在自己招牌的正底下。digits：用不用带数字的那一套
static const int SIGN_KEY[9]={8,1,2,3,4,5,6,7,9};           // 第几块牌子按哪个数字：交易所、造船厂、码头、酒馆、行会、王宫、旅馆、广场、遗迹
enum{KEYED=36};
static ScreenBox nameBox(const Layout *l,int i,int digits){
    const ScreenBox b=l->sign[i];const float u=l->on.ui,z=b.w/180,k=l->small?.72f*u:.8f*u,w=(152+(digits?KEYED:0))*k,h=60*k;const int beside=SIGN_LEFT>>i&1;
    ScreenBox n={b.x+b.w/2+(i==2||i==3||(l->small&&beside)?0:nameOff[i][0])*z-w/2,b.y+b.h/2+nameOff[i][1]*z-h/2,w,h};
    ScreenHole hole;const int by=l->small&&beside&&b.x<0&&screen_hole(&l->on,&hole);if(by)n.x=b.x+146*z,n.y=fminf(b.y+100*z,l->rack.y+12*u-30*u)-h/2;      // 开孔的手机上贴着屏幕边的两块：名牌摆在右边，开孔、底条都不压
    n.x=fmaxf(by?l->on.left:0,n.x);return n;
}
// 用键盘时换一套名牌：每块当中加宽 KEYED 格，数字写在店名前头，还是一整块牌子
static BOOL digitsReady(Town *town){
    if(town->keyed)return YES;static uint8_t ink[36*540*4];if(!lb_digits(ink))return NO;const uint8_t *from=air_table(152*60*NAME_ROWS*4,"../../towns/ports/common/names.rgba");if(!from)return NO;
    static const uint8_t KEY[NAME_ROWS]={8,1,2,3,4,5,6,7,6,9,9,9,9,6};enum{W=152+KEYED};uint8_t *to=calloc(W*60*NAME_ROWS,4);
    for(int r=0;r<NAME_ROWS;r++){const int cut=r==1||r==2||r==8?31:44;for(int y=0;y<60;y++){const uint8_t *a=from+(r*60+y)*152*4;uint8_t *b=to+(r*60+y)*W*4;memcpy(b,a,cut*4);memcpy(b+(cut+KEYED)*4,a+cut*4,(152-cut)*4);      // 三个字的从 31 格切开，两个字的从 44 格：都在边框里头、字前头
        for(int x=0;x<KEYED;x++){uint8_t *q=b+(cut+x)*4;memcpy(q,a+cut*4,4);const uint8_t *d=ink+((KEY[r]-1)*60+y)*144+x*4;for(int c=0;c<4;c++)q[c]=d[c]+q[c]*(255-d[3])/255;}}}
    munmap((void*)from,152*60*NAME_ROWS*4);MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:W height:60*NAME_ROWS mipmapped:NO];d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
    id<MTLTexture> t=[g_dev newTextureWithDescriptor:d];if(t){[t replaceRegion:MTLRegionMake2D(0,0,W,60*NAME_ROWS) mipmapLevel:0 withBytes:to bytesPerRow:W*4];town_keep(town,town->keyed=t);}free(to);return t!=nil;
}
// 底条的键帽：航线图、甲板、情报、功能，键和海上一样（内测 某位玩家）。海上没有的“分配水手”不写
static BOOL capsReady(Town *town){
    if(town->caps)return YES;static uint8_t ink[60*240*4];if(!lb_caps(ink))return NO;
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:60 height:240 mipmapped:NO];d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
    id<MTLTexture> t=[g_dev newTextureWithDescriptor:d];if(t){[t replaceRegion:MTLRegionMake2D(0,0,60,240) mipmapLevel:0 withBytes:ink bytesPerRow:240];town_keep(town,town->caps=t);}return t!=nil;
}
// 一帧里的界面，从下往上：牌子、牌子的亮光、底栏、日期条、情报牌、名牌
static void pileTown(Town *town,Pile *q,const Layout *l,const TownShot *s,uint64_t frame,uint64_t now){
    int old;float a;
    const float beat=fabsf((float)(frame%48)/24-1),dim=1-(192+32*beat)/255;    // 选中的牌子忽明忽暗，0.8 秒一轮，照原程序的节奏
    for(int pass=0;pass<2;pass++)for(int i=0;i<9;i++){
        const int j=i<8?i+pass*8:16+pass;a=fadeOf(town,l,l->sign[i],now,&old);const int at=q->n;pile(q,s->sign[j],l->sign[i],s->hang[j],a,PIECE_SIGN,s->lit[j],pass?dim:0);if(q->n>at)q->glow[at]=s->glow[j],q->fittings=town->kitFittings;
    }
    if(s->rack){
        const float row=112/336.f;a=fadeOf(town,l,l->rack,now,&old);pile(q,town->navAtlas,l->rack,(float[4]){0,0,1,row},a,PIECE_BOARD,0,0);
        // 按键提示只给有键盘、手柄的机器
        const float u=l->rack.w/RACK[2];if(!l->on.tap)pile(q,town->navButton,(ScreenBox){l->rack.x-3*u,l->rack.y+48*u,37*u,37*u},NULL,a,PIECE_BOARD,0,0);
        const NavFocus f=navFocus(frame);
        if(f.active){const float x=36+201*(f.active-1),y=29;const BOOL down=f.pressed>(uint32_t)frame;
            pile(q,town->navAtlas,(ScreenBox){l->rack.x+x*u,l->rack.y+y*u,182*u,74*u},(float[4]){x/1064,(y+(down?224:112))/336,182/1064.f,74/336.f},a,down?PIECE_PLAIN:PIECE_GLEAM,(float)((uint32_t)frame-f.entered),0);}
        if(hand_now()==HAND_KEYS&&capsReady(town))for(int i=0;i<4;i++)pile(q,town->caps,(ScreenBox){l->rack.x+(43+201*(i<3?i:4))*u,l->rack.y+51*u,28*u,28*u},(float[4]){0,i/4.f,1,1/4.f},a,PIECE_PLAIN,0,0);
    }
    if(s->strip&&!l->small)pile(q,s->strip,l->strip,NULL,fadeOf(town,l,l->strip,now,&old),PIECE_BOARD,0,0);
    if(s->card){
        a=fadeOf(town,l,l->card,now,&old);
        pile(q,l->small?tightCard(town,&l->on):s->card,l->card,NULL,a,PIECE_BOARD,0,0);
    }
    static int told;if(s->name)atomic_fetch_add(&streetLit,1);if(s->name&&s->name!=told)MLOG("[street] sign %d",told=s->name);   // 名牌亮了，街上可以操作了。测试等这一句
    const int digits=hand_now()==HAND_KEYS&&digitsReady(town);      // 用键盘的，名牌里头写着数字
    for(int i=0;i<9;i++)if(s->sign[i<8?i:16]){const ScreenBox n=nameBox(l,i,digits);const int row=i==8?9+s->ruin:i==6&&s->office?s->office>1?13:8:i;const float in=fadeOf(town,l,l->sign[i],now,&old);
        pile(q,digits?town->keyed:town->kitNames,n,(float[4]){0,row/(float)NAME_ROWS,1,1.f/NAME_ROWS},in,PIECE_NAME,0,0);}
}
static id<MTLTexture> sheetOf(Town *town,const Screen *s,unsigned n){       // 画布大小的成品，三张轮着用；比例变了就重建
    const float k=density(s);const unsigned w=lroundf(s->w*k),h=lroundf(s->h*k);
    id<MTLTexture> t=town->sheet[n];if(t&&t.width==w&&t.height==h)return t;
    town_drop(town,t);MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];
    d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
    town->sheet[n]=t=[g_dev newTextureWithDescriptor:d];town_keep(town,t);return t;
}
static BOOL pileOpen(void){
    static BOOL tried,ok;if(tried)return ok;tried=YES;
    NSError *e=nil;id<MTLLibrary> lib=town_lib("transition",&e);MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];
    d.vertexFunction=[lib newFunctionWithName:@"pieceAt"];d.fragmentFunction=[lib newFunctionWithName:@"pieceInk"];
    MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA8Unorm;c.blendingEnabled=YES;
    c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    ok=lib!=nil;for(int i=0;i<4&&ok;i++){d.fragmentFunction=[lib newFunctionWithName:i&1?@"pieceHung":@"pieceInk"];c.pixelFormat=i&2?MTLPixelFormatBGRA8Unorm:MTLPixelFormatRGBA8Unorm;ok=(pilePipe[i>>1][i&1]=[g_dev newRenderPipelineStateWithDescriptor:d error:&e])!=nil;}
    if(!ok)MLOG("[compose] %s",e.description.UTF8String);
    return ok;
}
static void pileInk(id<MTLRenderCommandEncoder> e,const Pile *q,const Screen *s,BOOL show){
    float size[2]={s->w,s->h};[e setVertexBytes:size length:sizeof size atIndex:1];if(q->fittings)[e setFragmentTexture:q->fittings atIndex:2];
    for(int i=0,was=-1;i<q->n;i++){const int hung=q->glow[i]!=nil;if(hung!=was)[e setRenderPipelineState:pilePipe[show][was=hung]];
        [e setVertexBytes:q->p+i length:sizeof(Piece) atIndex:0];[e setFragmentBytes:q->p+i length:sizeof(Piece) atIndex:0];[e setFragmentTexture:q->t[i] atIndex:0];if(hung)[e setFragmentTexture:q->glow[i] atIndex:1];
        [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    }
}
static id<MTLTexture> pileDraw(const Pile *q,id<MTLTexture> to,const Screen *s){
    MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];
    d.colorAttachments[0].texture=to;d.colorAttachments[0].loadAction=MTLLoadActionClear;d.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,1);d.colorAttachments[0].storeAction=MTLStoreActionStore;
    id<MTLCommandBuffer> cb=gate_page();id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:d];
    pileInk(e,q,s,NO);
    [e endEncoding];gate_page_done(1);
    if(cb.status==MTLCommandBufferStatusCompleted)return to;
    MLOG("[compose] render error %s",cb.error.description.UTF8String);return nil;
}
static BOOL passRemember(Town *town,id<MTLTexture> image){
    if(!town->passHeld)town->passHeld=air_texture(town,1920,1080,MTLPixelFormatRGBA8Unorm,NULL);
    if(!town->passHeld||!image)return NO;
    id<MTLBlitCommandEncoder> b=[gate_page() blitCommandEncoder];
    [b copyFromTexture:image toTexture:town->passHeld];[b endEncoding];return YES;
}
// 原程序一帧的末尾是两次整屏搬运：后台图→前台图→屏幕。后台图每帧用透明底刷重画，是干净的；前台图留着旧画。
// 所以搬到屏幕的那一次换成后台图。平时就按“上一帧的最后两张”记住谁是谁。
static id<MTLTexture> town_bare(id<MTLTexture> t){
    static uint64_t was;static int n;static __weak id<MTLTexture> x,y,back,front;      // 弱引用：城里睡下时画布会放掉，只记地址会认错新画布，交出一张死图
    const uint64_t f=atomic_load(&g_cur_frame);
    if(f!=was){if(n>=2&&x!=y){back=x;front=y;}was=f;n=0;}
    x=y;y=t;n++;
    TownShot *s=town_shot();if(s&&back&&t!=back&&t!=front)s->covered=1;
    return (s||atomic_load(&denOn)==1)&&t==front?back:nil;
}
// 摆好了还回 YES，东西在 laid 里；这一帧不归城里管还回 NO
static BOOL composed(id<MTLTexture> src,int blank,uint64_t frame,uint64_t ticket){
    Town *town=town_shown();if(!town||town->air<1||!pileOpen()||!passOpen(town)){if(!town&&laid.town&&frame>laid.frame+4)laidDrop();return NO;}
    const TownShot *s=&town->shot[frame%8];const uint64_t now=now_ns();
    const BOOL lead=atomic_load(&facilityLead[frame%8])==frame,gap=atomic_load(&portGap[frame%8])==frame;
    if(s->frame==frame&&s->picture&&!s->plaza&&s->sign[0])square_ahead(town);      // 第 0 块牌子是广场，没有广场的港不挂
    if(s->frame!=frame||!s->picture){                         // 这一帧没有城镇底图
        if(town->previous&&gap&&frame>town->previousFrame&&frame-town->previousFrame<=3&&town->last)return YES;
        if(frame>town->previousFrame+4){town->begin=0;town->previous=0;town->last=0;if(laid.town==town)laidDrop();}
        return NO;
    }
    // 标题比底图早一帧提交下一座建筑的菜单：画面没换之前沿用街上那一帧
    if(!town->begin&&lead&&!s->name&&town->last&&frame>town->previousFrame&&frame-town->previousFrame<=4)return YES;
    // 剧情插图盖着城镇时只有中间那块有画：按 16:9 合好交出去，四周由 screen.inc 接出去，和没有城镇的画面一个样
    const Screen on=s->covered?screen_make(MIDDLE_W,MIDDLE_H,MIDDLE_W,MIDDLE_H,0,0,0,0,0):*shell_screen();const unsigned m=ticket%4;id<MTLTexture> picture=s->picture,boards=nil;int place=s->place;
    if(s->plaza){                                            // 情报牌看得见的左边沿在贴图里的 151/708 处；小牌是整张
        const Layout z=layoutOf(&on,9,0);const ScreenCover c=coverOf(&on,9);
        const float card=(z.card.x+(z.small?-29*on.ui:z.card.w*151/708)-c.x)/c.k,low=(z.card.y+z.card.h-c.y)/c.k;
        if(market_present(town,s,m,card,z.small&&low>690,fmaxf(0,-c.x/c.k),fminf(MIDDLE_W,(on.w-c.x)/c.k))){picture=town->marketPreview[m];boards=town->marketBoards[m];place=9;atomic_store(&plazaUp,frame);}
    }
    const int key=town->city*16+place;
    if(town->previous&&town->previous!=key&&frame>town->previousFrame&&frame-town->previousFrame<=4){
        if(passRemember(town,town->wasPicture)){
            const int origin=town->previous%16;town->wasPlace=origin;town->was=town->now;town->wasBoards=town->nowBoards;town->begin=now;
            town->direction=place==11||place==13?1.f:place==9?-1.f:origin==9?1.f:-1.f;
            passage_sound(place==11||place==13?1:2);MLOG("[passage] start %llu %d->%d",(unsigned long long)frame,origin,place);
        }else town->begin=0;
    }
    town->previous=key;town->previousFrame=frame;town->wasPicture=picture;town->now=*s;town->nowBoards=boards;
    float t=1;
    if(town->begin&&(t=(now-town->begin)*1.e-6f/PASS_MS)>=1){MLOG("[passage] end %llu %d->%d",(unsigned long long)frame,town->wasPlace,place);town->begin=0;town->was=(TownShot){0};town->wasBoards=nil;}
    const BOOL old=town->begin&&t<.115f;const int from=old?town->wasPlace:place;const TownShot *ui=old?&town->was:s;const Layout l=layoutOf(&on,from,hasOf(ui));
    if(town->begin){PassageParams p={t,town->direction};picture=passDraw(town,town->passHeld,picture,p,(unsigned)ticket);if(!picture)return NO;}
    Pile q={.n=0};const ScreenCover c=coverOf(&on,from);
    pile(&q,picture,within(c,0,0,MIDDLE_W,MIDDLE_H),NULL,1,0,0,0);
    id<MTLTexture> plaques=old?town->wasBoards:boards;int past;
    if(plaques){                                              // 店招长在底图上，“离开广场”贴左下角：画在同一张图里，分两块摆
        const float cut=930/MIDDLE_H,wide=274/MIDDLE_W;ScreenBox b=within(c,0,0,MIDDLE_W,930);const float a=fadeOf(town,&l,(ScreenBox){b.x,b.y,b.w/2,b.h},now,&past);
        pile(&q,plaques,b,(float[4]){0,0,1,cut},a,0,0,0);pile(&q,plaques,l.leave,(float[4]){0,cut,wide,1-cut},a,0,0,0);
        for(int i=0,k=0;i<2;i++)if(!ui->stalls.talk&&ui->stalls.errand>>i&1)pile(&q,town->errands,errandBox(&l,k++),(float[4]){0,(i*2+(ui->stalls.focus==9+i))/4.f,1,.25f},a,0,0,0);
    }
    pileTown(town,&q,&l,ui,frame,now);
    if(!blank)pile(&q,src,screen_middle(&on),NULL,1,0,0,0);     // 原程序什么都没画就不叠它
    laid.q=q;laid.on=on;laid.town=town;laid.frame=frame;town->last=1;return YES;
}
static void laidPages(Pile *q){for(int i=0;i<laid.n;i++){const float z=laid.over[i].wide;pile(q,laid.over[i].t,(ScreenBox){0,0,laid.on.w,laid.on.h},(float[4]){-z/2,-z/2,1+z,1+z},laid.over[i].a,0,0,0);}}
// 要整张的成品：别的环节接着往上叠、截图、剧情插图盖着的那种 16:9 小块
static int sheetIdle;
static void sheetDrop(void){if(laid.town)for(int i=0;i<3;i++){town_drop(laid.town,laid.town->sheet[i]);shed(&laid.town->sheet[i],1);}}
static void sheetRest(void){                                // 直接画上屏的时候用不着整张：半秒没用上，三张都还掉
    if(++sheetIdle==30)sheetDrop();
}
// 换场的四张、广场的八张也是半秒没用上就还；摘下来的，眼前这一帧不拿着了才真还
static BOOL inHand(Town *t,id<MTLTexture> x){
    if(x==t->now.picture||x==t->was.picture||x==t->wasPicture||x==t->nowBoards||x==t->wasBoards||x==t->held)return YES;
    for(int i=0;i<laid.q.n;i++)if(laid.q.t[i]==x)return YES;return NO;
}
static void poolRest(uint64_t frame){
    Town *t=town_shown();if(!t)return;
    if(t->begin)t->wipeUsed=frame;else if(t->wipeUsed&&frame>t->wipeUsed+idle()){t->wipeUsed=0;town_spend(t,t->passOutput,3,frame);town_spend(t,&t->passHeld,1,frame);}
    if(t->plazaUsed&&frame>t->plazaUsed+idle()){t->plazaUsed=0;town_spend(t,t->marketPreview,4,frame);town_spend(t,t->marketBoards,4,frame);}
    @synchronized(t->spent){if(!t->spent.count||frame<t->spentAt+idle())return;
        for(NSInteger i=t->spent.count-1;i>=0;i--)if(!inHand(t,t->spent[i])){if(t->spent[i]==sceneSeen)MLOG("[RED] 街景停在的那张被还掉了，收页就要停机");[t->spent[i] setPurgeableState:MTLPurgeableStateEmpty];[t->spent removeObjectAtIndex:i];}}
}
static id<MTLTexture> flat(uint64_t ticket){
    sheetIdle=0;Pile q=laid.q;laidPages(&q);id<MTLTexture> out=sheetOf(laid.town,&laid.on,ticket%3);return out?pileDraw(&q,out,&laid.on):nil;
}
static _Atomic int canvasUp;                               // 上屏的是不是我们按屏幕比例摆好的
static BOOL town_compose(id<MTLTexture> src,int blank,uint64_t frame,uint64_t ticket){
    const BOOL ok=composed(src,blank,frame,ticket);const Screen *s=shell_screen();
    atomic_store(&canvasUp,ok&&fabsf(laid.on.w/laid.on.h-s->w/s->h)<.01f);return ok;
}
static int hit(ScreenBox b,float *x,float *y,float ox,float oy,float w,float h){
    if(b.w<=0||*x<b.x||*x>=b.x+b.w||*y<b.y||*y>=b.y+b.h)return 0;
    *x=ox+(*x-b.x)*w/b.w;*y=oy+(*y-b.y)*h/b.h;return 1;
}
// 画面上的一点（横竖都是 0–1）点在我们摆的东西上：换成原程序里那件东西的位置（也是 0–1），还回 1。没点中还回 0，坐标不动
static int town_point(float *u,float *v){
    Town *town=town_shown();if(!town||!town->previous||!atomic_load(&canvasUp))return 0;
    const int place=town->previous%16;const Screen *s=shell_screen();const Layout l=layoutOf(s,place,hasOf(&town->now));float x=*u*s->w,y=*v*s->h;int ok=0;
    for(int i=0;i<9&&!ok;i++)if(town->now.sign[i<8?i:16])ok=hit(l.sign[i],&x,&y,signAt[i][0],signAt[i][1],180,180);
    for(int i=0;i<9&&!ok;i++)if(town->now.sign[i<8?i:16]&&hit(nameBox(&l,i,hand_now()==HAND_KEYS&&town->keyed),&x,&y,0,0,1,1))ok=1,x=signAt[i][0]+90,y=signAt[i][1]+90;      // 点店名也算点那块牌子
    if(!ok&&town->now.rack)ok=hit(l.rack,&x,&y,RACK[0],RACK[1],RACK[2],RACK[3]);
    if(!ok&&place==9&&!town->now.stalls.talk){               // 广场的店铺和「离开广场」，对应原程序那排小店和按键
        static const float shop[5][5]={{538},{218,538},{218,538,698},{218,538,698,858},{218,378,538,698,858}};   // 1 到 5 家店时，从左到右每家的左边沿，都是 160×96
        ok=hit(l.leave,&x,&y,22,940,118,130);
        for(int i=0,k=0;i<2;i++)if(town->now.stalls.errand>>i&1){const ScreenBox b=errandBox(&l,k++);if(!ok)ok=hit(b,&x,&y,i?1061:175,940,118,130);}
        const ScreenCover c=coverOf(s,9);const int n=marketShops;
        const Figure *f=&ring.star;const float feet=marketVariant>=0||town->city?985:960;    // 路人走在店铺前面，先问他。原程序里他的小人是 112×96，左上角在 (-112…1212,500)
        if(!ok&&f->live&&!ring.meeting&&!ring.brawl)ok=hit(within(c,f->x-62,feet-225,124,235),&x,&y,ring.native,500,112,96);
        for(int j=0;j<n&&!ok;j++){const float a=j?(marketAt[j]-marketAt[j-1])/2:130,b=j<n-1?(marketAt[j+1]-marketAt[j])/2:130;
            ok=hit(within(c,marketAt[j]-fminf(a,130),530,fminf(a,130)+fminf(b,130),350),&x,&y,shop[n-1][j],433,160,96);}
    }
    if(ok)*u=x/MIDDLE_W,*v=y/MIDDLE_H;
    return ok;
}
// 数字键：在那块牌子正中点一下，和手指、鼠标走同一条路。演着戏、翻着页、在店里都不认
static Town *keyTown(void){Town *town=town_shown();return !town||!town->previous||!atomic_load(&canvasUp)||atomic_load(&lbOpen)||(mach_absolute_time()-atomic_load(&streetAt))/24e6>.25?NULL:town;}
static void keyTap(float x,float y){const dm_touch t={0,x,y};dm_touch_set(&t,1);dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{dm_touch_set(NULL,0);});}
// 字母键：底条第几格，1 航线图 2 甲板 3 情报 5 功能（Esc，海上是出设置）。规矩同数字键
int town_rack(int n){
    Town *town=keyTown();if(!town||!town->now.rack)return 0;const Screen *s=shell_screen();const Layout l=layoutOf(s,town->previous%16,hasOf(&town->now));const float u=l.rack.w/RACK[2];
    MLOG("[street] rack %d",n);keyTap((l.rack.x+(127+201*(n-1))*u)/s->w,(l.rack.y+66*u)/s->h);return 1;
}
int core_rack(int n,float *x,float *y){
    Town *town=keyTown();if(!town||!town->now.rack)return 0;const Screen *s=shell_screen();const Layout l=layoutOf(s,town->previous%16,hasOf(&town->now));const float u=l.rack.w/RACK[2];*x=(l.rack.x+(127+201*(n-1))*u)/s->w;*y=(l.rack.y+22*u)/s->h;return 1;
}
int town_key(int n){
    Town *town=keyTown();if(!town)return 0;
    int i=0;while(i<9&&SIGN_KEY[i]!=n)i++;if(i==9||!town->now.sign[i<8?i:16])return 0;
    const Screen *s=shell_screen();const Layout l=layoutOf(s,town->previous%16,hasOf(&town->now));const ScreenBox b=l.sign[i];
    MLOG("[street] key %d",n);keyTap((b.x+b.w/2)/s->w,(b.y+b.h/2)/s->h);return 1;
}
// 录像（passage/capture.inc）：成品多大由开录那一刻的画面定，先写进日志，录的一方照着开编码器，再来读管道 capture.pipe。
// 中途画面大小变了（拉了窗口，或手机密度下整页和街景像素数不同），等比缩进开录时的大小，不断片、不变形
static struct{FILE *pipe;unsigned w,h,bad;id<MTLTexture> fit[3];}take;
static id<MTLTexture> takeFrame(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    if(!take.w){take.w=src.width&~1u;take.h=src.height&~1u;MLOG("[take] size %ux%u",take.w,take.h);}   // 编码要偶数
    if(src.width==take.w&&src.height==take.h)return src;
    weatherQueue=g_queue;
    const unsigned n=ticket%3;if(!pileOpen())return nil;
    if(!take.fit[n]){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:take.w height:take.h mipmapped:NO];d.storageMode=MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        take.fit[n]=[g_dev newTextureWithDescriptor:d];res_add(take.fit[n]);res_commit();}
    if(ev&&g_ext_ev){id<MTLCommandBuffer> cb=[weatherQueue commandBuffer];[cb encodeWaitForEvent:g_ext_ev value:ev];[cb commit];}
    const Screen to={.w=take.w,.h=take.h};const float k=fminf(to.w/src.width,to.h/src.height),w=src.width*k,h=src.height*k;
    Pile q={.n=0};pile(&q,src,(ScreenBox){(to.w-w)/2,(to.h-h)/2,w,h},NULL,1,0,0,0);return pileDraw(&q,take.fit[n],&to);
}
static void takeEnd(void){
    if(take.pipe)fclose(take.pipe);take.pipe=NULL;take.w=take.h=take.bad=0;
    for(int i=0;i<3;i++){if(take.fit[i])defer_obj_release(take.fit[i]);take.fit[i]=nil;}
}
