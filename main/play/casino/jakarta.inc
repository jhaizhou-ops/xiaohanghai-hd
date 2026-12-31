// 雅加达 · 斗蟋蟀。规则在 cricket.h。先在桌上三只罐里挑一只，再切到斗盆近景：两只虫是连着放的片段，一口一段，头尾落在五种场面上（对峙、顶住、被顶、赢、输）。
// 近景里你的虫起翅（鼓起翅膀叫）那一下，点一下就是拿草须撩它。JK_WING 是起翅那段放到几秒翅膀真张开（三段都在第 2、3 格，2026-12-24 逐格量的），换了片子要重新量。
#include "cricket.h"
enum{JK_DOPE=OWN,JK_UNDOPE,JK_SMILE,JK_PUT,JK_IDLE,JK_CUE=JK_IDLE+3,JK_UP=JK_CUE+3,JK_DOWN=JK_UP+3,JK_WON=JK_DOWN+3,JK_LOST};      // JK_IDLE 起四组各三段：被顶、对峙、顶住
static const Take JK_TAKE[]={SHARED(0),{"caught",56},{"doubt",56},{"dope",39},{"undope",39},{"smile",56},{"put",56},
    {"bIdle",39,2},{"nIdle",39,2},{"aIdle",39,2},{"bCue",39,2},{"nCue",39,2},{"aCue",39,2},{"bUp",39,2},{"nUp",39,2},{"aUp",56,2},{"bDown",56,2},{"nDown",39,2},{"aDown",39,2},{"won",56,2},{"lost",56,2}};
enum{JP_PICK=P_OWN,JP_PUT,JP_WAIT,JP_CUE,JP_BOUT,JP_OVER};
enum{JKK_JAR=K_OWN,JKK_GO=K_OWN+4,JKK_TEASE};
#define JK_WING .11f
static const float JK_X[3]={1168,1568,1971};
static struct{Cricket g;int look,cheat,timing;double cue;NSString *word;}jk;
static CGImageRef jkArt(void){static CGImageRef m;if(!m){CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:[home stringByAppendingString:@"/art/jakarta/bugs.webp"]],NULL);if(s){m=CGImageSourceCreateImageAtIndex(s,0,NULL);CFRelease(s);}if(!m){static int told;if(!told++)NSLog(@"[RED] 赌场缺素材 %@，这处会空着",@"art/jakarta/bugs.webp");}}return m;}      // 画在纸上的那张，系统画图读，不能是显卡格式的箱子
static NSString *jkTrait(const int *t,int k){static NSString *const N[]={@"牙口",@"个头",@"叫声"},*const S[]={@"小",@"中",@"大"},*const V[]={@"哑",@"亮",@"沉"};return F_(@"%@ %@",N[k],k==CRK_SONG?V[t[k]-1]:S[t[k]-1]);}
static void jkClear(void){jkArt();for(int i=0;i<CARDS;i++)card[i].show=0;cardCols=3;altView=0;}
static void jkDeal(void){jk.g.seed=luck_^(uint64_t)(rnd()*1e15);crk_deal(&jk.g);jk.look=-1;jk.cheat=0;jk.word=nil;altView=0;idle();go(JP_PICK);}
static void jkIdle(void){act(JK_IDLE+1+jk.g.at,1);jk.cue=clock_+.8+1.5*rnd();jk.word=nil;go(JP_WAIT);}
static void jkFight(void){altView=1;jkIdle();}
static void jkBout(int timing){                            // 撩过了，或者没撩：咬一口
    static NSString *const W[]={@"早了，惊着它了",@"晚了一步",@"还行",@"撩得正好！"};const int from=jk.g.at,up=crk_bout(&jk.g,timing);jk.timing=timing;jk.word=W[timing];act((up?JK_UP:JK_DOWN)+1+from,1.15f);ring(N_SCUFFLE,1);go(JP_BOUT);
}
static void jkPress(int k){
    if(phase==JP_PICK){if(k>=JKK_JAR&&k<JKK_JAR+3){jk.look=k-JKK_JAR;pick=0;ring(N_CHIRP+jk.g.mine[jk.look][CRK_SONG]-1,.9f);dirty_=1;}
        else if(k==JKK_GO&&jk.look>=0){jk.g.pick=jk.look;jk.cheat=!trial_&&crk_tempted(&jk.g);act(jk.cheat?JK_DOPE:rnd()<.25?JK_SMILE:JK_PUT,1.2f);ring(N_CLICK,1);go(JP_PUT);}return;}
    if(phase==JP_PUT&&k==K_HAND&&!caught_&&!wrong){caught(jk.cheat);return;}
    if(k!=JKK_TEASE)return;if(phase==JP_WAIT&&held()>.35f)jkBout(CRK_EARLY);else if(phase==JP_CUE)jkBout(crk_timing(held()-JK_WING));
}
static int jkKey(unsigned b){                               // 左右换着看三只罐子，确定键就它了；斗盆里确定键撩一下
    if(phase==JP_WAIT||phase==JP_CUE){if(b&PAD_A)press(JKK_TEASE);return 1;}if(phase!=JP_PICK)return 0;
    const int to=b&PAD_LEFT?-1:b&PAD_RIGHT?1:0,n=jk.look<0?(to<0?2:0):jk.look+to;if(to){if(n>=0&&n<3)press(JKK_JAR+n);}else if(b&PAD_A&&ready())press(jk.look<0?JKK_JAR:JKK_GO);return 1;
}
static void jkStep(double t,float dt){(void)dt;
    const int jars=!altView&&phase>=P_OWN&&phase<=JP_PUT;for(int i=0;i<4;i++){Card *c=card+i;const int his=i==3,in=his?0:!(phase==JP_PUT&&i==jk.g.pick&&held()>.5f);c->show=jars&&!his&&in;if(!c->show)continue;const int *q=jk.g.mine[i];const float w=beat(t)*.9f+i*2.1f,dart=powf(fmaxf(0,sinf(w)),14);
        c->at=spot(JK_X[i]+10*dart*sinf(w*7),1056+3*dart);c->q=simd_quaternion((simd_float4){.05f*sinf(w*1.7f)+.12f*dart*sinf(w*9),0,0,1});c->face=q[CRK_JAW]-1;c->lit=(i==jk.look?1.12f:1)*(46+11*q[CRK_SIZE]);c->under=0;}
    if(phase==JP_PUT){
        if(caught_||wrong){if(held()>1.7f){settle(!caught_,0,nil);act(mood_,1.15f);}return;}
        if(hisTake==JK_DOPE){if(acted(.02f)){jk.g.doped=1;act(JK_UNDOPE,1.3f);}}else if(hisTake==JK_UNDOPE||hisTake==JK_SMILE){if(acted(.04f))act(JK_PUT,1.4f);}else if(acted(.1f))jkFight();}
    else if(phase==JP_WAIT){if(t>jk.cue){act(JK_CUE+1+jk.g.at,1);ring(N_CHIRP+jk.g.mine[jk.g.pick][CRK_SONG]-1,.8f);go(JP_CUE);}else if(acted(.03f))act(JK_IDLE+1+jk.g.at,1);}
    else if(phase==JP_CUE){if(held()>JK_WING+CRK_SHUT+.12f)jkBout(CRK_LATE);}
    else if(phase==JP_BOUT){if(acted(.03f)){if(crk_over(&jk.g)){act(jk.g.at>0?JK_WON:JK_LOST,1.1f);ring(N_CHIRP+(jk.g.at>0?jk.g.mine[jk.g.pick]:jk.g.his)[CRK_SONG]-1,1);jk.word=nil;go(JP_OVER);}else jkIdle();}}
    else if(phase==JP_OVER&&acted(.1f)){altView=0;crk_settle(&jk.g);settle(jk.g.won,0,jk.g.won?@"你的虫跑了":@"你的虫赢了");act(mood_,1.15f);}
}
static void jkDraw(CGFloat R){
    const int h=cH;
    if(altView){                                           // 斗盆近景
        static NSString *const S[]={@"快顶不住了",@"势均力敌",@"你占着上风"};const CGFloat z=46;const CGPoint l=onScreen(1010,1120),r=onScreen(2110,1120);words(@"你的",l.x-60,l.y,40,300,FRESH,WINE,1);words(@"他的",r.x-60,r.y,40,300,PAPER,INK,1);
        if(phase!=JP_OVER){NSString *s=jk.word&&phase==JP_BOUT?jk.word:S[1+jk.g.at];const int good=jk.word&&phase==JP_BOUT&&jk.timing>=CRK_FAIR;const CGFloat W=span(s,z*1.15,1)+z*1.4;words(s,cW/2-W/2,h*.045f,z*1.15,1200,FRESH,good?WINE:INK,1);}
        if(phase==JP_WAIT||phase==JP_CUE){if(trial_){NSString *s=phase==JP_CUE?keyed()?F_(@"起翅了，按 ⟦%@⟧！",keyWord(ACT_OK)):@"起翅了，点！":keyed()?F_(@"等它起翅叫，再按 ⟦%@⟧",keyWord(ACT_OK)):@"等它起翅叫，再点一下";const CGFloat W=span(s,z,1)+z*1.2;words(s,cW/2-W/2,h-150,z,1200,FRESH,phase==JP_CUE?WINE:INK,1);}spotHit(CGRectMake(0,150,cW,h-150),JKK_TEASE);}
        return;}
    if(phase==JP_PICK||phase==JP_PUT)for(int i=0;i<3;i++){const CGPoint a=onScreen(JK_X[i],1186),c=onScreen(JK_X[i],1070);const int on=i==(phase==JP_PICK?jk.look:jk.g.pick);const CGFloat z=32,W=span(@"牙口 大",z,0)+34;slip(CGRectMake(a.x-W/2,a.y,W,z*4.35),on?FRESH:PAPER,(unsigned)i+20,.96);for(int k=0;k<CRK_TRAITS;k++)text(jkTrait(jk.g.mine[i],k),a.x,a.y+z*(1.2+1.3*k),z,on?WINE:INK,1,0);
        if(phase==JP_PICK)spotHit(CGRectMake(c.x-185*cK,c.y-100*cK,370*cK,a.y+z*4.35-c.y+100*cK),JKK_JAR+i);}
    if(phase>=P_OWN){NSString *s=F_(@"他的：%@　%@　%@",jkTrait(jk.g.his,0),jkTrait(jk.g.his,1),jkTrait(jk.g.his,2));const CGFloat z=30,W=span(s,z,0)+30;const CGPoint a=onScreen(1568,926);slip(CGRectMake(a.x-W/2,a.y,W,46),PAPER,24,.95);text(s,a.x,a.y+33,z,INK,1,0);}
    if(phase==JP_PICK&&jk.look<0){NSString *s=keyed()?@"⟦← →⟧ 看罐子，挑你的虫":@"点一只罐子，挑你的虫";const CGFloat z=keyed()?40:46,x=cW-brim-span(s,z,1)-z*1.2,free=onScreen(JK_X[2],0).x+span(@"牙口 大",32,0)/2+27;words(s,x,x<free?130:onScreen(0,1290).y,z,900,FRESH,INK,1);}      // 不压第三只罐子的牌：键帽占地方，字小一号；底下还是放不下（偏方的屏），放右上
    if(phase==JP_PICK&&jk.look>=0){const CGFloat x=onScreen(square()?2110:2190,0).x,W=R-x,y=130,S_=MIN(W-30,h*.33f);const int *q=jk.g.mine[jk.look];slip(CGRectMake(x,y,W,S_+150),FRESH,26,1);CGImageRef m=jkArt();if(m){const int w=CGImageGetWidth(m)/3,g=CGImageGetHeight(m)/2;CGImageRef c=CGImageCreateWithImageInRect(m,CGRectMake((q[CRK_JAW]-1)*w,0,w,g));const CGFloat k=MIN(S_*1.04,W*.80)*(1+.05*q[CRK_SIZE]),H_=k*g/w;const CGRect at=CGRectMake(x+W/2-k/2,y+S_/2+14-H_/2,k,H_);id one=CFBridgingRelease(c);stroke(at,^{CGContextSaveGState(cx);CGContextTranslateCTM(cx,at.origin.x,CGRectGetMaxY(at));CGContextScaleCTM(cx,1,-1);CGContextDrawImage(cx,CGRectMake(0,0,at.size.width,at.size.height),(__bridge CGImageRef)one);CGContextRestoreGState(cx);});}
        slipKey(CGRectMake(x+W/2-115,y+S_+26,230,96),@"就它了",48,PAPER,WINE,JKK_GO);lead=JKK_GO;}
    hisHand(1740,640,2080,960,phase==JP_PUT);
}
static void jkRobot(double t){                             // 录片用：挑最强的；起翅以后零点二到零点九秒撩；抹药两回抓一回
    static double at_;if(t<robotAt)return;
    if(phase==JP_PICK&&jk.look<0&&held()>1){int b=0;for(int i=1;i<3;i++)if(crk_worth(jk.g.mine[i])>crk_worth(jk.g.mine[b]))b=i;press(JKK_JAR+b);robotAt=t+1.2;}else if(phase==JP_PICK&&jk.look>=0){press(JKK_GO);robotAt=t+.5;}
    else if(phase==JP_PUT&&jk.cheat&&hisTake==JK_DOPE&&t-now->at>.9){if(robotSeen++%2==0)press(K_HAND);robotAt=t+3;}
    else if(phase==JP_WAIT)at_=JK_WING+.2+.7*rnd();else if(phase==JP_CUE&&held()>at_)press(JKK_TEASE);
}
static const City CITY_JAKARTA={JAKARTA,{"jakarta",534,2.36f,797,{380,0,2240,1240},{380,0,2240,1240},{780,820,600,220},{0,0,0,0},0,0,.bet={2230,905,2370,960},.alt={0,5,3120,1435},.cards=1},JK_TAKE,jkDeal,jkPress,jkStep,jkDraw,jkClear,jkRobot,NULL,
    .name="斗蟋蟀",.rule={"三只罐子里各有一只虫，挑一只，跟他那只斗。","牙口最要紧，个头其次，叫声沉的有后劲。点一下罐子，能看清楚，也听得见它叫。","进了斗盆，你的虫会鼓起翅膀叫一声。就在那一下点它，拿草须一撩，它就往前顶。撩早了惊着它，撩晚了没用。","一口一口地顶，谁先比对方多顶过去两口，谁赢；输的那只掉头就跑。","开斗以前，他可能给自己那只抹药。觉得他手脚不干净，就按住他的手：抓着了赔你双倍，抓错了，这把算你输。"},.ruleKeys={[1]="牙口最要紧，个头其次，叫声沉的有后劲。左右换着看，听得见它叫；看中了按确定。",[2]="进了斗盆，你的虫会鼓起翅膀叫一声。就在那一下按确定，拿草须一撩，它就往前顶。撩早了惊着它，撩晚了没用。"},.key=jkKey,
    .greet="哎哟，稀客！坐坐坐。会玩虫吗？",.trial={"来来来，先斗一场玩玩，不算钱！","嘿，手挺快！下一场，咱们押点钱？"},.bye={"赢了就跑？哈哈，跟我那只黑的一个样！","别往心里去！回去捉只好的再来。","慢走啊！虫给你养着。"},.again={"又来啦！听听，它们都认得你的脚步。","二十万，一个不少。挑吧！"},.once="这个月斗过啦！虫也要歇歇腿，下个月来。",.poor="哎，口袋这么轻？先去跑一趟船，虫又飞不了。",
    .broke={"……没了？真没了？哈哈……哈。","等等，别走。还有一样东西。","有一年躲风暴，船下锚在苏门答腊外头的浅滩。起锚的时候，锚爪上挂着个箱子角，里头就剩这个。","后来有个葡萄牙老水手看见，当场跪下了。他说那是海之花号上的东西，沉了快两百年。","最后一场。你赢，手镯归你。我赢，二十万还我。"},.regain={"哎哟我的娘！虫没吓死，我先吓死了。","收好收好。来，接着斗！"},
    .quit={"拿去！海里来的东西，还是跟着跑船的人好。","我养虫养了三十年，铺子养没了，老婆也气跑了。","虫斗输了，掉头就跑，过两天又唱。人斗输了，还蹲在盆边上不肯走。你说谁聪明？","今天我也学它一回，掉头就跑。","往后不赌钱啦。你来，咱们听虫叫，输的人倒酒！"},
    .friend_={"来啦！听，刚捉的，嗓子多亮。","不赌钱，输的人倒酒！"},.guest={"%@的草丛里也有好虫，我刚才听见了。","坐！罐子我都带来了。"},.homeless={"去你家？你家的虫叫得响不响？咦，你还没有家？","等你有了自己的城，我带一笼虫去给你听。"},.coming={"%@？你自己盖的城？了不得！","那我可要多住几天，住到虫都不叫了再走！","好好好，我去捉几只嗓子好的带上！"},
    .slipped="……哈哈，这个，这个是给它补身子的。",.wronged="你看你看，手上干干净净！这一场算你输啦。",.early={"哎哟，怎么啦？","别急别急，虫子要让你吓着了。"},.toast={"他咕咚咕咚喝完，抹抹胡子","这杯你倒，你喝"},.last="押二十万，赌他的手镯",.gem="海之花号上的手镯",.gemWon="海之花号的手镯，归你了",.about={"葡萄牙人从苏门答腊得来的。","一五一一年，海之花号沉没，","满船珍宝，总督说，","最心疼的就是这一只。"}};
