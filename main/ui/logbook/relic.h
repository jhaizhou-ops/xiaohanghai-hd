// 霸者之证找到以后的三幕：拿在手里抹掉最后一层土、转着看（figure/proof.inc）→ 它当年所在的地方，一整屏的画（play/landmark/plate.h 那一套）→ 海图桌上放到自己那片海；第七件放下，天亮。
// 三幕都能跳。规则和记账在 hunt.h，这里只演。画：art/wonder/proof号.jpg，出图 界面/霸者之证/当年.py；模型：model/proof/号.pack。
#include "../../figure/proof.h"
static const struct{int id;const char *when,*say;}RELIC[]={
    {148,"维京人的年代，北欧","雪地里，猎人踩着雪板，把弓举到神柱前。乌勒尔是冬天和弓箭的神，住在长满紫杉的山谷里。谁射得准，就说这张弓是跟他借的。"},
    {149,"公元前 525 年，埃及的孟菲斯","肯毕西斯打下了埃及，戴着狮头王冠走上神庙的台阶。祭司们低着头，没有人敢抬眼看他。三年以后，他死在回国的路上。"},
    {150,"公元 4 世纪，阿克斯姆","红海的象牙、黄金和香料，都要经过这个王国。国王把金印按进软泥里，这笔买卖才算数。石碑如今还立在那儿。"},
    {151,"公元前 1000 年前后，印度的大河边","火堆边的人一句一句地念，错一个音，祭祀就不算数。这些诗全靠嘴传，传了上千年。把它刻上石头的人，大概是怕有一天没人记得。"},
    {152,"12 世纪，爪哇岛上的库德里","火山一冒烟，村里人就把它挂上柱子，摆上米和花。老人说，有它在，灾祸就落不到岛上。它挂了几百年，边角都让手摸圆了。"},
    {153,"公元前 3 世纪，秦的咸阳宫","烟顺着袖子进去，沉在灯座里，满屋不呛人。始皇帝每天要看完一百多斤竹简，才肯去睡。夜深了，大殿里只亮着这一盏。"},
    {154,"8 世纪，玛雅人的神庙","月亮照进来，它就亮了。祭司说，它看得见人死以后去的地方。没有人知道它是怎么磨出来的，上面连一道刀痕也找不到。"},
    {192,"公元前 600 年前后，山里的盐湖边","哈尔舒塔人靠挖盐发了财。送葬的时候，他们拉着这辆小车走到湖边，往顶上的盘子里倒酒。酒是敬神的，车上那些小人，排的就是送葬的队伍。"},
    {193,"公元前 16 世纪，迈锡尼","国王死了，祭司把这张金脸盖在他的脸上。后来的人都说，他就是阿葛曼侬，带着一千条船去打特洛伊的那个。"},
    {194,"公元前 700 年前后，库舒王国","库舒的王从这座圣山脚下出发，去做了埃及的法老。羊头是阿门神，狮身是王。抬它的人走得很慢，一步也不敢颠。"},
    {195,"公元前 2300 年前后，阿卡得","传说萨尔贡是装在篮子里，从河上漂来的。他给人浇过园子，后来把两河的城一座座打了下来。铜像出了模子，他捧着看了很久。"},
    {196,"公元 40 年，越南的红河边","姐妹俩骑着大象起兵，一口气拿下六十五座城。姐姐做了王，妹妹替她戴上王冠。三年以后，两个人一起投了江。"},
    {197,"公元前 1200 年前后，殷","天还没亮，鼎里的肉已经熟了。王要打仗、要下雨、要生孩子，都先在这儿问过祖先。铸得起这么大一口鼎的，天下只有王。"},
    {198,"公元 1400 年前后，契慕王国","契慕人的城是泥砖砌的，墙上刻满了鱼和鸟。太阳落海的时候，王举起这把刀。它只在祭典上用，打仗的时候谁也不许碰。"}};
static int relicAt(int id){for(int i=0;i<(int)(sizeof RELIC/sizeof *RELIC);i++)if(RELIC[i].id==id)return i;return -1;}
static const double RC_SEA[7][2]={{-4,63},{19,35},{-2,-3},{68,4},{106,-7},{135,30},{-72,23}};      // 七件立在哪儿：经度、纬度。照各自那片海，北海和地中海稍微挪开，免得挨着
static void rcSeat(int area,float *x,float *y){const CGPoint p=htFar(20000+RC_SEA[area][0]/.009,10000-RC_SEA[area][1]/.009);*x=(p.x-CHART.origin.x)/CHART.size.width;*y=(p.y-CHART.origin.y)/CHART.size.height;}
static int rcPen(float *x,float *y){const uint64_t v=atomic_load(&lbPen);*x=(v>>16&0xffff)/65535.f;*y=(v&0xffff)/65535.f;return v>>63;}      // 手指在屏幕的哪里，0..1
static void rcHeard(const char *n,float v){static int hush=-1;if(hush<0)hush=getenv("SILENT")!=NULL;if(hush)fprintf(stderr,"SND %s %.2f %.3f\n",n,v,now_());}      // 不出声的检查里记下哪一刻该响什么，录片子照它贴
static void rcBell(int id){lb_sound(id);char n[8];snprintf(n,sizeof n,"#%d",id);rcHeard(n,1);}
static void rcPlay(NSString *n,float loud){                  // 抹土、放稳这些真声音，认 SILENT
    static NSMutableDictionary *kept;if(!kept)kept=[NSMutableDictionary new];AVAudioPlayer *a=kept[n];if(!a){NSError *e=nil;a=[[AVAudioPlayer alloc]initWithContentsOfURL:[NSURL fileURLWithPath:near(F(@"../figure/art/relic/%@.m4a",n))] error:&e];if(!a){NSLog(@"[证] 缺声音 %@ %@",n,e);return;}kept[n]=a;}
    a.volume=loud*lpLoud();a.currentTime=0;[a play];rcHeard(n.UTF8String,loud);
}
static void rcPage(void(^draw)(void)){dispatch_sync(easel(),^{@autoreleasepool{surface();CGContextClearRect(cx,CGRectInfinite);nHit=0;CGContextSaveGState(cx);if(draw)draw();else wash(HEX(0x000000,1));CGContextRestoreGState(cx);hand();}});}
static void rcSoft(CGFloat v,CGFloat blur,void(^draw)(void)){if(v<=.01)return;CGContextSaveGState(cx);CGContextSetAlpha(cx,v);CGContextBeginTransparencyLayer(cx,NULL);lift(0,blur,.95);draw();CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
static void rcHint(NSString *s,CGFloat a){rcSoft(a,12,^{for(int i=0;i<2;i++)text(s,960,1000,KAI,32,HEX(0xfbeecb,1),C_);});}
static int rcReady(void){                                    // 等画面读好：1 好了 0 演不成 -1 程序要退出
    const double from=now_();rcPage(nil);atomic_store(&lbOpen,1);do{const double t=proof_clock();if(t>=0)return 1;if(t<-1.5||now_()-from>5)return 0;}while(turnOver());return -1;
}
static void rcDone(void){                                   // 收场：先压黑，再撤底下的场面，不然中间会漏一眼原来的画面
    const double at=now_();double t;int go=1;while(go&&(t=(now_()-at)/.28)<1){rcPage(^{wash(HEX(0x000000,ease_(t)));});go=turnOver();}rcPage(nil);for(int i=0;i<4&&go;i++)go=turnOver();proof_close();
}
static int rcTap(int down,float x,float y){                  // 点一下（按下又很快抬起、没挪开）才算；拖着转不算
    static int was;static float ox,oy;static double at;int hit_=0;if(down&&!was){ox=x;oy=y;at=now_();}if(!down&&was)hit_=now_()-at<.4&&hypot(x-ox,y-oy)<.025;was=down;return hit_;
}
static int rcKey(int down,unsigned *b){                      // 刚按在哪个按钮上：把那个键算进去
    static int was;int got=0;if(down&&!was){float x,y;pen(&x,&y);for(int i=nHit-1;i>=0&&!got;i--)if(hit[i].what==HIT_KEY&&CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){*b|=hit[i].arg;got=1;}}was=down;return got;
}
// 一、手里。返回 -1 程序要退出
static int relicHand(LBFind *f){
    char room[96];snprintf(room,sizeof room,"ui/logbook/art/hunt/land/%s_b.webp",LAND[f->place].name);const ProofSeat one={f->item[0].id,0,0};proof_open(PROOF_HAND,room,&one,1);const int r=rcReady();if(r<1){proof_close();return r;}
    LBItem *it=&f->item[0];const char *said=f->say,*who=f->sayer;float yaw=0,pitch=0,vy=0,ox=0,oy=0;int was=0,stroke=0,out=0,onKey=0;double clean=0,drawn=-9,last=now_(),busy=last,rubbed=-9,idle=0;const double at=last;NSString *power=effect(it),*more=F(@"%@%@估价 %@",power,power.length?@"　　":@"",num(it->value));lb_pad();
    do{
        float x,y;unsigned b=lb_pad_as(0);const unsigned d=lb_held();const int down=rcPen(&x,&y);const double now=now_(),dt=MIN(.05,now-last),t=now-at,s=clean?now-clean:-1;last=now;onKey=rcKey(down,&b)||(onKey&&down);const int tapped=rcTap(down,x,y)&&!onKey;lb_tap(&(float){0},&(float){0});
        if(!clean){
            if(down&&!onKey&&t>.5){if(was){proof_rub(ox,oy,x,y,.085f);yaw+=(x-ox)*1.5f;pitch=MAX(-.5f,MIN(.6f,pitch+(y-oy)*.55f));if(hypot(x-ox,y-oy)>.004&&now-rubbed>.16){rubbed=now;rcPlay(@"brush",.5);}}else proof_rub(x,y,x+.001f,y,.085f);busy=now;}
            if(b&A_&&t>.5)stroke=16,busy=now;if(stroke){const float q=1-stroke/16.f,row=.24f+.13f*((stroke+(int)(t*3))%4);proof_rub(.28f+.44f*q,row,.28f+.44f*(q+.07f),row+.02f,.11f);yaw+=.035f;if(!(stroke%8))rcPlay(@"brush",.5);stroke--;}      // 手柄：按一下抹一把，方向键转
            yaw+=((d&RIGHT?1:0)-(d&LEFT?1:0))*1.9f*dt;pitch=MAX(-.5f,MIN(.6f,pitch+((d&DOWN?1:0)-(d&UP?1:0))*1.1f*dt));
            if(proof_bare()>.30f||(b&X_&&t>.5)){clean=now;vy=0;proof_shine();rcBell(0x31);drawn=-9;}
        }else{
            if(s<1.1){const float home=roundf(yaw/6.2831853f)*6.2831853f;yaw+=(home-yaw)*(1-exp(-dt*3.2));pitch*=exp(-dt*3.2);if(s>.55)proof_aside(1);}
            else if(down&&was&&!onKey){idle=now;vy=dt>0?(x-ox)*4.2f/dt:0;yaw+=(x-ox)*4.2f;pitch=MAX(-.7f,MIN(.8f,pitch+(y-oy)*2.0f));}
            else{vy*=exp(-dt*2.4);yaw+=vy*dt+((d&RIGHT?1:0)-(d&LEFT?1:0))*2.2f*dt;pitch=MAX(-.7f,MIN(.8f,pitch+((d&DOWN?1:0)-(d&UP?1:0))*1.4f*dt));if(d&(LEFT|RIGHT|UP|DOWN))idle=now;else if(now-idle>1.1){const float home=roundf(yaw/6.2831853f)*6.2831853f,k=1-exp(-dt*1.5);yaw+=(home+.34f*sinf((now-clean)*.55f)-yaw)*k;pitch-=pitch*k;}}      // 松手片刻，自己转回正面，轻轻晃着
            if(s>1.6&&(b&(A_|B_)||(tapped&&s>2.4))){out=1;rcBell(SE_OK);}
        }
        proof_turn(yaw,pitch);was=down;ox=x;oy=y;const double u=clean?now-clean:-1;const int moving=clean?u<3.4:t<2.6||now-busy<.8||(now-busy>3&&now-busy<4);
        if(!out&&(resized()||now-drawn>(moving?.033:1.))){drawn=now;rcPage(^{
            if(!clean){rcHint(byTouch()?@"用手指把土抹掉":by(@"A",@"把土抹掉"),ease_((t-1.0)/.7)*(now-busy<.2?0:busy>at+.5?ease_((now-busy-3)/.7):1));if(t>1.2){CGFloat x=1868;KEY(@"X",@"跳过",X_)}}
            else{riteWords(F(@"%@的霸者之证",zh(f->areaName)),it,more,u,.9,1);
                if(*said)rcSoft(ease_((u-2.3)/.7),0,^{const CGRect q=CGRectMake(126,820,560,150);pinOver(EDGE_LEFT|EDGE_BOTTOM,q,20,16);sheet(q);text(zh(who),q.origin.x+26,q.origin.y+42,BRUSH,28,WINE,L_);para([zh(said) stringByReplacingOccurrencesOfString:@"\n" withString:@""],q.origin.x+26,q.origin.y+56,508,90,24,34,INK);unpinOver();});
                if(u>1.6){CGFloat x=1868;KEY(@"A",@"它的来历",A_)}}});}
    }while(!out&&turnOver());
    rcDone();return out?1:-1;
}
// 二、当年
static int relicThen(LBFind *f){
    const int k=relicAt(f->item[0].id);if(k<0)return 1;static SVSight p;memset(&p,0,sizeof p);snprintf(p.art,sizeof p.art,"proof%d",RELIC[k].id);snprintf(p.tag,sizeof p.tag,"%s",RELIC[k].when);snprintf(p.name,sizeof p.name,"%s",zh(f->item[0].name).UTF8String);snprintf(p.say,sizeof p.say,"%s",RELIC[k].say);
    int n=0;if(f->fame>0)snprintf(p.gain[n++],sizeof p.gain[0],"势力值上升 %d",f->fame);snprintf(p.gain[n],sizeof p.gain[0],"全队经验增加 200");logbook_ruin(&p);return 1;
}
// 三、海图桌。seat 最后一个是手上这件；第七件放稳以后天亮
static int relicTable(const int *item,const int *area,int n,NSString *sea,NSString *name){
    ProofSeat q[8];for(int i=0;i<n;i++){q[i].item=item[i];rcSeat(area[i],&q[i].x,&q[i].y);}const float gx=q[n-1].x,gy=q[n-1].y;const int all=n==7;proof_open(PROOF_TABLE,"ui/logbook/art/scene/cabin.jpg",q,n);const int r=rcReady();if(r<1){proof_close();return r;}
    float x=.46f,y=.70f;double down_=0,drawn=-9,last=now_(),busy=0;const double at=last;int held=0,own=0,out=0,onKey=0,rang=0,dawned=0;proof_hold(x,y,1,0);lb_pad();
    do{
        float sx,sy;unsigned b=lb_pad_as(0);const unsigned d=lb_held();const int down=rcPen(&sx,&sy);const double now=now_(),dt=MIN(.05,now-last),t=now-at,s=down_?now-down_:-1;last=now;onKey=rcKey(down,&b)||(onKey&&down);const int tapped=rcTap(down,sx,sy)&&!onKey;lb_tap(&(float){0},&(float){0});
        if(!down_){
            float u,v;const float k=PROOF_RATIO;if(down&&!onKey&&t>.6&&proof_spot(sx,sy,&u,&v)){held=1;busy=now;x+=(u-x)*(1-exp(-dt*18));y+=(v-y)*(1-exp(-dt*18));}else held=0;
            x+=((d&RIGHT?1:0)-(d&LEFT?1:0))*.42f*dt;y+=((d&DOWN?1:0)-(d&UP?1:0))*.42f*k*dt;x=MAX(.02f,MIN(.98f,x));y=MAX(.02f,MIN(.98f,y));if(b&(A_|X_)&&t>.6)own=1;
            const float dx=gx-x,dy=(gy-y)/k,off=hypotf(dx,dy);if(own){const float go=MIN(1,(.5f+2.4f*off)*dt/MAX(off,1e-4f));x+=(gx-x)*go;y+=(gy-y)*go;}else if(off<(down?.10f:.22f)){const float go=1-exp(-dt*(off<.05f?9:3.2f));x+=(gx-x)*go;y+=(gy-y)*go;}      // 快到了自己吸过去
            const float close=powf(MAX(0,1-off/.42f),2.1f);proof_hold(x,y,.25f+.75f*MIN(1,off/.16f),.30f+.70f*close*(1+.08f*sinf(now*(3+4*close))));
            if(off<.012f){down_=now;proof_hold(gx,gy,0,1);rcPlay(@"set",.9);drawn=-9;}
        }else{
            if(s>.22&&!rang){rang=1;lb_fanfare(1);rcHeard("#51",1);}
            if(all&&s>1.5){dawned=1;proof_dawn(MIN(n+2.3f,(s-1.5)*1.03f));proof_hold(gx,gy,0,MAX(0,1-(s-1.5)));}
            const double end=all?11.4:2.6;if((b&(A_|B_|X_)||tapped)&&s>end){out=1;rcBell(SE_OK);}else if(all&&(b&(A_|B_|X_)||tapped)&&s>2&&s<9.5){down_=now-9.5;drawn=-9;}      // 点一下，直接看天亮以后
        }
        const int moving=down_?s<3.2||(dawned&&s<12.5):t<2||now-busy<.6;
        if(!out&&(resized()||now-drawn>(moving?.033:1.))){drawn=now;rcPage(^{
            if(!down_){rcHint(F(@"放到%@上",sea),ease_((t-1.0)/.7)*(held?.0:1));if(t>1.2){CGFloat x=1868;KEY(@"X",@"跳过",X_)}}
            else{const CGFloat a=ease_((s-.5)/.7),z=all?ease_((s-9.6)/1.0):0,o=all?a*(1-ease_((s-3.2)/.8)):a;
                rcSoft(o,16,^{toEdge(800,HEX(0x140a04,0),HEX(0x140a04,.72));for(int i=0;i<2;i++)text(F(@"%@的霸者之证",sea),960,948,BRUSH,76,HEX(0xffe7ad,1),C_);static NSString *const N[]={@"",@"一",@"两",@"三",@"四",@"五",@"六"};text(all?name:F(@"%@　　还有%@片海",name,N[7-n]),960,1006,KAI,30,CREAM,C_);});
                rcSoft(z,16,^{toEdge(780,HEX(0x140a04,0),HEX(0x140a04,.72));for(int i=0;i<2;i++)text(@"七片海的霸者之证，齐了",960,960,BRUSH,84,HEX(0xffe7ad,1),C_);});
                if(s>(all?11.4:2.6)){CGFloat x=1868;KEY(@"A",@"好",A_)}}});}
    }while(!out&&turnOver());
    if(rang)lb_fanfare(0);rcDone();return out?1:-1;
}
static int relicFound(LBFind *f){                            // 登岸挖开以后接着演。0 程序要退出
    if(relicHand(f)<0||relicThen(f)<0)return 0;return relicTable(f->seat,f->sea,f->seats,zh(f->areaName),zh(f->item[0].name))>=0;
}
int logbook_relics(const int *item,const int *area,int n,const char *sea,const char *name){const int was=atomic_load(&lbOpen),r=relicTable(item,area,n,zh(sea),zh(name));atomic_store(&lbOpen,was);dirty=1;return r;}      // 不是挖来的第七件（剧情里给的），只演桌上这一幕
// ---- 合图：两件小物合成一张海域地图。七张七种手法，照原版码头上那段台词 ----
enum{MG_RUB,MG_PUT,MG_ROLL};                                 // 抹、烤、浇；把一件放到另一件上；摊开
static const struct{int how,tool[2];float from[2],to[2],rate;const char *hint,*sound;}MG[7]={      // 位置是桌面坐标（figure/proof.h）；rate：抹一下留多少
    {MG_RUB,{181,0},{.42f,.20f},{0,0},.26f,"把红染料抹到羊皮纸上","dye"},{MG_RUB,{0,0},{.42f,.12f},{0,0},.055f,"拿灯火慢慢地烤这块布","burn"},{MG_PUT,{0,0},{-.10f,-.34f},{0,0},0,"把两半石板对上","stone"},{MG_PUT,{184,0},{-.40f,.05f},{.46f,0},0,"把莲叶放进水里","leaf"},
    {MG_RUB,{185,0},{.42f,.10f},{0,0},.11f,"把乳液浇到钱币上","fizz"},{MG_ROLL,{0,0},{.14f,0},{1,0},0,"把竹简翻开","bamboo"},{MG_PUT,{187,180},{.349f,.359f},{-.024f,-.040f},0,"把小刀插进刀鞘","blade"}};
static int relicMerge(LBItem *map,double wx,double wy){
    const int k=map->id-155;if(k<0||k>6)return 1;const __typeof__(MG[0]) *g=MG+k;const __typeof__(PLATE[0]) *p=PLATE+k;ProofSheet a={map->id,wx,wy,p->u,{p->line[0],p->line[1],p->line[2]},{p->land[0],p->land[1],p->land[2]},p->tint,p->cut};proof_lay(&a);
    ProofSeat q[2]={{g->tool[0],0,0},{g->tool[1],0,0}};proof_open(PROOF_DESK,"ui/logbook/art/scene/cabin.jpg",q,(g->tool[0]>0)+(g->tool[1]>0));const int r=rcReady();if(r<1){proof_close();return r?-1:0;}
    float x=g->from[0],y=g->from[1],ox=0,oy=0,gx=0,gy=0;double done=0,drawn=-9,last=now_(),busy=last,rang=-9;const double at=last;int held=0,own=0,out=0,onKey=0,lit=0;proof_hold(x,y,1,0);lb_pad();
    do{
        float sx,sy,u=0,v=0;unsigned b=lb_pad_as(0);const unsigned d=lb_held();const int down=rcPen(&sx,&sy);const double now=now_(),dt=MIN(.05,now-last),t=now-at,s=done?now-done:-1;last=now;onKey=rcKey(down,&b)||(onKey&&down);const int tapped=rcTap(down,sx,sy)&&!onKey;lb_tap(&(float){0},&(float){0});
        if(!done){
            const int on=down&&!onKey&&t>.5&&proof_spot(sx,sy,&u,&v),pad=(d&(LEFT|RIGHT|UP|DOWN))!=0;if(on&&!held)gx=g->how==MG_PUT?x-u:0,gy=g->how==MG_PUT?y-v:0;if(on||pad)busy=now;if(b&A_&&t>.5)own=1,busy=now;if(b&X_&&t>.5)own=2;
            if(pad){x+=((d&RIGHT?1:0)-(d&LEFT?1:0))*.62f*dt;y+=((d&DOWN?1:0)-(d&UP?1:0))*.62f*dt;}
            if(own==2)done=now;
            else if(g->how==MG_RUB){
                static float walk;if(!own)walk=0;int work=0;if(own){walk+=dt*(k==1?.21f:.34f);const float row=walk*6;const int n=(int)row;const float f=row-n;x=(n&1?1-f*2:f*2-1)*.30f;y=-.40f+.80f*MIN(1,walk);work=1;}else if(on){x=u;y=v;work=1;}else if(pad)work=1;
                x=MAX(-.55f,MIN(.62f,x));y=MAX(-.56f,MIN(.56f,y));
                if(work){const float l=held||own?hypotf(x-ox,y-oy):0;const int n=MIN(12,1+(int)(l/.03f));for(int i=1;i<=n;i++)proof_work(ox+(x-ox)*(l?i/(float)n:1),oy+(y-oy)*(l?i/(float)n:1),g->rate*(k==0?MIN(1,.25f+l*22):1)*(float)(dt*60)/(k==0?1:n));if(now-rang>(k==0?.24:1.6)&&(k||l>.004f))rang=now,rcPlay(U(g->sound),.6);}
                proof_hold(x,y,work?0:.35f,0);held=work;if(proof_bare()>.62f||walk>1.02f)done=now,walk=0;
            }else if(g->how==MG_ROLL){
                if(own)x+=.62f*dt;else if(on)x=MAX(x,MIN(1,(u+.42f)/.8f)*(1-exp(-dt*16))+x*exp(-dt*16));else if(pad)x+=((d&RIGHT?1:0)-(d&LEFT?1:0))*.2f*dt;x=MAX(.14f,MIN(1,x));static float clack;if(x<clack)clack=.14f;if(x-clack>.09f)clack=x,rcPlay(U(g->sound),.7);proof_hold(x,0,0,0);if(x>.965f){done=now;proof_hold(1,0,0,0);}
            }else{
                if(own){const float l=hypotf(g->to[0]-x,g->to[1]-y),go=MIN(1,(.25f+1.6f*l)*dt/MAX(l,1e-4f));x+=(g->to[0]-x)*go;y+=(g->to[1]-y)*go;}else if(on){const float e=1-exp(-dt*20);x+=(u+gx-x)*e;y+=(v+gy-y)*e;}
                if(k==6){const float a=x-g->to[0],c=y-g->to[1],in=MAX(0,a*.681f+c*.733f),off=(a*.733f-c*.681f)*MAX(0,MIN(1,(in-.485f)/.10f));x=g->to[0]+in*.681f+off*.733f;y=g->to[1]+in*.733f-off*.681f;}      // 刀尖进了鞘口，就只能顺着鞘走
                const float l=hypotf(g->to[0]-x,g->to[1]-y),close=powf(MAX(0,1-l/.52f),2.1f);if(!own&&l<(on||pad?.12f:.26f)){const float e=1-exp(-dt*(l<.05f?11:3.4f));x+=(g->to[0]-x)*e;y+=(g->to[1]-y)*e;}      // 越近越亮，快到了自己吸过去；松了手离得不远，也自己合上
                proof_hold(x,y,.10f+.90f*MIN(1,l/.30f),close);if(l<.010f)done=now;held=on;
            }
            if(done){if(g->how==MG_PUT)proof_hold(g->to[0],g->to[1],0,1);if(k==2||k==6)proof_flash();rcPlay(k==2?@"lock":k==6?@"sheath":k==3?@"drop":U(g->sound),1);drawn=-9;}
            ox=x;oy=y;
        }else{
            const double lead_=k==6?.25:k==3?.5:.1,span=k==3?2.6:k==2?1.7:1.2;proof_step(ease_((s-lead_)/span));if(!lit&&s>lead_+span*.55)lit=1,rcBell(0x31);
            const double end=lead_+span+.9;if((b&(A_|B_|X_)||tapped)&&s>.8){if(s>end)out=1,rcBell(SE_OK);else done=now-end-.01,drawn=-9;}
        }
        const int moving=done?s<6:t<2||now-busy<.7||(now-busy>4&&now-busy<5);
        if(!out&&(resized()||now-drawn>(moving?.033:1.))){drawn=now;rcPage(^{
            if(!done){rcHint(U(g->hint),ease_((t-.9)/.7)*(now-busy<.2&&t>1?0:busy>at+.5?ease_((now-busy-4)/.7):1));if(t>1.2){CGFloat x=1868;KEY(@"X",@"跳过",X_)}}
            else{const double z=k==3?2.4:k==2?1.6:1.2;rcSoft(ease_((s-z)/.7),16,^{toEdge(840,HEX(0x140a04,0),HEX(0x140a04,.76));for(int i=0;i<2;i++)text(zh(map->name),960,964,BRUSH,70,HEX(0xffe7ad,1),C_);text([zh(map->text) stringByReplacingOccurrencesOfString:@"\n" withString:@""],960,1014,KAI,28,CREAM,C_);});
                if(s>z+1){CGFloat x=1868;KEY(@"A",@"收好",A_)}}});}
    }while(!out&&turnOver());
    rcDone();return out?1:-1;
}
int logbook_merge(LBItem *map,double x,double y){const int was=atomic_load(&lbOpen),r=relicMerge(map,x,y);atomic_store(&lbOpen,was);dirty=1;return r>0;}
