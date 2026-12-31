// 卡利卡特 · 三碗藏珠。规则在 bowls.h。碗和手是片子里真换的，一段换两只、头尾同一个姿势，一段接一段放；珠子是程序画的，碗掀起来才露。
#include "bowls.h"
enum{KL_SWAP=OWN,KL_FAKE=OWN+6,KL_HAND=OWN+7,KL_UP=OWN+13,KL_DOWN=OWN+16,KL_PALM=OWN+19,KL_UNPALM,KL_LAUGH,KL_FAKELM,KL_FAKEMR};
static const Take KL_TAKE[]={SHARED(0),{"caught",56},{"doubt",56},{"swapLMa",19},{"swapLMb",19},{"swapMRa",19},{"swapMRb",19},{"swapLRa",19},{"swapLRb",19},{"fake",19},{"sitLM",19},{"sitMR",19},{"lmSit",19},{"mrSit",19},{"lmMR",19},{"mrLM",19},{"upL",39,0,1},{"upM",39,0,1},{"upR",39,0,1},{"downL",39,0,1},{"downM",39,0,1},{"downR",39,0,1},{"palm",39},{"unpalm",39},{"laugh",56},{"fakeLM",19},{"fakeMR",19}};      // fakeLM、fakeMR 手扶着左中、中右时的假动作
enum{KP_SHOW=P_OWN,KP_MIX,KP_TEASE,KP_PICK,KP_LIFT,KP_TRUTH};
enum{KK_BOWL=K_OWN};
static const float KL_OFF[3]={.44f,.77f,.35f},KL_ON[3]={.70f,.60f,.73f};      // 掀碗那段原速放到几秒碗沿离桌、扣碗那段几秒碗落桌（左中右，2026-12-24 逐格量的）。声音掐着这两下，换了片子要重新量
static const float KL_X[3]={1240,1564,1872};               // 三只碗正中在底图哪一列
enum{KL_SIT,KL_LM,KL_MR};                                   // 两只手扶着哪两只：外边两只、左中、中右。要换哪两只，手得先挪过去
static struct{Bowls g;int i,cheat,pick,up,seen,hand,rang,next;float lift;double due,roll;}kl;        // i 换到第几下；up 正掀着哪只（-1 没有）；seen 这一只底下有没有珠子
static void klClear(void){bead.show=0;kl.up=-1;}
static void klLift(int w){kl.up=w;kl.seen=!kl.g.palmed&&w==kl.g.at;kl.rang=0;kl.due=0;act(KL_UP+w,kl.lift);}
static void klUp(int w,float rate){kl.lift=rate;kl.roll=0;klLift(w);}
static void klOpen(int w){                                  // 揭晓：半秒鼓点，最后一下碗正好离桌。碗动得早的先等一等，动得晚的鼓晚一点起
    kl.lift=1.05f;const float off=KL_OFF[w]/kl.lift;kl.next=w;kl.due=clock_+fmaxf(0,.5f-off);kl.roll=clock_+fmaxf(0,off-.5f)+1e-6;
}
static void klDeal(void){kl.g.seed=luck_^(uint64_t)(rnd()*1e15);bowls_deal(&kl.g);kl.i=kl.cheat=kl.hand=0;kl.pick=-1;klUp(BOWL_M,1.5f);go(KP_SHOW);}
static int klHand(int to,float rate){                      // 把手挪到 to 那两只上；已经在那儿就返回 0
    static const int T[3][3]={{-1,0,1},{2,-1,4},{3,5,-1}};if(kl.hand==to)return 0;act(KL_HAND+T[kl.hand][to],rate*1.25f);kl.hand=to;return 1;
}
static int klMix(void){                                    // 接着放下一段：要么挪手，要么换碗。都换完、手也回到外边两只了，返回 0
    if(kl.i>=kl.g.n)return klHand(KL_SIT,2);const int m=kl.g.moves[kl.i];const float r=bowls_rate(&kl.g,kl.i);const int near=m==3&&kl.hand!=KL_SIT;if(!near&&klHand(m==0?KL_LM:m==1?KL_MR:KL_SIT,r))return 1;
    act(near?KL_FAKELM+(kl.hand==KL_MR):m==3?KL_FAKE:KL_SWAP+m*2+(rnd()<.5),r);kl.g.at=bowls_after(kl.g.at,m);ring(N_GLIDE,.8f+.03f*kl.i);kl.i++;return 1;
}
static void klPress(int k){
    if((phase==KP_TEASE||phase==KP_PICK)&&k==K_HAND&&!caught_&&!wrong){caught(kl.cheat);return;}
    if((phase==KP_PICK||(phase==KP_TEASE&&held()>.5f))&&k>=KK_BOWL&&k<KK_BOWL+3&&!caught_&&!wrong){kl.pick=k-KK_BOWL;klOpen(kl.pick);go(KP_LIFT);}
}
static void klEnd(void){bowls_settle(&kl.g,kl.pick);settle(kl.g.won,0,kl.g.won?kl.g.palmed?@"空的":@"猜错了":@"猜中了");act(mood_,1.15f);}
static void klStep(double t,float dt){(void)dt;
    if(phase<P_OWN&&phase!=P_PAY){bead.show=0;return;}const int lifting=hisTake>=KL_UP&&hisTake<KL_UP+3,lowering=hisTake>=KL_DOWN&&hisTake<KL_DOWN+3;
    bead.show=kl.up>=0&&kl.seen&&(lifting||lowering);if(kl.up>=0)bead.at=spot(KL_X[kl.up]-4,934);if(lowering&&acted(.1f)){bead.show=0;kl.up=-1;}
    if(kl.roll&&clock_>=kl.roll){kl.roll=0;ring(N_ROLL,1);}if(kl.due&&clock_>=kl.due)klLift(kl.next);
    if(lifting&&!kl.rang&&clock_-now->at>KL_OFF[kl.up]/kl.lift){kl.rang=1;if(phase==KP_LIFT)ring(kl.seen?N_FOUND:N_EMPTY,1);else{ring(N_LIFT,1);if(kl.seen)ring(N_SEED,.8f);}}
    if(lowering&&kl.rang==1&&kl.up>=0&&clock_-now->at>KL_ON[kl.up]/1.7f){kl.rang=2;ring(N_BOWL,1);}
    if(phase==KP_SHOW){if(lifting&&acted(-.55f))act(KL_DOWN+BOWL_M,1.7f);else if(lowering&&acted(.05f)){bead.show=0;kl.up=-1;klMix();go(KP_MIX);}}
    else if(phase==KP_MIX){if(acted(.03f)&&!klMix()){{kl.cheat=!trial_&&bowls_tempted(&kl.g);if(kl.cheat){act(KL_PALM,1.3f);}else if(rnd()<bowlsWay.laugh)act(KL_LAUGH,1.3f);else idle();go(KP_TEASE);}}}
    else if(phase==KP_TEASE||phase==KP_PICK){
        if(caught_||wrong){if(held()>1.7f){if(!caught_)kl.g.won=1;settle(!caught_,0,nil);act(mood_,1.15f);}return;}
        if(hisTake==KL_PALM&&acted(.02f)){kl.g.palmed=1;act(KL_UNPALM,1.4f);}else if((hisTake==KL_UNPALM||hisTake==KL_LAUGH)&&acted(.02f))idle();if(phase==KP_TEASE&&held()>1.1f)go(KP_PICK);}
    else if(phase==KP_LIFT){if(lifting&&acted(-.7f)){if(!kl.seen&&!kl.g.palmed){act(KL_DOWN+kl.pick,1.8f);go(KP_TRUTH);}else klEnd();}}      // 没猜中：把珠子真在哪只底下也掀给你看。珠子捏走了的，他只说一声“空的”，不肯再掀
    else if(phase==KP_TRUTH){if(lowering&&acted(.05f))klUp(kl.g.at,1.5f);else if(lifting&&acted(-.5f))klEnd();}
}
static void klDraw(CGFloat R){(void)R;
    if((phase==KP_PICK||phase==KP_TEASE)&&!caught_&&!wrong){lead=KK_BOWL+1;if(phase==KP_PICK)telling(@"珠子在哪只底下？",52,INK);for(int i=0;i<3;i++){const CGPoint a=onScreen(KL_X[i]-125,760),b=onScreen(KL_X[i]+125,1010);spotHit(CGRectMake(a.x,a.y,b.x-a.x,b.y-a.y),KK_BOWL+i);}
    }hisHand(1975,700,2240,990,phase==KP_TEASE||(phase==KP_PICK&&(hisTake==KL_PALM||hisTake==KL_UNPALM||hisTake==KL_LAUGH)));
}
static void klRobot(double t){                             // 录片用：十回里盯得住八回，两回使坏抓一回
    if(t<robotAt)return;if(phase==KP_TEASE&&kl.cheat&&hisTake==KL_PALM&&t-now->at>.75){if(robotSeen++%2==0)press(K_HAND);robotAt=t+2;}
    else if(phase==KP_PICK&&held()>.9f){press(KK_BOWL+(rnd()<.8?kl.g.at:(kl.g.at+1)%3));robotAt=t+1;}
}
static const City CITY_CALICUT={CALICUT,{"calicut",600,2.07f,811,{520,0,2380,1240},{520,0,2380,1240},{500,1000,640,260},{1140,760,840,200},280,66},KL_TAKE,klDeal,klPress,klStep,klDraw,klClear,klRobot,NULL,
    .name="三碗藏珠",.rule={"珠子先亮给你看，扣进当中那只碗。",
        "他两只两只地换，越换越快。盯紧珠子那只。",
        "停下来，点一只。珠子在底下，你赢；不在，他赢。",
        "觉得他手脚不干净，就按住他的手：抓着了赔你双倍，抓错了，这把算你输。"},
    .greet="来来来，坐！一颗珠子，三只碗，天底下最公道的买卖。",.trial={"先变一回给您看，不要钱！","看明白啦？下一回可要真金白银。"},.bye={"哎，这就走？我的手刚热呢！","走好走好！回去练练眼力。","贵客慢走！下回我变个新的。"},.again={"您又来啦！我这双手，这个月还没热呢。","二十万，换个手气，来不来？"},.once="贵客，这个月咱们玩过啦。再玩，我师父要从坟里出来打我手心。",.poor="您那荷包，比我的碗还空。改天，改天。",
    .broke={"……咦？我的钱呢？这回可真不是我变没的。","等等，等等！还有一样。","有个比贾普尔的老兵，输急了，拿它抵账，说是玻璃。","我信了三年。后来晓得，那是毗奢耶那伽罗的国王，缀在马头上的。城破那年丢的。","最后一回！您赢，它归您。我赢，二十万还我。"},.regain={"哎哟！心都跳到嗓子眼了。","收好收好。来，接着来！"},
    .quit={"拿去吧。这回我没变戏法，是真给您。","我这双手，骗过香料商，骗过船长，骗过一个传教士三回。","骗来的钱，当晚就让别人赢走了，一个子儿也没存下。","我师父早就劝过我，手再快，也快不过追债的。","往后我只变戏法，不赌。您来，我给您变，猜错了，罚酒一杯。"},
    .friend_={"贵客来啦！今天不收钱，收酒。","猜错了，您喝。猜中了，我喝。"},.guest={"%@的风大，差点把我的珠子吹跑。","坐！碗我带来了。"},.homeless={"上您家变戏法？您家在哪儿呀？","等您有了自己的城，喊一声，我连夜赶路。"},.coming={"%@？您自己盖的？比我变的还大！","从来是我在街边，等人停下来看我。头一回有人请我进门。","我把三只碗擦亮了就来。"},
    .slipped="……嘿，这珠子自己跳上来的。",.wronged="您瞧，两手空空。这一回算您输啦。",.early={"哎哟，贵客，您吓我一跳！","您看碗呀，看我的手做什么？"},.toast={"他一仰脖子，喝得精光","这杯您喝"},.last="押二十万，赌他的钻石",.gem="毗奢耶那伽罗的钻石",.gemWon="鸡蛋大的钻石，归你了",.about={"缀在国王坐骑的额前。","一五六五年城破，","归了比贾普尔，","往后再没有记载。"}};
