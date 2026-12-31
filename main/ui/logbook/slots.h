// 存取档：桌上一本翻开的航海日记。左页是目录，一行一份航程；右页是这一份的主人、所在和日子，按下火漆就是存或载入。
// 载入时最上面多两行自动存的：眼下那份、上次进港时那份（ledger.h）。页底多一行“从备份恢复”（作者 2026-12-26 撤掉“继续航程”以后，都从这里回去）。存的时候两样都没有：自动存的那份玩家不能往里写
#include <time.h>
static LBSlot *sl;static int nSlot,slotAt,slotTop,slotSave,slotNew,slotAsk;      // slotAsk：正问着删不删。1 停在“留着”（一翻开就是），2 停在“删掉”
enum{SLOT_CUT=1<<20};                                      // 直接点中“删掉”那枚火漆。哪个键都按不出这一位
static int slotRows=9;static CGFloat slotH=80;                // 一页几行、一行多高，slotNow 里照屏幕算
static int eastern(int hero){return hero==3||hero==4;}         // 李华梅、佐伯杏太郎：姓在前，不加点
static NSString *whoIs(LBSlot *q){return eastern(q->hero)?F(@"%@%@",zh(q->family),zh(q->name)):*q->family?F(@"%@·%@",zh(q->name),zh(q->family)):zh(q->name);}
static NSString *heroArt(int h){static const int b[7]={0,1,2,3,178,194,184};return F(@"bust/%03d.webp",h>=0&&h<7?b[h]:0);}   // 七位主角的胸像
static NSString *whenIs(int64_t t,int full){time_t v=t;struct tm m;localtime_r(&v,&m);return full?F(@"%d 年 %d 月 %d 日　%02d:%02d",m.tm_year+1900,m.tm_mon+1,m.tm_mday,m.tm_hour,m.tm_min):F(@"%d-%02d-%02d  %02d:%02d",m.tm_year+1900,m.tm_mon+1,m.tm_mday,m.tm_hour,m.tm_min);}
static void cheatMark(CGFloat x,CGFloat mid,CGFloat z){      // 用过金手指的航程：一枚小签，只是个记号。字号先照屏幕放到看得清，框按字真正的笔画量，四边一样宽
    NSString *s=@"小金手";z=legible(z);CTLineRef l=line(s,KAI,z,INK);const CGRect g=CTLineGetBoundsWithOptions(l,kCTLineBoundsUseGlyphPathBounds);CFRelease(l);
    const CGFloat side=z*.42,edge=z*.24,y=YY(mid);const CGRect r=CGRectMake(x,y-g.size.height/2-edge,g.size.width+2*side,g.size.height+2*edge);const CGFloat was=tightK;
    box(r,z*.2,HEX(0xe2b44e,.38));rim(r,z*.2,HEX(0x8f5f14,.85),1.3);tightK=1;text(s,x+side-g.origin.x,y+g.size.height/2+g.origin.y,KAI,z,HEX(0x7a4a08,1),L_);tightK=was;
}
static int slotBack(void){return !slotSave&&keepHere();}       // 有没有“从备份恢复”那一行
static int slotAuto(void){int n=0;while(n<nSlot&&sl[n].slot>=50)n++;return n;}      // 最上面几行是自动存的
static NSString *slotName(const LBSlot *q){return q->slot==50?@"自动存档":q->slot==52?@"上次进港时":F(@"第 %d 格",q->slot+1);}
static void slotLatest(void){slotNew=-1;for(int i=0;i<nSlot;i++)if(sl[i].used&&(slotNew<0||sl[i].when>sl[slotNew].when))slotNew=i;}
static void slotDropAsk(void){                             // 删之前只问这一次：哪一格、谁、什么时候存的
    LBSlot *q=&sl[slotAt];const CGRect c=CGRectMake(610,262,700,530);nHit=0;fill(HEX(0x0a0502,.5));CGContextFillRect(cx,CGRectInset(CGContextGetClipBoundingBox(cx),-4,-4));if(display_here())spot(CGRectMake(-9999,-9999,29999,29999),HIT_KEY,B_);pinTo(0,c,MIN(Z,MIN(canvas.w*.92/c.size.width,canvas.h*.94/c.size.height)),0,0);vellum9(c);if(display_here())spot(c,HIT_KEY,0);
    text(@"删掉这份存档？",960,352,BRUSH,56,INK,C_);rule(c.origin.x+60,380,CGRectGetMaxX(c)-60,380,HEX(0x8a6030,.45),1);
    text(F(@"%@　%@",slotName(q),whoIs(q)),960,436,KAI,32,INK,C_);text(F(@"%@ 存的",whenIs(q->when,1)),960,478,KAI,25,SEPIA,C_);text(@"删掉以后，游戏里找不回来",960,520,KAI,25,WINE,C_);
    // 两条路长得不一样：留着是纸签，删掉才盖火漆。键盘、手柄停在哪一边，哪一边描红、写着确认键；手指没有停在哪儿这回事
    const int at=byTouch()?0:slotAsk;const CGFloat k=at==1?lead(40):0;const CGRect r=CGRectMake(700,622,210,78);slip(r,at==1);if(k>0)knob(@"A",r.origin.x+44,CGRectGetMidY(r));text(@"留着",CGRectGetMidX(r)+k/2,CGRectGetMidY(r)+12,BRUSH,34,INK,C_);spot(CGRectInset(r,-12,-14),HIT_KEY,B_);
    if(at==2)hrGroove(CGRectMake(1012,534,186,214),1);sealBy(CGRectMake(1043,580,124,156),@"删掉",1,at==2?@"A":nil,at==2?A_:SLOT_CUT);
    unpin();if(byTouch())backLeaf(B_);
}
static void slotNow(void){
    surface();nHit=0;CGContextSaveGState(cx);onBook();scene(@"journal");int used=0;const int own=slotAuto();for(int i=own;i<nSlot;i++)used+=sl[i].used;
    {const CGFloat f=fingerH(),low=slotBack()?MAX(62,MIN(f,110)):0,all=720-low;slotRows=f>80?MAX(4,(int)(all/f)):slotBack()?8:9;slotH=all/slotRows;slotTop=keep(slotAt,slotTop,nSlot,slotRows);}
    text(slotSave?@"储存进度":@"载入存档",phone?500:222,146,BRUSH,46,INK,phone?C_:L_);text(F(@"已用 %d / %d 格",used,nSlot-own),906,142,KAI,22,SEPIA,R_);rule(222,166,906,166,HEX(0x6f5a34,.55),1.4);
    for(int i=slotTop;i<nSlot&&i<slotTop+slotRows;i++){
        LBSlot *q=&sl[i];int on=i==slotAt;CGFloat y=172+(i-slotTop)*slotH+(slotH-80)/2;CGRect r=CGRectMake(214,172+(i-slotTop)*slotH+3,700,slotH-6);spot(r,HIT_ROW,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(228,CGRectGetMaxY(r)+2,900,CGRectGetMaxY(r)+2,HEX(0x8a6030,.25),1);
        if(q->slot>=50)text(q->slot==50?@"自动":@"上次",262,y+36,KAI,25,on?WINE:HEX(0x5b3a1e,1),C_),text(q->slot==50?@"存档":@"进港",262,y+63,KAI,25,on?WINE:HEX(0x5b3a1e,1),C_);else text(F(@"%d",q->slot+1),262,y+51,NUM,30,on?WINE:q->used?HEX(0x5b3a1e,1):fade(SEPIA,.5),C_);if(!q->used){text(@"空格",308,y+50,KAI,24,fade(SEPIA,.6),L_);continue;}
        {const CGFloat w=fit(whoIs(q),308,y+35,KAI,27,on?WINE:INK,L_,340);if(q->cheat)cheatMark(308+w+20,y+27,17);}{const CGFloat w=q->year?text(F(DATE_SAY,q->year,q->month,q->day),308,y+62,KAI,21,HEX(0x5b3a1e,1),L_)+18:0;text(whenIs(q->when,0),308+w,y+62,NUM,19,SEPIA,L_);}fit(zh(q->where),892,y+(i==slotNew?62:50),KAI,23,HEX(0x5b3a1e,1),R_,210);if(i==slotNew)text(@"最新",892,y+33,KAI,19,WINE,R_);
    }
    if(slotBack()){const CGFloat y=172+slotRows*slotH;const CGRect r=CGRectMake(214,y+5,700,892-y-5);spot(r,HIT_TAB,0);hrGroove(CGRectInset(r,4,3),0);text(@"从备份恢复",564,CGRectGetMidY(r)+10,KAI,27,INK,C_);}
    if(nSlot>slotRows)text(F(@"第 %d – %d 格",MAX(1,slotTop+1-own),MIN(nSlot,slotTop+slotRows)-own),564,922,KAI,19,SEPIA,C_);
    LBSlot *q=&sl[slotAt];
    if(q->used){                                           // 右页：主人的画像淡进纸里
        bookFace(heroArt(q->hero));
        CGFloat x=1470,x2=1716;text(slotName(q),x2,132,KAI,22,SEPIA,R_);fit(eastern(q->hero)?whoIs(q):zh(q->name),x,232,BRUSH,66,INK,L_,x2-x);if(!eastern(q->hero))fit(zh(q->family),x+2,278,KAI,29,SEPIA,L_,x2-x);
        CGFloat y=346;pair(@"势力值",num(q->power),x,x2,y,INK);pair(@"等级",F(@"%d",q->level),x,x2,y+48,INK);if(*q->where)pair(@"所在",zh(q->where),x,x2,y+96,INK);
        text(@"储存于",x,y+158,KAI,20,SEPIA,L_);NSArray *d=[whenIs(q->when,1) componentsSeparatedByString:@"　"];text(d[0],x,y+190,KAI,24,INK,L_);const CGFloat w=d.count>1?text(d[1],x,y+222,NUM,24,INK,L_):0;if(q->cheat)cheatMark(x+w+18,y+214,20);
        if(slotSave)para(@"存到这里会盖掉这份航程。",x+14,604,x2-x-14,70,20,29,SEPIA);
        if(q->slot==52)para(@"港里的事想重来，就读这一份。",x,604,x2-x,70,20,29,SEPIA);
    }else{
        text(slotName(q),1354,400,BRUSH,62,fade(SEPIA,.75),C_);text(slotSave?@"还空着，可以把当前航程存在这里":@"这一格没有存档",1354,462,KAI,25,SEPIA,C_);
    }
    if(q->used){                                           // 删除：右页左下角，离火漆远远的
        const CGFloat h=MAX(60,MIN(fingerH(),104)),k=lead(40),w=MAX(150,widthOf(@"删除",KAI,27)+k+56);const CGRect r=CGRectMake(1024,892-h,w,h);
        slip(r,0);if(k>0)knob(@"Y",r.origin.x+34,CGRectGetMidY(r));text(@"删除",CGRectGetMidX(r)+k/2,CGRectGetMidY(r)+10,KAI,27,INK,C_);spot(CGRectInset(r,-8,-8),HIT_KEY,Y_);}
    if(slotSave||q->used)sealBy(CGRectMake(1514,724,134,170),slotSave?@"存在这里":@"载入",1,@"A",A_),sealFor("存取");
    offStage();rail(1000);CGFloat x=1868;KEY(@"B",@"返回",B_)if(nSlot>slotRows){KEY(@"R",@"后一页",TR)KEY(@"L",@"前一页",TL)}if(slotBack()&&!byTouch())KEY(@"X",@"从备份恢复",X_)
    bookSays();if(slotAsk)slotDropAsk();
    CGContextRestoreGState(cx);hand();
}
static int slotPress(unsigned b){                          // 0 继续 1 选定 2 取消 3 从备份恢复
    if(!b)return 0;dirty=1;if(toast&&!(b&(UP|DOWN)))toast=nil;
    if(slotAsk){
        if(b&SLOT_CUT||(b&A_&&slotAsk==2)){
            slotAsk=0;lb_sound(SE_OK);LBSlot *q=&sl[slotAt];if(lb_slot_drop(q->slot))say(@"没删掉，这份存档还在");
            else{NSString *n=slotName(q);const int k=q->slot;if(k>=50)nSlot--,memmove(q,q+1,(size_t)(sl+nSlot-q)*sizeof *q);else memset(q,0,sizeof *q),q->slot=k;slotAt=MIN(slotAt,nSlot-1);slotLatest();say(F(@"%@删掉了",n));}
        }else if(b&(A_|B_|PLUS))slotAsk=0,lb_sound(SE_BACK);
        else if(b&(LEFT|RIGHT|UP|DOWN)){const int to=b&(RIGHT|DOWN)?2:1;if(to!=slotAsk)slotAsk=to,lb_sound(SE_MOVE);}
        return 0;
    }
    if(b&(B_|PLUS)){lb_sound(SE_BACK);return 2;}if(b&Y_&&sl[slotAt].used){lb_sound(SE_OK);slotAsk=1;return 0;}if(b&X_&&slotBack()){lb_sound(SE_OK);return 3;}
    if(b&UP)step(&slotAt,-1,nSlot);if(b&DOWN)step(&slotAt,1,nSlot);if(b&(TL|LEFT))step(&slotAt,-slotRows,nSlot);if(b&(TR|RIGHT))step(&slotAt,slotRows,nSlot);
    if(b&A_){if(!slotSave&&!sl[slotAt].used)say(@"这一格没有存档");else{lb_sound(SE_OK);return 1;}}
    return 0;
}
int logbook_slots(LBSlot *s,int n,int saving,int at){
    sl=s;nSlot=n;slotSave=saving;slotAsk=slotTop=0;slotLatest();      // 自动存的那份最新，就停在它上面
    slotAt=at>=0&&at<n?at:MAX(0,slotNew);toast=nil;nHit=0;lb_pad();dirty=1;int go=0,k=0;
    do{
        lb_gesture(1,(int)(slotH*canvas.h/1080));const int roll=lb_rolled();if(roll&&!slotAsk){slide(roll,&slotAt,&slotTop,nSlot,slotRows);dirty=1;}
        float x,y;unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)go=slotPress(b);
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){   // 点一行只是看，火漆才是选定，盖一下就办
                int w=hit[i].what,a=hit[i].arg;dirty=1;if(w==HIT_KEY)go=slotPress(a);else if(w==HIT_TAB)go=slotPress(X_);else{if(sl[a].used!=(slotSave!=0))sealArm("存取");if(slotAt!=a){slotAt=a;lb_sound(SE_MOVE);}}break;}      // 盖掉旧档的不挂号
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            slotTop=keep(slotAt,slotTop,nSlot,slotRows);
            if(dirty&&!go){dirty=0;painted(!k,^{slotNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);if(go==1&&!saving)logbook_reading();                    // 载入：这一页留在屏幕上，直到城里画好。要赶在合上之前说
    if(go==3)return -2;                                    // 接着翻开备份那一页，书不合上
    atomic_store(&lbOpen,0);dirty=1;return go==1?(int)(sl-s)+slotAt:-1;
}
