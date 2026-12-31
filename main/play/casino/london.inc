// 伦敦 · 推硬币。规则在 shove.h。线是程序刻在桌上的，币是真滑、真撞；玩家用手指把币往前一送，松手那一下多快，它就滑多远。
#include "shove.h"
enum{LT_AIM=OWN,LT_RISE,LT_GLAD,LT_SOUR,LT_BUMP,LT_UNBUMP,LT_LOOK};
static const Take LT_TAKE[]={SHARED(0),{"caught",56,0,1},{"doubt",56},{"aim",39,0,1},{"rise",39,0,1},{"glad",56},{"sour",56},{"bump",39,0,1},{"unbump",39,0,1},{"look",73}};
enum{LP_HIS=P_OWN,LP_MINE,LP_SLIDE,LP_BEAT,LP_SHOW};
#define LT_S (SILVER_R/SHOVE_R)                             // 规则里一格等于桌面坐标多少
#define LT_X .10f                                          // 场子正中在桌面哪里
#define LT_Z 4.97f
#define LT_LAUNCH .86f                                     // 他弹那一段，走到几秒币出手（按原速）
static struct{Shove g;float x,far,slant,want,z;int held,cheat,done,bumping,k;double t0,pull;float zfrom;struct{float x,z;double t;}path[24];int n;}lt;   // pull 几时按下确定键蓄力的，0 没按；x 我这枚摆在哪；held 手指按着；path 手指最近走过的点；bumping 被带的那枚正在挪
static simd_float3 ltAt(float x,float z){return simd_make_float3(LT_X+x*LT_S,0,LT_Z+z*LT_S);}
static CGPoint ltScreen(float x,float z){const simd_float3 w=ltAt(x,z);return onScreen(X0+F*w.x/w.z,Y0+F*H/w.z);}
static void ltUnder(float sx,float sy,float *x,float *z){  // 屏上的点落在场子哪里
    const float px=sx/cK+cX,py=fmaxf(sy/cK+cY,Y0+60),w=F*H/(py-Y0);*x=((px-X0)*w/F-LT_X)/LT_S;*z=(w-LT_Z)/LT_S;
}
static void ltLines(void){nLine=0;for(int i=0;i<=SHOVE_BEDS;i++){const simd_float3 a=ltAt(0,(i-SHOVE_BEDS*.5f)*SHOVE_BED);line[nLine++]=(Body){{a.x,0,a.z,0},{0,0,0,1},{SHOVE_WIDE*LT_S,.024f*a.z/LT_Z,1,0}};}}
static void ltShow(void){                                  // 照规则里的位置摆：弹出去的在场上，没弹的两边各排一溜，轮到的那枚摆在手边
    for(int i=0;i<SHOVE_ALL;i++){const Shoved *c=lt.g.c+i;const int me=i&1;silver[i].his=!me;silver[i].lit=0;
        if(i<lt.g.thrown){silver[i].show=c->on;silver[i].at=ltAt(c->x,c->z);silver[i].yaw=c->x*3+c->z*2;continue;}
        const int next_=i==lt.g.thrown,left_=(SHOVE_ALL-1-i)/2;silver[i].show=1;silver[i].yaw=i*1.7f;
        if(me)silver[i].at=next_&&phase==LP_MINE?ltAt(lt.x,lt.z):ltAt(2.35f+.02f*left_,-3.3f);else silver[i].at=ltAt(-2.55f,3.3f);
        silver[i].at.y=next_&&phase==LP_MINE?0:left_*SILVER_R*.24f;if(next_&&phase==LP_MINE)silver[i].lit=lt.held?.0f:.5f+.5f*sinf(beat(clock_)*4);}
}
static void ltClear(void){for(int i=0;i<SILVER;i++)silver[i].show=0;ltLines();}
static void ltTurn(void){if(lt.g.thrown&1){lt.x=0;lt.z=-SHOVE_FROM;lt.held=lt.n=0;lt.pull=lt.slant=0;idle();go(LP_MINE);}else{shove_his(&lt.g,&lt.x,&lt.far,&lt.slant);act(LT_AIM,1.6f);go(LP_HIS);}}
static void ltThrow(float x,float far,float slant){shove_flick(&lt.g,x,far,slant);ring(N_FLICK,1);ring(N_SKATE,fminf(1,.35f+far*.12f));}
static void ltDeal(void){memset(&lt,0,sizeof lt);lt.g.seed=luck_^(uint64_t)(rnd()*1e15);ltTurn();}
static void ltMine(float x,float far,float slant){ltThrow(x,far,slant);lt.held=0;go(LP_SLIDE);}
#define LT_LONG 8.f                                         // 按键蓄力最远能滑多远；从零到最远、再回来，各一秒二
static void ltPull(float dt){                              // 键盘、手柄：没按着时左右挪币，按住确定键蓄力，左右偏方向，松手弹出去。粉线画到大概停在哪，准不准看松手的那一下
    const int side=!!(keysHeld&PAD_RIGHT)-!!(keysHeld&PAD_LEFT);if(asking_||lt.held){lt.pull=0;if(!lt.held)lt.z=-SHOVE_FROM;return;}
    if(!lt.pull){lt.x=fmaxf(-1.9f,fminf(1.9f,lt.x+side*2.2f*dt));return;}
    const float u=(clock_-lt.pull)/1.2f;lt.far=LT_LONG*(1-fabsf(fmodf(u,2)-1));lt.slant=fmaxf(-.45f,fminf(.45f,lt.slant+side*.6f*dt));lt.z=-SHOVE_FROM-.25f*lt.far/LT_LONG;
    if(keysHeld&PAD_A)return;lt.pull=0;if(lt.far<.8f){lt.z=-SHOVE_FROM;return;}const float from=lt.z;ltMine(lt.x,lt.far,lt.slant);lt.g.c[lt.g.thrown-1].z=from;      // 碰一下就松：不算
}
static int ltKey(unsigned b){if(phase!=LP_MINE)return 0;if(b&PAD_A&&!lt.held&&held()>.2f){lt.pull=clock_;lt.slant=0;}return 1;}
static void ltChalk(void){                                 // 桌上那道粉线，头上一小横是大概停的地方
    nLine=SHOVE_BEDS+1;if(phase!=LP_MINE||!lt.pull||lt.far<.4f)return;const float s=sinf(lt.slant),c=cosf(lt.slant),a=SHOVE_R+.08f,b=fmaxf(a+.05f,lt.far),m=(a+b)/2;const simd_float3 p=ltAt(lt.x+m*s,lt.z+m*c),q=ltAt(lt.x+b*s,lt.z+b*c);
    line[nLine++]=(Body){{p.x,0,p.z,(float)M_PI_2-lt.slant},{0,0,0,1},{(b-a)/2*LT_S,.030f,1,1}};line[nLine++]=(Body){{q.x,0,q.z,-lt.slant},{0,0,0,1},{SHOVE_R*LT_S,.034f,1,1}};
}
static void ltFinger(int what,float sx,float sy,double t){
    if(phase!=LP_MINE)return;float x,z;ltUnder(sx,sy,&x,&z);
    if(what==0){if(z<-1.9f&&fabsf(x)<SHOVE_WIDE+.6f){lt.held=1;lt.n=0;}else return;}if(!lt.held)return;
    if(lt.n==24){memmove(lt.path,lt.path+1,23*sizeof*lt.path);lt.n--;}lt.path[lt.n++]=(typeof(lt.path[0])){x,z,t};
    const float line_=-2.75f;const int over=z>line_;if(!over&&what<2){lt.x=fmaxf(-1.9f,fminf(1.9f,x));lt.z=fmaxf(-SHOVE_FROM-.25f,z);return;}
    int k=lt.n-1;while(k>0&&t-lt.path[k-1].t<.09)k--;const double dt=t-lt.path[k].t;const float vx=dt>.004?(x-lt.path[k].x)/dt:0,vz=dt>.004?(z-lt.path[k].z)/dt:0;       // 最后不到十分之一秒走得多快
    if(vz<2.5f){if(what==2)lt.held=0;if(over)lt.z=line_;return;}                                                          // 没送出去：币留在手边，接着来
    lt.g.c[lt.g.thrown].on=0;const float from=lt.z>line_?line_:lt.z;ltMine(lt.x,fminf(.31f*vz,9),fmaxf(-.45f,fminf(.45f,atan2f(vx,vz))));lt.g.c[lt.g.thrown-1].z=from;
}
static void ltPress(int k){if(phase==LP_BEAT&&k==K_HAND&&!caught_&&!wrong)caught(lt.cheat);}
static void ltEnd(void){lt.done=1;const int up=shove_score(&lt.g,0)>=shove_score(&lt.g,1);act(up?LT_GLAD:LT_SOUR,1.3f);go(LP_SHOW);}
static void ltStep(double t,float dt){
    if(phase<P_OWN&&phase!=P_PAY)return;const double played=(t-now->at)*now->rate;
    if(phase==LP_MINE&&keyed())ltPull(dt);
    if(phase==LP_HIS&&hisTake==LT_AIM&&played>LT_LAUNCH&&lt.g.thrown%2==0){ltThrow(lt.x,lt.far,lt.slant);go(LP_SLIDE);}
    if(phase==LP_SLIDE){const int r=shove_move(&lt.g,fminf(dt,.05f));if(r&1)ring(N_CLINK,.9f);if(hisTake==LT_AIM&&acted(.02f))act(LT_RISE,1.6f);
        if(!(r&2)&&held()>.25f&&hisTake!=LT_AIM&&(lt.g.thrown&1||hisTake!=LT_RISE||acted(.15f))){
            if(lt.g.thrown<SHOVE_ALL)ltTurn();else{lt.cheat=!trial_&&shove_tempted(&lt.g);if(lt.cheat){act(LT_BUMP,1.15f);go(LP_BEAT);}else if(rnd()<.35){act(LT_LOOK,1.5f);go(LP_BEAT);}else ltEnd();}}}
    if(phase==LP_BEAT){
        if(caught_||wrong){if(held()>1.7f){settle(!caught_,0,nil);act(mood_,1.15f);}}
        else if(hisTake==LT_BUMP){if(played>1.0&&!lt.bumping){Shove old=lt.g;lt.k=shove_bump(&lt.g);if(lt.k>=0){lt.zfrom=old.c[lt.k].z;lt.want=lt.g.c[lt.k].z;lt.g.c[lt.k].z=lt.zfrom;lt.bumping=1;lt.t0=t;}}if(acted(.02f))act(LT_UNBUMP,1.3f);}
        else if(acted(.05f))ltEnd();}
    if(lt.bumping&&lt.k>=0)lt.g.c[lt.k].z=lt.zfrom+(lt.want-lt.zfrom)*easeS((t-lt.t0)/.35f);
    if(phase==LP_SHOW&&held()>1.5f){shove_settle(&lt.g);NSString *w=F_(@"%d 分对 %d 分",shove_score(&lt.g,1),shove_score(&lt.g,0));settle(lt.g.won,0,w);act(mood_,1.15f);}
    ltShow();ltChalk();static int was_=-1;const int now_=lt.g.thrown*100+shove_score(&lt.g,0)*10+shove_score(&lt.g,1);if(now_!=was_){was_=now_;dirty_=1;}
}
static void ltDraw(CGFloat R){
    const int h=cH;const CGFloat z=50*cK/.75;static NSString *const N[]={@"一",@"三",@"五",@"三",@"一"};for(int i=0;i<SHOVE_BEDS;i++){const CGPoint p=ltScreen(SHOVE_WIDE+.30f,i-2);text(N[i],p.x,p.y+z*.32,z*(1.14f-.09f*i),0x2a170d,1,1);}      // 刻在线头上的分数
    if(lt.done)for(int i=0;i<SHOVE_ALL;i++){const Shoved *c=lt.g.c+i;if(!c->on)continue;const int p=shove_points(c);const CGPoint a=ltScreen(c->x,c->z);text(p?F_(@"%d",p):@"线",a.x,a.y+(p?14:11),p?42:32,p?(i&1?WINE:0xf3ead6):(i&1?0x6d6558:0xb9b1a3),1,1);}
    {const CGPoint a=onScreen(2160,850);const CGFloat x=MIN(a.x,R-330);words(F_(@"他 %d 分",shove_score(&lt.g,0)),x,a.y,42,400,PAPER,INK,1);words(F_(@"你 %d 分",shove_score(&lt.g,1)),x,a.y+88,42,400,FRESH,WINE,1);}
    if(phase==LP_MINE&&lt.g.thrown==1){if(keyed()){NSString *w=F_(@"按住 ⟦%@⟧ 蓄力，松手弹",keyWord(ACT_OK));words(F_(@"%@\n⟦← →⟧ 挪位置、偏方向",w),R-span(w,40,1)-48,onScreen(0,square()?690:1080).y,40,900,FRESH,INK,1);}else{NSString *w=@"按住银币，往前一送";words(w,R-span(w,44,1)-53,onScreen(0,square()?730:1080).y,44,900,FRESH,INK,1);}}
    hisHand(1560,740,2140,1000,phase==LP_BEAT);
    (void)h;
}
static void ltRobot(double t){                             // 录片用：手有点准头，两回里抓一回
    if(t<robotAt)return;
    if(phase==LP_MINE){const double s=t-since;static float x,f,a;static double from;if(!lt.held){if(s>.5){const double h=shoveWay.hand,m=shoveWay.aim;shoveWay.hand=.05;shoveWay.aim=.025;shove_his(&lt.g,&x,&f,&a);shoveWay.hand=h;shoveWay.aim=m;lt.held=1;from=t;}}
        else{const float u=(t-from)/.55f;lt.x=x*easeS(u);lt.z=-SHOVE_FROM-.25f*easeS(u);if(u>1.15f)ltMine(x,f,a);}}
    else if(phase==LP_BEAT&&lt.cheat&&t-since>1.1&&hisTake==LT_BUMP){if(robotSeen++%2==0)press(K_HAND);robotAt=t+3;}
}
static const City CITY_LONDON={LONDON,{"london",260,2.36f,782,{380,0,2240,1240},{380,0,2240,1240},{380,930,720,320},{1180,840,980,200},326,66},LT_TAKE,ltDeal,ltPress,ltStep,ltDraw,ltClear,ltRobot,ltFinger,
    .name="推硬币",.rule={"各三枚银币，轮着弹，他先，你收尾。",
        "按住自己那枚，往前一送再松手：送得快，滑得远；斜着送，就斜着走。",
        "当中那格五分，往两边三分、一分。压着线、出了格，一分没有。",
        "可以撞开他的币。六枚弹完，分多的赢；一样多，算他赢。",
        "觉得他手脚不干净，就按住他的手：抓着了赔你双倍，抓错了，这把算你输。"},
    .ruleKeys={[1]="左右挪好位置，按住确定，粉线伸出去又缩回来，画到哪，大概就停到哪；松手就弹。按着的时候左右，是偏方向。"},.key=ltKey,
    .greet="请坐，阁下。推硬币，会吗？各三枚，轮着来。",.trial={"先试一局，阁下。这局不算钱。","手热了吧？那么，请下注。"},.bye={"见好就收，阁下是个明白人。我就从来学不会。","不送了，阁下。门口台阶滑。","慢走，阁下。下一杯记在我账上。"},.again={"又见面了，阁下。这个月的年金刚到。","二十万，一便士不少。请。"},.once="阁下，这个月我们玩过了。绅士一个月只破一次产。",.poor="阁下的钱袋比我的还瘪。改日吧。",
    .broke={"……好极了。一便士都没有了。","且慢，阁下。","我祖父替国王跑过腿。有一年，国王派他去荷兰，当掉一件东西，换火药。","仗打输了，国王掉了脑袋。当票还在我祖父口袋里。我父亲卖了庄园，把它赎了回来。","这件叫“三兄弟”，伊丽莎白女王戴过。最后一局，阁下，拿你那二十万赌它。"},.regain={"谢天谢地。祖父刚才在坟里翻了个身。","东西我收好，钱也回来了。接着来，阁下。"},
    .quit={"拿走吧，阁下。它戴在谁身上，都比揣在我怀里体面。","我输过一座庄园、两辆马车，还有一门好亲事。每一回我都说，这是最后一回。","输惨了，我倒能消停几天。就怕差一点赢，当晚我准又坐回来。","从今天起，我不赌了。绅士说话算话，虽然我很多年没算过了。","硬币留着。往后阁下来，谁输谁请一杯麦酒。"},
    .friend_={"啊，阁下。麦酒已经叫好了。","还是老规矩，只赌一杯。"},.guest={"%@的椅子，比伦敦的舒服。","请坐。输的人付酒钱。"},.homeless={"府上在哪儿？……没有府上？","等阁下有了自己的城，我一定登门。"},.coming={"%@？阁下亲手盖起来的？","我上一回收到请柬，国王还姓斯图亚特。","我把外套刷一刷就动身。"},
    .slipped="……袖子太长。老毛病了。",.wronged="阁下，我只是看看船。这一局算你输。",.early={"阁下，有什么事吗？","阁下，请看硬币，别看我的手。"},.toast={"他举杯，一饮而尽","这杯你请"},.last="押二十万，赌他的三兄弟",.gem="三兄弟",.gemWon="三兄弟，归你了",.about={"三颗红宝石，一颗钻石。","伊丽莎白一世戴过它。","一六四五年在荷兰当掉以后，","再没有人见过。"}};
