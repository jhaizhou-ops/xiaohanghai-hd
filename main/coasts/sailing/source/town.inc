// The original's rules live in this program (app/link.h), on a thread of their
// own: they are woken once, when the voyage opens, and from then on either have
// the screen, in town, or sleep at sea and take the watch when asked. The books
// are theirs alone (ledger.inc); what is shown here is a copy.
-(BOOL)keptAny {                                           // 有没有存档
    for(NSString *s in [NSFileManager.defaultManager contentsOfDirectoryAtPath:[@(sea->desk103.c_str()) stringByAppendingPathComponent:@"save"] error:nil])if([s hasPrefix:@"sc_slot"]||[s hasPrefix:@"tc_slot"])return YES;return NO;      // tc_ 是自动存的那两格（ledger.h）。漏了它，没手动存过的人会被当成新来的，存档夹整个重铺
}
// 打开游戏先到标题：开始新游戏、载入存档，都在这里选（作者 2026-12-26 撤掉了“继续航程”；启航.command 和手机的入口才这么说，走查直接进海上）。底下是活的海面（opening.inc）：头一次开游戏放完整的开场，以后镜头直接在落定的地方
-(void)openCurtain {
    if(!sea->ledger103||!getenv("TITLE_FIRST")||!atoi(getenv("TITLE_FIRST")))return;
    titled=townTask=YES;sea->openAtSea97([NSUserDefaults.standardUserDefaults boolForKey:@"openingSeen"]&&!getenv("OPENING")?Sea::OPENING_DOWN:0);[self darken];
}
-(void)darken {                                            // 黑的盖着，海面走稳了再淡入（dawn）
    cover=[[NSView alloc]initWithFrame:self.bounds];cover.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
#if !TARGET_OS_IPHONE
    cover.wantsLayer=YES;
#endif
    cover.layer.backgroundColor=CGColorGetConstantColor(kCGColorBlack);[self addSubview:cover];
}
-(void)dawn {
    NSView *was=cover;cover=nil;[CATransaction begin];[CATransaction setCompletionBlock:^{[was removeFromSuperview];}];
    CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"opacity"];a.fromValue=@1;a.toValue=@0;a.duration=1.4;was.layer.opacity=0;[was.layer addAnimation:a forKey:@"dawn"];[CATransaction commit];
}
// logo 升起来。标题曲也从这时响起；选单等内核给出来
-(void)hoist {
    if(board)return;board=[[TitleBoard alloc]initWithFrame:self.bounds];board.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;board.wantsLayer=YES;[self addSubview:board];
    board.alphaValue=0;[NSAnimationContext runAnimationGroup:^(NSAnimationContext *c){c.duration=1.2;self->board.animator.alphaValue=1;} completionHandler:nil];core_curtain();
    [NSUserDefaults.standardUserDefaults setBool:YES forKey:@"openingSeen"];
}
// 从游戏里结束、或者选单里退回来：海面已经拆了，后台再造一片，城里那一层留着最后一格垫着
-(void)raiseTitle {
    titled=townTask=YES;if(sea||rising)return;
    const simd_int2 z=Sea::opening(self.drawableSize.width,self.drawableSize.height);const int sky=weather;rising=YES;const Sea::Berthed103 *from=berthed.get();[self shelve:NO];
    NSThread *yard=[[NSThread alloc] initWithBlock:^{@autoreleasepool{
        Away::Job job;Sea::Build105 one;Sea::leaving103=from;Sea *built=new Sea(z.x,z.y);Sea::leaving103=nullptr;[self trim:built];built->openAtSea97(Sea::OPENING_DOWN);
        rollUp(*built,sky,job);
        Away::home(^{
            self->rising=NO;{std::lock_guard<std::recursive_mutex> lock(self->sceneGate);self->sea=built;self->berthed.reset();self->time=0;self->frame=45;self->last=0;built->opening97=Sea::OPENING_DOWN;}
            self->halted=self->frozen=NO;self->ticker.paused=NO;self->hud.hidden=YES;[self street:NO over:.8];if(self->cover)[self dawn];
        });
    }}];
    yard.stackSize=8<<20;yard.qualityOfService=NSQualityOfServiceUserInitiated;[yard start];
}
// 慢慢黑下去，再做后面的事。黑幕由谁揭开看后面（dawn）
-(void)dusk:(void(^)(void))then {
    [self darken];cover.layer.opacity=1;CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"opacity"];a.fromValue=@0;a.toValue=@1;a.duration=.5;
    [CATransaction begin];[CATransaction setCompletionBlock:^{Away::home(then);}];[cover.layer addAnimation:a forKey:@"dusk"];[CATransaction commit];
}
// 设置页的「回到主菜单」「退出游戏」：叫内核来问要不要存档（watch.h 的 19、20），它问完、存完，报 CORE_ENDED、CORE_QUIT。正办着事就等它办完；靠着港也问得
-(void)endVoyage:(int)page {
    if(!getenv("TITLE_FIRST")||!atoi(getenv("TITLE_FIRST"))||worldTest){[NSApp terminate:nil];return;}
    if(!sea||titled||townTask||engaged.load())return;
    if(frozen){halted=frozen=NO;last=0;}hud->plate=NO;duty.page=page;
}
-(void)putBy {
    townAsleep=NO;townTask=halted=frozen=YES;fprintf(stderr,"VOYAGE put by\n");[self forget];
    [self dusk:^{self->hud.hidden=YES;[self layUp];[self raiseTitle];}];
}
// 海上攒着还没演、还没报的，都是眼下这一位的：账换了主人就一样不留
-(void)forget {
    [self skyAnew];NSTimer *clock=duty.clock;const bool up=duty.up;duty=Watch104{};duty.clock=clock;duty.up=up;grand=Grand{};deed=Deed{};troveGift=false;troveBeast=0;troveNow=-1;
    if(hud){hud->ranked=hud->vista=hud->building=hud->deed=hud->room=hud->hailOn=hud->boatOn=NO;hud->rank.low=0;hud.needsDisplay=YES;}
}
-(BOOL)stale {if(!sea||!sea->life103)return NO;CoreBooks b;core_books(&b);return b.seq&&b.life!=sea->life103;}      // 手上这片海是上一位的
-(void)bootTown {
    if(!sea->ledger103||worldTest)return;                  // WORLD_TEST 只验海面，没人收消息
    NSString *save=[@(sea->desk103.c_str()) stringByAppendingPathComponent:@"save"];NSFileManager *files=NSFileManager.defaultManager;const bool kept=[self keptAny];
    sea->fresh103=!kept&&!titled&&!getenv("KEEP_FLEET");
    if(titled){{std::lock_guard<std::recursive_mutex> lock(sceneGate);sea->opening97=max(0.,sea->opening97-1);}[self dawn];}
    if(titled){hud.hidden=YES;[files createDirectoryAtPath:save withIntermediateDirectories:YES attributes:nil error:nil];}
    else if(!kept){                                        // 新航程从这座港的开局档起头，往后一直是它。村子没有档，用威尼斯的
        const char *from=townSaves[sea->nav.last];NSError *why=nil;[files removeItemAtPath:save error:nil];
        if(![files copyItemAtPath:[@"../.." stringByAppendingPathComponent:@(from?from:townSaves[18])] toPath:save error:&why]){NSLog(@"开局档铺不上 %@",why.localizedDescription);return;}
    }
    for(NSView *v in @[core_street(),core_sheet()]){v.frame=self.bounds;[self addSubview:v];}
    core_boot(save.fileSystemRepresentation,titled);
}
// 城和海同时在，要多占四百来兆，只在码头页那一会儿。手机剩得不多就算了，照旧点了出港再造
static bool roomy(){
#if TARGET_OS_IPHONE
    return os_proc_available_memory()>600u<<20;
#else
    return true;
#endif
}
-(void)townNews {                                          // 每帧收一次内核的消息
    if(static const char *const file=getenv("HAND_WAY");file&&sea&&!townTask&&!titled&&!sea->nav.berthed){      // 量具：亲自掌舵，照一串点每帧打舵（qa/跑商/计时.py）。不给这个环境变量就没有这回事
        static vector<passage::V> to;static size_t k=0;if(to.empty()){ifstream f(file);double x,y;while(f>>x>>y)to.push_back({x,y});}
        std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;double best=1e18;for(size_t i=k,e=min(to.size(),k+400);i<e;i++)if(const double d=passage::rel(to[i],n.pos).len();d<best)best=d,k=i;
        size_t j=k;const double look=max(34.,n.speed*n.haste*.7);while(j+1<to.size()&&passage::rel(to[j],n.pos).len()<look)j++;
        if(to.size()>1&&!n.automatic){if(k+2<to.size()||!n.canDock()){n.helm();n.sail=1;n.order=n.course+passage::delta(passage::rel(to[j],n.pos).angle(),n.course);}else n.sail=0;}
    }
    if(static const bool tell=getenv("NAV_LOG");tell&&sea&&!townTask&&!titled){static int beat;static double near=99;static passage::V beside;
        if(!sea->nav.berthed&&!asleep){std::lock_guard<std::recursive_mutex> lock(sceneGate);const auto &g=sea->giveWay;const auto &n=sea->nav;const passage::Hull me{n.pos,passage::unit(n.course),passage::GiveWay::flagHalf,passage::GiveWay::flagBeam};double least=1e9;for(const auto &b:g.moored){const auto h=b.id?g.hull(b.id,g.now):b.hull;const double d=passage::hullGap(me,h);near=std::min(near,d);if(d<least)least=d,beside=h.at;}}      // 每一格都量和旁边的船离多远，负的就是穿进去了
        // 浪推船的力读的是三格以前的结果，没读到算漏（feedback.inc 的 misses）。海战里是停下来等的，不会漏，这里只数航行。连：这四分之一秒里最长连着漏几格
        static unsigned tick0,miss0,steps,lost,run,worst;{const unsigned a=sea->tick,b=sea->misses;if(a<tick0||b<miss0)tick0=miss0=run=0;const unsigned da=a-tick0,db=b-miss0;steps+=da;lost+=db;if(da)run=db>=da?run+db:db?1:0;worst=std::max(worst,run);tick0=a;miss0=b;}
        if(++beat%15==0){      // 长跑乱开时看船位：四分之一秒一行（soak.py 的“手动乱开”）
        std::lock_guard<std::recursive_mutex> lock(sceneGate);const auto &n=sea->nav;const auto &r=n.sea.ports[n.last].road;fprintf(stderr,"NAV %.1f %.1f 朝 %.3f 速 %.2f 帆 %.2f 离岸 %.1f 泊 %d 近 %d 锚地 %.1f %.1f 停 %d 敌 %d 追 %d 令 %.3f 堵 %d 倒 %.1f 船距 %.2f 去 %d 页 %d 镜 %.2f 邻 %.1f %.1f 望 %.3f 格 %u 漏 %u 连 %u 船 %d 自动 %d 目的 %d 倍 %.2f 底 %.2f 许 %.1f 弯 %.1f 拴 %.1f 收 %d 事 %d 装 %d 看 %d 剩 %.0f 日 %.2f 时 %.2f 天色 %.2f 施工 %d\n",n.pos.x,n.pos.y,n.course,n.speed,n.sail,n.lastGap,n.berthed,n.nearby,r.x,r.y,frozen,sea->strangers97,sea->hunt97,n.order,n.blocked,n.backing,near,n.bound,duty.up?9:[self page],passage::FollowCamera::reach,beside.x,beside.y,n.view,steps,lost,worst,sea->count+1,n.automatic,n.goal,n.haste,n.pace,n.rate(),n.riding()?n.spry()*n.rail->at(n.run,n.hint).top:-1.,min(9999.,n.leash),n.mustering,n.heed,n.loading,n.gazing,n.riding()?n.rail->length()-n.run:-1.,n.time/90.,sea->hour,sea->displayHour,int(sea->home.busy()));near=99;worst=0;}
        static BOOL told;if(hud&&hud->told!=told&&(told=hud->told)){int sunk=0;const auto &t=hud->tale;for(int k=0;k<t.n;k++)sunk+=t.ship[k].fate==1;fprintf(stderr,"TOLD 结果 %d 沉 %d 共 %d\n",t.result,sunk,t.n);}}
    if(townTask&&!titled&&core_stranded(!core_street().hidden))[self showStreet:YES];
    if(titled&&sea){if(sea->opening97>=Sea::OPENING_TITLE)[self hoist];if(board){CoreTitle t;core_title(&t);[board show:t];}}
    for(CoreNews n;(n=core_news()).kind;)switch(n.kind){
        case CORE_ASLEEP:
            if(sea&&(titled||[self stale])){                // 读了海上存的档：这片海是上一位的，整片放掉，照新账另造。标题底下那片也一样
                turning=NO;if(titled){titled=NO;TitleBoard *b=board;board=nil;[b removeFromSuperview];}[self forget];[self layUp];called=YES;calledPort=n.port;[self raiseSea:n.port];break;}
            if(!sea){called=YES;calledPort=n.port;if(!rising&&!risen)[self raiseSea:n.port];[self launch];break;}
            [self readTroves];[self freshWatch];
            if(n.port>=0){[self putToSea:n.port];break;}
            fprintf(stderr,"TOWN awake behind the voyage\n");
            if(sea->fresh103){[self outfitFleet];break;}
            townAsleep=YES;
            [self takeBooks];if(townTask)[self goAshore];break;             // 起来之前就要进城的，接着进
        case CORE_QUAY:quay=n.port>0;if(!quay)[self spare];                                                     // 站在码头上，多半就要走：海先造好等着，点出港时不用现等
            else if(!sea&&!rising&&!risen&&roomy())[self raiseSea:-1];break;
        case CORE_LEAVING:quay=NO;if(!sea&&!rising&&!risen)[self raiseSea:n.port];break;
        case CORE_REPLY:[self report];break;
        case CORE_SHOWN:
            if(turning&&sea){turning=NO;[self forget];townTask=YES;halted=frozen=YES;[self showStreet:YES];[self layUp];break;}      // 在海上读了港里存的档：街景盖上来，这片海放掉，出港时照新账另造（launch）
            if(townTask){[self showStreet:YES];if(titled){[self strikeSea];titled=NO;TitleBoard *b=board;board=nil;[b removeFromSuperview];}}break;
        case CORE_TITLE:[self raiseTitle];break;
        case CORE_LOADING:turning=YES;townAsleep=NO;halted=frozen=YES;[self forget];[self freshWatch];if(hud){hud->townMessage=nil;hud.needsDisplay=YES;}break;
        case CORE_ENDED:[self putBy];break;                 // 在海上回主菜单，存不存已经问过、办过了
        case CORE_QUIT:[NSApp terminate:nil];break;
        case CORE_UNSAVED:sayUnsaved(n.port);break;
    }
    [self takeBooks];if(lamp_on())[self lampGlow];
}
// 新航程：内核照着我们这几条船造一支船队，要半秒（造船、存盘）。以前在这里攥着场景锁干等，画面和触摸一起冻住；现在后台等，船照开，好了再接上班
-(void)outfitFleet {
    vector<int> types;int left=-1;
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);for(int k=0;k<int(sea->hold103.size());k++)types.push_back(int(sea->code103(k)));if(!sea->nav.berthed)left=sea->nav.last;}
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        const bool made=core_fleet(types.data(),int(types.size()));if(left>=0)core_unmoor(left);      // 内核还没起来就离了港：这会儿补上
        dispatch_async(dispatch_get_main_queue(),^{
            if(!self->sea)return;
            {std::lock_guard<std::recursive_mutex> lock(self->sceneGate);if(made)self->sea->fresh103=false;}
            self->townAsleep=YES;[self takeBooks];if(self->townTask)[self goAshore];
        });
    });
}
// How many half hours have gone by since the rules last heard?
-(int)idle {std::lock_guard<std::recursive_mutex> lock(sceneGate);return max(0,int(sea->nav.time/90.*48+1e-6)-sea->date103);}
// The books have changed: look again. The rules' date holds; between two half hours the clock is ours.
-(void)takeBooks {
    if(!sea||titled)return;                                // 标题底下那条船不是玩家的
    CoreBooks b;core_books(&b);if(!b.seq||b.seq==sea->seen103||sea->fresh103||engaged.load())return;
    if(!sea->life103)sea->life103=b.life;else if(sea->life103!=b.life)return;      // 账已经是下一位的，这片海不收
    std::lock_guard<std::recursive_mutex> lock(sceneGate);
    if([self books:b to:sea]){sea->shot=3;time=0;frame=0;}       // another flagship, or other company: raise them anew
    sea->write103();if(hud){hud->lost=b.blind;hud.needsDisplay=YES;}
}
-(BOOL)books:(const CoreBooks&)b to:(Sea*)on {
    const bool woke=!on->seen103,moved=on->take103(b);auto &n=on->nav;
    const double t=b.date/48.*90.;if(n.time<t||((woke||townTask)&&int(n.time/90.*48+1e-6)!=b.date))n.time=t;     // 刚起来，或者在城里读了更早的档、另开了一局
    return moved;
}
// ---------- 场景离场 ----------
// 一上岸就放：这片海的显卡资源、船模、海图整片放掉，只留 Sea::Berthed103 那一份，再轮到城装东西，两边不同时在。海面本来就定住了，屏幕自己留着最后一格，街景从它化过来。
// 登岸时旁边有别人的船就不放：重造的海里没有它们。
-(void)strikeSea {
    if(!sea||!townTask||(!titled&&!sea->nav.berthed&&sea->strangers97))return;
    [self layUp];
}
-(void)layUp {
    [self takeBooks];                                      // 刚结的账先抄下来
    if(battleReady){battleReady=siegeReady=NO;battle97Drop();}
    Sea *old;{std::lock_guard<std::recursive_mutex> lock(sceneGate);if(titled)sea->closeOpening97();      // 开场不算数。算靠着港，选了别处起家的主角，出港才会换到那座城
        if(!titled)sea->write103();berthed=sea->berth103();old=sea;sea=nullptr;pace.reset();last=0;}ticker.paused=YES;[self shelve:YES];[self scrap:old];
}
-(void)scrap:(Sea*)old {                                   // 等显卡手上的活干完，在后台拆
    const bool tell=getenv("STREAM_LOG")||townTest;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{Cmd end=[old->queue commandBuffer];[end commit];[end waitUntilCompleted];id<MTLDevice> dev=old->dev;delete old;
        if(tell)fprintf(stderr,"SEA struck, %.0f MB on the card\n",dev.currentAllocatedSize/1048576.);}});
}
// 海面这一层收着的时候不占整屏的画布
-(void)shelve:(BOOL)on {surface.drawableSize=on?CGSizeMake(8,8):self.drawableSize;}
// 出港：在后台按靠泊那一份新造一片海，走满 45 格让浪和船身稳下来，城里最后一格一直垫着，造好了才换。码头一点出港就开造，内核睡下时多半已经好了
-(void)raiseSea:(int)port {
    if(berthed)if(auto &n=berthed->nav;n.berthed&&port>=0&&port<97&&port!=n.last){n.reset(port);n.dock();}                          // 在城里换了一趟航程：从那座港出来
    const simd_int2 z=Sea::opening(self.drawableSize.width,self.drawableSize.height);const int sky=weather;rising=YES;const Sea::Berthed103 *from=berthed.get();       // 换上之前 berthed 一直留着：中途退出要靠它收账
    [self shelve:NO];
    NSThread *yard=[[NSThread alloc] initWithBlock:^{@autoreleasepool{
        Away::Job job;Sea::Build105 one;const double began=CACurrentMediaTime();Sea::leaving103=from;Sea *built=new Sea(z.x,z.y);Sea::leaving103=nullptr;[self trim:built];
        CoreBooks b;core_books(&b);[self books:b to:built];
        rollUp(*built,sky,job);
        if(getenv("STREAM_LOG")||townTest)fprintf(stderr,"SEA raised in %.0f ms\n",1000*(CACurrentMediaTime()-began));
        Away::home(^{
            self->risen=built;self->rising=NO;[self launch];
            [self spare];
        });
    }}];
    yard.stackSize=8<<20;yard.qualityOfService=NSQualityOfServiceUserInitiated;[yard start];
}
-(void)spare {                                             // 又不走了：造好的海放掉。还站在码头上就留着
    Sea *made=risen;if(!made)return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_main_queue(),^{if(self->risen!=made||self->called||self->quay)return;self->risen=nullptr;[self shelve:YES];[self scrap:made];fprintf(stderr,"SEA not needed yet\n");});
}
-(void)launch {                                            // 海造好了，内核也睡下了，才换过去
    if(!risen||!called)return;Sea *built=risen;const int port=calledPort;risen=nullptr;called=NO;
    if(port>=0&&port<97&&built->nav.berthed&&built->nav.last!=port){[self scrap:built];called=YES;[self raiseSea:port];return;}     // 造的不是这座港
    CoreBooks b;core_books(&b);if([self books:b to:built]){[self scrap:built];called=YES;[self raiseSea:port];return;}      // 等着的时候在船坞换过船：照新船队重造
    if(port==-1||built->life103!=b.life){built->place103(b,port==-1);[self forget];}      // 读过档、另开了一局：船和发现过的港都换成这一位的
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);sea=built;berthed.reset();time=0;frame=45;last=0;built->write103();}ticker.paused=hud.hidden=NO;
    [self readTroves];[self freshWatch];
    [self putToSea:port];
}
-(void)trim:(Sea*)s {                                      // 整船近航的镜头和起手的帆、风
    if(getenv("THROTTLE"))s->throttle=clamp(float(atof(getenv("THROTTLE"))),0.f,1.4f);
    s->shot=3;s->yaw=getenv("YAW")?atof(getenv("YAW")):3.04f;if(!s->customWind){s->wind=getenv("WIND")?atof(getenv("WIND")):2.24f;s->customWind=true;}
}
// The town lies over the sea in the same window.
-(void)showStreet:(BOOL)on {[self street:on over:.16];}
-(void)street:(BOOL)on over:(double)secs {
    NSView *street=core_street();if(on?!street.hidden&&street.alphaValue>0:street.hidden)return;      // 正往回淡的也算没开：淡完的收尾会晚到，这时又进城了它就不收，光看 hidden 会以为街景还在
    if(on){street.hidden=NO;[self.window makeFirstResponder:street];fprintf(stderr,"[街] 摆上来\n");}else [self.window makeFirstResponder:self];
    CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"opacity"];a.fromValue=on?@0:@1;a.toValue=on?@1:@0;a.duration=secs;a.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut];     // 起点写明：刚取消隐藏的层还没上过屏，让系统自己找起点会一格跳到头
    [CATransaction begin];[CATransaction setCompletionBlock:^{if(!on&&(!self->townTask||self->titled))street.hidden=YES;}];street.alphaValue=on;[street.layer addAnimation:a forKey:@"cross"];[CATransaction commit];
}
-(void)putToSea:(int)port {
    std::lock_guard<std::recursive_mutex> lock(sceneGate);auto &n=sea->nav;
    [self takeBooks];townAsleep=YES;townTask=NO;townTime=n.time;if(hud)hud->landing=0;
    halted=frozen=NO;last=0;pace.reset();
    if(n.berthed)sea->faceOut97();                         // 海面这时还没露出来
    if(n.berthed&&port>=0)[self castOff];else sea->keep103();      // LAND_HOME：在大本营的店里转了一圈，船没动
    fprintf(stderr,"TOWN asleep at %.1f days\n",townTime/90.);[self showStreet:NO];
    if(core_plot()&&hud){hud->quay=YES;dispatch_async(dispatch_get_main_queue(),^{if(self->sea&&!self->townTask&&!self->hud->chart)[self toggleMap];else self->hud->quay=NO;});}      // 点的是“自动移动”：摊开海图选城，合上就回城（foldMap）
}
-(void)visitTown {
    auto &n=sea->nav;
    if(townTask||!n.berthed||!townSlots[n.last]||!sea->ledger103||[self onDuty:^{[self visitTown];}])return;
    townTask=YES;halted=frozen=YES;hud->townMessage=@"正在进城   ·   从城里出港就回到海上";hud.needsDisplay=YES;
    if(townAsleep)[self goAshore];                         // 内核还没起来：它一睡下就进（townNews）
}
-(void)goAshore {
    const int ticks=[self idle];townAsleep=NO;skies.trip();[self freshWatch];[self bearLamp];core_enter(sea->nav.last,ticks);[self strikeSea];
}
// 对账：coasts/sailing/townwalk.py 在外头起这个程序，城里归它走，海上归这里走。TOWN_TEST=2 在雅加达和马六甲之间来回，走到它收工为止；3 是海上续航，不进港先登岸寻宝，再进城；4 是巡港，十一座港各进一次。
-(void)testTown {
    int i=smokeStep++;
    auto key=[&](int code,NSString *text){
        [self keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:text charactersIgnoringModifiers:text isARepeat:NO keyCode:code]];
    };
    if(atoi(getenv("TOWN_TEST"))==6){[self testDoors:i];return;}if(atoi(getenv("TOWN_TEST"))==7){[self testDeed:i];return;}if(atoi(getenv("TOWN_TEST"))==9){[self testWonder];return;}if(atoi(getenv("TOWN_TEST"))==10){[self testLeap:i];return;}      // 大本营上岸，见 play/homeport/ashore.inc
    auto& n=sea->nav;
    static int stage=0,trips=0,diary=0;static double when=0;
    if(atoi(getenv("TOWN_TEST"))==3){
        if(i==4&&(n.berthed||townTask))abort();
        static bool fought=false;if(fought&&stage!=2&&stage<3||stage==11)if(townAsleep&&!townTask&&troves.empty()&&!engaged.load())stage=2;      // 按掉战报的那下回车，正好也放了小艇：已经登完岸
        if(!stage&&townAsleep){                             // 内核起来睡下了：挪到第一处宝物的岸边
            if(troves.empty())abort();auto at=troves[0].at;
            for(double r=30;r<(troves[0].w>0?6000:900);r+=8)for(int a=0;a<48;a++){auto p=at+passage::unit(a*M_PI/24)*r;if(n.sea.distance(p)>passage::keel+8&&(troves[0].w<=0||(n.sea.shore(p)<troveReach*.5&&fabs(p.x-at.x)<=troves[0].w&&fabs(p.y-at.y)<=troves[0].h))){double t=n.time;n.pos=p;n.lastGap=n.sea.distance(p);n.speed=n.sail=0;n.time=t;r=1e4;break;}}
            stage=1;smokeStep=100;return;
        }
        if(stage==1&&i>160&&hud->boatOn){                   // 水里有怪物守着的，头一下是开打；打赢了再放小艇
            bool foe=false;for(auto &t:troves)foe|=t.id==troveNow&&t.guard;if(foe&&fought)abort();const int id=troveNow;
            if(duty.out){if(foe)return;if(![self lower]||!duty.then)abort();fprintf(stderr,"LAND asked while the watch is out\n");void(^next)(void)=duty.then;duty.then=^{next();if(!townTask)abort();stage=2;};stage=12;return;}      // 条子还没交（水手正说着“发现了某某”）时点的登岸：记下了，说完接着登，点的这一下不许丢
            if(![self lower]||townTask==foe)abort();if(foe){fought=true;fprintf(stderr,"GUARD fight for %d\n",id);stage=11;__weak OceanView *me=self;[NSTimer scheduledTimerWithTimeInterval:1.5 repeats:YES block:^(NSTimer *c){OceanView *me_=me;if(stage!=11||!me_){[c invalidate];return;}static int beat=0;if(++beat%10==0&&me_->sea&&!me_->townTask)fprintf(stderr,"GUARD waits 战中 %d 醒着 %d 备着 %d 停着 %d 有船 %d 装着 %d\n",int(engaged.load()),!me_->townAsleep,int(me_->battleReady),int(me_->halted),int([me_ sailsUp]),int(waking120));if(waking120||!engaged.load())[me_ keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:me_.window.windowNumber context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36]];}];}else stage=2;return;      // 战报开着时海面不走拍子，靠那只钟把战报按掉
        }
        if(stage==11){static int calm=0;if(engaged.load()||!townAsleep||battleReady){calm=0;return;}
            if(++calm>120&&![self sailsUp]&&!halted){fprintf(stderr,"GUARD done, troves %zu\n",troves.size());stage=0;smokeStep=100;}return;}      // 船打着打着漂开了，照头一回那样再停到岸边
        if(stage==1&&i%300==299)fprintf(stderr,"GUARD boat %d now %d hail %d shore %.0f land %d hunting %d 守着 %x 船队 %d 画面 %.0f,%.0f\n",int(hud->boatOn),troveNow,int(hud->hailOn),n.sea.shore(n.pos),int(troveLand),int(n.hunting),troves.empty()?0:troves[0].guard,int(sea->strangers97),hud->boatAt.x,hud->boatAt.y);
        if(stage==1&&i>1500)abort();
        if(stage==2&&townAsleep){                           // 登完岸回到原处，停两秒让内核对完账，接着进城
            static int back=i;if(i<back+120||duty.out||duty.up)return;      // 正值班的时候按进城会记下来等一等，不是当场进，别拿它当没进成
           
            if(n.berthed||halted)abort();fprintf(stderr,"LANDED and back at sea\n");      // 宝物就在一座港门口的话，“入港”还指着那座，挪走要一起清
           
            double t=n.time;n.reset(47);n.door=-1;n.time=t+90.;key(36,@"\r");if(!n.berthed)abort();key(35,@"p");if(!townTask)abort();stage=3;return;
        }
        if(stage==3&&townAsleep){fprintf(stderr,"PASS a voyage gone on with lands, then P47\n");stage=4;}
        return;
    }
    if(atoi(getenv("TOWN_TEST"))==5){                       // 开到 TOWN_AT 这处补给站跟前：第一回等它自己出来问，第二回在锚地按停靠
        const int at=atoi(getenv("TOWN_AT"));static bool shown=false;
        if(shown!=duty.up)fprintf(stderr,"STATION %s %d nearby=%d\n",(shown=duty.up)?"up":"down",stage,n.nearby);
        if(!stage&&townAsleep&&!duty.fresh&&!duty.out&&i>90){
            {RulesOutcome o{};CoreBooks b;CoreSpoils got;core_books(&b);o.result=FIGHT_LEFT;for(int k=0;k<b.nShips;k++)o.mine[k].hp=max(1,b.ship[k].hp*6/10),o.mine[k].crew=b.ship[k].crew;o.tired[0]=20;if(!core_settle(-1,&o,&got))abort();}
            const auto road=n.sea.ports[at].road;double t=n.time;n.reset(at);n.time=t+9*90.;n.manual();
            for(int a=0;a<48;a++)if(auto p=road+passage::unit(a*M_PI/24)*((getenv("TOWN_FROM")?atof(getenv("TOWN_FROM")):3.6)*passage::cell);n.sea.clear(p,road,passage::keel+6)){n.pos=p;n.lastGap=n.sea.distance(p);n.course=n.order=passage::rel(road,p).angle();if(!n.seek(n.sea,{road}))abort();stage=1;break;}
            if(!stage)abort();fprintf(stderr,"STATION sails for %s\n",n.sea.ports[at].id.c_str());return;
        }
        if(hud->deed)[self shutDeed];                           // 能买的岸，头一回问完大本营那页自己摊开：这里不买
        if(stage==1&&n.canDock()&&n.speed<.05&&!duty.up&&!duty.out&&!duty.call){static int still=i;if(i<still+90)return;fprintf(stderr,"STATION at the road, asks again\n");key(36,@"\r");if(n.berthed||!duty.call)abort();stage=2;}
        return;
    }
    if(i==4&&(duty.out||duty.up)){smokeStep=4;return;}      // 起来就在值班、有人说话：外头的走查点完再进港
    if(i==4){
        if(!n.canDock()){double t=n.time;n.reset(50);n.time=t;}          // 接着打过仗的航程测：挪到雅加达门口
        key(36,@"\r");if(!n.berthed)abort();key(35,@"p");if(!townTask)abort();stage=1;when=n.time;return;}
    if(stage==1&&townAsleep){                               // 出港了：内核睡着，船已离泊，海面照走
        if(hud->chart)return;                               // 点的是“自动移动”，海图摊开了：等外头的走查来点
        if(n.berthed||halted)abort();
        fprintf(stderr,"LINK at sea from %s, trip %d\n",n.sea.ports[n.last].id.c_str(),++trips);stage=2;smokeStep=100;return;
    }
    if(stage==2&&trips==1){                                 // 头一趟在海上翻一次日志：页面真的露出来，再合上
        if(!diary&&i>=150&&[self logReady]&&!duty.up){key(37,@"l");diary=1;}
        else if(diary==1&&duty.up)diary=i;
        else if(diary>1&&i==diary+90){[core_sheet() keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\033" charactersIgnoringModifiers:@"\033" isARepeat:NO keyCode:53]];}
        else if(diary>1&&i==diary+100){[core_sheet() keyUp:[NSEvent keyEventWithType:NSEventTypeKeyUp location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil characters:@"\033" charactersIgnoringModifiers:@"\033" isARepeat:NO keyCode:53]];fprintf(stderr,"DIARY opened at sea\n");}
        if(diary<2||i<diary+110||duty.up||duty.out){if(i>1500)abort();return;}
    }
    if(stage==2&&i>=(trips==1?300:180)&&!duty.out){                    // 船队受点伤、累一点，过五天，进另一座港
        if(core_awake()>0){if(i>4000)abort();return;}    // 海上随机来的信、事件正说着话，内核醒着，不收战果：等 townwalk.py 点过去
        if(n.time<=when||n.pos.len()<=0)abort();
        {RulesOutcome o{};CoreBooks b;CoreSpoils got;core_books(&b);o.result=FIGHT_LEFT;for(int k=0;k<b.nShips;k++)o.mine[k].hp=b.ship[k].hp,o.mine[k].crew=b.ship[k].crew;o.mine[1].hp=max(1,b.ship[1].hp*6/10);o.mine[1].crew=max(1,b.ship[1].crew-9);o.tired[0]=20;if(!core_settle(-1,&o,&got))abort();}
        double t=townTime;static const int round[]={50,47,18,1,11,24,33,42,57,65,80};const int to=atoi(getenv("TOWN_TEST"))==4?round[trips%11]:n.last==50?47:50;n.reset(to);n.time=t+5*90.+.01;key(36,@"\r");if(!n.berthed||n.last!=to)abort();
        key(35,@"p");stage=1;when=n.time;smokeStep=300;
    }
}
