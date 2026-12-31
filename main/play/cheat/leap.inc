// 金手指的瞬间移动（作者 2026-12-26：“可以点击任何海面可移动位置瞬间抵达”）。由 voyage.inc 引入
// 它不顶替自动航行（作者 同日：“只是玩家部分时候会使用的一个增强功能，你别给这个直接顶了”）：点海面、点城，船照旧开过去，底下纸条上多一项「瞬间移动」；海图上选好港、名胜，或者点一片海，大按钮分两半，左边自动起航，右边瞬间移动
// 只落在船真开得到的海面，深浅问航行自己那份（Ocean::distance）；陆地、浅滩点了不动，说一句。去港口是落在港外，船头朝着它，进不进由玩家按「入港」，和自己开过来一样。
// 靠着港、说好了要打、内核正说着话，都不许用。日子不走，水粮不耗；到了以后该碰上的（名胜、补给站、宝物、敌港）照常由原来那几处自己认；在海上碰见谁才演的剧情，落地那一班补判（watch.h 的 leapMeet）。
// 换地方照 town.inc 的 turnTo：海面原地重新铺 45 格，船队照旗舰的新位置重排；一层雾盖住，岸上的东西装好才开
-(BOOL)leaps {return sea&&sea->ledger103&&!sea->nav.berthed&&sea->cheats103>>CH_LEAP&1;}
// 点中的地方开得到就是那儿；reach 是海图上点得不准，最多挪多远。海图上够深的 1866292 格，从各座港往外漫全漫得到（2026-12-26 数过），没有去了出不来的水
static bool leapSpot(const passage::Ocean &o,passage::V to,double reach,passage::V &at){
    using namespace passage;auto good=[&](V p){return p.y>=cell*2&&p.y<=cell*(H-3)&&o.distance(p)>keel+6;};
    for(double r=0;r<=reach;r+=12)for(int a=0;a<(r>0?24:1);a++){V p=to+unit(a*M_PI/12)*r;p.x-=floor(p.x/period)*period;if(good(p)){at=p;return true;}}return false;
}
// 一座港的港外：锚地朝海那边一百来米，望得见锚地、开得进去，纸条上给得出「入港」（Pilot::Offer 以内）
static bool leapOffing(const passage::Ocean &o,int port,passage::V &at){
    using namespace passage;const auto &s=o.ports[port];for(double r:{120.,100.,80.,60.,40.})for(int k=0;k<13;k++){const V p=s.road+unit(s.phi+M_PI/2+(k&1?-1:1)*((k+1)/2)*M_PI/12)*r;if(o.distance(p)>keel+10&&o.clear(p,s.road,keel)){at=p;return true;}}return false;
}
// ---------- 到岸页 ----------
// 画在 arrive.h，这里让它动：海图慢慢推近，红线照海上的路划过来（lane.hpp），船跟着到，纸浮上来写着到了哪儿，盖下火漆。岸景在它底下装；最少演 2.75 秒，路长的到 3.1 秒，点一下提前走。hud 的图层里最上面那一层
static bool leapDone,leapRung;static int leapRings;         // 这一趟真换了地方；生效的一声响过；一共响过几回（走查数）
-(void)leapCheer {if(!leapDone||leapRung)return;leapRung=true;leapRings+=[self homeSound:HS_DONE]!=nil;[self homeRing:HS_DONE];fprintf(stderr,"LEAP rings %d\n",leapRings);}
static double lingers;                                      // 路长的，这一页多演的那一点
static CALayer *arrival;static double arrivedAt;            // 正演着的那一页；几时盖严的，0 还没有
static NSString *F_(NSString *f,...){va_list v;va_start(v,f);NSString *s=[[NSString alloc]initWithFormat:f arguments:v];va_end(v);return s;}
-(SVArrive)arrival:(passage::V)at port:(int)port mark:(int)mark {
    using namespace passage;SVArrive a{};auto &n=sea->nav;auto put=[](char *d,size_t z,NSString *s){strlcpy(d,s.UTF8String?:"",z);};
    a.hull=hud->fame?100+hud->fame:hud->hull;a.x=at.x/cell;a.y=at.y/cell;a.x0=n.pos.x/cell;a.y0=n.pos.y/cell;put(a.tag,sizeof a.tag,@"到了");CoreBooks b;core_books(&b);
    NSString *where=b.blind?@"":sv_geo(a.x,a.y),*gap=@"　　";const auto join=[&](NSString *s){return where.length&&s.length?[@[s,where] componentsJoinedByString:gap]:where.length?where:s;};      // 测量不出船位的，不写经纬度
    if(port>=0){put(a.name,sizeof a.name,word(n.sea.ports[port].name));put(a.sub,sizeof a.sub,join(port<RULES_PORTS?@"船在港外，点「入港」靠岸":@"船在岸外"));return a;}
    if(mark>=0){const char *name=MARKS[mark].wonder>=0?WONDER[MARKS[mark].wonder].name:"";for(auto &s:SIGHT)if(!strcmp(s.key,MARKS[mark].name))name=s.name;if(mark==Sea::endMark(0))name="冰里的船";if(mark==Sea::endMark(1))name="无名礁";put(a.name,sizeof a.name,@(name));put(a.sub,sizeof a.sub,where);return a;}
    int near=-1;double least=1e18;for(int i=0;i<int(n.sea.ports.size());i++)if(!n.unseen(i))if(const double d=rel(n.sea.ports[i].road,at).len();d<least)least=d,near=i;
    const V d=near<0?V{}:rel(at,n.sea.ports[near].road);NSString *by=near<0?@"":word(n.sea.ports[near].name);
    if(near>=0&&least<25*cell){put(a.name,sizeof a.name,[by stringByAppendingString:@"外海"]);put(a.sub,sizeof a.sub,where);return a;}
    static NSString *const N[8]={@"以东",@"东南",@"以南",@"西南",@"以西",@"西北",@"以北",@"东北"};const double lon=(a.x*16-20000)*.009,lat=(10000-a.y*16)*.009;      // 同 marks.h 的 geo
    NSString *sea_=lat>66?@"北冰洋":lat<-60?@"南冰洋":lat>30&&lat<47&&lon>-5&&lon<42?(lon>27&&lat>40.5?@"黑海":@"地中海"):lat>53&&lon>10&&lon<31?@"波罗的海":lat>50&&lon>-4&&lon<=10?@"北海":lat>9&&lat<22&&lon>-88&&lon<-60?@"加勒比海":lat>18&&lat<31&&lon>-98&&lon<-81?@"墨西哥湾":
        lat<31&&lon>20&&lon<(lat<0?115:100)?@"印度洋":lon<20&&lon>(lat<8?-69:lat<18?-84:-98)?@"大西洋":@"太平洋";
    put(a.name,sizeof a.name,sea_);put(a.sub,sizeof a.sub,join(near<0?@"":F_(@"%@%@的海上",by,N[int(lround(d.angle()/M_PI_4))&7])));return a;
}
-(void)unroll:(SVArrive)a {
    const Screen on=[hud screen];const double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080),k=on.pxW/on.w;arrivedAt=lingers=0;arriveSoon=NO;const auto field=sea->nav.sea.field;__weak OceanView *view=self;
    dispatch_async(sv_desk(),^{
        SVArrive b=a;const double t0=CACurrentMediaTime();const auto lane=passage::seaLane(field,{b.x0*passage::cell,b.y0*passage::cell},{b.x*passage::cell,b.y*passage::cell});b.n=lane.size()>SV_LANE?0:int(lane.size());for(int i=0;i<b.n;i++)b.way[i][0]=lane[i].x,b.way[i][1]=lane[i].y;const double t1=CACurrentMediaTime();
        sv_screen(&on);SVWay w;CGRect r[3];CGImageRef first=sv_arrive_map(&b,k,&w);CGImageRef m[4]={first,sv_arrive_ship(&b,w.east[w.n-1],k,r),sv_arrive_card(&b,w.side,k,r+1),sv_arrive_seal(k,r+2)};fprintf(stderr,"LEAP lane %d points, found in %.0f ms, page drawn in %.0f\n",b.n,(t1-t0)*1e3,(CACurrentMediaTime()-t1)*1e3);const CGPoint to=w.to;const CGRect boat=r[0],card=r[1],wax=CGRectInset(r[2],-20,-20);id pic[4];for(int i=0;i<4;i++)pic[i]=CFBridgingRelease(m[i]);NSArray *all=@[pic[0],pic[1],pic[2],pic[3]];
        dispatch_async(dispatch_get_main_queue(),^{
            OceanView *me=view;if(!me||!me->hud||!leaping){arrivedAt=CACurrentMediaTime();return;}const double W=on.w*fit,H=on.h*fit,u=on.ui*fit;auto spot=[&](CGPoint p){return CGPointMake(p.x*fit,H-p.y*fit);};
            auto leaf=[&](int i,CGRect q){CALayer *l=[CALayer layer];l.contents=all[i];l.frame=CGRectMake(q.origin.x*fit,H-CGRectGetMaxY(q)*fit,q.size.width*fit,q.size.height*fit);return l;};
            auto play=[&](CALayer *l,NSString *key,id a_,id b_,double after,double secs,CAMediaTimingFunction *f){CABasicAnimation *x=[CABasicAnimation animationWithKeyPath:key];x.fromValue=a_;x.toValue=b_;x.beginTime=CACurrentMediaTime()+after;x.duration=secs;x.fillMode=kCAFillModeBackwards;x.timingFunction=f;[l addAnimation:x forKey:key];};
            CAMediaTimingFunction *soft=[CAMediaTimingFunction functionWithControlPoints:.16 :.84 :.3 :1],*glide=[CAMediaTimingFunction functionWithControlPoints:.45 :.05 :.25 :1],*drop=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseIn];
            [CATransaction begin];[CATransaction setDisableActions:YES];CALayer *page=[CALayer layer];page.frame=CGRectMake(0,0,W,H);page.masksToBounds=YES;
            // 海图、红线、圈、船在一张上，绕着目的地慢慢推近
            CALayer *world=[CALayer layer];const CGPoint aim=spot(to);world.bounds=page.bounds;world.anchorPoint=CGPointMake(aim.x/W,aim.y/H);world.position=aim;[world addSublayer:leaf(0,CGRectMake(0,0,on.w,on.h))];
            // 线和船走同一串点，按走过的长短对时刻：线划到哪儿，船就在哪儿
            const double run=w.run,off=.2,late=run-1.15;NSMutableArray *spots=[NSMutableArray array],*when=[NSMutableArray array],*side=[NSMutableArray array];double all=0,far=0;CGMutablePathRef way=CGPathCreateMutable();auto leg=[&](int i){return i?hypot(w.p[i].x-w.p[i-1].x,w.p[i].y-w.p[i-1].y):0.;};for(int i=1;i<w.n;i++)all+=leg(i);
            for(int i=0;i<w.n;i++){const CGPoint q=spot(w.p[i]);if(!i)CGPathMoveToPoint(way,NULL,q.x,q.y);else CGPathAddLineToPoint(way,NULL,q.x,q.y);far+=leg(i);[spots addObject:[NSValue valueWithBytes:&q objCType:@encode(CGPoint)]];[when addObject:@(i+1==w.n?1:min(1.,far/max(1.,all)))];[side addObject:@(w.east[i]==w.east[w.n-1]?1:-1)];}
            CAShapeLayer *line=[CAShapeLayer layer];line.frame=page.bounds;line.path=way;line.fillColor=nil;line.strokeColor=[NSColor colorWithSRGBRed:.62 green:.13 blue:.09 alpha:.92].CGColor;line.lineWidth=5*u;line.lineDashPattern=@[@(16*u),@(11*u)];[world addSublayer:line];play(line,@"strokeEnd",@0,@1,off,run,glide);
            CAShapeLayer *ring=[CAShapeLayer layer];const double q=30*u;ring.bounds=CGRectMake(-q,-q,2*q,2*q);ring.position=aim;CGPathRef o=CGPathCreateWithEllipseInRect(CGRectMake(-q,-q*.42,2*q,q*.84),NULL);ring.path=o;CGPathRelease(o);ring.fillColor=nil;ring.strokeColor=line.strokeColor;ring.lineWidth=4*u;ring.opacity=0;[world addSublayer:ring];      // 船到的那一下，水上荡开一圈
            play(ring,@"opacity",@.9,@0,off+run-.1,.9,soft);play(ring,@"transform.scale",@.5,@2.6,off+run-.1,.9,soft);for(NSString *key in @[@"opacity",@"transform.scale"]){CABasicAnimation *x=[[ring animationForKey:key] copy];x.fillMode=kCAFillModeRemoved;[ring addAnimation:x forKey:key];}      // 没到之前不露面
            CALayer *ship=leaf(1,boat);ship.anchorPoint=CGPointMake(-boat.origin.x/boat.size.width,1+boat.origin.y/boat.size.height);ship.position=aim;[world addSublayer:ship];CAKeyframeAnimation *sail=[CAKeyframeAnimation animationWithKeyPath:@"position"];sail.values=spots;sail.keyTimes=when;sail.beginTime=CACurrentMediaTime()+off;sail.duration=run;sail.fillMode=kCAFillModeBackwards;sail.timingFunction=glide;[ship addAnimation:sail forKey:@"sail"];CGPathRelease(way);
            if([side containsObject:@-1]){CAKeyframeAnimation *face=[sail copy];face.keyPath=@"transform.scale.x";face.values=side;[ship addAnimation:face forKey:@"face"];}      // 拐了向就掉头
            CAKeyframeAnimation *rock=[CAKeyframeAnimation animationWithKeyPath:@"transform.rotation.z"];rock.values=@[@0,@.05,@-.04,@.03,@-.015,@0];rock.beginTime=CACurrentMediaTime()+off;rock.duration=run+.9;[ship addAnimation:rock forKey:@"rock"];      // 走着、停住都还在浪上
            [page addSublayer:world];play(world,@"transform.scale",@1.09,@1,0,3.2,soft);
            CALayer *paper=leaf(2,card);[page addSublayer:paper];play(paper,@"opacity",@0,@1,.95+late,.35,soft);play(paper,@"transform.translation.y",@(-34*u),@0,.95+late,.5,soft);
            CALayer *seal=leaf(3,CGRectOffset(wax,CGRectGetMaxX(card)-84*on.ui,card.origin.y+60*on.ui));[page addSublayer:seal];play(seal,@"opacity",@0,@1,1.55+late,.08,drop);play(seal,@"transform.scale",@1.8,@1,1.55+late,.16,drop);
            [me->hud.layer addSublayer:page];arrival=page;play(page,@"opacity",@0,@1,0,.25,soft);[CATransaction commit];arrivedAt=CACurrentMediaTime()+.27;lingers=late;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t((950+late*1000)*NSEC_PER_MSEC)),dispatch_get_main_queue(),^{if(arrival==page)[view leapCheer];});      // 跟着纸浮上来，末一个和弦正落在盖火漆那一下
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t((1700+late*1000)*NSEC_PER_MSEC)),dispatch_get_main_queue(),^{if(arrival==page)[view homeRing:HS_SEAL];});
        });
    });
}
-(void)furl {CALayer *was=arrival;arrival=nil;if(!was)return;[CATransaction begin];[CATransaction setCompletionBlock:^{[was removeFromSuperlayer];}];CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"opacity"];a.fromValue=@1;a.toValue=@0;a.duration=.55;was.opacity=0;[was addAnimation:a forKey:@"furl"];[CATransaction commit];}
// ---------- 换地方 ----------
// 落在 at。face：船头朝着哪儿，NULL 就照原来的朝向，前头没水才转；port、mark：去的是哪座港外、哪处名胜奇观，-1 不是。海图上挑的、走得远的摊开到岸页；眼前挪一小段只合一下雾。还回动没动
enum{LEAP_NEAR=20};                                         // 二十格以内算一小段
-(BOOL)leapTo:(passage::V)at face:(const passage::V*)face port:(int)port mark:(int)mark {
    using namespace passage;if(leaping||![self leaps]||townTask||!townAsleep||engaged.load()||duty.up||hud->vista)return NO;auto &n=sea->nav;
    auto fight=[](OceanView *me){return me->engaged.load()||me->sea->foe104.sworn||me->sea->siege104of.on||me->sea->engaged97;};
    if(fight(self)){if(hud->chart)[self toggleMap];[hud say:@"眼前要打仗，走不开" at:CGPointMake(self.sheet.width/2,172) mark:0 of:0];return NO;}
    double yaw=n.course;if(face)yaw=rel(*face,at).angle();
    else{double most=-1;for(int k=0;k<16;k++){const double a=n.course+(k&1?-1:1)*((k+1)/2)*M_PI/8;double far=0;while(far<400&&n.sea.distance(at+unit(a)*(far+12))>keel+4)far+=12;if(far>most+60){most=far;yaw=a;}}}
    leaping=YES;leapDone=leapRung=false;const bool paged=hud->chart||rel(at,n.pos).len()>LEAP_NEAR*cell;const double since=CACurrentMediaTime();NSView *fog=nil;
    if(paged)[self unroll:[self arrival:at port:port mark:mark]];
    else{
        fog=[[NSView alloc]initWithFrame:self.bounds];fog.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
#if !TARGET_OS_IPHONE
        fog.wantsLayer=YES;
#endif
        fog.layer.backgroundColor=[NSColor colorWithSRGBRed:.80 green:.84 blue:.86 alpha:1].CGColor;fog.alphaValue=0;[self addSubview:fog];
        [NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=.18;fog.animator.alphaValue=1;} completionHandler:nil];
    }
    __block double gone=0;__block bool moved=false;__weak OceanView *view=self;
    [NSTimer scheduledTimerWithTimeInterval:1/60. repeats:YES block:^(NSTimer *t){
        OceanView *me=view;const double now=CACurrentMediaTime();if(!me||!me->sea){[t invalidate];leaping=NO;[fog removeFromSuperview];if(me)[me furl];return;}auto &s=*me->sea;const double hid=paged?arrivedAt:since+.22;
        if(!gone&&!fight(me)&&!me->townTask&&!duty.up){            // 盖严了，条子也回来了，才换。这一班里冒出一仗、一段话：不走了，揭开让给它
            if((!hid||now<hid||duty.out)&&now-since<6)return;if(me->hud->chart)[me toggleMap];[me land:at yaw:yaw mark:mark];gone=now;leapDone=true;return;}
        if(gone&&now-gone<8&&(me->frame<52||!s.ashore122()))return;
        if(gone&&!moved){moved=true;if([me elbow])return;}       // 停着的船要海面铺好了才认全：落点挨着谁，就在旁边另挑一处空的，重铺一遍，还盖着
        if(gone&&paged&&now-hid<(arriveSoon?.0:2.75+lingers))return;
        [t invalidate];leaping=NO;[me leapCheer];std::lock_guard<std::recursive_mutex> lock(me->sceneGate);s.fogged122=false;if(gone){if(mark<0)s.nav.sail=.91;      // 盖着的时候收着帆，揭开再走
            fprintf(stderr,"LEAP clear after %.2f s%s\n",now-since,paged?", paged":"");[me refreshRoute];}
        if(paged)[me furl];else [NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=.45;fog.animator.alphaValue=0;} completionHandler:^{[fog removeFromSuperview];}];
    }];
    return YES;
}
-(BOOL)elbow {
    using namespace passage;std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;auto me=sea->flag112();if(sea->clear112(me,12))return NO;const V from=me.at;
    for(double r=8;r<200;r+=6)for(int i=0,m=std::max(12,int(r/3));i<m;i++){me.at=from+unit(i*2*M_PI/m)*r;if(n.sea.distance(me.at)<=keel+8||!n.sea.clear(from,me.at,keel)||!sea->clear112(me,14))continue;
        V p=me.at;p.x-=floor(p.x/period)*period;n.pos=p;n.lastGap=n.minimum=n.sea.distance(p);sea->shot=3;time=0;frame=0;last=0;sea->write103();fprintf(stderr,"LEAP elbow room, %.0f aside\n",r);return YES;}
    return NO;
}
-(void)land:(passage::V)at yaw:(double)yaw mark:(int)mark {
    using namespace passage;std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;float sky[9];sea->skyOut97(sky,0);if(sea->strangers97)sea->strike97();sea->foe104={};sea->ally104={};
    n.manual();n.goal=n.via=-1;n.legs.clear();n.path.clear();n.rail.reset();n.aside={};n.plannedLegs=0;n.landmark=n.door=-1;n.came=mark;n.speed=n.gather=n.backing=n.rudderRate=0;n.haste=1;eyed=-1;      // 正自动开着的、点过的去处，都作罢
    n.pos=at;n.view=n.course=n.order=yaw;n.cameraRig.reset(yaw);n.sail=0;n.lastGap=n.minimum=n.sea.distance(at);n.nearby=n.sea.nearSite(at,94,&n.shut);
    sea->fogged122=true;sea->shot=3;time=0;frame=0;last=0;halted=frozen=NO;pace.reset();sea->elapsedVoyage=sky[0];sea->skyIn97(sky);
    sea->write103();skies.trip();[self freshWatch];duty.near=-1;duty.leapt=true;fprintf(stderr,"LEAP to %.1f %.1f gap %.0f day %.3f\n",at.x/cell,at.y/cell,n.lastGap,n.time/90);      // 下一班报的就是新地方，内核随即存一份
}
-(BOOL)leapPort:(int)port {passage::V at;return leapOffing(sea->nav.sea,port,at)&&[self leapTo:at face:&sea->nav.sea.ports[port].road port:port mark:-1];}
-(BOOL)leapMark:(int)k {passage::V at;const passage::V to=passage::Pilot::markAt(k);return leapSpot(sea->nav.sea,passage::Pilot::viewAt(k),96,at)&&[self leapTo:at face:&to port:-1 mark:k];}
// 点了「瞬间移动」：海图摊开着，去图上选中的那处；在海上，去船正开往的那处
-(void)leapPick {
    auto &n=sea->nav;passage::V at;if(hud->chart){if(hud->asea)[self leapTo:hud->seaAt face:nullptr port:-1 mark:-1];else if(const int id=hud->links[hud->selected];id>=CHART_SITES)[self leapMark:id-CHART_SITES];else [self leapPort:id];return;}
    if(!n.bound||n.landmark>=0)return;if(n.harbour>=0)[self leapPort:n.harbour];else if(leapSpot(n.sea,n.mark,96,at))[self leapTo:at face:nullptr port:-1 mark:-1];
}
// 海图上点了空处，不是记号、不是纸上的：在那儿立个小记号，写出经纬度（内测 某位玩家），怎么去再从纸上那几颗钮里挑。瞬间移动开着，点在近岸的挪到船能停的水上
-(BOOL)chartPoint:(NSPoint)u {
    double x,y;if(!sv_chartAt(u.x,u.y,&x,&y))return NO;passage::V at;const passage::V raw={x*passage::cell,y*passage::cell};const BOOL can=[self leaps];
    const bool wet=can?leapSpot(sea->nav.sea,raw,1.5*passage::cell,at):sea->nav.sea.distance(raw)>0;[self pointAt:can&&wet?at:raw wet:wet];return YES;
}
-(void)pointAt:(passage::V)at wet:(BOOL)wet {
    hud->asea=wet;hud->leapDry=!wet;hud->seaAt=at;hud->seaTick++;if(wet){const SVArrive a=[self arrival:at port:-1 mark:-1];strlcpy(hud->seaName,a.name,sizeof hud->seaName);}else strlcpy(hud->seaName,"陆地上",sizeof hud->seaName);hud.needsDisplay=YES;
}
// 走查（TOWN_TEST=10，瞬移.py 起）：开关由内核那头拨好（HP_TEST），这里真的点。靠着港按了不动 → 点海面，船照旧开过去；再点纸条上的「瞬间移动」→ 说好要打时不动 → 海图上点大西洋中间，只是选中；点右半边才走 → 点非洲当中选不中 → 图上点一片近海，点左半边，船自己开 → 名册上选威尼斯，确定键照旧是自动起航 → 再选威尼斯点右半边，落在港外，再按入港。LEAP_GO=m3 或 p115：只去那处名胜、那座站，停一会儿看它自己触发
-(void)testLeap:(int)i {
    #define MUSTL(X) if(!(X)){fprintf(stderr,"LEAP FAILED step %d: %s\n",step,#X);abort();}
    static int step=0,since=0;static passage::V was;static double when=0;static int casks=0;using namespace passage;auto &n=sea->nav;if(!since)since=i;if(i>since+(step==10?18000:2400)&&!getenv("LEAP_BOOK")&&!getenv("LEAP_STAY")){fprintf(stderr,"LEAP stuck at %d berthed %d asleep %d leaping %d out %d up %d fresh %d chart %d frozen %d leaps %d at %.0f,%.0f\n",step,n.berthed,townAsleep,leaping,duty.out,duty.up,duty.fresh,hud->chart,frozen,[self leaps],n.pos.x,n.pos.y);MUSTL(!"等太久")}
    auto next=[&]{step++;since=i;};auto rest=[&](int k){return i>=since+k;};CoreBooks b;core_books(&b);if(leaping)since=i;if(!b.seq||!townAsleep||leaping||duty.out||duty.up||(duty.fresh&&!n.berthed))return;
    auto tap=[&](NSPoint u){const double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080);for(int t:{int(NSEventTypeLeftMouseDown),int(NSEventTypeLeftMouseUp)}){NSEvent *e=[NSEvent mouseEventWithType:NSEventType(t) location:[self convertPoint:NSMakePoint(u.x*fit,self.bounds.size.height-u.y*fit) toView:nil] modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];if(t==NSEventTypeLeftMouseDown)[self mouseDown:e];else [self mouseUp:e];}};
    auto onMap=[&](double x,double y,NSPoint &u){double best=1e9;for(double q=60;q<self.sheet.height-40;q+=3)for(double p=60;p<self.sheet.width-60;p+=3){double cx,cy;if(sv_chartAt(p,q,&cx,&cy)&&hypot(cx-x,cy-y)<best)best=hypot(cx-x,cy-y),u=NSMakePoint(p,q);}return best<6;};
    auto mark=[&]{was=n.pos;when=n.time;casks=sea->casks103(false)+sea->casks103(true);};auto free_=[&]{return fabs(n.time-when)<45&&sea->casks103(false)+sea->casks103(true)>=casks-4;};
    static NSPoint at;static double tx,ty;static V to;const V at0=n.pos;      // free_：90 是一天。落地以后船接着开，等着看的那几拍也走日子，留半天
    auto spotOf=[&](int page,int code,NSPoint &u){const SVHit *h;const int m=sv_hits(page,&h);for(int k=0;k<m;k++)if(h[k].code==code&&h[k].key[0]){u=NSMakePoint(CGRectGetMidX(h[k].r),CGRectGetMidY(h[k].r));return true;}return false;};
    auto has=[&](int page,int code){NSPoint u;return spotOf(page,code,u);};auto hit=[&](int page,int code){NSPoint u;MUSTL(spotOf(page,code,u))tap(u);};      // 真点那颗按钮
    auto chart=[&]{if(!hud->chart){[self toggleMap];[hud turn:7];halted=NO;since=i;return false;}return rest(120);};auto pick=[&](int id){auto v=std::find(hud->links.begin(),hud->links.end(),id);MUSTL(v!=hud->links.end())[hud choose:v-hud->links.begin()];};
    static int asked;if(getenv("LEAP_SAIL")&&step==1&&!asked&&!n.berthed&&!leaping&&n.door>=0&&rest(90)){asked=1;fprintf(stderr,"LEAP taps city %d at %.0f\n",n.door,rel(n.pos,n.sea.ports[n.door].road).len());[self goTo:CGPointMake(self.sheet.width/2,self.sheet.height*.36) city:n.door];return;}      // LEAP_SAIL=1：到了港外，照玩家点着城开过去，要自己进城
    if(const char *loop=getenv("LEAP_LOOP")){static int hop=0;if(leaping||!rest(45))return;if(n.berthed){[self enter];since=i;return;}      // LEAP_LOOP=多少回：在各港外头连着跳，跳完就走（2026-12-27 内测 某位玩家：一局里第 52 回落地就闪退）
        fprintf(stderr,"LEAP loop %d at %.0f,%.0f\n",hop,n.pos.x,n.pos.y);
        if(hop>=atoi(loop)){fprintf(stderr,"LEAP LOOP PASS %d\n",hop);[NSApp terminate:nil];since=i;return;}for(int t=0;t<97&&![self leapPort:(hop*37+t+3)%86];t++);hop++;since=i;return;}
    if(const char *book=getenv("LEAP_BOOK")){static int sent,was=-2;if(step==1&&!sent&&!n.berthed&&!leaping&&rest(90)){sent=1;n.crewGate=0;const int id=atoi(book);fprintf(stderr,"LEAP books %d from %d, verdict %d, by",id,n.last,n.verdict(id));for(int k:n.stops(id))fprintf(stderr," %d",k);fprintf(stderr,"\n");[self book:id];return;}      // LEAP_BOOK=几号港：照海图上选港自动航行，路过的不进，到了自己进城
        if(sent&&n.last!=was)fprintf(stderr,"LEAP now from %d\n",was=n.last);}
    if(const char *go=getenv("LEAP_GO")){if(!rest(step?getenv("LEAP_STAY")?atoi(getenv("LEAP_STAY")):1200:120))return;if(step){[NSApp terminate:nil];step=99;return;}if(n.berthed){[self enter];since=i;return;}MUSTL(*go=='m'?[self leapMark:atoi(go+1)]:*go=='p'?[self leapPort:atoi(go+1)]:NO)fprintf(stderr,"LEAP goes %s\n",go);next();return;}
    switch(step){
    case 0:{if(!rest(120))return;MUSTL(!n.berthed||![self leaps])if(n.berthed){mark();[self leapPort:18];MUSTL(!leaping&&rel(n.pos,was).len()<1)[self book:18];if(hud->chart)[self toggleMap];if(n.berthed)[self enter];n.manual();return;}MUSTL([self leaps])      // 先不点：随手挑两千处，说去得了的都得真停得下
        std::srand(7);int yes=0,wrong=0;for(int k=0;k<2000;k++){V p{std::rand()/double(RAND_MAX)*period,std::rand()/double(RAND_MAX)*cell*H},q;if(leapSpot(n.sea,p,1.5*cell,q)){yes++;wrong+=n.sea.distance(q)<=keel+6||rel(p,q).len()>1.5*cell+1;}}
        int dry=0;for(int k=0;k<CHART_SITES;k++){V q;if(!leapOffing(n.sea,k,q)){dry++;fprintf(stderr,"LEAP no offing %d\n",k);}}fprintf(stderr,"LEAP random 2000 yes %d wrong %d, ports dry %d\n",yes,wrong,dry);MUSTL(!wrong&&!dry)
        next();return;}
    case 1:if(!rest(90)||n.berthed)return;mark();at=NSMakePoint(self.sheet.width*.8,self.sheet.height*.36);if([self heaven:at]||[self cityAt:at]>=0||[self aboard:at]||n.sea.distance([self chartAt:at])<keel+6||rel([self chartAt:at],n.pos).len()<90){since=i-60;n.view+=.4;n.cameraRig.reset(n.view);return;}tap(at);MUSTL(!leaping)next();return;      // 那边是岸、是城，就转个头再点
    case 2:if(!n.bound||!has(0,16))return;MUSTL(!leaping&&rel(n.pos,was).len()<120)fprintf(stderr,"LEAP tapped the sea, sails there herself, %.0f to go\n",rel(n.mark,n.pos).len());mark();to=n.mark;hit(0,16);MUSTL(leaping)next();return;
    case 3:if(!rest(60))return;MUSTL(rel(n.pos,to).len()<120&&free_()&&!n.bound)fprintf(stderr,"LEAP sea moved %.0f, %.1f units of time\n",rel(n.pos,was).len(),n.time-when);sea->foe104.sworn=true;MUSTL(![self leapTo:at0 face:nullptr port:-1 mark:-1]&&!leaping)sea->foe104={};fprintf(stderr,"LEAP refused before a fight\n");next();return;
    case 4:if(!rest(60))return;if(!chart())return;tx=1000;ty=520;MUSTL(has(1,36)&&has(1,16)&&onMap(tx,ty,at))mark();tap(at);MUSTL(!leaping&&hud->chart&&hud->asea&&rel(n.pos,was).len()<1)fprintf(stderr,"LEAP chart picked %s\n",hud->seaName);next();return;
    case 5:if(!rest(60))return;mark();hit(1,16);MUSTL(leaping)next();return;
    case 6:if(!rest(90))return;fprintf(stderr,"LEAP there %.1f off, %.1f of time, casks %d from %d, automatic %d bound %d goal %d\n",rel(n.pos,{tx*cell,ty*cell}).len()/cell,n.time-when,int(sea->casks103(false)+sea->casks103(true)),casks,n.automatic,n.bound,n.goal);MUSTL(rel(n.pos,{tx*cell,ty*cell}).len()<12*cell&&free_()&&!n.automatic&&!n.bound&&n.goal<0)fprintf(stderr,"LEAP chart to %.1f %.1f wanted %.0f %.0f\n",n.pos.x/cell,n.pos.y/cell,tx,ty);next();return;
    case 7:if(!chart())return;{V c=n.sea.ports[18].road*(1/cell);MUSTL(onMap(c.x+20,c.y+190,at))}mark();tap(at);MUSTL(!leaping&&hud->chart&&hud->leapDry&&!hud->asea&&rel(n.pos,was).len()<1)fprintf(stderr,"LEAP land refused\n");next();return;
    case 8:if(!rest(60))return;n.crewGate=0;[self refreshRoute];MUSTL(onMap(n.pos.x/cell+8,n.pos.y/cell+30,at))tap(at);MUSTL(hud->asea)next();return;      // 左半边：自己开到那片海上。往南点：正东那一带有可点的海名
    case 9:if(!rest(60)||!has(1,36))return;mark();to=hud->seaAt;hit(1,36);MUSTL(!leaping&&!hud->chart)next();return;
    case 10:if(rel(n.pos,to).len()>60||n.bound)return;MUSTL(rel(n.pos,was).len()>8*cell)fprintf(stderr,"LEAP sailed herself %.0f, stopped %.0f off, %d beats\n",rel(n.pos,was).len(),rel(n.pos,to).len(),i-since);next();return;
    case 11:if(!rest(90)||!chart())return;pick(18);hud->asea=NO;mark();[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36]];MUSTL(!leaping&&!hud->chart&&n.goal==18&&rel(n.pos,was).len()<1)fprintf(stderr,"LEAP enter still books the voyage, automatic %d\n",n.automatic);next();return;      // 确定键：照旧自动起航，走不了的设方位标
    case 12:if(!rest(60)||!chart())return;pick(18);hud->asea=NO;hud.needsDisplay=YES;next();return;
    case 13:if(!rest(60))return;mark();hit(1,16);MUSTL(leaping)next();return;
    case 14:if(!rest(90))return;MUSTL(!n.berthed&&n.door==18&&rel(n.pos,n.sea.ports[18].road).len()<Pilot::Offer&&free_())fprintf(stderr,"LEAP off port 18 at %.0f\n",rel(n.pos,n.sea.ports[18].road).len());[self comeIn];MUSTL(!leaping)next();return;
    case 15:if(!n.berthed)return;MUSTL(n.last==18&&leapRings==3)fprintf(stderr,"LEAP PASS sailed in to 18\n");next();return;
    default:if(rest(120)){[NSApp terminate:nil];next();}return;}
}
