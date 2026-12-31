// 功能：日记摊开。左页写着能做的事，音量就在那一行上拨；右页是眼下这趟航程，点主人的名字、势力的名字就改名（作者 2026-12-26），回到主菜单先问一句要不要存档（part.h）。最后一行退出游戏只有电脑上有。
static void bookSays(void){if(!toast)return;pin(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(52,1006,600,54));CGFloat w=widthOf(toast,KAI,24)+64;slip(CGRectMake(52,1006,w,54),1);text(toast,52+w/2,1041,KAI,24,WINE,C_);unpin();}   // 摊开的书旁边那条提示
static LBFunc *fu;static int fuAt;enum{FU_SAVE,FU_LOAD,FU_MUSIC,FU_SOUND,FU_AIR,FU_FULL,FU_FINE,FU_KEEP,FU_CHEAT,FU_END,FU_QUIT,FROWS,FU_NAME=FROWS,FU_HOUSE,FU_ASKED,FSTOPS};      // 全屏、画质两行只有电脑上有（app/display.h）；日志那一页在 keep.h
static const int FUID[FSTOPS]={FN_SAVE,FN_LOAD,FN_OPT,FN_OPT,FN_OPT,FN_OPT,FN_OPT,FN_KEEP,FN_CHEAT,FN_END,FN_QUIT,FN_NAME,FN_HOUSE,FN_MANUAL};      // 末三样在右页。FN_MANUAL 原是在线说明书，换成我们的“常有人问”（asked.h）
static NSString *lookSays(void){char s[48];display_fine_say(s,sizeof s);return @(s);}
static int fuHere(int i){return i==FU_KEEP?keepHere():(i!=FU_FULL&&i!=FU_FINE&&i!=FU_QUIT)||display_here();}
static CGRect fuRow(int i){
    if(i==FU_NAME)return CGRectMake(1452,150,282,144);if(i==FU_HOUSE)return CGRectMake(1452,472,282,92);if(i==FU_ASKED)return CGRectMake(1452,phone?776:790,282,phone?104:92);
    int at=0;for(int k=0;k<i;k++)at+=fuHere(k);const int gaps=(i>=FU_MUSIC)+(i>=FU_END);if(phone)return CGRectMake(214,170+at*95+gaps*6,700,91);
    return display_here()?CGRectMake(214,176+at*63+gaps*12,700,59):CGRectMake(214,180+at*82+gaps*26,700,76);}      // 手机上行高到手指那么大，占满左页
static CGRect fuNotch(int i,int k){CGRect r=fuRow(i);return CGRectMake(r.origin.x+338+k*42,r.origin.y,42,r.size.height);}
static int fuOn(int i){return fuHere(i)&&(i==FU_FULL||i==FU_FINE||fu->on[FUID[i]>FN_BACK?FN_OPT:FUID[i]]);}
static void bookFace(NSString *who){                       // 右页：主人的画像淡进纸里
    const CGRect m=CGRectMake(972,222,538,700);kept([@"淡 " stringByAppendingString:who],m,^{CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(984,100,760,822));CGContextBeginTransparencyLayer(cx,NULL);image(art(who),m);
    CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGFloat v[16]={0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0},at[4]={.02,.16,.72,.96};
    CGGradientRef g=CGGradientCreateWithColorComponents(cs,v,at,4);CGContextDrawLinearGradient(cx,g,CGPointMake(m.origin.x,0),CGPointMake(CGRectGetMaxX(m),0),3);CGGradientRelease(g);
    CGFloat e[8]={0,0,0,1,0,0,0,0};g=CGGradientCreateWithColorComponents(cs,e,NULL,2);CGContextDrawLinearGradient(cx,g,CGPointMake(0,800),CGPointMake(0,922),kCGGradientDrawsBeforeStartLocation);CGGradientRelease(g);CGColorSpaceRelease(cs);
    CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);});
}
static void fuDial(int i,int on){                          // 一行上的八个刻度，珠子停在哪一格就是几成响
    CGRect r=fuRow(i);int k=i-FU_MUSIC,v=fu->o.on[k];CGFloat c=CGRectGetMidY(r),x0=CGRectGetMidX(fuNotch(i,0)),x1=CGRectGetMidX(fuNotch(i,7)),at=x0+(x1-x0)*fu->o.level[k]/7;
    text(v?@"开":@"关",r.origin.x+300,c+10,KAI,25,v?TEAL:fade(SEPIA,.8),C_);spot(CGRectMake(r.origin.x+262,r.origin.y,76,r.size.height),HIT_TAB,i);
    for(int j=0;j<8;j++){CGFloat x=CGRectGetMidX(fuNotch(i,j));rule(x,c+9,x,c+17,HEX(0x5b3a1e,v?.6:.3),1.3);spot(fuNotch(i,j),HIT_SLOT,i*8+j);}
    box(CGRectMake(x0,c-2.5,x1-x0,5),2.5,HEX(0x5b3a1e,.22));if(v)box(CGRectMake(x0,c-2.5,at-x0,5),2.5,on?WINE:HEX(0x9b6d2c,1));
    CGContextSaveGState(cx);if(!v)CGContextSetAlpha(cx,.45);boss(at,c,28);CGContextRestoreGState(cx);
}
static void fuPage(void){
    onBook();scene(@"journal");if(phone)text(@"功能",560,146,BRUSH,46,INK,C_);else text(@"功能",222,146,BRUSH,46,INK,L_);      // 手机上居中：左上角有摄像孔
    rule(222,166,906,166,HEX(0x6f5a34,.55),1.4);
    static NSString *const T[FROWS]={@"储存进度",@"载入进度",@"背景音乐",@"音效",@"平时的曲子",@"全屏显示",@"画质",@"日志",@"金手指",@"回到主菜单",@"退出游戏"},*const W[FROWS]={@"把当前航程写进日记",@"回到以前的航程",nil,nil,nil,nil,nil,@"备份、恢复、发日志"};
    for(int i=0;i<FROWS;i++){
        if(!fuHere(i))continue;CGRect r=fuRow(i);int on=i==fuAt,ok=fuOn(i);CGFloat y=CGRectGetMidY(r)+10;spot(r,HIT_ROW,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(228,CGRectGetMaxY(r)+3,900,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);
        text(T[i],242,y,KAI,31,!ok?fade(SEPIA,.55):on?WINE:INK,L_);
        if(i==FU_MUSIC||i==FU_SOUND)fuDial(i,on);else if(i==FU_FULL||i==FU_FINE)text(i==FU_FULL?display_full()?@"现在是全屏":@"现在是窗口":lookSays(),892,y-1,KAI,24,HEX(0x5b3a1e,1),R_);else if(i==FU_AIR)text(lb_air(-1)?@"不放，剧情和海战照放":@"放着",892,y-1,KAI,22,lb_air(-1)?WINE:SEPIA,R_);else if(i==FU_CHEAT)text(fu->cheats?F(@"开着 %d 样",fu->cheats):@"全都关着",892,y-1,KAI,22,fu->cheats?TEAL:SEPIA,R_);else if(W[i])text(W[i],892,y-1,KAI,22,SEPIA,R_);
    }
    {
        bookFace(F(@"bust/%03d.webp",fu->bust));CGFloat x=1470,x2=1716,y=346;for(int i=FU_NAME;i<FSTOPS;i++){spot(fuRow(i),HIT_ROW,i);hrGroove(fuRow(i),i==fuAt);}{const CGRect r=fuRow(FU_ASKED);text(@"怎么玩",x,r.origin.y+34,KAI,21,SEPIA,L_);text(@"翻开",x2,r.origin.y+34,KAI,20,WINE,R_);text(@"常有人问",x,r.origin.y+75,KAI,30,INK,L_);}fit(zh(fu->name),x,232,BRUSH,66,INK,L_,x2-x);if(*fu->family)fit(zh(fu->family),x+2,278,KAI,29,SEPIA,L_,x2-x-60);text(@"改名",x2,277,KAI,20,WINE,R_);
        text(@"势力",x,506,KAI,21,SEPIA,L_);text(@"改名",x2,506,KAI,20,WINE,R_);fit(zh(fu->o.house),x,546,KAI,27,INK,L_,x2-x);
        fit(F(DATE_SAY,fu->year,fu->month,fu->day),x,y,KAI,28,INK,L_,x2-x);y+=48;if(*fu->where){pair(@"所在",zh(fu->where),x,x2,y,INK);y+=48;}pair(@"金币",num(fu->gold),x,x2,y,INK);
    }
    offStage();rail(1000);CGFloat x=1868;KEY(@"B",@"合上日记",B_)
    if(fuAt==FU_MUSIC||fuAt==FU_SOUND){KEY(@"A",fu->o.on[fuAt-FU_MUSIC]?@"关掉":@"打开",A_)keysIn();text(@"左右拨大小",x,1052,KAI,21,CREAM,R_);unpin();}else if(fuAt==FU_AIR)KEY(@"A",lb_air(-1)?@"放":@"不放",A_)else if(fuAt==FU_FULL)KEY(@"A",display_full()?@"换成窗口":@"换成全屏",A_)else if(fuAt==FU_FINE)KEY(@"A",@"换一档",A_)else if(fuAt==FU_KEEP||fuAt==FU_CHEAT||fuAt==FU_ASKED)KEY(@"A",@"翻开",A_)else if(fuAt>=FU_NAME)KEY(@"A",@"改名",A_)else if(fuAt==FU_END)KEY(@"A",@"回到主菜单",A_)else if(fuAt==FU_QUIT)KEY(@"A",@"退出游戏",A_)else if(fuAt<FU_MUSIC&&fuOn(fuAt))KEY(@"A",fuAt?@"载入":@"储存",A_)
    bookSays();
}
static void fuNow(void){surface();nHit=0;CGContextSaveGState(cx);fuPage();CGContextRestoreGState(cx);hand();}
static int fuPress(unsigned b){                            // -1 继续，否则是 FN_ 编号
    if(!b)return -1;dirty=1;if(toast)toast=nil;
    if(b&(B_|PLUS)){lb_sound(SE_BACK);return FN_BACK;}
    int d=b&UP?-1:b&DOWN?1:0;if(d){do fuAt=(fuAt+d+FSTOPS)%FSTOPS;while(!fuOn(fuAt));lb_sound(SE_MOVE);}
    if(fuAt==FU_AIR&&b&(A_|LEFT|RIGHT)){lb_sound(SE_OK);lb_air(!lb_air(-1));return -1;}
    if((fuAt==FU_FULL||fuAt==FU_FINE)&&b&(A_|LEFT|RIGHT)){lb_sound(SE_OK);fuAt==FU_FULL?display_full_set(-1):display_fine_set(b&LEFT?-2:-1);return -1;}
    if(fuAt==FU_MUSIC||fuAt==FU_SOUND){LBOptions *o=&fu->o;int k=fuAt-FU_MUSIC,l=MAX(0,MIN(7,o->level[k]+(b&RIGHT?1:0)-(b&LEFT?1:0)));if(l!=o->level[k]||(b&RIGHT&&!o->on[k])){o->level[k]=l;o->on[k]=1;lb_volume(k,1,l);}if(b&A_){o->on[k]^=1;lb_volume(k,o->on[k],o->level[k]);}return -1;}
    if(b&A_&&fuOn(fuAt)){lb_sound(SE_OK);return FUID[fuAt];}
    return -1;
}
// 音量那一行不用点准哪一格：按在刻度上拖，珠子跟着手走
static int pen(float *x,float *y);                           // treasure.h
static void fuDrag(void){
    static int row=-1,was;float x,y;const int down=pen(&x,&y);if(!down){row=-1;was=0;return;}
    int near=-1;double least=1e9;for(int i=0;i<nHit;i++)if(hit[i].what==HIT_SLOT){const CGRect r=hit[i].r;if(!was&&y>=r.origin.y&&y<=CGRectGetMaxY(r)&&x>=r.origin.x-r.size.width&&x<=CGRectGetMaxX(r)+r.size.width)row=hit[i].arg/8;if(row!=hit[i].arg/8)continue;const double d=fabs(x-CGRectGetMidX(r));if(d<least)least=d,near=hit[i].arg%8;}
    was=1;if(row<0||near<0)return;LBOptions *o=&fu->o;const int k=row-FU_MUSIC;if(o->level[k]==near&&o->on[k]&&fuAt==row)return;fuAt=row;o->level[k]=near;o->on[k]=1;lb_volume(k,1,near);dirty=1;
}
int logbook_func(LBFunc *f){
    under=NULL;fu=f;fuAt=f->at;toast=nil;nHit=0;if(*f->note)say(zh(f->note));lb_pad();dirty=1;int go=-1,k=0;
    do{
        float x,y;unsigned b=lb_pad();if(k)fuDrag();static unsigned turns;if(turns!=display_turns())turns=display_turns(),dirty=1;      // 全屏切完了才算数，切完再改字
        @autoreleasepool{
            if(k&&b)go=fuPress(b);
            if(k&&go<0&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){
                int w=hit[i].what,a=hit[i].arg,r=w==HIT_SLOT?a/8:a;dirty=1;if(w==HIT_KEY){go=fuPress(a);break;}
                if(w==HIT_SLOT){fuAt=r;f->o.level[r-FU_MUSIC]=a%8;f->o.on[r-FU_MUSIC]=1;lb_volume(r-FU_MUSIC,1,a%8);}else if(w==HIT_TAB){fuAt=r;fuPress(A_);}else if(fuOn(r)){fuAt=r;if(r==FU_MUSIC||r==FU_SOUND)lb_sound(SE_MOVE);else go=fuPress(A_);}break;}      // 点一下就进
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(dirty&&go<0){dirty=0;painted(!k,^{fuNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(go<0&&turnOver());
    f->at=fuAt;toast=nil;dirty=1;if(go==FN_NAME||go==FN_HOUSE||go==FN_END||go==FN_QUIT)under=fuPage;return go<0?FN_BACK:go;     // 收不收起画面由 bridge.c 定：存、载接着翻目录，不闪回街景
}
