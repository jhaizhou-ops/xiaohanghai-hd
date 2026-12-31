// 七家赌场共用的一份：坐下、说话、押注、桌上的钱、输赢结账、终极一赌、宝物那一屏、交朋友、请回家，和画在纸条上的字。
// 每家只写一份 City：赌法怎么走、说什么话、场景在哪。时间全用 clock_（秒），录片时按固定步长走，和现玩一样。
#include <CoreText/CoreText.h>
#include <pthread.h>
#include "book.h"
#include "../../app/input.h"
#include "../../app/keycap.h"
#define F_(...) [NSString stringWithFormat:__VA_ARGS__]
enum{IDLE_A,IDLE_B,WIN,LOSE,OFFER,STOW,LEAVE,TALK_A,TALK_B,CAUGHT,DOUBT,OWN};      // 每家都有的片段，次序固定；OWN 起是各家自己的
#define SHARED(wide) {"idleA",90},{"idleB",90},{"win",56},{"lose",56},{"offer",90,wide},{"stow",73,wide},{"leave",56,wide},{"talkA",90},{"talkB",90}
enum{P_TALK,P_BET,P_PAY,P_GEM,P_AGAIN,P_RULE,P_TRY,P_OWN};             // P_OWN 起是各家自己的阶段
enum{K_NONE,K_LEAVE,K_BET,K_INVITE=8,K_HAND,K_STAY,K_RULE,K_OWN=16};     // 点中了什么；K_BET 起四档；K_HAND 按住对手的手
enum{N_RATTLE,N_DICE,N_THUMP,N_TABLE,N_COIN,N_SLIDE,N_CLICK,N_CLOTH,N_CARD,N_FLIP,N_SHUFFLE,N_KNOCK,N_CUP,N_BOWL,N_LIFT,N_GLIDE,N_ROLL,N_FOUND,N_EMPTY,N_SEED,N_SCOOP,N_FLICK,N_SKATE,N_CLINK,N_CHIRP,N_CHIRP1,N_CHIRP2,N_SCUFFLE,N_CLAP,N_GOOD,N_BAD,N_GEM,NOISES};     // N_CHIRP 起三声虫叫：哑、亮、沉
static const struct{const char *name;int n;}NOISE[NOISES]={{"rattle",5},{"dice",2},{"thump",2},{"table",1},{"coin",3},{"slide",3},{"click",3},{"cloth",3},{"card",6},{"flip",3},{"shuffle",1},{"knock",2},{"cup",2},{"bowl",3},{"lift",2},{"glide",3},{"roll",1},{"found",1},{"empty",1},{"seed",5},{"scoop",2},{"flick",2},{"skate",3},{"clink",3},{"chirp0",2},{"chirp1",2},{"chirp2",2},{"scuffle",3},{"clap",1},{"good",2},{"bad",1},{"gem",1}};      // 每种几条，轮着放；从 界面/赌场/音效.py 出
typedef struct{
    int slot;Scene scene;const Take *take;void (*deal)(void),(*press)(int),(*step)(double,float),(*draw)(CGFloat),(*clear)(void),(*robot)(double),(*finger)(int,float,float,double);int (*key)(unsigned);   // key(刚按下的键) 自己用掉了返回 1，不用的留空； finger(0 按下 1 拖 2 抬起, 屏上的点, 时刻)，不用的留空； step(此刻, 步长)，这一阶段过了几秒问 held()；clear 把桌上自己的东西收走
    const char *name,*rule[6],*greet,*trial[2],*bye[3],*again[3],*once,*poor,*broke[7],*regain[3],*quit[7],*friend_[3],*guest[3],*homeless[3],*coming[4],*slipped,*wronged,*early[2],*toast[2],*last,*gem,*gemWon,*about[5],*ruleKeys[6];   // ruleKeys 键盘、手柄玩法不一样的那几条，别的留空。各种话；%@ 是大本营的名字。name、rule 赌法叫什么、怎么玩，头一回坐下给看；trial 看完规矩他招呼你试打一把、试完了招呼你押钱；bye 两局之间离桌他说的：你赢着走、你输着走、戒了赌以后
}City;
static const City *at_;static Gambler *him;
#define book (*casino_book())                               // 账本只有一份，跟着存档走（book.c）
static int month_=1;      // him 对面这一位；month_ 游戏里第几个月。大本营叫什么、请过谁，问 main/play/homeport/guests.h 的 home_name()、home_guest()、home_invite()，号码就是赌徒次序
static const int64_t BETS[4]={10000,20000,50000,100000};
static double robotAt;static int robotSeen;                 // 录片用的假人：下回什么时候动手
static uint64_t luck_;static double rnd(void){uint64_t z=(luck_+=0x9e3779b97f4a7c15ull);z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;return ((z^z>>31)>>11)*0x1p-53;}
static int64_t sat_,gold=1500000,stake_,bonus_;      // bonus_ 赢的比押的多出来那部分（折角牌翻倍）；banked_ 赢面已经到手、等着收，这时离桌照给
static double clock_,since,until_;
static int phase,betAt=2,hisTake,caught_,wrong,won_,final_,free_,quit_,asking_,banked_,trial_,taught_,paid_,sat0_,dirty_=1,mood_,settled_;
static NSString *hisWord,*myWord,*note;static float hisSize=46;static NSArray<NSString*> *lines;static int lineAt,after;
static struct{CGRect r;int what;CGPoint cap;}hit[24];static int nHit;
typedef struct{double t;int kind,take;float loud;}Noise;static Noise noise[4096];static int nNoise,stung_;static void (*heard)(int kind,int take,float loud);      // stung_ 这一把揭晓时已经响过结果，算账就不再响一遍
static void ring(int k,float loud){static int turn[NOISES];const int v=turn[k]++%NOISE[k].n;if(k==N_FOUND||k==N_EMPTY)stung_=1;if(nNoise<4096)noise[nNoise++]=(Noise){clock_,k,v,loud};if(heard)heard(k,v,loud);}
static void act(int k,float rate){hisTake=k;play(at_->take+k,clock_,rate);}
static void idle(void){act(rnd()<.5?IDLE_A:IDLE_B,1);}
static int acted(float early){return clock_-now->at>reelLong(now)-early;}      // 这一段放完了没有
static float held(void){return clock_-since;}      // 这一阶段过了几秒。要现算：同一步里刚换过阶段，先算好的那个是上一阶段的（曾经牌没翻开就先报了输赢）
static int pick;      // 键盘、手柄眼下选中的那样。换阶段就重选；正问着离不离桌的时候不动，桌上别人还接着打，一动就把刚挪过去的“离桌”弹回来了
static void go(int p){if(p==P_PAY)asking_=0;if(!asking_)pick=0;phase=p;since=clock_;dirty_=1;}
static NSString *CN(int n){static NSString *const s[]={@"零",@"一",@"两",@"三",@"四",@"五",@"六",@"七",@"八",@"九",@"十"};return s[n];}
static NSString *cash(int64_t v){return v%10000?F_(@"%lld",(long long)v):v?F_(@"%lld 万",(long long)v/10000):@"零";}
static NSArray *say_(const char *const *s,int n){NSMutableArray *a=[NSMutableArray new];for(int i=0;i<n&&s[i];i++)[a addObject:[@(s[i]) stringByReplacingOccurrencesOfString:@"%@" withString:home_name()?@(home_name()):@"你家"]];return a;}
#define SAY(x) say_(at_->x,sizeof at_->x/sizeof*at_->x)
// ---------- 桌上的钱：一枚一万 ----------
enum{ST_HIS,ST_MINE=3,ST_BET_HIS=6,ST_BET_MINE};           // 对手的三摞、我的三摞、押上的两摞（一摞最多二十枚）
static float safe=100,brim=100;static int tight(void){return cW<2100;}static int square(void){return cW<cH*1.5f;}static float panel(void){return tight()?770:930;}   // 右下那片纸条多宽；窄屏收紧一点
static float left(float x){return fmaxf(x,cX+150);}
static float lay(int w,int i){                             // 钱堆在底图哪里：w 0 对手 1 我；i 0 横 1 竖 2 两摞隔多远 3 押上的横 4 押上的竖。桌沿高低各城不同，按桌面深浅算
    static const float x[2][5]={{745,.245f,72,1050,.395f},{330,.77f,96,1035,.705f}};if(i>2&&sc.bet[w*2])return sc.bet[w*2+i-3];if(i==1||i==4)return sc.edge+(PH-sc.edge)*x[w][i];return x[w][i];
}
static void piles(void){                                   // 照账摆好，不带动作。钱多的时候只摆得下这些，数目看字
    for(int w=0;w<2;w++){int n=(int)((w?gold:him->purse)/10000);for(int i=0;i<3;i++){const int k=w&&i==2&&square()?0:n>(w?8:12)?(w?8:12):n;n-=k;const float x=left(lay(w,0))+lay(w,2)*i,y=lay(w,1)-(i%2)*7;stack[w*3+i]=(Stack){x,y,x,y,0,0,k};}}
    if(free_)for(int i=0;i<STACKS;i++)stack[i].n=0;
}
static void push(int s,float x,float y,float tx,float ty,int n,float wait){stack[s]=(Stack){x,y,tx,ty,clock_+wait,.45f,n};}
static void ante(int64_t v){if(trial_){stake_+=v;return;}paid_=1;                              // 两边各押上 v
    gold-=v;him->purse-=v;stake_+=v;piles();for(int w=0;w<2;w++){const int s=ST_BET_HIS+w;push(s,left(lay(w,0)),lay(w,1),fmaxf(lay(w,3),left(0)+(square()?285:w?385:400)),lay(w,4),(int)(stake_/10000),w?0:.12f);}ring(N_SLIDE,.8f);ring(N_COIN,.6f);
}
// ---------- 说话 ----------
static void say(NSString *s,float size){hisWord=s;hisSize=size;dirty_=1;}
static void talk(NSArray *l,int next,int clip){lines=l;lineAt=0;after=next;say(l[0],38);act(clip,1);go(P_TALK);}
static float mineX(void);static void hvHis(void);static int mayGrab(void);static CGRect handAt_;static NSString *mutter;static double mutterTill;      // handAt_ 对手的手在屏上哪儿，各桌 draw 里报；mutter 他嘟囔的那句，过一会儿收回去
// ---------- 一把的开头和结尾 ----------
static void deal(void){
    mutter=nil;caught_=wrong=settled_=banked_=0;hisWord=myWord=note=nil;stake_=bonus_=0;stack[ST_BET_HIS].n=stack[ST_BET_MINE].n=0;at_->clear();
    if(trial_)stake_=BETS[betAt];else if(!free_&&!final_){const int64_t most=gambler_most(him,gold);ante(BETS[betAt]<most?BETS[betAt]:most);}at_->deal();
}
static void settle(int won,int half,NSString *why){        // won 0 我赢 1 对手赢；half 认输，只赔一半；why 给这一把的说明，可以空
    won_=won;settled_=1;const int me=!won;if(!stung_)ring(me?N_GOOD:N_BAD,.9f);stung_=0;
    if(trial_){note=wrong?@"抓错了。真赌的时候，这把就算你输":F_(@"试打：%@",won?@"你输了":half?@"弃牌":@"你赢了");if(why&&!wrong)note=F_(@"%@　%@",why,note);bonus_=0;}
    else if(free_)note=@(at_->toast[won]);
    else if(final_){note=me?@(at_->gemWon):F_(@"%@ 赢了回去",cash(GB_PURSE));gambler_last(him,&gold,me);piles();ring(N_COIN,1);}
    else{int64_t fine=0,back=half?stake_/2:0;if(caught_)fine=stake_<him->purse?stake_:him->purse;if(me){if(bonus_>him->purse)bonus_=him->purse;him->purse-=bonus_;if(fine>him->purse)fine=him->purse;gold+=stake_*2+bonus_+fine;}else{gold+=back;him->purse+=stake_*2-back;}him->purse-=fine;
        note=caught_?F_(fine<stake_?@"抓了现行，赔到光：＋%@":@"抓了现行，赔双倍：＋%@",cash(stake_+bonus_+fine)):wrong?F_(@"抓错了，这把算你输：－%@",cash(stake_)):half?F_(@"弃牌，赔一半：－%@",cash(stake_-back)):F_(me?@"＋%@":@"－%@",cash(stake_+(me?bonus_:0)));if(why&&!caught_&&!wrong&&!half)note=F_(@"%@　%@",why,note);
        for(int i=0;i<2;i++){Stack *s=stack+ST_BET_HIS+i;push(ST_BET_HIS+i,s->tx,s->ty,left(lay(me,0))+lay(me,2)*(i+1),lay(me,1),s->n,.1f*i);}ring(N_SLIDE,1);ring(N_COIN,.9f);}
    mood_=me?LOSE:WIN;go(P_PAY);
}
static void early(void){                                    // 他手上没动作，你就去按：不罚，他抬眼看你一下，嘟囔一句（内测 某位玩家：按了没反应，像坏了）。真伸手的时候按下去只有抓着和抓错两种，所以这一句不漏底
    static int turn;if(mutter&&clock_<mutterTill-.6)return;mutter=@(at_->early[turn++&1]);mutterTill=clock_+1.6;ring(N_CLOTH,.8f);if(hisTake==IDLE_A||hisTake==IDLE_B)act(TALK_A,1.3f);dirty_=1;
}
static void caught(int cheat){                             // 按住对手的手：真在使坏就赔双倍，冤枉了这把算输
    mutter=nil;if(cheat){caught_=1;say(@(at_->slipped),44);act(CAUGHT,1.2f);}else{wrong=1;say(@(at_->wronged),38);act(DOUBT,1.2f);}ring(N_TABLE,1);since=clock_;
}
static void next(void){                                    // 这一把清了账，接着是什么
    at_->clear();stack[ST_BET_HIS].n=stack[ST_BET_MINE].n=0;piles();hisWord=myWord=note=nil;
    if(trial_){trial_=0;taught_=1;stake_=0;talk(@[@(at_->trial[1])],P_BET,TALK_A);return;}
    if(him->state==GB_FRIEND&&!free_){if(phase!=P_GEM){for(int i=0;i<STACKS;i++)stack[i].n=0;cup.show=0;act(TALK_A,1);ring(N_GEM,1);go(P_GEM);return;}free_=1;final_=0;piles();talk(SAY(quit),P_BET,TALK_A);return;}
    if(final_){final_=0;talk(SAY(regain),P_BET,STOW);return;}
    if(gambler_broke(him)){final_=1;talk(SAY(broke),P_BET,OFFER);return;}
    if(!free_&&gold<10000){talk(@[@(at_->poor)],P_AGAIN,TALK_B);return;}
    idle();go(P_BET);
}
static void begin(void){                                    // 走进来坐下
    him=book.who+at_->slot;sat0_=him->month;paid_=0;const int first=!him->month,ok=gambler_sit(him,month_);quit_=final_=asking_=trial_=0;stake_=0;sat_=gold;taught_=!first;free_=him->state!=GB_BETTING;hisWord=myWord=note=nil;for(int i=0;i<STACKS;i++)stack[i].n=0;cup.show=0;for(int i=0;i<DICE;i++)die[i].show=0;for(int i=0;i<CARDS;i++)card[i].show=0;at_->clear();piles();
    if(!ok)talk(@[@(at_->once)],P_AGAIN,TALK_B);else if(free_&&home_guest(at_->slot))talk(SAY(guest),P_BET,TALK_B);else if(free_)talk(SAY(friend_),P_BET,TALK_B);else if(first)talk(@[@(at_->greet)],P_RULE,TALK_B);else talk(SAY(again),P_BET,TALK_B);
}
static void invite(void){talk(home_invite(at_->slot)?SAY(coming):SAY(homeless),P_BET,TALK_A);}      // 请到大本营坐坐
// ---------- 离桌：什么时候都能走，不许把人困在桌上 ----------
static int atStake(void){return phase>=P_OWN&&phase<100&&!free_&&!trial_&&!settled_&&!caught_&&!banked_&&(final_||stake_);}      // 钱还押在桌上，没见分晓
static void leave(void){                                   // 押着钱走，先问一句；真走，这把算输：不然看着不妙就开溜，赌局就没了输赢
    if(atStake()&&!asking_){asking_=1;dirty_=1;return;}if(atStake()){if(final_)gambler_last(him,&gold,0);else him->purse+=stake_*2;stake_=0;settled_=1;}if((caught_||banked_)&&!settled_&&!free_&&!trial_)settle(0,0,nil);asking_=0;      // 已经按住他作弊的手：赢的照给
    if(phase==P_BET||(phase==P_PAY&&settled_)){at_->clear();stack[ST_BET_HIS].n=stack[ST_BET_MINE].n=0;piles();myWord=note=nil;talk(@[@(at_->bye[free_?2:gold<sat_])],P_AGAIN,TALK_B);return;}quit_=1;      // 两局之间走，他说一句再散；急着走的再点一下
}
// ---------- 点 ----------
static void press(int k){
    if(k==K_LEAVE){leave();return;}if(k==K_STAY){asking_=0;dirty_=1;return;}
    if(phase==P_TALK){if(clock_-since>.25){if(lineAt+1<(int)lines.count){say(lines[++lineAt],38);since=clock_;}else{hisWord=nil;if(after==P_AGAIN)quit_=1;      /* 停在最后一句上：同一步里后头还要量它多长，曾经数过了头，他说再见时点一下就退出程序 */else{if(hisTake!=OFFER)idle();else act(LEAVE,1.3f);go(after);}}}return;}
    if(phase==P_RULE){if(clock_-since>.4){if(taught_){idle();go(P_BET);}else talk(@[@(at_->trial[0])],P_TRY,TALK_A);}return;}
    if(phase==P_BET){if(k==K_RULE){go(P_RULE);return;}if(k==K_INVITE)invite();else if(k>=K_BET&&k<K_BET+4){betAt=k-K_BET;deal();}return;}
    if(phase==P_GEM){if(clock_-since>1.5)next();return;}
    if(phase==P_PAY){if(clock_-since>1)next();return;}
    at_->press(k);
}
static void step(double t,float dt){
    clock_=t;if(mutter&&(t>mutterTill||!mayGrab()))mutter=nil,dirty_=1;const float s=t-since;if(final_&&!tNear)tNear=must(@"near.jpg");      // 近看宝物那一屏，押宝物的时候才读
    if(now&&acted(0)&&hisTake<OWN&&hisTake!=OFFER&&hisTake!=CAUGHT&&hisTake!=DOUBT){if(phase==P_TALK)act(hisTake==TALK_A?TALK_B:TALK_A,1);else idle();}
    if(hisTake==OFFER)gemOn=0;else if(hisTake==LEAVE)gemOn=acted(.1f);else if(hisTake==STOW||!final_)gemOn=0;else gemOn=1;      // 片段里对手自己拿着的时候不另画
    {const float to=phase==P_GEM;nearOn=to?easeS(s/.7f):fmaxf(0,nearOn-dt/.6f);nearZoom=to?1+.045f*easeS(s/7):nearZoom;}
    if(phase==P_TALK&&s>1.1f+.115f*lines[lineAt].length)press(K_NONE);
    if(phase==P_TRY){trial_=1;deal();}      // 他说完那句，试打就开了
    at_->step(t,dt);
    if(phase==P_PAY&&t-since>(final_||caught_||wrong?3.f:2.35f))next();
}
// ---------- 纸上的字 ----------
enum{PAPER=0xeadcbb,FRESH=0xf8efd9,INK=0x2c1d13,WINE=0x7d2018,SEPIA=0x6b4d31};
// 上屏线程只排版：每一笔记成一段，连同它占哪一块。落笔在后台（paint），画好了再换，中间照旧看上一张。cx 只在落笔那条线程上有
static CGContextRef cx;static NSMutableArray<dispatch_block_t> *strokes;static CGRect marks[96];static int nMark;
static struct{int who;CGRect r;CGPoint mid;}tags[12];static NSMutableArray<NSMutableArray*> *tagInk;static int nTag,tagging;      // 会弹、会挪的字条：一条单写一块，弹的时候由显卡缩放，不重写
static void tagOpen(int who,CGPoint mid){if(nTag<12){tags[nTag].who=who;tags[nTag].mid=mid;tags[nTag++].r=CGRectNull;[tagInk addObject:[NSMutableArray new]];tagging=1;}}
static void tagShut(void){tagging=0;}
static void stroke(CGRect r,dispatch_block_t s){           // 和已有的哪块挨上了就并成一块
    r=CGRectIntegral(r);if(tagging){[tagInk.lastObject addObject:s];tags[nTag-1].r=CGRectUnion(tags[nTag-1].r,r);return;}[strokes addObject:s];for(int i=0;i<nMark;i++)if(CGRectIntersectsRect(marks[i],r)){r=CGRectUnion(marks[i],r);marks[i]=marks[--nMark];i=-1;}if(nMark<96)marks[nMark++]=r;else marks[0]=CGRectUnion(marks[0],r);
}
static CGFloat span(NSString *s,CGFloat z,int brush);
static CGFloat capWide(NSString *k);static void cap(NSString *k,CGFloat x,CGFloat y,uint32_t c);
static CGFontRef kai(void){static CGFontRef f;if(!f){CGDataProviderRef p=CGDataProviderCreateWithFilename([home stringByAppendingString:@"/../../towns/navigation/fonts/LXGWWenKaiScreen.ttf"].fileSystemRepresentation);f=p?CGFontCreateWithDataProvider(p):NULL;if(p)CGDataProviderRelease(p);if(!f){NSLog(@"[RED] 赌场缺素材 %@，这处会空着",@"LXGWWenKaiScreen.ttf");f=CGFontCreateWithFontName(CFSTR("STKaiti"));}}return f;}      // 和游戏里别的纸条同一套楷体，要紧的字描粗一点
static CTFontRef face(CGFloat z){static struct{CGFloat z;CTFontRef f;}had[32];static int n;for(int i=0;i<32&&had[i].f;i++)if(had[i].z==z)return had[i].f;const int i=n++%32;if(had[i].f)CFRelease(had[i].f);had[i].z=z;return had[i].f=CTFontCreateWithGraphicsFont(kai(),z,NULL,NULL);}      // 一种字号造一次
static CTLineRef ink(NSString *s,CGFloat z,int brush,CGColorRef c){CTFontRef f=face(z);NSDictionary *a=@{(id)kCTStrokeWidthAttributeName:@(brush?-3.6:-1.2),(id)kCTStrokeColorAttributeName:(__bridge id)c,(id)kCTFontAttributeName:(__bridge id)f,(id)kCTForegroundColorAttributeName:(__bridge id)c};CTLineRef l=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)(key_in(s)?key_line(s,a,^CGFloat(NSString *k){return capWide(k)+8;}):[[NSAttributedString alloc] initWithString:s attributes:a]));return l;}
static CGColorRef rgb(uint32_t h,CGFloat a){return (CGColorRef)CFAutorelease(CGColorCreateSRGB((h>>16&255)/255.,(h>>8&255)/255.,(h&255)/255.,a));}
static CGFloat span(NSString *s,CGFloat z,int brush){CTLineRef l=ink(s,z,brush,rgb(0,1));const CGFloat w=CTLineGetTypographicBounds(l,NULL,NULL,NULL);CFRelease(l);return w;}
static void text(NSString *s,CGFloat x,CGFloat y,CGFloat z,uint32_t c,int align,int brush){
    id l=CFBridgingRelease(ink(s,z,brush,rgb(c,1)));const CGFloat w=CTLineGetTypographicBounds((__bridge CTLineRef)l,NULL,NULL,NULL),a=x-w*align/2.;stroke(CGRectMake(a-z*.3,y-z*1.2,w+z*.6,z*1.75),^{CGContextSaveGState(cx);CGContextTranslateCTM(cx,a,y);CGContextScaleCTM(cx,1,-1);CGContextSetTextPosition(cx,0,0);CTLineDraw((__bridge CTLineRef)l,cx);CGContextRestoreGState(cx);});
    if(key_in(s))key_each((__bridge CTLineRef)l,^(NSString *k,CGFloat o){cap(k,a+o,y-z*.35,INK);});      // 句子里的键名写在 ⟦ ⟧ 里，见 app/keycap.h
}
static void slip(CGRect r,uint32_t c,unsigned seed,CGFloat a){   // 一张手撕的纸：四边毛一点，底下有影子
    CGMutablePathRef p=CGPathCreateMutable();const int n=22;for(int e=0;e<4;e++)for(int i=0;i<n;i++){const CGFloat u=(CGFloat)i/n;seed=seed*1103515245+12345;const CGFloat j=((seed>>16&255)/255.-.5)*3.4;CGFloat x=e==0?r.origin.x+u*r.size.width:e==1?CGRectGetMaxX(r)+j:e==2?CGRectGetMaxX(r)-u*r.size.width:r.origin.x+j,y=e==0?r.origin.y+j:e==1?r.origin.y+u*r.size.height:e==2?CGRectGetMaxY(r)+j:CGRectGetMaxY(r)-u*r.size.height;if(!e&&!i)CGPathMoveToPoint(p,NULL,x,y);else CGPathAddLineToPoint(p,NULL,x,y);}
    CGPathCloseSubpath(p);id k=CFBridgingRelease(p);stroke(CGRectInset(r,-28,-32),^{CGPathRef p=(__bridge CGPathRef)k;CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeMake(2,-7),14,rgb(0x120a05,.5*a));CGContextAddPath(cx,p);CGContextSetFillColorWithColor(cx,rgb(c,a));CGContextFillPath(cx);CGContextRestoreGState(cx);
    CGContextAddPath(cx,p);CGContextSetStrokeColorWithColor(cx,rgb(0x6b4a2a,.45*a));CGContextSetLineWidth(cx,1.5);CGContextStrokePath(cx);});
}
static void spotHit(CGRect r,int k){if(nHit<24)hit[nHit++]=(typeof(hit[0])){r,k,{CGRectGetMidX(r),CGRectGetMinY(r)}};}
// ---------- 键盘和手柄 ----------
// 触屏什么都不多画。别的两种：确定键的小签停在选中的那样上，方向键挪它；返回键离桌，正问着就是接着玩；主操作按住对手的手，次操作看怎么玩。键叫什么都问 app/input.h
static int lead,grab;static unsigned keysHeld;               // lead 没挑过时先选中哪样；grab 主操作键管什么；keysHeld 眼下按着的
static int keyed(void){return hand_now()!=HAND_TOUCH;}
static int mayGrab(void){return phase>=P_OWN&&phase<100&&grab==K_HAND&&!asking_&&!altView&&!settled_&&!caught_&&!wrong;}      // 眼下该不该理会“按住对方的手”：顶上那张纸条写着的时候都算
static NSString *keyWord(int act){return @(hand_word(act));}
static CGFloat capWide(NSString *k){return MAX(46,span(k,30,1)+22);}
static void cap(NSString *k,CGFloat x,CGFloat y,uint32_t c){if(!keyed()||!k.length)return;const CGFloat W=capWide(k);slip(CGRectMake(x-W/2,y-23,W,46),c,(unsigned)k.hash,1);text(k,x,y+10.5,30,FRESH,1,1);}      // 一枚键：深色小签，字是浅的，压在哪种纸上都看得见
static int hasHit(int k){for(int i=0;i<nHit;i++)if(hit[i].what==k)return 1;return 0;}
static int canPick(int k){return asking_?k==K_LEAVE||k==K_STAY:k!=K_LEAVE&&k!=K_STAY&&k!=K_RULE&&k!=K_HAND;}      // 有自己那个键的不用选
static int pickFix(void){                                   // 选中的那样没了，就回到先选中的那样。换过返回 1
    if(!keyed())return 0;if(pick&&canPick(pick)&&hasHit(pick))return 0;int k=asking_?K_STAY:lead&&canPick(lead)&&hasHit(lead)?lead:0;for(int i=0;!k&&i<nHit;i++)if(canPick(hit[i].what))k=hit[i].what;const int c=k!=pick;pick=k;return c;
}
static void pickMark(void){for(int i=0;keyed()&&i<nHit;i++)if(hit[i].what==pick&&hit[i].r.size.width<cW*.8){cap(keyWord(ACT_OK),hit[i].cap.x,hit[i].cap.y,WINE);return;}}
static int pickNear(int dx,int dy){                         // 往那边最近的一样，偏得多的算远；那边没有就不动
    int at=-1,to=0;for(int i=0;i<nHit;i++)if(hit[i].what==pick)at=i;if(at<0)return 0;const CGFloat x=CGRectGetMidX(hit[at].r),y=CGRectGetMidY(hit[at].r);CGFloat best=1e9;
    for(int i=0;i<nHit;i++){if(i==at||!canPick(hit[i].what))continue;const CGFloat a=CGRectGetMidX(hit[i].r)-x,b=CGRectGetMidY(hit[i].r)-y,on=a*dx+b*dy,off=fabs(a*dy)+fabs(b*dx);if(on<12||off>on*3)continue;const CGFloat d=on+2.2*off;if(d<best){best=d;to=hit[i].what;}}return to;
}
static void ivory(CGRect r,int f,int on,CGFloat ok){stroke(CGRectInset(r,-28,-28),^{       // 一颗画在纸上的骰子，ok 画几成
    CGContextSaveGState(cx);CGContextSetAlpha(cx,ok);
    CGPathRef p=CGPathCreateWithRoundedRect(r,16,16,NULL);CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeMake(1,-5),on?16:8,rgb(0x120a05,.55));CGContextAddPath(cx,p);CGContextSetFillColorWithColor(cx,rgb(on?0xfbf3df:0xe2d5b8,1));CGContextFillPath(cx);CGContextRestoreGState(cx);CGContextAddPath(cx,p);CGContextSetStrokeColorWithColor(cx,rgb(on?0x7a1f16:0x5b4128,1));CGContextSetLineWidth(cx,on?5:2.5);CGContextStrokePath(cx);CGPathRelease(p);
    static const float P[7][6][2]={{{0}},{{0}},{{-1,-1},{1,1}},{{-1,-1},{0,0},{1,1}},{{-1,-1},{1,-1},{-1,1},{1,1}},{{-1,-1},{1,-1},{0,0},{-1,1},{1,1}},{{-1,-1},{-1,0},{-1,1},{1,-1},{1,0},{1,1}}};const CGFloat d=r.size.width*.255,z=r.size.width*(f==1?.17:.098);
    CGContextSetFillColorWithColor(cx,rgb(f==1?0x9e2a1f:0x2a1d15,1));for(int i=0;i<f;i++)CGContextFillEllipseInRect(cx,CGRectMake(CGRectGetMidX(r)+P[f][i][0]*d-z,CGRectGetMidY(r)+P[f][i][1]*d-z,2*z,2*z));
    CGContextRestoreGState(cx);});}
static CGPoint onScreen(float x,float y){return CGPointMake((x-cX)*cK,(y-cY)*cK);}
static void hisHand(float x0,float y0,float x1,float y1,int open){const CGPoint a=onScreen(x0,y0),b=onScreen(x1,y1);handAt_=CGRectMake(a.x,a.y,b.x-a.x,b.y-a.y);if(open&&!caught_&&!wrong)spotHit(handAt_,K_HAND);}      // 他的手在底图哪一块；open 他正伸手，按下去算数
static NSUInteger fits(NSString *s,NSUInteger i,NSUInteger n,CGFloat z,CGFloat most,int brush){      // 从 i 起最多放得下几个字：先按整行里每个字的位置估，再照实量一两回
    CTLineRef l=ink([s substringWithRange:NSMakeRange(i,n)],z,brush,rgb(0,1));NSUInteger k=n;if(CTLineGetTypographicBounds(l,NULL,NULL,NULL)>most){k=1;while(k<n&&CTLineGetOffsetForStringIndex(l,k+1,NULL)<=most)k++;while(k<n-1&&span([s substringWithRange:NSMakeRange(i,k+1)],z,brush)<=most)k++;while(k>1&&span([s substringWithRange:NSMakeRange(i,k)],z,brush)>most)k--;}CFRelease(l);return k;
}
static NSArray *folds(NSString *s,CGFloat z,CGFloat most,int brush){   // 折行：标点不落在行头
    NSMutableArray *L=[NSMutableArray new];for(NSUInteger i=0;i<s.length;){NSUInteger n=s.length-i;n=fits(s,i,n,z,most,brush);while(i+n<s.length&&n>1&&[@"，。、；！？：…”）" containsString:[s substringWithRange:NSMakeRange(i+n,1)]])n--;[L addObject:[s substringWithRange:NSMakeRange(i,n)]];i+=n;}return L;
}
static void words(NSString *s,CGFloat x,CGFloat y,CGFloat z,CGFloat most,uint32_t paper,uint32_t c,int brush){   // 一张写着话的纸条，左上角在 x,y，太长就折行
    NSMutableArray *L=[NSMutableArray new];for(NSString *q in [s componentsSeparatedByString:@"\n"])[L addObjectsFromArray:folds(q,z,most,brush)];CGFloat w=0;for(NSString *q in L)w=MAX(w,span(q,z,brush));
    const CGFloat lead=z*1.32;slip(CGRectMake(x,y,w+z*1.2,lead*L.count+z*.62),paper,(unsigned)s.hash,1);for(NSUInteger i=0;i<L.count;i++)text(L[i],x+z*.6,y+z*1.12+lead*i,z,c,0,brush);
}
static void slipKey(CGRect r,NSString *s,CGFloat z,uint32_t paper,uint32_t c,int key){if(paper==FRESH)lead=key;if(keyed()&&(paper==FRESH||c==INK)){const int on=key==pick;paper=on?FRESH:PAPER;c=on?WINE:INK;}slip(r,paper,(unsigned)key+70,1);text(s,CGRectGetMidX(r),CGRectGetMidY(r)+z*.35,z,c,1,1);spotHit(CGRectInset(r,-7,-11),key);if(nHit)hit[nHit-1].cap=CGPointMake(CGRectGetMinX(r)+12,CGRectGetMinY(r)+2);}   // 一张能点的纸条
static CGFloat topWide(NSString *s,int act){return span(s,40,1)+56+(keyed()&&act>=0?capWide(keyWord(act))+12:0);}
static CGFloat topY=34;
static void topSlip(CGFloat x,NSString *s,int act,uint32_t paper,uint32_t c,unsigned seed){      // 顶上一排的纸条，有键的把键写在头里
    const CGFloat W=topWide(s,act),k=keyed()&&act>=0?capWide(keyWord(act))+12:0;slip(CGRectMake(x,topY,W,76),paper,seed,.96);text(s,x+(W+k)/2,topY+52,40,c,1,1);if(k)cap(keyWord(act),x+20+(k-12)/2,topY+38,INK);
}
static NSString *leaveSays(void){return keyed()?@"离桌":@"‹ 离桌";}
static CGFloat topNext(void){return safe-30+topWide(leaveSays(),ACT_BACK)+26;}      // 离桌右边那一张从哪开始
static void ruleSlip(void){const CGFloat x=topNext();topSlip(x,@"怎么玩",ACT_SIDE,PAPER,INK,9);spotHit(CGRectMake(x-6,10,topWide(@"怎么玩",ACT_SIDE)+30,120),K_RULE);}
static void leaveDraw(NSString *cost){                     // 左上角那张纸条。cost 正问着的时候，走了要付什么
    CGFloat x=safe-30;if(!asking_){topSlip(x,leaveSays(),ACT_BACK,PAPER,INK,7);spotHit(CGRectMake(x-20,10,topWide(leaveSays(),ACT_BACK)+30,120),K_LEAVE);return;}
    const CGFloat z=44,h_=92;CGFloat W=span(cost,z,1)+56;slip(CGRectMake(x,34,W,h_),FRESH,7,.96);text(cost,x+W/2,34+h_/2+z*.35,z,WINE,1,1);spotHit(CGRectMake(x-20,10,W+30,h_+44),K_LEAVE);hit[nHit-1].cap=CGPointMake(x+W/2,34+h_+8);x+=W+26;W=span(@"接着玩",z,1)+56;slip(CGRectMake(x,34,W,h_),PAPER,8,.96);text(@"接着玩",x+W/2,34+h_/2+z*.35,z,INK,1,1);spotHit(CGRectMake(x-6,10,W+30,h_+44),K_STAY);hit[nHit-1].cap=CGPointMake(x+W/2,34+h_+8);
}
static CGFloat keysFrom(CGFloat x,CGFloat y,CGFloat z,int n,NSString *const *s,const int *key,uint32_t first){   // 从右往左排一行纸条，返回最左边；first 最右那张的纸色
    for(int i=0;i<n;i++){const CGFloat W=span(s[i],z,1)+z*1.35;x-=W;slipKey(CGRectMake(x,y,W,112),s[i],z,i?PAPER:first,i?INK:WINE,key[i]);x-=22;}return x;
}
static const char *const *rules(void){static const char *R[6];for(int i=0;i<6;i++)R[i]=keyed()&&at_->ruleKeys[i]?at_->ruleKeys[i]:at_->rule[i];return R;}
static struct{const char *rule;int hand;CGFloat w,h,z,tall;NSArray *L[8];int m;}fit_;      // 试字号、折行最费工夫，试好的记着
static void ruleFit(const char *const *rule,int n,CGFloat w){
    if(fit_.rule==rule[0]&&fit_.hand==keyed()&&fit_.w==w&&fit_.h==cH)return;CGFloat z=cH>1300?46:42,h_=0;int m=0;for(;;z-=2){h_=z*3.1;m=0;for(;m<n&&m<8&&rule[m];m++){fit_.L[m]=folds(@(rule[m]),z,w-z*3.1,0);h_+=z*(1.30*fit_.L[m].count+.42);}if(h_+150<cH-170||z<30)break;}fit_.rule=rule[0];fit_.hand=keyed();fit_.w=w;fit_.h=cH;fit_.z=z;fit_.tall=h_+150;fit_.m=m;
}
static CGFloat ruleLeft(void){return onScreen(square()?1860:2010,0).x-(brim-safe);}
static void rulePaper(const char *name,const char *const *rule,int n,CGFloat x,CGFloat w,int key){   // 怎么玩：一整张纸，看明白了再点
    ruleFit(rule,n,w);const CGFloat z=fit_.z,h_=fit_.tall;const int m=fit_.m;
    const CGFloat y=MAX(130,(cH-h_)*.42);slip(CGRectMake(x,y,w,h_),FRESH,33,1);text(@(name),x+w/2,y+z*1.9,z*1.4,WINE,1,1);CGFloat t=y+z*3.5;static NSString *const N[]={@"一",@"二",@"三",@"四",@"五",@"六",@"七",@"八"};
    for(int i=0;i<m;i++){text(N[i],x+z*1.25,t+z*.35,z,WINE,1,1);for(NSString *q in fit_.L[i]){text(q,x+z*2.2,t+z*.35,z,INK,0,0);t+=z*1.30;}t+=z*.42;}slipKey(CGRectMake(x+w/2-150,y+h_-128,300,100),@"明白了",50,PAPER,WINE,key);
}
static void telling(NSString *s,CGFloat z,uint32_t c){const CGPoint p=onScreen(sc.tell?sc.tell:1990,1250);const CGFloat m=sc.tell?MAX(420,cW-safe-p.x):1200;if(span(s,z,1)+z*1.2>m)s=[s stringByReplacingOccurrencesOfString:@"　" withString:@"\n"];const CGFloat w=MIN(m,span(s,z,1)+z*1.2);words(s,MIN(p.x,cW-safe-w),MIN(p.y-40,cH-150),z,m,FRESH,c,1);}   // 右下角报这一把的结果
static void lsPaper(void),lsPress(int k);static int lsKey(unsigned b);                 // 最后一桌自己排字、自己认按钮（last.inc），阶段号从 100 起
// 落笔：借一张空画布画完，只把有东西的几块拼成一小张交出去，画布当场还掉
typedef struct{int n,tags,w,h;CGRect r[96];typeof(tags[0]) tag[12];}Plan;      // 一张字要占哪几块
static Leaf *paint(NSArray<dispatch_block_t> *S,NSArray<NSArray*> *T,Plan P){
    const int w=P.w,h=P.h;Leaf *f=[Leaf new];CGRect r[108],from[108];int m=0;for(int i=0;i<P.n;i++){const CGRect q=CGRectIntersection(P.r[i],CGRectMake(0,0,w,h));if(!CGRectIsNull(q)&&q.size.width>=1&&q.size.height>=1)from[m]=r[m]=q,m++;}f->still=m;
    int bx=0,by=h,row=0;for(int i=0;i<P.tags;i++){const CGRect q=P.tag[i].r;if(CGRectIsNull(q))continue;if(bx+q.size.width>w){by+=row;bx=row=0;}r[m]=q;from[m]=(CGRect){{bx,by},q.size};bx+=q.size.width;row=MAX(row,(int)q.size.height);f->who[m-f->still]=P.tag[i].who;f->mid[m-f->still]=(simd_float4){P.tag[i].mid.x/w,P.tag[i].mid.y/h,1,0};m++;}      // 会动的几条借画布底下加出来的一截，各写各的，不和别的叠在一起
    if(!m)return f;const int hh=by+row;const size_t all=4ul*w*hh;uint8_t *px=mmap(NULL,all,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);static CGColorSpaceRef c;if(!c)c=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);cx=CGBitmapContextCreate(px,w,hh,8,4*w,c,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGContextTranslateCTM(cx,0,hh);CGContextScaleCTM(cx,1,-1);for(dispatch_block_t s in S)s();
    for(int i=0,k=f->still;i<P.tags;i++){if(CGRectIsNull(P.tag[i].r))continue;CGContextSaveGState(cx);CGContextClipToRect(cx,from[k]);CGContextTranslateCTM(cx,from[k].origin.x-r[k].origin.x,from[k].origin.y-r[k].origin.y);for(dispatch_block_t s in T[i])s();CGContextRestoreGState(cx);k++;}CGContextRelease(cx);cx=NULL;
    int o[108];for(int i=0;i<m;i++){o[i]=i;for(int k=i;k&&r[o[k]].size.height>r[o[k-1]].size.height;k--){const int q=o[k];o[k]=o[k-1];o[k-1]=q;}}      // 高的先放，一排一排码
    int W=1024,x=0,y=0,tall=0;for(int i=0;i<m;i++)W=MAX(W,(int)r[i].size.width);int at[108][2];for(int k=0;k<m;k++){const int i=o[k],a=r[i].size.width,b=r[i].size.height;if(x+a>W){y+=tall+2;x=tall=0;}at[i][0]=x;at[i][1]=y;x+=a+2;tall=MAX(tall,b);}const int H_=y+tall;
    f->pic=target(W,H_,MTLPixelFormatBGRA8Unorm,0);f->n=m;simd_float4 q[216];for(int i=0;i<m;i++){const int a=from[i].origin.x,b=from[i].origin.y,p=r[i].size.width,g=r[i].size.height;[f->pic replaceRegion:MTLRegionMake2D(at[i][0],at[i][1],p,g) mipmapLevel:0 withBytes:px+4ul*(b*(size_t)w+a) bytesPerRow:4*w];q[2*i]=(simd_float4){(float)r[i].origin.x/w,(float)r[i].origin.y/h,(float)p/w,(float)g/h};q[2*i+1]=(simd_float4){(float)at[i][0]/W,(float)at[i][1]/H_,(float)p/W,(float)g/H_};}
    f->at=[dev newBufferWithBytes:q length:32*m options:0];munmap(px,all);return f;
}
static dispatch_queue_t brushQ;static pthread_mutex_t leafLock=PTHREAD_MUTEX_INITIALIZER;static Leaf *fresh;static dispatch_block_t waiting;static int painting,leafAge;static double inkSpent;static int inkCount;      // waiting 正画着的时候又要改：只留最后一张；leafAge 散了场，还在画的那张作废
static void paperShut(void){pthread_mutex_lock(&leafLock);leafAge++;fresh=nil;waiting=nil;pthread_mutex_unlock(&leafLock);tLeaf=nil;}
static void paperRun(dispatch_block_t b){dispatch_async(brushQ,^{@autoreleasepool{b();}pthread_mutex_lock(&leafLock);dispatch_block_t next=waiting;waiting=nil;painting=next!=nil;pthread_mutex_unlock(&leafLock);if(next)paperRun(next);});}
static void paperTake(void){pthread_mutex_lock(&leafLock);if(fresh){if(tLeaf)shed(&tLeaf->pic,1);tLeaf=fresh;fresh=nil;}pthread_mutex_unlock(&leafLock);}
static void paperLay(void);
static void paperDraw(int wait){                           // 字要改了。wait：录片时等它画好
    do{strokes=[NSMutableArray new];tagInk=[NSMutableArray new];nMark=nTag=0;paperLay();}while(pickFix());pickMark();NSArray *S=strokes,*T=tagInk;strokes=nil;tagInk=nil;__block Plan P={nMark,nTag,cW,cH};memcpy(P.r,marks,sizeof marks);memcpy(P.tag,tags,sizeof tags);const int age=leafAge;
    dispatch_block_t b=^{const double t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-6;Leaf *f=paint(S,T,P);pthread_mutex_lock(&leafLock);inkSpent+=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-6-t;inkCount++;if(age==leafAge)fresh=f;pthread_mutex_unlock(&leafLock);};
    if(wait){dispatch_sync(brushQ,b);paperTake();return;}
    pthread_mutex_lock(&leafLock);const int busy=painting;if(busy)waiting=b;else painting=1;pthread_mutex_unlock(&leafLock);if(!busy)paperRun(b);
}
static void paperLay(void){
    const int w=cW,h=cH;
    nHit=lead=0;grab=K_HAND;handAt_=CGRectZero;const CGFloat R=w-safe;if(phase>=100){lsPaper();return;}
    if(phase==P_GEM){                                       // 是什么、管什么用、摆到哪去了（内测 某位玩家：收下以后找不到）。字多就往上挪，不压“收下”
        NSArray *use=folds(@(gem_says(at_->slot,0)),40,w*.22,1),*where=folds(home_name()?F_(@"已经摆到%@家里的架子上了，日志的宝物页也能看。",@(home_name())):@"先收在船上，有了大本营就摆到架子上。日志的宝物页也能看。",34,w*.24,0);int n=0;while(n<5&&at_->about[n])n++;
        const CGFloat tall=96+n*62+22+use.count*56+8+where.count*46,y=MAX(190,MIN(h*.30,h-226-tall));text(@(at_->gem),safe+10,y,78,INK,0,1);for(int i=0;i<n;i++)text(@(at_->about[i]),safe+14,y+96+i*62,44,INK,0,1);CGFloat z=y+96+n*62+22;
        for(NSString *q in use){text(q,safe+14,z,40,WINE,0,1);z+=56;}z+=8;for(NSString *q in where){text(q,safe+14,z,34,INK,0,0);z+=46;}slipKey(CGRectMake(safe,h-200,260,112),@"收下",56,FRESH,WINE,K_NONE+15);leaveDraw(nil);return;}
    if(phase==P_RULE){const CGFloat x=ruleLeft();rulePaper(at_->name,rules(),6,x,w-brim-x,K_NONE+15);leaveDraw(nil);return;}
    if(trial_&&phase!=P_TALK)topSlip(topNext(),@"试打，不算钱",-1,FRESH,WINE,10);
    if(phase==P_BET)ruleSlip();
    if(mutter||hisWord){const CGPoint p=onScreen(1800,150);const float z=mutter?38:hisSize;words(mutter?:hisWord,p.x,p.y,z,MIN(700,w-brim-p.x-60),PAPER,z>50?WINE:INK,z>50);}
    if(!free_&&!altView)for(int i=0;i<2;i++){if(!i&&!him->purse)continue;const CGPoint a=onScreen(left(lay(i,0))+lay(i,2),lay(i,1));NSString *t=F_(i?@"你 %@":@"本钱 %@",cash(i?gold:him->purse));const CGFloat W=span(t,36,0)+36;CGFloat x=a.x-W/2,y=MIN(a.y+(i?14:22),h-58);
        if(!i&&at_->slot==HAVANA&&x+W>onScreen(mineX()-190,0).x)x=onScreen(mineX()-190,0).x-W,y-=26;      // 窄屏上我的骰子就在他的钱旁边，纸条往左让，别盖住点数
        slip(CGRectMake(x,y,W,50),PAPER,(unsigned)i+90,.93);text(t,x+W/2,y+37,36,INK,1,0);}
    if(phase==P_BET){
        if(final_||free_){NSString *s[2]={final_?@(at_->last):@"谁输谁喝，来！",@"请到家里坐坐"};const int k[2]={K_BET+3,K_INVITE};keysFrom(R,h-190,46,free_&&!home_guest(at_->slot)?2:1,s,k,FRESH);}
        else{const int64_t most=gambler_most(him,gold);CGFloat x=R;for(int i=3;i>=0;i--){const int64_t v=BETS[i];if(v>most&&(i&&BETS[i-1]>=most))continue;const int64_t real=v<most?v:most;NSString *s=F_(@"押 %@",cash(real));const CGFloat W=span(s,46,1)+58;x-=W;slipKey(CGRectMake(x,h-190,W,112),s,46,i==betAt?FRESH:PAPER,i==betAt?WINE:INK,K_BET+i);x-=22;}
            text(@"一把最多十万",R,h-214,30,0xf6e8c8,2,0);}
    }
    if(phase>=P_OWN)at_->draw(R);if(phase==P_PAY&&at_->slot==HAVANA)hvHis();
    if(keyed()&&mayGrab()){topY=126;topSlip(safe-30,@"按住对方的手",ACT_MAIN,PAPER,INK,11);topY=34;}      // 这一把从头写到尾：只在能抓的时候才写，就等于告诉你他正在使坏
    if(phase==P_PAY&&note)telling(note,note.length>8?52:72,won_?SEPIA:WINE);
    leaveDraw(F_(@"这把算输（%@），离桌",cash(final_?GB_PURSE:stake_)));
}
static void tap(float x,float y){int k=K_NONE;for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){k=hit[i].what;break;}if(k==K_NONE&&mayGrab()&&CGRectContainsPoint(handAt_,CGPointMake(x,y))){early();return;}if(phase>=100)lsPress(k);else press(k);}
static void pressed(int k){if(phase>=100)lsPress(k);else press(k);}
static int ready(void){return held()>.3f;}                  // 刚换过一样要选的，先看清了再认确定键：上一句话连着按快的，不能顺手就押了钱
static void key(unsigned b){                                // 刚按下的键
    if(b&PAD_Y&&hasHit(K_RULE)){pressed(K_RULE);return;}
    if(b&PAD_X&&mayGrab()){if(hasHit(K_HAND))pressed(K_HAND);else early();return;}
    if(!asking_&&(phase>=100?lsKey(b):phase>=P_OWN&&at_->key&&at_->key(b)))return;
    const int to=b&PAD_LEFT?pickNear(-1,0):b&PAD_RIGHT?pickNear(1,0):b&PAD_UP?pickNear(0,-1):b&PAD_DOWN?pickNear(0,1):0;if(to&&to!=pick){pick=to;ring(N_CLICK,.35f);dirty_=1;return;}
    if(b&PAD_X&&!asking_&&hasHit(grab)){pressed(grab);return;}
    if(b&PAD_A){if(pick&&!hasHit(pick))return;if(!pick||asking_||ready())pressed(pick);}
}
static void touch(int what,float x,float y,double t){if(what==0)tap(x,y);if(phase<100&&at_->finger)at_->finger(what,x,y,t);}   // 手指
static void sit(const City *c){at_=c;robotAt=robotSeen=0;sceneOpen(c->scene);begin();}
