// 酒馆：站在酒台外面。掌柜和女招待在台子后头，水手坐满大堂；右边一张纸写能办的事和听到的话。
// 请全场喝过酒，大堂就换成满屋举杯；跟女招待说话时凑到她跟前，斟酒、交心、收礼各是一幅画。底图在 art/tavern/（出图见 界面/场景/酒馆.py、对饮.py）。
enum{TV_ROOM,TV_GOAL,TV_LIST};
static LBTavern *tv;static LBMenu *tm;static int tvView,tvRow,tvTop;static NSString *tvNow,*tvWas,*tvNote;static uint64_t tvCame;
static NSString *tvBack(void){return tv->pose&&tv->her>=0?F(@"h%d_%d",tv->her,tv->pose):F(@"%d%@",tv->room,tv->treated?@"b":@"a");}
static int tvActs(int *o){int n=0;if(tv->shown[TV_LOVE])o[n++]=TV_LOVE;for(int i=0;i<TV_ACTS;i++)if(i!=TV_LOVE&&tv->shown[i])o[n++]=i;return n;}
static NSString *tvYes(void){return tv->asking==2?@"再来一杯":tv->asking==3?@"送给她":@"就这样";}
static int tvAct(void){int o[TV_ACTS],n=tvActs(o);return o[MIN(tvRow,n-1)];}
static void tvPoint(int k){int o[TV_ACTS],n=tvActs(o);for(int i=0;i<n;i++)if(o[i]==k)tvRow=i;}
static NSString *tvWord(int k){if(k==TV_LOVE)return U(tv->love);if(k==TV_CASINO)return F(@"去赌桌：%@",U(tv->game));return k==TV_DRINK?@"喝一杯":k==TV_HER?F(@"请%@喝一杯",zh(tv->herName)):k==TV_TREAT?@"请全场喝酒":k==TV_CREW?@"募集水手":@"拟定计划";}
static NSString *tvAside(int k){
    if(!tv->on[k])return U(tv->why[k]);if(k==TV_LOVE)return U(tv->loveAside);if(k==TV_CASINO)return U(tv->gameAside);if(k==TV_DRINK)return @"听掌柜说说近来的事";if(k==TV_HER)return @"边喝边聊，兴许能听到宝物的消息";
    if(k==TV_TREAT)return tv->treated?@"今天已经请过一回":@"能多听些消息，也好招人";if(k==TV_CREW)return tv->crew<tv->need?F(@"还差 %d 人才能开船",tv->need-tv->crew):F(@"船上 %d 人，还能上 %d 人",tv->crew,tv->cap-tv->crew);return F(@"%@出主意",zh(tv->mateName));
}
// ---------- 场面 ----------
static int tvOf(void){return tv->asking?tv->act:tvView==TV_GOAL?TV_CREW:tvView==TV_LIST?TV_PLOT:tvAct();}     // 眼下指着哪桩事
static int tvCrowd(void){const int k=tvOf();return !tv->pose&&(k==TV_TREAT||k==TV_CREW);}
static void tvGlow(void){CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModeSoftLight);hrGlow(CGPointMake(980,620),60,430,HEX(0xffe2a0,.85),HEX(0xffe2a0,0));CGContextRestoreGState(cx);}      // 大堂亮起来
static void tvRoom(void){                                  // 台子后面的人：指着谁的事，谁就在灯下
    const int k=tvOf(),crowd=tvCrowd();
    CGContextSaveGState(cx);CGContextClipToRect(cx,across(0,801));int left=k==TV_PLOT&&tv->mate>=0?tv->mate:tv->keeper;
    if(left>=0){atBar=left==tv->keeper;person(left,!(k==TV_DRINK||k==TV_PLOT),CGRectMake(14,242,431,560),1);spot(CGRectMake(40,300,350,500),HIT_ROW,TV_DRINK);}
    if(tv->her>=0){atBar=1;person(tv->her,k!=TV_HER,CGRectMake(392,250,424,551),1);spot(CGRectMake(430,320,340,480),HIT_ROW,TV_HER);}
    atBar=0;CGContextRestoreGState(cx);{CGImageRef j=art(F(@"tavern/%dp.png",tv->room));if(j){CGFloat x=tv->her>=0?800:470,w=CGImageGetWidth(j)/1.5,h=CGImageGetHeight(j)/1.5;image(j,CGRectMake(x,874-h,w,h));}}   // 壶和杯摆在人的右手边，谁也不挡谁
    ramp(CGRectMake(0,801,tv->her>=0?800:430,16),HEX(0x1a0c04,.45),HEX(0x1a0c04,0),0);spot(CGRectMake(tv->her>=0?800:430,300,1160-(tv->her>=0?800:430),500),HIT_ROW,crowd?k:TV_TREAT);
}
static void whisper(NSString *s,CGFloat w){pinTo(EDGE_TOP|EDGE_LEFT,CGRectMake(606-w/2,120,w,50),Z,phone?40:606-w/2,phone?104:120);slip(CGRectMake(606-w/2,120,w,50),1);text(s,606,153,KAI,24,WINE,C_);unpin();}   // 为什么办不成
static void uttered(LBWord *w,CGFloat bottom,CGFloat top){  // 刚说的那句，写在台面上，压在左下角；top：不必比这更高
    NSString *s=zh(w->say),*n=zh(w->who);CGFloat most=0;for(NSString *l in [s componentsSeparatedByString:@"\n"])most=MAX(most,widthOf(l,KAI,27));const CGFloat big=phone?1:deskK(),room=phone?MIN(690,(paperLeft(PG)-canvas.left)/Z-20):MIN(900,(paperLeft(PG)-96)/big-16);CGFloat wd=MIN(room,MAX(420,most+64));      // 手机上到纸边为止
    int rows=0;for(NSString *l in [s componentsSeparatedByString:@"\n"])if(l.length)rows+=ceil(widthOf(l,KAI,27)/(wd-62));CGFloat h=(n.length?52:28)+rows*36;
    bottom=MIN(bottom,top+h*big);CGRect r=CGRectMake(96,bottom-h,wd,h);if(phone)pinTo(EDGE_BOTTOM|EDGE_LEFT,r,Z,40,12);else pinTo(EDGE_BOTTOM|EDGE_LEFT,r,big,96/big,(1080-bottom)/big);slip(r,1);if(n.length)text(n,r.origin.x+28,r.origin.y+30,KAI,20,WINE,L_);para(s,r.origin.x+28,r.origin.y+(n.length?33:10),wd-56,h-34,27,36,INK);unpin();
}
static void tvSay(void){if(tv->from<tv->nSaid&&!tv->said[tv->nSaid-1].ask){uttered(&tv->said[tv->nSaid-1],1056,tv->pose?1056:896);}}   // 问话写在纸上，答过就不再挂着
// ---------- 纸 ----------
static void tvCrew(CGFloat y){                             // 船队的人手
    CGFloat x=PA,x2=PB,w=x2-x-66-130;int low=tv->crew<tv->need;text(@"水手",x,y+14,KAI,22,INK,L_);meter(x+66,y,w,12,tv->cap?MIN(1,(CGFloat)tv->crew/tv->cap):0,0,low?WINE:HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));
    if(tv->cap){CGFloat q=x+66+w*tv->need/tv->cap;rule(q,y-6,q,y+18,WINE,2.5);}text(F(@"%d / %d",tv->crew,tv->cap),x2,y+16,NUM,25,low?WINE:INK,R_);
}
static CGFloat tvWrite(LBWord *q,CGFloat y,int now,int draw){   // 一句话写在纸上，返回占多高；draw 为 0 只量不写
    CGFloat x=PA,X=x,Y=y+23;NSString *n=zh(q->who),*s=[zh(q->say) stringByReplacingOccurrencesOfString:@"\n" withString:@""];
    if(n.length){if(draw)text(n,x,Y,KAI,21,now?WINE:fade(SEPIA,.8),L_);X+=widthOf(F(@"%@　",n),KAI,21);}
    for(NSUInteger i=0;i<s.length;){NSRange r=[s rangeOfComposedCharacterSequenceAtIndex:i];NSString *c=[s substringWithRange:r];CGFloat v=widthOf(c,KAI,21);if(X+v>PB&&![@"，。？！…、”" containsString:c]){X=x;Y+=30;}if(draw)text(c,X,Y,KAI,21,now?INK:fade(SEPIA,.9),L_);X+=v;i=NSMaxRange(r);}
    return Y-y+13;
}
static void words(LBWord *s,int n,int fresh,CGFloat y0,CGFloat y1){   // 听到的话：新的在下，写不下就从旧的让起
    int from=n;CGFloat need=0;while(from>0){CGFloat h=tvWrite(&s[from-1],0,0,0);if(need+h>y1-y0)break;need+=h;from--;}
    for(CGFloat y=y0;from<n;from++)y+=tvWrite(&s[from],y,from>=fresh,1);
}
static void tvTalk(CGFloat y0,CGFloat y1){words(tv->said,tv->nSaid,tv->from,y0,y1);}
static int payBack;                                         // 三兄弟：办完退回百分之几，付钱那几页自己先定好
static void tvPay(int64_t v,CGFloat y){CGFloat x=PA;const int64_t back=v*payBack/100;if(back)text(F(@"办完退回 %@",num(back)),x,y-46,KAI,22,LEAF,L_);payBack=0;text(@"要付",x,y,KAI,22,SEPIA,L_);CGFloat w=text(num(v),x+64,y+6,NUM,46,INK,L_);coin(x+64+w+20,y-9,12);text(@"手上",x,y+44,KAI,22,SEPIA,L_);w=text(num(lb.gold),x+64,y+45,NUM,24,INK,L_);if((int64_t)lb.gold>=v)text(F(@"→ %@",num((int64_t)lb.gold-v+back)),x+72+w,y+45,NUM,24,INK,L_);}
static void tvRowAt(CGRect r,NSString *a,NSString *b,NSString *v,int on,int ok,int warn,int i){
    if(on)hrGroove(r,1);else rule(PA,CGRectGetMaxY(r)+3,PB,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);Ink c=ok?on?WINE:INK:fade(SEPIA,.75);CGFloat y=CGRectGetMidY(r)+11,z=text(a,PA+4,y,KAI,29,c,L_),w=0;
    if(v.length){w=text(v,PB-4,y,NUM,28,c,R_);if(ok)coin(PB-w-22,y-10,11),w+=30;}CGFloat at=PA+z+22,room=PB-w-20-at;if(room>60&&b)fit(b,at,y-1,KAI,20,warn?WINE:SEPIA,L_,room);spot(r,HIT_PICK,i);
}
static int tvCosts(int k){return tv->on[k]&&tv->pay[k]>0&&k!=TV_CREW;}      // 点了就要掏钱的：先亮出价钱，按火漆才算数。募水手另有一页说清
// 纸上一张长名单：酒馆参谋的几问、会馆选哪一家都是它。还回名单底下从哪儿接着写
static int listRows=10;static CGFloat listH=68;
static CGFloat listOf(LBMenu *m,int *top,CGFloat y){
    listRows=rowsOf(68,10,m->n,&listH);*top=keep(m->at,*top,m->n,listRows);
    for(int i=*top;i<m->n&&i<=*top+listRows;i++){const int half=i==*top+listRows;if(half&&listH<=68)break;const CGRect r=CGRectMake(PA-12,y+(i-*top)*listH,PB-PA+24,listH-6);
        if(half){CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectMake(PA-20,r.origin.y,PB-PA+40,listH*.45)));CGContextSetAlpha(cx,.45);text(zh(m->item[i].text),PA+4,r.origin.y+listH*.27+11,KAI,29,INK,L_);CGContextRestoreGState(cx);}
        else tvRowAt(r,zh(m->item[i].text),nil,nil,i==m->at,m->item[i].on,0,i);}
    slider(PB+14,y,listRows*listH-8,*top,m->n,listRows);return y+MIN(m->n,listRows)*listH;
}
static void tvSheet(void){
    vellum9(PG);tvCrew(142);int o[TV_ACTS],n=tvActs(o);CGFloat y=182;const CGFloat h=rowOf(68,n,480);
    for(int i=0;i<n;i++)tvRowAt(CGRectMake(PA-12,y+i*h,PB-PA+24,h-6),tvWord(o[i]),tvAside(o[i]),o[i]==TV_LOVE||o[i]==TV_CASINO?nil:num(tv->pay[o[i]]),i==tvRow,tv->on[o[i]],o[i]==TV_CREW&&tv->on[TV_CREW]&&tv->crew<tv->need,i);
    y+=n*h+38;const int k=tvAct(),pay=tvCosts(k)&&!sealShut;head(@"听到的话",PA,y,PB);if(tv->nSaid)tvTalk(y+14,pay?790:970);
    if(pay){tvPay(tv->pay[k],866);sealRow(CGRectMake(1722,868,104,118),k==TV_HER?@"请一杯":tvWord(k),1,@"A",A_);sealFor("酒馆");}
}
static void tvGoal(void){                                  // 募到多少为止：想好了一次说完，不用每一轮都答一遍
    vellum9(PG);CGFloat x=PA,x2=PB;text(@"募集水手",x,184,BRUSH,54,INK,L_);text(tv->treated?@"刚请过酒，愿意跟船的人会多些":@"花上一天，在店里招人",x,226,KAI,23,SEPIA,L_);rule(x,250,x2,250,HEX(0x8a6030,.45),1);tvCrew(286);
    NSString *a[3]={@"募到能开船",@"把船募满",@"只募一轮"},*b[3]={tv->crew<tv->need?F(@"还差 %d 人",tv->need-tv->crew):@"人手已经够了",F(@"还能上 %d 人",tv->cap-tv->crew),@"招到几个算几个"};const CGFloat h=rowOf(68,3,240);for(int i=0;i<3;i++)tvRowAt(CGRectMake(x-12,336+i*h,x2-x+24,h-6),a[i],b[i],nil,i==tvRow,i||tv->crew<tv->need,0,i);
    entry(@"每一轮",F(@"%@ 金币，过一天",num(tv->pay[TV_CREW])),x,x2,592,INK);entry(@"手上的钱",F(@"最多够 %lld 轮",(long long)(lb.gold/tv->pay[TV_CREW])),x,x2,640,INK);entry(@"募完以后",@"接着把人分到各船",x,x2,688,INK);
    tvPay(tv->pay[TV_CREW],846);sealBy(CGRectMake(1722,868,104,118),@"招人",tvRow||tv->crew<tv->need,@"A",A_);sealFor("酒馆");
}
static void tvList(void){                                  // 参谋的几问，选项写在纸上
    vellum9(PG);CGFloat x=PA,x2=PB;text(tm->title?@(tm->title):@"怎么办",x,184,BRUSH,54,INK,L_);rule(x,214,x2,214,HEX(0x8a6030,.45),1);const CGFloat y=listOf(tm,&tvTop,240)+40;
    if(y<760&&tv->nSaid){head(@"听到的话",x,y,x2);tvTalk(y+14,970);}
}
static void tvAsk(void){
    vellum9(PG);LBWord *w=&tv->said[tv->nSaid-1];CGFloat x=PA,y=470;text(*w->who?zh(w->who):@"要这样办吗",x,184,BRUSH,50,INK,L_);rule(x,214,PB,214,HEX(0x8a6030,.45),1);para(zh(w->say),x,238,PB-x,190,31,48,INK);
    if(tv->asking==3){                                     // 她看中了你手上的东西：把东西摆出来
        CGImageRef m=art(F(@"item/%03d.jpg",tv->gift));CGFloat h=320,v=m?h*CGImageGetWidth(m)/CGImageGetHeight(m):h;CGRect r=CGRectMake(CGRectGetMidX(PG)-v/2,326,v,h);
        CGContextSaveGState(cx);lift(6,22,.45);slip(CGRectInset(r,-10,-10),0);CGContextRestoreGState(cx);image(m,r);text(zh(tv->giftName),CGRectGetMidX(PG),706,BRUSH,36,INK,C_);y=760;}
    head(@"听到的话",x,y,PB);tvTalk(y+14,tv->asking==2?740:840);if(tv->asking==2)tvPay(tv->cup,846);{const CGRect q=CGRectMake(1722,868,104,118);sealBy(q,tvYes(),1,@"A",A_);otherWay(q,tv->asking==2?@"不喝了":tv->asking==3?@"自己留着":@"算了");}
}
static void tavernNow(void){
    NSString *b=tvBack();if(![b isEqual:tvNow]){tvWas=tvNow;tvNow=b;tvCame=0;}double t=tvWas&&!tvCame?0:tvWas?MIN(1,(mach_absolute_time()-tvCame)/24e6/.45):1;t=t*t*(3-2*t);
    onStage(450,paperLeft(PG));const int lit=tvCrowd();
    crossed(tvWas,tvNow,t,&tvCame,lit?@" 亮":@"",^(NSString *n){spread(once(F(@"tavern/%@.jpg",n)));if(lit)tvGlow();});if(t<1)dirty=1;else tvWas=nil;
    if(!tv->pose)tvRoom();offStage();titled(F(@"%@酒馆",zh(tv->town)));rail(960);footPurse();tvSay();
    onPaper(PG);if(tv->asking)tvAsk();else if(tvView==TV_LIST)tvList();else if(tvView==TV_GOAL)tvGoal();else tvSheet();offPaper();
    // 确定都在纸上（一点就进的行、火漆），底下只留返回；触屏时返回自己去左上角
    CGFloat x=1868;if(tv->asking){if(byTouch())backLeaf(B_);return;}
    if(tvView==TV_LIST){KEY(@"B",@"不谈了",B_)if(!byTouch())KEY(@"A",@"选定",A_)return;}
    KEY(@"B",tvView==TV_GOAL?@"再想想":tv->pose?@"回到台边":@"离开",B_)if(!byTouch()&&tvView!=TV_GOAL&&tv->on[tvAct()]&&!tvCosts(tvAct()))KEY(@"A",tvWord(tvAct()),A_)
    if(tvNote){CGFloat w=widthOf(tvNote,KAI,24)+48;whisper(tvNote,w);}
}
// ---------- 操作 ----------
static unsigned tvPress(unsigned b){                       // 返回值减一是 TV_*（选单里是第几项）
    dirty=1;tvNote=nil;if(tv->asking){if(b&B_){lb_sound(SE_BACK);return TV_NO+1;}if(b&A_){lb_sound(SE_OK);return TV_YES+1;}return 0;}
    if(tvView==TV_LIST){int d=b&UP?-1:b&DOWN?1:0;if(d){for(int k=0;k<tm->n;k++){tm->at=(tm->at+d+tm->n)%tm->n;if(tm->item[tm->at].on)break;}lb_sound(SE_MOVE);}if(b&B_){lb_sound(SE_BACK);return 1000;}if(b&A_&&tm->item[tm->at].on){lb_sound(SE_OK);return tm->at+1;}return 0;}
    if(tvView==TV_GOAL){if(b&B_){tvView=TV_ROOM;tvPoint(TV_CREW);lb_sound(SE_BACK);return 0;}if(b&(UP|DOWN)){do tvRow=(tvRow+(b&UP?2:1))%3;while(!tvRow&&tv->crew>=tv->need);lb_sound(SE_MOVE);}if(b&A_){tv->goal=tvRow==0?TG_NEED:tvRow==1?TG_FULL:TG_ONCE;lb_sound(SE_OK);return TV_CREW+1;}return 0;}
    if(b&B_){lb_sound(SE_BACK);if(tv->pose){tv->pose=0;tv->from=tv->nSaid;return 0;}return TV_LEAVE+1;}
    int o[TV_ACTS],n=tvActs(o),d=b&(UP|LEFT)?n-1:b&(DOWN|RIGHT)?1:0;if(d){tvRow=(tvRow+d)%n;sealShut=0;lb_sound(SE_MOVE);}
    if(b&A_){int k=tvAct();if(tvCosts(k)){if(sealShut){sealShut=0;lb_sound(SE_MOVE);return 0;}sealShut=1;}      // 盖过一次就收起来，再来得重新点这一行
        if(!tv->on[k]){tvNote=U(tv->why[k]);toastAt=mach_absolute_time();lb_sound(SE_BACK);return 0;}lb_sound(SE_OK);if(k==TV_CREW){tvView=TV_GOAL;tvRow=tv->crew<tv->need?0:1;return 0;}return k+1;}return 0;
}
static unsigned tvTapped(int w,int a){
    dirty=1;if(w==HIT_KEY)return tvPress(a);
    if(w==HIT_ROW){if(!tv->shown[a]||tvView)return 0;tvPoint(a);tvNote=nil;sealShut=0;if(!tvCosts(a))return tvPress(A_);sealArm("酒馆");lb_sound(SE_MOVE);return 0;}   // 点人、点行：不花钱的一点就办；要花钱的只亮出价钱和印章，盖了才付
    if(w!=HIT_PICK)return 0;
    if(tvView==TV_LIST){if(!tm->item[a].on)return 0;tm->at=a;return tvPress(A_);}
    if(tvView==TV_GOAL){if(!a&&tv->crew>=tv->need)return 0;tvRow=a;sealArm("酒馆");lb_sound(SE_MOVE);return 0;}
    int o[TV_ACTS],n=tvActs(o);return a<n?tvTapped(HIT_ROW,o[a]):0;
}
static int tvLoop(void){
    unsigned go=0;int k=0;nHit=0;dirty=1;lb_pad();
    do{
        lb_gesture(1,(int)(listH*Z));float x,y;unsigned b=lb_pad();const int roll=lb_rolled();
        if(roll&&tvView==TV_LIST){slide(roll,&tm->at,&tvTop,tm->n,listRows);dirty=1;}      // 手指滚的是纸，选中的那行留在看得见的地方
        @autoreleasepool{
            if(k&&b)go=tvPress(b);if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){go=tvTapped(hit[i].what,hit[i].arg);break;}
            if(tvNote&&(mach_absolute_time()-toastAt)/24e6>2.6){tvNote=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);tavernNow();CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    lb_gesture(0,0);const int r=go?(int)go-1:tv->asking?TV_NO:TV_LEAVE;if(r==TV_LEAVE)soonDrop();return r;
}
int logbook_tavern(LBTavern *t){
    tv=t;tvView=TV_ROOM;tvNote=nil;if(t->fresh){tvNow=tvWas=nil;tvRow=0;sealShut=0;if(t->crew<t->need)tvPoint(TV_CREW);if(t->shown[TV_LOVE]==2)tvPoint(TV_LOVE);if(t->her>=0)dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{for(int i=1;i<4;i++)soon(F(@"tavern/h%d_%d.jpg",t->her,i),0);}});}
    else if(!t->asking&&t->act>=0)tvPoint(t->act);return tvLoop();
}
int logbook_tavern_pick(LBTavern *t,LBMenu *m){tv=t;tm=m;tvView=TV_LIST;tvTop=0;tvNote=nil;int r=tvLoop();if(r>=0&&r<m->n)return m->item[r].id;return m->cancel;}
