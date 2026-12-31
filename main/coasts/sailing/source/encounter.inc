// Meeting another fleet. The fight opens in this window, over this very sea;
// the voyage waits underneath and goes on from wherever the ships have got to.
static bool siegeReady=false;                              // 造好的是港口那一场
// Runs with the instruments, ten times a second on the main thread.
-(void)watchForSails {
    if(!sea||engaged.load()||frozen||Away::one().off())return;      // 人切走了，别在后台开战
    Meeting97 m;bool near,meet;int foes;
    {
        std::lock_guard<std::recursive_mutex> lock(sceneGate);
        if(!worldTest&&!sea->roving97){
            // A voyage at the helm: from here on others are about.
            sea->roving97=true;sea->dice97^=arc4random();
            // Consorts sail with the flagship from the first; --mates names others.
            // The books are closed properly however the program ends.
            __weak OceanView *view=self;
            static bool minding=false;if(!minding){minding=true;void(^keep)(NSNotification*)=^(NSNotification *){
                OceanView *me=view;if(!me)return;bool ours=false;{std::lock_guard<std::recursive_mutex> lock(me->sceneGate);Sea *s=me->sea;auto &b=me->berthed;ours=s?s->ledger103&&s->own103:b&&b->own;}if(ours)core_save();      // 等内核存完，不攥着画面的锁等
                std::lock_guard<std::recursive_mutex> lock(me->sceneGate);Sea *s=me->sea;auto &b=me->berthed;if(s?!s->ledger103:!b)return;
                if(s?s->own103:b->own){if(s)s->write103();Scribe::one().settle();}else Scribe::one().settle(),[NSFileManager.defaultManager removeItemAtPath:@((s?s->desk103:b->desk).c_str()) error:nil];
            };[NSNotificationCenter.defaultCenter addObserverForName:NSApplicationWillTerminateNotification object:nil queue:nil usingBlock:keep];[NSNotificationCenter.defaultCenter addObserverForName:@"备份前存盘" object:nil queue:nil usingBlock:keep];}      // 后一个是玩家自己按“备份存档”（app/carry_apple.inc）
            if(!getenv("MATES")&&(!getenv("WORLD_TEST")||getenv("TEST_ENCOUNTER"))&&sea->wanted97.empty()&&!sea->ledger103)sea->company97(2);
        }
        sea->tick103();
        foes=sea->strangers97;meet=sea->engaged97;
        near=foes&&!sea->spared97&&(sea->hunt97||sea->sighted104()||(sea->range97<330&&!sea->nav.automatic));
        if(near||meet)m=sea->meeting97(weather);
    }
    if(battleReady&&(!foes||sea->spared97)&&!((troveBeast||siegeReady)&&!foes)){
        battleReady=NO;battle97Drop();
    }
    if(battleReady&&(troveBeast||siegeReady)&&foes){troveBeast=0;siegeReady=false;battleReady=NO;battle97Drop();}   // 造好的是鲨鱼那一场，来的却是船
    if(near&&!battleReady){
        // Fit her out while the others are still coming up.
        m.demo=!getenv("TEST_HELM")&&(getenv("TEST_ENCOUNTER")||getenv("DUEL_DEMO"));
        battle97Prepare(&m);battleReady=YES;
    }
    if(!foes&&!troveBeast&&!meet){                         // 敌港的炮台近了，先把那一场造好；开远了再撤
        Meeting97 s;bool close;{std::lock_guard<std::recursive_mutex> lock(sceneGate);const double d=sea->reach104();close=d<sea->sight104()+130&&sea->siege104of.armed&&!sea->nav.berthed;if(siegeReady&&d>sea->sight104()+260)close=false,siegeReady=false;else if(siegeReady)close=false;if(close){sea->siege104of.on=true;s=sea->meeting97(weather);sea->siege104of.on=false;}}
        if(close&&!battleReady){s.demo=getenv("DUEL_DEMO");battle97Prepare(&s);battleReady=siegeReady=YES;}
    }
    if(meet&&!duty.out)[self engage];                       // 值班还没交完（说不定正有话等人点）先不开战：内核醒着，打完那笔账递不进去
}
-(void)engage {
    if(Parting97 end{};getenv("PART97")&&Sea::file97("PART97",end,false)){   // a fight already fought: straight to its dispatch
        static bool once=false;if(!once){once=true;voyageTitle=self.window.title;[self afterBattle:end curtain:{}];}return;
    }
    {__weak OceanView *me=self;battle97Deck=nil;if(sea->ledger103)battle97Deck=^{[me deckInBattle];};}
    engaged=true;battleReady=NO;siegeReady=false;hud->hailOn=hud->boatOn=NO;
    if(sea->strangers97)halted=frozen=YES;                     // 两支船队就停在这一刻，等海战接过去布阵
    if(worldTest)fprintf(stderr,"WINDOW %ld\n",(long)self.window.windowNumber);
    voyageTitle=self.window.title;
    {
        std::lock_guard<std::recursive_mutex> lock(sceneGate);const bool foes=sea->strangers97>0;
        battle97Names(sea->bust103,sea->name103.c_str(),foes?sea->bust102():-1,foes?sea->name102().c_str():"",sea->siege104of.on?word(sea->nav.sea.ports[sea->siege104of.port].name).UTF8String:"");
    }
    __weak OceanView *view=self;
    battle97Open(self.window,^Meeting97{
        OceanView *me=view;std::lock_guard<std::recursive_mutex> lock(me->sceneGate);
        auto m=me->sea->meeting97(me->weather,me->frozen?0:.3f);m.demo=!getenv("TEST_HELM")&&(getenv("TEST_ENCOUNTER")||getenv("DUEL_DEMO"));
        if(me->halted)me->sea->shed();                      // 两支船队已经停在这一刻：屏上留着最后一格，自己的画布先放掉，别和战场的叠着
        return m;
    },^{
        OceanView *me=view;std::lock_guard<std::recursive_mutex> lock(me->sceneGate);
        me->asleep=true;me->ticker.paused=YES; // covered from here on
        if(me->hud){me->hud->bare=YES;me->hud.needsDisplay=YES;}   // 海上的仪表先收好：打完战报要从这一层摊到战场上，不能带着罗盘闪一下
        dispatch_async(dispatch_get_main_queue(),^{[view rosterForWar];});
        me->sea->shed();[me shelve:YES];                    // 自己那份画面放掉，海战正要用这块地方
        // She may come back marked. Have the hulls for that ready by then.
        Sea *ours=me->sea;ours->shelf98=1ull<<ours->p.hull;for(int j=0;j<ours->end97();j++)ours->shelf98|=1ull<<ours->escorts[j].view.hull;
        const uint64_t hulls=ours->shelf98;static dispatch_queue_t line=dispatch_queue_create("yard98",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_UTILITY,0));      // 装和放排成一队，不会撞上
        dispatch_group_async(ours->yard98,line,^{ours->scarYard98(hulls);});
        Sea::aside121=^(bool on){dispatch_group_async(ours->yard98,line,^{if(on)ours->scarBerths98(0);else ours->scarYard98(hulls);});};
        if(me->worldTest){
            fprintf(stderr,"LEAVE_MAIN %.6f %.6f %.6f\n",me->sea->nav.time,me->sea->nav.pos.x,me->sea->nav.pos.y);
            double wait=getenv("BATTLE_SECONDS")?atof(getenv("BATTLE_SECONDS")):15;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(wait*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                NSWindow *win=view.window;
                const SEL off=NSSelectorFromString(@"leave97");if([win.firstResponder respondsToSelector:off])[(id)win.firstResponder performSelector:off withObject:nil afterDelay:0];      // 只在测试里：玩家要驶出战场才能脱离。仗可能早打完、已经回到海上了
            });
        }
    },^(const Parting97 *end,Curtain120 curtain){[view afterBattle:*end curtain:curtain];});
    // 海面停在接战那一刻等着，别让人以为死机了
    if(battle97Late())dispatch_after(dispatch_time(DISPATCH_TIME_NOW,900*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        OceanView *me=view;if(!me||!me->sea||!battle97Late())return;fprintf(stderr,"[先译] 接战了还没造好，等着\n");me->sea->nav.notice="两边正在布阵，稍等片刻";[me refreshRoute];});
}
// The dispatch of the fight, from what the battle hands back and what the
// books still say of both fleets. Called before the places are dealt anew.
-(SVReport)dispatch:(const Parting97&)end {
    SVReport r;memset(&r,0,sizeof r);const int mine=sea->mine97(),all=2+mine+max(0,sea->foes104()-1);
    r.result=end.result;r.how=end.result==1?end.ship[1].fate:end.ship[0].fate;r.day=1+int(sea->nav.time/90.);r.x=end.x/passage::cell;r.y=end.y/passage::cell;
    for(int k=2;k<2+mine;k++)if(!end.ship[k].lost){r.heir=end.ship[k].face;break;}      // 旗舰没了，接任的是头一条还浮着的，和 parted97 一个挑法
    // The place is told by the nearest port one has been to.
    int near=-1;double least=40*passage::cell;for(int i=0;i<CHART_SITES;i++){double d=passage::rel({end.x,end.y},sea->nav.sea.ports[i].road).len();if(sea->nav.discovered[i]&&d<least)least=d,near=i;}
    put97(r.place,near<0?@"远海":[word(sea->nav.sea.ports[near].name) stringByAppendingString:@"外海"]);
    if(end.beast){r.prey.kind=end.beast-0xc9;r.ship[0].hull=end.ship[0].face;r.ship[0].hp=end.ship[0].left;r.ship[0].cap=end.ship[0].full;return r;}
    const bool fort=end.fort&&(!end.guard||end.struck);    // 有船队出来守、炮台又没降的，照两支船队的一仗报
    if(fort){                                              // 打的是港口的炮台：右边写炮台，当中印这一仗真实的一刻
        r.fort=1;r.arms=end.arms;r.armsWas=end.armsWas;r.how=end.result==1?2:end.ship[0].fate;put97(r.name[1],word(sea->nav.sea.ports[end.fort-1].name));put97(r.from[1],@"岸防炮台");
    }
    const int crest=fort?-1:sea->crest102();auto house=[&](const char *s){return [NSString stringWithUTF8String:s];};
    r.bust[0]=sea->bust103;put97(r.name[0],word(sea->name103));put97(r.from[0],word(sea->clan103));
    if(fort)r.bust[1]=-1;else{r.bust[1]=sea->bust102();put97(r.name[1],word(sea->name102()));}if(crest>=0)put97(r.from[1],house(clans103[crest/2]));
    auto add=[&](int k,bool foe){
        auto &s=end.ship[k];SVHand h;memset(&h,0,sizeof h);h.foe=foe;h.lead=k<2;h.fate=s.fate;h.hp=s.left;h.cap=s.full;
        h.hull=s.face;
        if(!foe){const int had=sea->crew100(k?k-1:0).current;h.fell=max(0,had-(s.lost?0:s.scars.men));r.fallen+=h.fell;}
        r.ship[r.n++]=h;
    };
    add(0,false);for(int k=2;k<2+mine;k++)add(k,false);if(!fort||end.guard)add(1,true);for(int k=2+mine;k<all&&(!fort||end.guard);k++)add(k,true);
    if(sea->after104.size()){put97(r.ally,word(sea->ally104.name));for(auto &a:sea->after104)r.allies++,r.allySunk+=a.ship.lost;}
    if(crest>=0&&end.purse103)put97(r.purse,house(clans103[crest/2]));
    return r;
}
// 自动航行半路被打断的，了结了自己接着走
-(void)onward {
    if(!sea||!sea->nav.onward)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;n.onward=false;if(n.berthed||n.riding()||!n.legs.size()||sea->foe104.sworn||sea->engaged97)return;
    const bool on=n.resume();fprintf(stderr,"ONWARD %d to %d\n",on,n.goal);if(on)[self refreshRoute];
}
-(void)afterBattle:(Parting97)end curtain:(Curtain120)curtain {
    waking120=true;folded120=NO;
    {
        std::lock_guard<std::recursive_mutex> lock(sceneGate);
        Sea::aside121=nil;const double begun=sea->nav.time;sea->aside104(end);SVReport told=[self dispatch:end];
        [self owe:end];sea->parted97(end);[self settled];
        const bool wiped=sea->wiped103,beaten=end.result==2;if(!wiped)sea->nav.time=begun+end.seconds;
        told.towSeen=Sea::TowShown104;told.wiped=wiped;told.gold=sea->loot103;told.casks=sea->stock103;told.joined=sea->joined102;told.extra=sea->extra;told.paid=sea->paid;for(int k=0,j=0;k<told.n;k++)if(told.ship[k].foe)told.ship[k].tow=sea->towed>>j++&1;for(int k=0;k<5&&k<told.n&&!told.ship[k].foe;k++)told.ship[k].fell-=sea->saved[k],told.saved+=sea->saved[k];told.fallen-=told.saved;
        if(end.beast)[self settle:end into:told];
        if(end.fort){sv_scene(end.shot,1944,672);free(end.shot);fprintf(stderr,"SIEGE over port=%d result=%d left=%d of %d\n",end.fort-1,end.result,end.arms,end.armsWas);}
        if(wiped||beaten)sea->nav.onward=false;sea->nav.notice=wiped||beaten||sea->nav.onward||!sea->nav.legs.size()?"":"点“续航”接着走原路";
        if(wiped||beaten){sea->shot=3;time=0;frame=0;}    // another flagship: raise her anew
        sea->tick103();sea->write103();
        // The sea lies still under the dispatch until it has been read.
        hud->bare=NO;[hud tell:told hush:end.hush];halted=NO;frozen=YES;
        if(worldTest)testEnd=CACurrentMediaTime()+9;
        if(worldTest)fprintf(stderr,"RETURN_MAIN %.6f %.6f %.6f result=%d seconds=%.1f mates=%d foes=%d\n",sea->nav.time,sea->nav.pos.x,sea->nav.pos.y,end.result,end.seconds,sea->mine97(),sea->strangers97);
    }
    // 两片海不许叠着：战报摊在还活着的战场上；纸盖上了，屏上留住战场最后一格，它的海当场还掉，还完才装航行的海；
    // 海面真画出来几张了，那一格才淡掉。玩家看战报的工夫够用；收得快，就多垫一会儿
    const int sky=weather;const float now=time;Curtain120 *hold=new Curtain120(curtain);
    if(curtain.under)curtain.under(hud);
    void (^light)(void)=^{
        [self shelve:NO];self->last=0;self->pace.reset();self->asleep=false;self->halted=NO;self->ticker.paused=NO;
        const unsigned from=self->observedFrames;const double began=CACurrentMediaTime();
        [NSTimer scheduledTimerWithTimeInterval:1/60. repeats:YES block:^(NSTimer *t){
            if(self->observedFrames<from+4&&CACurrentMediaTime()-began<1.5)return;
            [t invalidate];self->waking120=false;if(hold->gone)hold->gone();delete hold;[self refreshRoute];if(self->folded120){self->folded120=NO;if(![self unwrap])[self onward];}
        }];
    };
    void (^raise)(void)=^{
        Away::Job job;const double began=CACurrentMediaTime();{std::lock_guard<std::recursive_mutex> lock(self->sceneGate);if(self->sea)self->sea->refill(sky,now,max(46u,unsigned(self->frame)));}
        if(getenv("STREAM_LOG"))fprintf(stderr,"SEA back in %.0f ms\n",1000*(CACurrentMediaTime()-began));
        Away::home(light);
    };
    __block BOOL let=NO;void (^cover)(void)=^{Away::home(^{if(let)return;let=YES;if(hold->spent)hold->spent(raise);else dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0),raise);});};
    if(hud)hud->covered=cover;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(3*NSEC_PER_SEC)),dispatch_get_main_queue(),cover);      // 窗口收着，战报一直没画出来，也不能干等
    engaged=false;
    self.window.title=voyageTitle;[self.window makeFirstResponder:self];
    if(getenv("READ_REPORT"))for(int k=6;k<=10;k+=2)dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(k*NSEC_PER_SEC)),dispatch_get_main_queue(),^{[self reportKey:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36]];});      // 只在走查里：替玩家看完战报、点印章
    if(!worldTest)return;
    // The test reads it: other keys do nothing, one press lays out the rest, a click on the seal closes it.
    auto after=[&](double wait,void(^act)(void)){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(wait*NSEC_PER_SEC)),dispatch_get_main_queue(),act);};
    auto key=^(unsigned short code,NSString *s){[self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:s charactersIgnoringModifiers:s isARepeat:NO keyCode:code]];};
    auto told=^(const char *when){fprintf(stderr,"REPORT %s up=%d telling=%d frozen=%d at=%.6f\n",when,int(self->hud->told),int([self->hud telling]),int(self->frozen),self->sea->nav.time);};
    after(1.5,^{key(45,@"n");key(46,@"m");told("other");key(36,@"\r");told("enter");});
    after(3,^{
        NSSize z=self.bounds.size;double fit=min(z.width/1920,z.height/1080);NSPoint at=self->hud->tale.prey.kind?NSMakePoint(z.width/2+(1560-960)*fit,z.height/2-(640-540)*fit):NSMakePoint(z.width/2,z.height/2-(908-540)*fit);
        [self mouseDown:[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:[self convertPoint:at toView:nil] modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1]];told("seal");});
    after(5,^{told("later");});
}
// 敌队露了帆：了望手喊话，视线转过去；敌旗舰底下牵一行「迎敌布阵」，点船点字都行。喊话只留一会儿，字一直在。
static bool sailSeen=false;static double sailAt=0,sailInView=0;static int raced=-1;
-(BOOL)sailsUp {
    auto &n=sea->nav;if(!sea->sighted104()||engaged.load()||duty.up){if(sailSeen){sailSeen=false;hud->hailOn=hud->boatOn=NO;}return NO;}
    const auto foe=sea->escorts[sea->mine97()].at;const double now=CACurrentMediaTime();
    if(!sailSeen){
        sailSeen=true;sailInView=0;sailAt=sea->foe104.sworn?-99:now;      // 找上门来的，原程序已经让了望手报过
        const auto q=passage::rel(sea->chart97(foe),n.pos);if(!n.cameraRig.still())n.cameraRig.glance(n.view+passage::delta(q.angle()+M_PI_2,n.view));
        put97(hud->hail.text,word(sea->call104()));fprintf(stderr,"SAILS %s range=%.0f\n",hud->hail.text,sea->range97*sea->p.stow.z);
    }
    if(sea->chased104()&&sea->foe104.id!=raced){               // 碰上了：说清谁快，跑不跑得掉
        raced=sea->foe104.id;sailAt=now;sailInView=0;const double k=sea->nav.urge/max(1.,sea->foe104.legs);const auto q=passage::rel(sea->chart97(foe),n.pos);if(!n.cameraRig.still())n.cameraRig.glance(n.view+passage::delta(q.angle()+M_PI_2,n.view));
        put97(hud->hail.text,k>1.03?@"他们比我们慢，甩得开！":k<.97?@"他们比我们快，躲不掉了！":@"他们跟我们差不多快，不好甩！");fprintf(stderr,"RACE %d 她 %.2f 我 %.2f 离 %.0f 问 %d 尺 %.4f\n",raced,sea->foe104.legs,sea->nav.urge,sea->range97,int(sea->asking104()),sea->Open104/sea->open104());
    }else if(!sea->foe104.sworn)raced=-1;
    auto &p=sea->p;NSSize z=self.sheet;const double size=sea->unit(sea->caravel),m=1.015*MIDDLE_H/p.distance*size;const CGPoint deck=[self glass:p.focus.x deep:p.distance up:0],a=[self spot:sea->chart97(foe)];
    const double wide=(sv_tight()?620:700)*sv_scale();const BOOL see=a.x>70&&a.x<z.width-70,left=sv_tight()?deck.x>z.width/2:!see||a.x>deck.x-40;      // 手机上字大，写在宽的那一侧，线头才不用离开桅杆
    hud->hail.big=1;hud->hail.flip=!left;hud->hailAt=CGPointMake(clamp(deck.x,left?wide:120.,left?z.width-60:z.width-wide),clamp(deck.y-15*m,sv_tight()?left?575.:490.:260.,z.height-420.));if(see&&!sailInView)sailInView=now;hud->hailOn=sailAt>0&&now-sailAt<20&&(!sailInView||now-max(sailInView,sailAt)<6);      // 视线转过去要十来秒，看得见船了才开始数
    put97(hud->boat.text,@"迎敌布阵");hud->boat.big=!sv_tight();hud->boat.flip=sv_tight()?a.x>=z.width-wide:a.x<z.width-1000*sv_scale();      // 手机上写在船底下，上头是日志和工具条      // 右上角是工具条
    hud->boatAt=a;hud->boatOn=see&&!sea->foe104.accept&&(sea->range97<sea->open104()||sea->chased104());return YES;      // 进到开战距离才给，离得远时只喊话
}
-(BOOL)formLine {if(!sailSeen||!hud->boatOn)return NO;sea->accept104();hud->hailOn=hud->boatOn=NO;[self refreshRoute];return YES;}
-(NSString*)fledSays {return [NSString stringWithFormat:@"%@的残船 %d 艘　已经散了，正在撤离",word(sea->remnant104()),sea->fled104()];}
// J: with a fleet in sight, give chase or let them go.
-(void)encounter {
    if(townTask||engaged.load()||!sea||hud->chart||!(sea->strangers97||sea->whaling()))return;
    if(sea->chased104()){std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->accept104();hud->hailOn=hud->boatOn=NO;[self refreshRoute];return;}      // 正叫人追着：这颗钮是迎敌布阵，她在画面外头也按得到
    if(sea->fled104()){[hud say:[self fledSays] at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];return;}
    {auto &f=sea->foe104;if(sea->strangers97&&sea->ledger103&&f.id>=0&&f.kind&&!f.cleared&&!f.sworn&&!sea->hunt97&&!sea->spared97&&sea->open97>0){[self openPage:16];return;}}      // 不是敌对的，先问过再追
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->nav.notice=sea->strangers97?sea->call97():sea->callWhale();}
    [self refreshRoute];
}
