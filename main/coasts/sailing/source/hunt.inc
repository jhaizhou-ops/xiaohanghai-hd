// ---------- 寻宝：瞭望手喊话、点岸边放下小艇 ----------
// 要找什么由内核算好，出海时写在 hunt_put 那张清单里：听说过还没到手的宝物、残片拼齐的古老地图、原版的探索半径。
// 这边只管「船到了没有」。点了岸边就把编号递过去（core_land），画面交给内核去演登岸、挖沙、得宝和记账，演完它再睡下。
struct Trove{int id;passage::V at;double w,h;int guard;passage::V grave;double ring;};       // 世界坐标。古老地图是一个框，at 是正中，w、h 是半宽半高；传闻里的宝物是一个点，grave 是它埋的地方，at 是离它最近、船到得了的岸边，离 grave 不到 ring 就是船能到的最近处
static std::vector<Trove> troves;static double troveReach;static int troveFight=-1;
static int doorHot,doorPick,doorKind[6];                                // 大本营的牌子：指着哪一间、每块是哪一间
static int troveNow=-1,troveBeast;static string troveFigure;static int troveKept;static bool troveIdol,troveLand,troveGift;static passage::V troveShore,troveFrom;static int troveZoom=1;
constexpr double troveUnit=passage::cell/16;                    // 原版坐标 16 是海图一格
static passage::Ashore ashore;                                  // 小艇从哪儿上岸，见 ashore.hpp
-(void)readTroves {
    troves.clear();troveNow=-1;troveBeast=0;troveFigure.clear();char *text=core_hunt();NSString *s=text?@(text):@"";free(text);
    for(NSString *l in [s componentsSeparatedByString:@"\n"]){
        int id,g=208;double a,b,c,d,r;const char *t=l.UTF8String;
        if(!strncmp(t,"figure ",7))troveFigure=t+7;
        else if(sscanf(t,"kept %d %d",&id,&g)==2){troveKept=id;troveIdol=g;}
        else if(sscanf(t,"reach %lf",&r)==1)troveReach=r*troveUnit;
        else if(sscanf(t,"item %d %lf %lf",&id,&a,&b)==3){const passage::V grave=passage::V{a,b}*troveUnit;double ring;const auto at=ashore.landing(sea->nav.sea,grave,ring);troves.push_back({id,at,0,0,0,grave,ring});}
        else if(sscanf(t,"map %d %lf %lf %lf %lf %d",&id,&a,&b,&c,&d,&g)==6)troves.push_back({id,passage::V{(a+c)/2,(b+d)/2}*troveUnit,(c-a)/2*troveUnit,(d-b)/2*troveUnit,g==208?0:g,{},0});
    }
    fprintf(stderr,"HUNT %zu within %.0f\n",troves.size(),troveReach);
}
// 赶路赶在高处：前头有没到过的城、没见过的村庄，水手喊一声，用原版的原话。船自己慢一慢，镜头往那边偏一点；不理就接着赶。一处一趟只喊一回。名胜另有一套（wonder.inc）
// 喊得密了反而没人听：两回之间至少隔 8 秒、半天航程；一片没去过的岸只喊最近的一处，它周围 Shore 以内的也算喊过了。岸上的高旗照样立着
-(void)callOut {
    constexpr double Shore=1500,Rest=8,Leg=45;static array<bool,CHART_SITES> told{};static double until=0,quiet=0,sailed=-1e9;static int at=-1,seat=0;
    const double now=CACurrentMediaTime();if(!sea)return;auto &n=sea->nav;if(n.berthed){told.fill(false);return;}
    if(at>=0&&(now>until||troveNow>=0||sailSeen||hud->chart||n.easy())){if(troveNow<0&&!sailSeen)hud->hailOn=NO;at=-1;}
    if(at<0){
        if(troveNow>=0||sailSeen||hud->hailOn||sea->lofted97<.3||frozen||townTask||n.lull>0||n.easy()||now<quiet||(n.time>=sailed&&n.time<sailed+Leg))return;
        const double sight=520+1.15*n.speed*n.haste;double least=sight;auto fresh=[&](int i){return !n.discovered[i]&&!(i<97&&n.shut[i]);};
        for(int i=0;i<CHART_SITES;i++){if(told[i]||!fresh(i))continue;const auto d=passage::rel(n.sea.ports[i].town,n.pos);const double l=d.len();if(l<least&&d.dot(passage::unit(n.course))>-.2*l)least=l,at=i;}
        if(at<0)return;int hushed=0;for(int i=0;i<CHART_SITES;i++)if(fresh(i)&&!told[i]&&passage::rel(n.sea.ports[i].town,n.sea.ports[at].town).len()<Shore)told[i]=true,hushed++;
        until=now+3.6;quiet=now+Rest;sailed=n.time;seat=0;if(!n.riding())n.lull=2.4;const auto d=passage::rel(n.sea.ports[at].town,n.pos);if(!n.cameraRig.still())n.cameraRig.glance(n.view+.45*passage::delta(d.angle()+M_PI_2,n.view)),n.cameraRig.peek=2.6;
        fprintf(stderr,"CALL %d %.0f away day %.2f with %d\n",at,least,n.time/90,hushed-1);
    }
    // 字写在船边；那儿正插着旗就换一边、挪高挪低，挑一处不压旗的。挑定了只要没压上就不动
    const NSSize z=self.sheet;const CGPoint deck=[self glass:sea->p.focus.x deep:sea->p.distance up:0],to=[self spot:n.sea.ports[at].town];const bool near=to.x>deck.x-40;const float unit=sea->p.chart.z;
    put97(hud->hail.text,at<97?@"提督，看见城市了！":@"看见村庄了！");hud->hail.big=1;
    auto write=[&](int k){const bool left=near^(k&1);const double dy[4]={-60,-150,90,170},top=(sv_tight()?575.:490.);      // 上头是日志和工具条，不许写上去
        hud->hail.flip=!left;hud->hailAt=CGPointMake(clamp(deck.x,left?700.:120.,left?z.width-60:z.width-700.),clamp(deck.y+dy[k/2],top,max(top,z.height-420.)));
        const CGPoint o=sv_callAt(&hud->hail);const CGSize r=sv_frame(SV_HAIL).size;const CGRect words=CGRectMake(hud->hailAt.x-o.x,hud->hailAt.y-o.y,r.width,r.height);double over=0;
        for(int i=0;i<sea->flying97;i++){const auto &f=sea->flown97[i];const CGPoint a=[self glass:(f.x-.55*f.tall)*unit deep:f.z*unit up:(f.up+1.06*f.tall)*unit],b=[self glass:(f.x+.55*f.tall)*unit deep:f.z*unit up:(f.up+.55*f.tall)*unit];const CGRect c=CGRectIntersection(words,CGRectMake(a.x,a.y,b.x-a.x,b.y-a.y));if(!CGRectIsNull(c))over+=c.size.width*c.size.height;}
        return over;};
    if(write(seat)>0){double best=1e18;int k=seat;for(int i=0;i<8;i++)if(const double o=write(i);o<best)best=o,k=i;write(seat=k);}
    hud->hailOn=YES;
}
-(bool)strand:(passage::V)at {                               // 古老地图只圈了一片海岸：小艇在离船最近的岸上去
    using namespace passage;auto &water=sea->nav.sea;
    for(double d=8;d<=troveReach;d+=4)for(int i=0;i<48;i++){V p=at+unit(i*M_PI/24)*d;if(water.shore(p)<.5){troveShore=p;return true;}}
    return false;
}
-(void)lookOut {                                             // 每十分之一秒看一眼
    [self signDoors];hud->land=NO;
    if([self sailsUp]){troveNow=-1;sea->glimpse97=false;return;}                 // 敌队在前，岸上的事先放一放
    auto &n=sea->nav;int found=-1;double best=1e18;bool soon=false;      // soon：照眼下这样开，刹住以前就进圈了。快进时先慢下来，免得一晃就过
    if(!n.berthed&&!n.hunting&&townAsleep)for(size_t i=0;i<troves.size();i++){
        auto &t=troves[i];auto q=passage::rel(t.at,n.pos);double d=q.len(),from=troveReach;if(const auto g=passage::rel(t.grave,n.pos);t.w<=0&&g.len()-max(troveReach,t.ring)<d-troveReach)q=g,d=g.len(),from=max(troveReach,t.ring);      // 照原版从埋的地方量半径，船能到的最近处也算；登岸的地方够得着一样喊
        const double slack=t.id==troveNow?1.25:1;   // 喊过了就别因为船晃一下又收回去
        bool in=t.w>0?fabs(q.x)<=t.w&&fabs(q.y)<=t.h&&n.sea.shore(n.pos)<troveReach*slack:d<=from*slack;if(in&&d<best)best=d,found=int(i);
        if(const double run=n.speed*n.haste/2.2;!in&&run>60){const auto o=q-passage::unit(n.course)*clamp(q.dot(passage::unit(n.course)),0.,run+40);soon|=t.w>0?fabs(o.x)<=t.w&&fabs(o.y)<=t.h&&n.sea.shore(n.pos+q-o)<troveReach:o.len()<from*.9;}
    }
    sea->glimpse97=found>=0||soon;
    if(found<0){troveNow=-1;hud->hailOn=hud->boatOn=NO;troveBeast=0;return;}
    auto &t=troves[found];bool fresh=t.id!=troveNow;
    if(fresh||passage::rel(n.pos,troveFrom).len()>6){troveFrom=n.pos;troveShore=t.at;troveLand=t.w>0?[self strand:n.pos]:true;if(t.w<=0&&passage::rel(t.at,n.pos).len()>troveReach)troveShore=passage::Ashore::strand(n.sea,n.pos,t.grave);}
    auto q=passage::rel(troveShore,n.pos);
    if(fresh){                                               // 刚望见：倍速收回来，视线转过去
        troveNow=t.id;if(!n.cameraRig.still()&&q.len()>1)n.cameraRig.glance(n.view+passage::delta(q.angle()+M_PI_2,n.view));
        fprintf(stderr,"HAIL %d at %.0f,%.0f shore %.0f\n",t.id,n.pos.x,n.pos.y,q.len());
    }
    auto &p=sea->p;NSSize z=self.sheet;double size=sea->unit(sea->caravel),m=1.015*MIDDLE_H/p.distance*size;const CGPoint deck=[self glass:p.focus.x deep:p.distance up:0];
    double sx=deck.x,sy=deck.y-15*m;CGPoint a=[self spot:troveShore];
    BOOL see=a.x>70&&a.x<z.width-70,left=!see||a.x>sx-40;
    sx=clamp(sx,left?700.:120.,left?z.width-60:z.width-700.);sy=clamp(sy,260.,z.height-420.);
    put97(hud->hail.text,t.guard?@"提督！水里有怪物守着！":@"提督！岸上有古迹！");hud->hail.big=1;hud->hail.flip=!left;hud->hailAt=CGPointMake(sx,sy);hud->hailOn=YES;
    const bool risen=t.guard>=0xca&&t.guard<=0xcd&&!sea->strangers97;put97(hud->boat.text,hand_now()==HAND_PAD?[NSString stringWithFormat:@"⟦%s⟧　%@",hand_word(ACT_OK),risen?@"迎战怪物":@"放下小艇"]:risen?@"点水面　迎战怪物":@"点岸边　放下小艇");hud->boat.big=0;hud->boat.flip=a.x>z.width-460||(a.x>z.width-800&&a.y>z.height-560);   // 别压着罗盘
    hud->boatAt=a;hud->boatOn=hud->land=see&&troveLand&&(!t.guard||risen);
    if(risen&&!troveBeast&&!battleReady&&!engaged.load()){      // 趁还没开打先把那场海战造好
        troveBeast=t.guard;Meeting97 m;{std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->prowler=t.guard;sea->adrift=false;sea->carvedHere=troveFigure;m=sea->meeting97(weather);sea->prowler=0;}
        m.demo=getenv("DUEL_DEMO");battle97Prepare(&m);battleReady=YES;
    }
}
-(CGPoint)spot:(passage::V)at {                              // 海面上一点落在画面哪里，坐标轴同 seaEye：画面右边是 view，往里是 view-90°；在身后就放到画外
    auto &p=sea->p;auto q=passage::seaEye(passage::rel(at,sea->nav.pos),sea->nav.view);double k=p.scale/.699,depth=q.y*k+p.focus.y,side=q.x*k+p.focus.x;
    if(depth<p.distance*.35)return CGPointMake(-999,0);return [self glass:side deep:depth up:0];
}
-(BOOL)onStrand:(NSPoint)u {return hud->boatOn&&!sea->nav.berthed&&(hypot(u.x-hud->boatAt.x,u.y-hud->boatAt.y)<(hud->boat.big?150:90)||(hud->boat.big?fabs(u.x-hud->boatAt.x-(hud->boat.flip?245:-245)*sv_scale())<120*sv_scale()&&fabs(u.y-hud->boatAt.y+110*sv_scale())<50*sv_scale():fabs(u.x-hud->boatAt.x-(hud->boat.flip?-215:215)*sv_scale())<190*sv_scale()&&fabs(u.y-hud->boatAt.y-95*sv_scale())<50*sv_scale()));}
// 打完海怪：赢了就能登岸；经验、被吃掉的船首像、白鲸像由内核照原函数记账。同一笔账挂到战利品墙上。
-(void)settle:(const Parting97&)end into:(SVReport&)r {
    static const int worth[4]={90,80,70,100};const int k=end.beast-0xca;const bool won=end.result==1,wiped=sea->wiped103;
    const bool ate=end.eaten&&end.result!=2&&!wiped&&!troveFigure.empty(),gift=!wiped&&troveIdol&&k==3&&(won||end.gone);   // 旗舰沉了，船首像也跟着没了，不另记
    r.gold=0;r.prey.was=end.was;r.prey.bites=end.nips;r.prey.exp=worth[k];r.prey.gift=gift;r.prey.gone=end.gone;r.prey.adrift=troveFight<-1;if(won)troveKept|=1<<k;r.prey.kept=troveKept;if(ate)put97(r.prey.ate,word(troveFigure));
    sv_scene(end.shot,1084,824);free(end.shot);
    if(won)for(auto &t:troves)if(t.id==troveFight)t.guard=0;
    if(ate||won||gift||end.gone)core_beast(troveFight,won,ate,gift);
    if(gift)troveIdol=false,troveGift=true;
    if(ate||end.result==2)troveFigure.clear();
    fprintf(stderr,"BEAST over %d kind=%d result=%d bites=%d was=%d left=%d eaten=%d gift=%d kept=%d\n",troveFight,k,end.result,end.nips,end.was,r.ship[0].hp,int(ate),int(gift),troveKept);troveFight=-1;troveBeast=0;
    if(wiped)[self readTroves];                            // 退回上次出海的时候，守着的怪物也还在
}
-(BOOL)unwrap {                                              // 战报看完了，手上有刚得的白鲸像：画面交给内核，揭开它（figure/gain.inc），看完再接着走
    if(!troveGift||townTask||!townAsleep)return NO;if([self onDuty:^{[self unwrap];}])return YES;auto &n=sea->nav;troveGift=false;
    fprintf(stderr,"GIFT at %.0f,%.0f\n",n.pos.x,n.pos.y);n.manual();n.sail=n.speed=0;hud->hailOn=hud->boatOn=NO;halted=frozen=YES;townTask=YES;townAsleep=NO;[self freshWatch];core_land(LAND_GIFT,[self idle]);return YES;
}
-(BOOL)lower {                                               // 放下小艇
    if([self formLine])return YES;auto &n=sea->nav;if(troveNow<0||!hud->boatOn||townTask||!townAsleep)return NO;if([self onDuty:^{[self lower];}])return YES;
    for(auto &t:troves)if(t.id==troveNow&&t.guard){          // 水里那只还在：先打
        {std::lock_guard<std::recursive_mutex> lock(sceneGate);if(sea->strangers97)return NO;sea->prowler=t.guard;sea->adrift=false;sea->carvedHere=troveFigure;sea->engaged97=true;}
        fprintf(stderr,"BEAST %x for %d\n",t.guard,t.id);troveFight=t.id;hud->hailOn=hud->boatOn=NO;[self engage];return YES;
    }
    fprintf(stderr,"LAND %d at %.0f,%.0f\n",troveNow,n.pos.x,n.pos.y);
    n.manual();n.sail=n.speed=0;hud->hailOn=hud->boatOn=NO;halted=frozen=YES;townTask=YES;townAsleep=NO;[self freshWatch];
    core_land(troveNow,[self idle]);
    troveNow=-1;[self refreshRoute];[self strikeSea];return YES;
}
