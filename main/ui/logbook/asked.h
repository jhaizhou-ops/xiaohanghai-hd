// 常有人问：还是那本日记。左页列问题，四类各五条；右页把点着的那一条讲清。“功能”、海上的“设置”、主菜单右上角都进得来（作者 2026-12-30）
// 只收玩家真问过的（官网“常有人问”和来信里问得最多的二十条），不写成说明书。字照 交接/文案.md；讲到怎么按，手指、键盘、手柄各写一句，页上只出眼下用的那种，键名从 app/input.m 那张表里拿
// 改了操作，这里那一条要跟着改：按哪颗钮、钮上写什么字，两边要一样
typedef struct{NSString *q,*all,*hand[3],*more;}Asked;       // all 先说的，hand 手指、手柄、键盘各一句（次序同 HAND_），more 接着说的。没有的写 nil
static NSString *akKey(int act){NSString *w=@(hand_word(act));return [w containsString:@"⟦"]?w:F(@"⟦%@⟧",w);}      // 表里“按住 ⟦B⟧”这种自己带着框
enum{AK_KINDS=4,AK_EACH=5};static NSString *const AK_KIND[AK_KINDS]={@"海上",@"打仗",@"城里",@"家和船"};
static Asked akOf(int i){
#define K(a) akKey(ACT_##a)
    switch(i){
    case 0:return (Asked){@"船怎么停",nil,{@"点一下屏幕左边的铁锚，船就停下；再点一下，接着走。\n停着的时候推舵轮，船在原地掉头。",F(@"%@ 半秒左右，船就停下；再来一回，接着走。\n停着的时候推左摇杆，船在原地掉头。",K(MOOR)),F(@"按 %@，船就停下；再按一下，接着走。\n停着的时候按 %@，船在原地掉头。",K(MOOR),K(STEER))}};
    case 1:return (Asked){@"怎么进港",nil,{@"不用贴着岸，看得见哪座城，就点哪座城，船自己开过去、自己靠港。\n自己开着船到了港外，屏幕下方会出来一张纸条，点上头的“入港”也行。",F(@"不用贴着岸。开到港外，屏幕下方会出来一张纸条，写着“入港”，按 %@ 就进城。",K(OK)),F(@"不用贴着岸，看得见哪座城，就点哪座城，船自己开过去、自己靠港。\n自己开着船到了港外，屏幕下方会出来一张纸条，写着“入港”，按 %@ 也行。",K(OK))}};
    case 2:return (Asked){@"船太慢，怎么快些",nil,{@"点右上角的“倍速”，几档转着换。",F(@"按 %@ 换倍速，几档转着换。",K(SPEED)),F(@"按 %@ 换倍速，几档转着换，点右上角的“倍速”也行。",K(SPEED))},@"自己掌舵、自动航行都管用。进出港和贴着岸走的时候，船会自己慢下来。"};
    case 3:return (Asked){@"怎么转头看，怎么拉远",nil,{@"手指在海面上左右拖，是转头看；上下拖，或者两根手指开合，是拉远拉近。",F(@"%@ 左右推，是转头看；上下推，是拉远拉近。",K(LOOK)),@"按住鼠标在海面上左右拖，是转头看；转滚轮，是拉远拉近。"},@"看完一松手，镜头会慢慢转回船后头。想让它停在你转到的地方，把右上角的望远镜换成“自由”。"};
    case 4:return (Asked){@"选了港，怎么不自动开",@"要三样齐了，船才认得路：甲板上有舰长；有测量员；两头和沿途停靠的城，都有自家的份额。差哪一样，海图右边的纸上写着。\n回自己的大本营不看份额，有舰长和测量员就行。",{@"不够的时候，点远处的海面，或者点看得见的城，船也会自己开过去，自己绕开岸。",nil,@"不够的时候，点远处的海面，或者点看得见的城，船也会自己开过去，自己绕开岸。"}};
    case 5:return (Asked){@"旗舰能不能自己打",nil,{@"能。点一条敌船，旗舰就自己追上去，侧过船身绕着她打，炮装好了自己开。想换一条打，再点那一条。\n一推舵轮，船就又归你开。",F(@"能。按 %@ 挑一条敌船，旗舰就自己追上去，侧过船身绕着她打，炮装好了自己开。再按一下，换下一条。\n一推左摇杆，船就又归你开。",K(RESUME)),@"能。按 ⟦Tab⟧ 挑一条敌船，或者直接点她，旗舰就自己追上去，侧过船身绕着她打，炮装好了自己开。再按一下，换下一条。\n一按方向键，船就又归你开。"}};
    case 6:return (Asked){@"怎么贴上去打白刃战",@"随行的船：开打以前，或者暂停的时候，挑中她，打法选“直冲接舷”，她就自己冲过去。",{nil,nil,nil},@"旗舰：自己掌着舵靠过去，两条船挨上了，水手就跳帮。跳帮靠的是人多，水手少的船别去。"};
    case 7:return (Asked){@"怎么指挥随行的船",@"开打以前会停一停，这时给每条船各定一个打法、先打谁。下一仗开打前，还是上回定的那样。",{@"打到一半想改，点右上角的“暂停”，点自己的一条船，再点敌船或者海面。",F(@"打到一半想改，按 %@ 暂停，十字键左右挑自己的船，上下挑敌船。",K(PAUSE)),F(@"打到一半想改，按 %@ 暂停，⟦← →⟧ 挑自己的船，再点敌船或者海面。",K(PAUSE))}};
    case 8:return (Asked){@"单挑什么时候挡",@"轮到对手出刀，他举起刀，会有一个铜环往他的刀上合拢。",{@"铜环合拢以前，点中他的刀，就挡住了。",F(@"铜环合拢以前按 %@，就挡住了。",K(OK)),F(@"铜环合拢以前，点中他的刀，或者按 %@，就挡住了。",K(OK))},@"早一点晚一点都一样，不用等到最后。对手放奥义的那一下挡不住。"};
    case 9:return (Asked){@"俘来的船去哪儿了",@"只有赫德拉姆和佐伯会把俘来的船拖回家，另外五位主角拿的是钱和船上的货。",{nil,nil,nil},@"拖着的船跟在船队最后头，进一座有造船厂的城，就停进那里的船坞。到船厂的“停坞”里找，能编进船队，也能卖掉。\n拖着船的时候别再打仗，半路逃走，或者旗舰沉了，拖着的船就丢了。"};
    case 10:return (Asked){@"流行的货，怎么赚钱",@"城牌上写着这座城正流行什么、价钱涨了几成、大概还有多少天。带上这种货来卖，最多能卖到两倍的价。",{nil,nil,nil},@"刚流行的时候还没涨价，过些日子才涨，涨到顶再慢慢落回去。一回卖得越多，散得越快，分几回卖更划算。"};
    case 11:return (Asked){@"委托办完了，去哪儿领钱",@"回托你的那座城，进行会，报酬就结给你。",{nil,nil,nil},@"委托纸底下“委托城市”那一行，写着是哪座城。东西送到了只算办妥，钱不在送货的地方领。\n别点“中断委托”，那是不办了，要赔违约金。"};
    case 12:return (Asked){@"推荐信、介绍信，哪儿来",@"是交易所的掌柜写的。找一座自家份额到八成的城，在那儿的交易所一回卖出当地流行的货：十六舱以上，他写推荐信；十到十五舱，他写介绍信。",{nil,nil,nil},@"分几回卖不算。信到了手，回托你的那座城，进行会交差。"};
    case 13:return (Asked){@"怎么换一条船当旗舰",@"进码头，选“船坞”，再选“变更队列”，把那条船挪到头一个，再点“就这样”。",{nil,nil,nil},@"那条船停在这座港里，还没编进来的，先在“船坞”里选“交换船舶”，把她编进船队。船队最多五条，满了就先留一条在港里。"};
    case 14:return (Asked){@"打过的城，不让我进店",@"等多久都不会自己消气，要给那座城出钱。进它的王宫或者总督府，选“军事投资”，没签合约也能投。",{nil,nil,nil},@"投了也要看运气，一回投满二十袋，大约有两成机会消气；没成，就再投一回。"};
    case 15:return (Asked){@"大本营在哪儿，怎么盖",@"能安家的有六处：海南、塔希提、鳕角、孟特维的亚、卡里比布、纳尔维克。船靠近了，水手会问停不停，答“停”，就能买下来。一位主角只能买一处，买了不能换。",{nil,nil,nil},@"进了自己家，点“动工”就往上盖，不耗游戏里的日子。五级依次要 20 万、60 万、200 万、600 万、1,500 万。办婚礼，要盖到第四级。"};
    case 16:return (Asked){@"怎么自己捏一条船",@"进造船厂，场地上有一张摆着小船模的台子，点“捏船”。先挑一条起手的，再慢慢改长短、桅杆、帆、船头、颜色。",{nil,nil,nil},@"换的只是样子，耐久、火炮、货舱照原来那条船，不花钱，随时能换回原来的样子。换回去以前先点“晒船图”留一张，不留，捏的这条就没了。\n点“晒船图”出一张图，发给朋友，他在“捏船”里点“换一条”，再点“收图纸”，就能接着捏。要发原图，底下的二维码别裁掉。"};
    case 17:return (Asked){@"怎么画自己的纹章",@"进造船厂，场地上有一副画架，点“画纹章”，直接在布上画，画好了点“满意了就这个”。",{nil,nil,nil},@"一枚纹章，全船队的帆和旗一起换。帆布和旗布是分开的：点大帆，换的是帆；点桅杆顶上的小旗，换的是旗。"};
    case 18:return (Asked){@"存档在哪儿，怎么换机器",@"平时游戏自己存着，也自己备份，在主菜单的“载入存档”里，自动存的排在最上面。",{nil,nil,nil},TARGET_OS_IPHONE?@"换手机：进城点“功能”，翻开“日志”，选“备份存档”，把文件发给自己；到新手机上，在同一页选“恢复存档”。\n删掉游戏，存档也会跟着没，删以前先备份。更新游戏，盖着装就行，存档都在。":@"换电脑：进城点“功能”，翻开“日志”，选“备份存档”，把文件拷走；到新电脑上，在同一页选“恢复存档”。\n更新游戏，盖着装就行，存档都在。"};
    default:return (Asked){@"宝物带上了，怎么没用",@"主角和各条船的舰长，带什么都管用。旗舰上别的海员，宝物写着哪个岗位，人就要派在那个岗位上才算。",{nil,nil,nil},@"没派对的，底下写着“任某某时生效”，到甲板上换个岗位就好。武器和防具，谁带都算。"};
    }
#undef K
}
// 折行：键帽整枚算一个字，不从当中折；标点不落在行首。没有键名的走 para
static CGFloat akPara(NSString *s,CGFloat x,CGFloat y,CGFloat w,CGFloat size,CGFloat lead){
    if(!key_in(s))return para(s,x,y,w,1000,size,lead,INK)-size;
    CGFloat at=y+size;NSMutableString *now=[NSMutableString new];for(NSUInteger i=0;i<s.length;){NSRange r=[s characterAtIndex:i]==u'⟦'?NSMakeRange(i,[s rangeOfString:@"⟧" options:0 range:NSMakeRange(i,s.length-i)].location+1-i):NSMakeRange(i,1);NSString *one=[s substringWithRange:r];i+=r.length;
        if(widthOf([now stringByAppendingString:one],KAI,size)>w&&![@"，。；：、！？”）" containsString:one]){text(now,x,at,KAI,size,INK,L_);at+=lead;[now setString:[one isEqualToString:@" "]?@"":one];}else [now appendString:one];}
    text(now,x,at,KAI,size,INK,L_);return at+lead-size;
}
static int akKind,akAt;static CGFloat akLow;                 // 眼下哪一类、第几条；右页字写到哪儿，走查量压没压线
static CGRect akTab(int k){return CGRectMake(214+k*177,phone?178:180,169,phone?92:64);}
static CGRect akRow(int i){const CGFloat h=phone?99:84,y=phone?284:262;return CGRectMake(214,y+i*(h+(phone?10:14)),700,h);}
static void akPage(void){
    onBook();scene(@"journal");text(@"常有人问",phone?560:222,146,BRUSH,46,INK,phone?C_:L_);rule(222,166,906,166,HEX(0x6f5a34,.55),1.4);
    for(int k=0;k<AK_KINDS;k++){const CGRect r=akTab(k);const int on=k==akKind;spot(r,HIT_TAB,k);if(on)hrGroove(CGRectInset(r,2,6),1);text(AK_KIND[k],CGRectGetMidX(r),CGRectGetMidY(r)+11,BRUSH,phone?34:32,on?WINE:HEX(0x5b3a1e,1),C_);}
    for(int i=0;i<AK_EACH;i++){const CGRect r=akRow(i);const int on=i==akAt;spot(r,HIT_ROW,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(228,CGRectGetMaxY(r)+4,900,CGRectGetMaxY(r)+4,HEX(0x8a6030,.25),1);fit(akOf(akKind*AK_EACH+i).q,242,CGRectGetMidY(r)+11,KAI,phone?34:32,on?WINE:INK,L_,656);}
    const Asked a=akOf(akKind*AK_EACH+akAt);{const CGFloat x=1008,x2=1712,size=phone?37:32,lead=phone?56:50;fit(a.q,x,phone?166:232,BRUSH,phone?46:50,INK,L_,x2-x);CGFloat y=phone?188:256;rule(x,y,x2,y,HEX(0x8a6030,.35),1);y+=phone?18:26;
    NSString *said[3]={a.all,a.hand[hand_now()],a.more};for(int k=0;k<3;k++)for(NSString *s in [said[k] componentsSeparatedByString:@"\n"])if(s.length)y=akPara(s,x,y,x2-x,legible(size),lead)+(phone?14:16);akLow=y;text(@"这儿没有的，官网上的“常有人问”更全。",x,phone?884:896,KAI,phone?26:23,SEPIA,L_);}
    offStage();rail(1000);CGFloat x=1868;KEY(@"B",@"返回",B_)if(!byTouch()){PILL(@"R",@"后一类",TR)PILL(@"L",@"前一类",TL)}
}
static void akNow(void){surface();nHit=0;CGContextSaveGState(cx);akPage();CGContextRestoreGState(cx);hand();if(getenv("HIT_LOG"))fprintf(stderr,"ASKED %d %d 写到 %.0f\n",akKind,akAt,akLow);}
static int akPress(unsigned b){                             // 1 是合上
    if(!b)return 0;if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}const int d=b&UP?-1:b&DOWN?1:0,t=b&(TL|LEFT)?-1:b&(TR|RIGHT)?1:0;
    if(d)akAt=(akAt+d+AK_EACH)%AK_EACH;if(t)akKind=(akKind+t+AK_KINDS)%AK_KINDS,akAt=0;if(d||t)dirty=1,lb_sound(t?SE_PAGE:SE_MOVE);return 0;
}
void logbook_asked(void){
    under=NULL;toast=nil;nHit=0;lb_pad();dirty=1;int go=0,k=0,was=hand_turns();
    do{
        float x,y;const unsigned b=lb_pad();if(was!=hand_turns())was=hand_turns(),dirty=1;      // 放下手柄拿起鼠标，讲法跟着换
        @autoreleasepool{
            if(k&&b)go=akPress(b);
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){const int w=hit[i].what,a=hit[i].arg;if(w==HIT_KEY)go=akPress(a);else if(w==HIT_TAB&&a!=akKind)akKind=a,akAt=0,dirty=1,lb_sound(SE_PAGE);else if(w==HIT_ROW&&a!=akAt)akAt=a,dirty=1,lb_sound(SE_MOVE);break;}
            if(dirty&&!go){dirty=0;painted(!k,^{akNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    toast=nil;dirty=1;
}
