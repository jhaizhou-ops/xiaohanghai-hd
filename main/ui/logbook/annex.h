// 标题附录：音乐厅（琴上摊着歌谱）、摄影沙龙（画室里画架上一幅幅人像）、照相馆（挑一位主角，翻他的剧情插图）。
// 曲子、点数、谁通关过都由原程序管（annexrules.h），这里只画、只收按键。
static int anLoop(void (^draw)(void),int (^press)(unsigned),int (^tap)(int,int)){   // press、tap 还回非零就收场
    int go=0,k=0;nHit=0;dirty=1;toast=nil;lb_pad();
    do{
        float x,y;const unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b){dirty=1;go=press(b);}
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){dirty=1;go=hit[i].what==HIT_KEY?press(hit[i].arg):tap(hit[i].what,hit[i].arg);break;}
            if(toast&&(mach_absolute_time()-toastAt)/24e6>2.6){toast=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);draw();CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    atomic_store(&lbOpen,0);dirty=1;return go;
}
// 照 交接/交互.md：返回在左上角，点一下就进，页面里不写键名。键盘、手柄照样能用，按键提示等统一的输入层来画
static void homeTag(NSString *s){pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,28,700,66));homeLeaf=BACKW-12;const CGRect r=homeArt(s);spot(CGRectInset(r,-14,-14),HIT_KEY,B_);unpin();}   // 左上角一张签：写着这是哪儿，点它就回去
static void leafTag(NSString *s,CGFloat x,CGFloat y,int b){const CGFloat w=widthOf(s,BRUSH,30)+56;const CGRect r=CGRectMake(x-w/2,y,w,56);slip(r,0);text(s,x,y+39,BRUSH,30,INK,C_);spot(CGRectInset(r,-22,-32),HIT_KEY,b);}   // 翻页的小签
// ---------- 音乐厅：一开二十二首，最后一开是只有编号的音效 ----------
enum{SONGS=42,NOISES=60};
#define SOLINES (phone?6:11)                                 // 一页几行。手机上六行，每行才够一根手指点
static int soAt,soOn;
static int soLast(void){return (SONGS+2*SOLINES-1)/(2*SOLINES);}   // 最后一开是音效
static int soLeaf(void){return soAt<SONGS?soAt/(2*SOLINES):soLast();}
static CGRect soRow(int i){                                 // 这一条写在谱子的哪里
    if(i<SONGS){const int k=i%(2*SOLINES),right=k>=SOLINES;const CGFloat h=605./SOLINES;return CGRectMake(right?1000:352,104+(k%SOLINES)*h,right?556:572,h-2);}
    const int k=i-SONGS,right=k>=NOISES/2,j=k%(NOISES/2);return CGRectMake((right?1006:366)+j%5*108,(phone?92:196)+j/5*(phone?104:82),104,phone?100:78);
}
static void songsNow(void){
    onBook();scene(@"songs");const int leaf=soLeaf();
    const int end0=soLast();if(leaf==end0&&!phone){text(@"音效",366,152,BRUSH,46,INK,L_);rule(366,172,900,172,HEX(0x8a6030,.4),1);}
    for(int i=leaf<end0?leaf*2*SOLINES:SONGS,end=leaf<end0?MIN(SONGS,i+2*SOLINES):SONGS+NOISES;i<end;i++){
        const CGRect r=soRow(i);const int at=i==soAt,on=i==soOn;const CGFloat y=CGRectGetMidY(r);spot(r,HIT_ROW,i);if(at)hrGroove(r,1);
        if(i>=SONGS){text(F(@"%d",i-SONGS+1),CGRectGetMidX(r),y+11,NUM,31,at?WINE:INK,C_);continue;}
        else if(i%(2*SOLINES)%SOLINES<SOLINES-1)rule(r.origin.x+8,CGRectGetMaxY(r)+1,CGRectGetMaxX(r)-8,CGRectGetMaxY(r)+1,HEX(0x8a6030,.2),1);
        text(F(@"%d",i+1),r.origin.x+44,y+9,NUM,24,at?WINE:SEPIA,R_);int ours;const char *s=lb_song(i,&ours);fit(ours?U(s):zh(s),r.origin.x+64,y+10,KAI,29,on||at?WINE:INK,L_,on?360:470);if(on)text(@"正在演奏",CGRectGetMaxX(r)-16,y+8,BRUSH,25,WINE,R_);
    }
    if(leaf)leafTag(leaf==1?@"前一页":@"往前翻",470,884,TL);if(leaf<end0)leafTag(leaf==end0-1?@"听音效":@"后一页",1440,884,TR);offStage();homeTag(@"音乐厅");
}
static void soPlay(int i){soAt=i;if(i>=SONGS){soOn=-1;lb_noise(i-SONGS);}else if(soOn==i){soOn=-1;lb_tune(-1);}else{soOn=i;lb_tune(i);}}
void logbook_songs(void){
    soAt=0;soOn=-1;
    anLoop(^{songsNow();},^int(unsigned b){
        const int all=SONGS+NOISES,was=soAt,grid=soAt>=SONGS;if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}
        if(b&A_){soPlay(soAt);return 0;}
        if(grid){const int k=soAt-SONGS;if(b&UP)soAt=k%30<5?SONGS-1:soAt-5;if(b&DOWN&&k%30<25)soAt+=5;if(b&LEFT)soAt=k%5?soAt-1:k>=30?soAt-26:soAt;if(b&RIGHT)soAt=k%5<4?soAt+1:k<30?soAt+26:soAt;}
        else{if(b&UP)soAt=(soAt+all-1)%all;if(b&DOWN)soAt++;if(b&LEFT&&soAt%(2*SOLINES)>=SOLINES)soAt-=SOLINES;if(b&RIGHT&&soAt%(2*SOLINES)<SOLINES)soAt=MIN(SONGS-1,soAt+SOLINES);}
        if(b&(TL|TR)){const int n=soLast(),l=soLeaf()+(b&TR?1:-1);if(l>=0&&l<=n){soAt=l==n?SONGS:l*2*SOLINES;lb_sound(SE_PAGE);}}
        else if(was!=soAt)lb_sound(SE_MOVE);return 0;
    },^int(int w,int a){if(w==HIT_ROW)soPlay(a);return 0;});
    lb_tune(-1);
}
// ---------- 摄影沙龙 ----------
#define EASEL CGRectMake(290,122,575,706)                  // 画架上那块空画布
static LBSitter sa;static int saAt,saGroup,saAsk,saShow;   // saAsk：1 花点数看来历 2 花点数看另外的画；saShow：第几张画，0 是头一张
static const int SAFROM[3]={0,39,70};
static void saOpen(int i,int show){saAt=i;saShow=show;saAsk=0;lb_sitter(i,&sa);saGroup=i>=SAFROM[1];}
static int saCost(void){return saAsk==1?1:sa.more+1;}
static void salonNow(void){
    onStage(phone?500:578,paperLeft(PG));scene(@"studio");CGRect e=EASEL;
    CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectInset(e,3,2)));image(art(F(@"salon/%03d.webp",saShow?70+sa.first+saShow-1:saAt)),CGRectMake(e.origin.x,e.origin.y+6,e.size.width,e.size.width/.72));
    ramp(CGRectMake(e.origin.x,e.origin.y,e.size.width,120),HEX(0x5b3a1e,.10),HEX(0x5b3a1e,0),0);CGContextRestoreGState(cx);spot(e,HIT_PICK,1);if(!saAsk){leafTag(@"前一位",384,872,TL);leafTag(@"后一位",772,872,TR);}offStage();homeTag(@"摄影沙龙");
    onPaper(PG);vellum9(PG);const CGFloat x=PA,x2=PB;static NSString *const T[2]={@"伙伴",@"其他人"};
    for(int i=0;i<2;i++){const CGFloat a=x+i*170;const int on=i==saGroup;text(T[i],a,166,BRUSH,34,on?WINE:fade(SEPIA,.75),L_);if(on)rule(a,178,a+widthOf(T[i],BRUSH,34),178,WINE,2);spot(CGRectMake(a-24,100,166,104),HIT_SLOT,i);}
    text(F(@"%d / %d",saAt-SAFROM[saGroup]+1,SAFROM[saGroup+1]-SAFROM[saGroup]),x2,164,NUM,25,SEPIA,R_);
    const CGFloat aw=sa.known?widthOf(U(sa.age),KAI,24)+20:0;fit(zh(sa.name),x,262,BRUSH,54,INK,L_,x2-x-aw);if(sa.known)text(U(sa.age),x2,260,KAI,24,SEPIA,R_);rule(x,284,x2,284,HEX(0x8a6030,.45),1);
    if(saAsk)para(F(saAsk==1?@"花 %d 点，看看这个人的来历？":@"花 %d 点，看看另外画的？",saCost()),x,316,x2-x,150,30,46,WINE);
    else if(sa.known){NSString *s=[zh(sa.story) stringByReplacingOccurrencesOfString:@"\n" withString:@""];const int full=s.length>215;para(s,x,308,x2-x,500,full?25:27,full?36:42,INK);}   // 最长的 271 个字，要让出右下角的火漆
    else para(@"画像挂在这里，来历还没有写上。",x,316,x2-x,100,27,42,SEPIA);
    text(F(@"手上还有 %d 点　每位主角头一次通关得 4 点",sa.points),x,956,KAI,23,SEPIA,L_);
    if(saAsk){sealBy(CGRectMake(1722,836,104,118),@"看",1,nil,A_);text(@"算了",1590,896,BRUSH,30,SEPIA,C_);spot(CGRectMake(1510,830,160,110),HIT_KEY,B_);}else if(!sa.known)sealBy(CGRectMake(1722,836,104,118),@"看来历",sa.points>0,nil,A_);
    else if(sa.more&&!sa.open)sealBy(CGRectMake(1722,836,104,118),@"另外的画",sa.points>sa.more,nil,A_);else if(sa.more)sealBy(CGRectMake(1722,836,104,118),@"换一张",1,nil,A_);
    offPaper();if(toast)chide();
}
static void saTurn(int d){const int a=SAFROM[saGroup],n=SAFROM[saGroup+1]-a;saOpen(a+(saAt-a+d+n)%n,0);lb_sound(SE_PAGE);}
void logbook_salon(void){
    saOpen(0,0);
    anLoop(^{salonNow();},^int(unsigned b){
        if(saAsk){if(b&B_){saAsk=0;lb_sound(SE_BACK);}else if(b&A_){const int extra=saAsk==2;if(lb_sitter_buy(saAt,extra)){lb_sound(SE_OK);saOpen(saAt,extra);}else saAsk=0;}return 0;}
        if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}
        if(b&(TL|LEFT))saTurn(-1);if(b&(TR|RIGHT))saTurn(1);if(b&(UP|DOWN)){saOpen(SAFROM[!saGroup],0);lb_sound(SE_PAGE);}
        if(b&A_){
            if(!sa.known||(sa.more&&!sa.open)){const int ask=sa.known?2:1;if(sa.points<(ask==1?1:sa.more+1)){say(@"点数不够");lb_sound(SE_BACK);}else{saAsk=ask;lb_sound(SE_OK);}}
            else if(sa.more){saShow=(saShow+1)%(sa.more+1);lb_sound(SE_PAGE);}
        }return 0;
    },^int(int w,int a){if(w==HIT_PICK&&!saAsk)saTurn(1);if(w==HIT_SLOT&&!saAsk&&a!=saGroup){saOpen(SAFROM[a],0);lb_sound(SE_PAGE);}return 0;});
}
// ---------- 照相馆：挑一位通关过的主角 ----------
int logbook_album(const unsigned char *won){               // 还回第几位主角，8 是不看了
    static NSString *const W[7]={@"拉斐尔·卡斯特罗",@"赫德拉姆·柏格斯通",@"丽璐·阿歌特",@"华梅·李",@"杏太郎·佐伯",@"亚伯拉罕·伍丁",@"蒂雅·恰斯卡"};
    static int at;if(!won[at])for(at=0;at<6&&!won[at];at++);
    const int go=anLoop(^{
        onBook();scene(@"journal");
        for(int i=0;i<7;i++){const CGRect r=CGRectMake(214,176+i*106,700,104);const int on=i==at;spot(r,HIT_ROW,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(228,CGRectGetMaxY(r)+1,900,CGRectGetMaxY(r)+1,HEX(0x8a6030,.25),1);
            text(W[i],254,CGRectGetMidY(r)+13,KAI,33,!won[i]?fade(SEPIA,.6):on?WINE:INK,L_);if(!won[i])text(@"还没有通关",884,CGRectGetMidY(r)+10,KAI,23,fade(SEPIA,.7),R_);}
        if(won[at]){bookFace(heroArt(at));sealBy(CGRectMake(1514,724,134,170),@"翻看",1,nil,A_);para(F(@"一路走来的画面，一张张翻过去。%@。",byTouch()?@"点一下，看下一张":by(@"A",@"看下一张")),1470,300,246,300,25,38,SEPIA);}
        offStage();homeTag(@"照相馆");bookSays();
    },^int(unsigned b){
        if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}if(b&UP)step(&at,-1,7);if(b&DOWN)step(&at,1,7);
        if(b&A_){if(!won[at]){say(@"这一位还没有通关");lb_sound(SE_BACK);return 0;}lb_sound(SE_OK);return 2;}return 0;
    },^int(int w,int a){if(w!=HIT_ROW)return 0;at=a;if(won[a]){lb_sound(SE_OK);return 2;}say(@"这一位还没有通关");lb_sound(SE_BACK);return 0;});
    return go==2?at:8;
}
int logbook_album_rest(int ticks){                          // 插图铺满着，左上角留着那枚返回签。还回 0 到时候了、2 不看了、4 下一张；签一直亮到下一页接上
    __block int go=0;int k=0;nHit=0;lb_pad();const uint64_t t0=mach_absolute_time();
    do{
        float x,y;const unsigned b=lb_pad();if(k&&b)go=b&(B_|PLUS)?2:4;
        if(k&&!go&&tapOn(&x,&y)){go=4;for(int i=0;i<nHit;i++)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y)))go=2;}
        if(!k||resized())dispatch_sync(easel(),^{@autoreleasepool{surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());homeTag(@"照相馆");CGContextRestoreGState(cx);hand();}});
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&(mach_absolute_time()-t0)/24e6<ticks/60.&&turnOver());
    if(go==2)lb_sound(SE_BACK);return go;
}
