// 金手指那一页：还是功能那本日记。左页四样开关、三样点一下就办，右页写着正指着的这一样是怎么回事。由 pages.m 引入，规则在 rules.h
static LBCheat cu;static int cuAt;
static NSString *const CUNAME[CH_ALL]={@"水手不累",@"水粮不减",@"伙伴经验加倍",@"瞬间移动",@"加一百万金币",@"修好全队，补满水手",@"养好伙伴的伤病",@"改船员的等级和能力"};
static NSString *const CUSAY[CH_ALL]={
    @"打开以后，水手的疲劳一直是零。",
    @"打开的时候先把水和粮装满，往后出海多少天都不少。",
    @"自己和伙伴得到的经验，变成两倍或者五倍。",
    @"打开以后，选好要去的地方，船马上就到，不用等它开过去。陆地和浅滩去不了。",
    @"点一下加一百万。身上最多能带 99,999,999。",
    @"船队里每条船都修到没有伤，水手补到住满为止。不花钱，也不用等。",
    @"自己和伙伴的伤病全好，生命补满，心情也好起来。",
    @"翻开就能改自己和船上每个伙伴的等级、体力、智力这些。还没上船的人不在里面。"};
static CGRect cuRow(int i){return phone?CGRectMake(214,174+i*92+(i>=CH_SWITCH)*8,700,86):CGRectMake(214,180+i*76+(i>=CH_SWITCH)*22,700,70);}
static void cuSwitch(int i,int on){                         // 一条短槽，珠子停在第几档。只有两档的就是关、开
    const CGRect r=cuRow(i);const int v=cu.on[i],most=CH_MOST[i];const CGFloat c=CGRectGetMidY(r),x1=872,x0=x1-most*44-(most<2)*12,at=x0+(x1-x0)*v/most;
    text(!v?@"关":most<2?@"开":F(@"%d 倍",CH_TIMES[v]),x0-34,c+10,KAI,25,v?TEAL:fade(SEPIA,.8),R_);
    box(CGRectMake(x0,c-3,x1-x0,6),3,HEX(0x5b3a1e,.3));if(v)box(CGRectMake(x0,c-3,at-x0,6),3,on?WINE:HEX(0x9b6d2c,1));for(int k=0;k<=most;k++){const CGFloat x=x0+(x1-x0)*k/most;rule(x,c+10,x,c+18,HEX(0x5b3a1e,.5),1.3);}
    CGContextSaveGState(cx);if(!v)CGContextSetAlpha(cx,.5);boss(at,c,30);CGContextRestoreGState(cx);
}
static void cuPage(void){
    onBook();scene(@"journal");if(phone)text(@"金手指",560,146,BRUSH,46,INK,C_);else text(@"金手指",222,146,BRUSH,46,INK,L_);rule(222,166,906,166,HEX(0x6f5a34,.55),1.4);
    for(int i=0;i<CH_ALL;i++){
        const CGRect r=cuRow(i);const int on=i==cuAt;const CGFloat y=CGRectGetMidY(r)+10;spot(r,HIT_ROW,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(228,CGRectGetMaxY(r)+3,900,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);
        text(CUNAME[i],242,y,KAI,31,on?WINE:INK,L_);if(i<CH_SWITCH){cuSwitch(i,on);continue;}
        NSString *now=i==CH_CREW?F(@"船上 %d 人",cu.folk):i==CH_GOLD?F(@"现在 %@",num(cu.gold)):i==CH_HEAL?cu.hurt?F(@"%d 个人有伤病",cu.hurt):cu.glum?F(@"%d 个人心情还能更好",cu.glum):@"大家都好好的":F(@"耐久 %d / %d　水手 %d / %d",cu.hp,cu.hpMax,cu.crew,cu.cap);
        fit(now,892,y-1,KAI,22,SEPIA,R_,i==CH_FLEET?340:400);
    }
    const CGFloat x=1050,x2=1690;                          // 右页：正指着的这一样
    text(CUNAME[cuAt],x,250,BRUSH,50,INK,L_);rule(x,276,x2,276,HEX(0x6f5a34,.55),1.4);if(cuAt!=CH_LEAP||!cu.on[CH_LEAP])para(CUSAY[cuAt],x,330,x2-x,260,30,46,INK);
    else{                                                  // 拨开了就写怎么用（作者 2026-12-26 点名要的）
        text(@"已经打开了，这样用：",x,330,KAI,30,WINE,L_);para(@"出海以后打开海图，选好地方，点「瞬间移动」，船马上就到。",x,388,x2-x,140,30,46,INK);
        para(@"在海上点一处海面，底下也会有这个按钮。",x,504,x2-x,140,30,46,INK);para(@"自动航行还和原来一样。",x,574,x2-x,50,30,46,INK);}
    para(@"用过金手指的航程，存档页上会写一个「小金手」，留个记号，别的都不影响。",x,786,x2-x,110,24,36,SEPIA);
    offStage();rail(1000);CGFloat k=1868;{CGFloat x=k;KEY(@"B",@"返回",B_)if(!byTouch())KEY(@"A",cuAt<CH_SWITCH?cu.on[cuAt]?CH_MOST[cuAt]>cu.on[cuAt]?@"换一档":@"关掉":@"打开":cuAt==CH_CREW?@"翻开":@"就这么办",A_)}
    bookSays();
}
static float lpLoud(void);
static void cuCheer(void){                                  // 生效了：原作的一小段，三个往上走的和弦（作者 2026-12-26 点名要的）。海上瞬间移动到了也是这一声
    static AVAudioPlayer *a;if(!a){NSError *e=nil;a=[[AVAudioPlayer alloc]initWithContentsOfURL:[NSURL fileURLWithPath:near(@"../coasts/sailing/assets/report/done.wav")] error:&e];if(!a){NSLog(@"[金手指] 缺声音 %@",e);return;}}
    a.volume=lpLoud();a.currentTime=0;const int on=[a play];fprintf(stderr,"[金手指] 生效的一声，%s，音量 %.2f\n",on?"放了":"没放出来",a.volume);
}
#include "crew.h"
static void cuNow(void){surface();nHit=0;CGContextSaveGState(cx);cuPage();CGContextRestoreGState(cx);hand();}
static int cuPress(unsigned b){                             // 1 是翻回去
    if(!b)return 0;dirty=1;if(toast)toast=nil;if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}
    if(b&(UP|DOWN)){cuAt=(cuAt+(b&UP?CH_ALL-1:1))%CH_ALL;lb_sound(SE_MOVE);}
    if(cuAt<CH_SWITCH){const int v=cu.on[cuAt],most=CH_MOST[cuAt],to=b&A_?(v+1)%(most+1):MAX(0,MIN(most,v+(b&RIGHT?1:0)-(b&LEFT?1:0)));if(to!=v){cheat_set(cuAt,to);cheat_read(&cu);if(to>v)cuCheer();else lb_sound(SE_OK);}}
    else if(cuAt==CH_CREW){if(b&A_){lb_sound(SE_PAGE);cfRun();cheat_read(&cu);lb_pad();}}
    else if(b&A_){char s[160];const int done=cheat_do(cuAt,s,sizeof s);cheat_read(&cu);if(done)cuCheer();else lb_sound(SE_OK);say(@(s));}
    return 0;
}
void logbook_cheat(void){
    cheat_read(&cu);cuAt=0;toast=nil;nHit=0;lb_pad();dirty=1;int go=0,k=0;
    do{
        float x,y;const unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)go=cuPress(b);
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){if(hit[i].what==HIT_KEY)go=cuPress(hit[i].arg);else{cuAt=hit[i].arg;go=cuPress(A_);}break;}      // 点一行就拨、就办
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{cuNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    toast=nil;dirty=1;
}
