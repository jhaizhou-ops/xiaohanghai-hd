// 大本营上岸：船停在湾里，城就在眼前，房子上挂牌子，点哪栋进哪间（作者 2026-12-24：“上岸的方式就直接点房子，房子上面有个标签就可以”）
-(void)signDoors{                                            // 每十分之一秒把牌子摆到房子上
    const int n=engaged.load()?0:signsNow(*sea,self.sheet,sv_scale(),doorHot?doorHot:doorPick,hud->door,hud->doorAt,doorKind);
    if(n||hud->doors)hud.needsDisplay=YES;hud->doors=n;
}
-(int)doorAt:(NSPoint)p{                                      // 牌子、线和它底下那截房子都算
    const double u=sv_scale();int best=0;double near=1e9;if(!hud->bare)for(int k=0;k<hud->doors;k++){const CGPoint a=hud->doorAt[k];const double y=p.y-a.y,tag=y+(59+(hud->door[k].big>>4))*u,x=p.x-a.x-hud->door[k].side*u;
        if(fabs(x)<88*u&&fabs(tag)<36*u&&fabs(x)<near){near=fabs(x);best=doorKind[k];}                       // 牌子
        else if(fabs(p.x-a.x)<55*u&&y>-40*u&&y<60*u&&200*u+fabs(p.x-a.x)<near){near=200*u+fabs(p.x-a.x);best=doorKind[k];}}      // 房子
    return best;
}
-(BOOL)knock:(NSPoint)p{const int k=[self doorAt:p];doorPick=0;if(!k)return NO;doorHot=k;[self signDoors];doorHot=0;[self visit:k];return YES;}      // 按下去亮一下，下回摆牌子就灭
// 进 k 号店：和放小艇登岸同一条路（hunt.inc 的 lower）。海面停住、放掉，内核在自己的线程上进店（bridge.c 的 ashore），出来它再睡下，海照原样造回来
-(void)visit:(int)k{
    if(k==64){[self openDeed];return;}
    if(!sea||townTask||!townAsleep||duty.up||engaged.load()||!sea->ledger103||!sea->home.on||!sea->nav.berthed||sea->nav.last!=sea->home.site)return;
    CoreBooks b;core_books(&b);if(!b.home||[self onDuty:^{[self visit:k];}])return;      // 买没买，内核说了算
    if(k==16){[self goHome];return;}if(k==128){[self openDeed];return;}
    fprintf(stderr,"DOOR %d\n",k);halted=frozen=YES;townTask=YES;townAsleep=NO;[self freshWatch];core_land(LAND_HOME-k,[self idle]);[self strikeSea];
}
-(void)goHome{CoreBooks b;core_books(&b);if(b.home<=0||b.homeLevel<3)return;if(b.homeCall&&!deed.door){deed.door=true;deed.order=HD_DOOR;deed.since=CACurrentMediaTime();return;}deed.door=false;fprintf(stderr,"DOOR 16\n");[self enterRoom:b];}      // 屋里那一页见 room.inc
// 对账：qa/上岸.py 在外头起程序、在店里按键，海上归这里走（TOWN_TEST=6）。四块牌子各点一次，回来核船位、牌子、日历、钱、人；再核不该进店的几种情形。DOORS=rest：靠着不动过一天，看海面报给内核的是哪座港、水粮疲劳怎么变。平时靠着钟是停的，这里替它拨
-(void)testDoors:(int)i{
    #define WANT(X) if(!(X)){fprintf(stderr,"DOORS FAILED %d %s\n",step,#X);abort();}
    static const int all[4]={1,2,4,8};static int step=0,since=0;static passage::V at;static NSString *signs;const char *how=getenv("DOORS");auto &n=sea->nav;
    auto quiet=[&]{return self->townAsleep&&!duty.out&&(!duty.fresh||n.berthed)&&!duty.up&&!self->hud->told;};
    auto list=[&]{NSMutableString *s=[NSMutableString new];for(int k=0;k<self->hud->doors;k++)[s appendFormat:@"%d@%.0f,%.0f ",doorKind[k],self->hud->doorAt[k].x,self->hud->doorAt[k].y];return s;};
    auto tap=[&](int kind){                                 // 真的点在那块牌子上
        for(int k=0;k<self->hud->doors;k++)if(doorKind[k]==kind){const double u=sv_scale(),fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080),x=self->hud->doorAt[k].x,y=self->hud->doorAt[k].y-(65+(self->hud->door[k].big>>4))*u;
            for(NSEventType t:{NSEventTypeLeftMouseDown,NSEventTypeLeftMouseUp}){NSEvent *e=[NSEvent mouseEventWithType:t location:[self convertPoint:NSMakePoint(x*fit,self.bounds.size.height-y*fit) toView:nil] modifierFlags:0 timestamp:0 windowNumber:self.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];if(t==NSEventTypeLeftMouseDown)[self mouseDown:e];else [self mouseUp:e];}return true;}
        return false;};
    auto idle=[&]{return !self->townTask&&self->sea&&self->sea->nav.berthed&&!duty.then;};
    if(!since)since=i;if(i>since+900)WANT(!"等太久");if(!quiet()||i<since+(n.berthed?180:60))return;       // 每一步先等三秒：内核对完日子；刚造好的海镜头还要两秒才推到位
    CoreBooks b;core_books(&b);int crew=0;for(int k=0;k<b.nShips;k++)crew+=b.ship[k].crew;
    if(how&&!strcmp(how,"rest")){
        static CoreBooks was;auto sum=[](const CoreBooks &q,int RulesShip::*what){int s=0;for(int k=0;k<q.nShips;k++)s+=q.ship[k].*what;return s;};
        if(!n.berthed){n.dock();WANT(n.berthed)n.time+=90/48.;since=i;return;}      // 靠上以前剩的那一格照旧按在海上过，报完才算靠稳
        if(!duty.ashore)return;if(!step){was=b;n.time+=90;step=1;since=i;return;}if(b.date<was.date+48)return;
        fprintf(stderr,"DOORS rest at %d date %d>%d water %d>%d food %d>%d fatigue %d>%d\n",n.last,was.date,b.date,sum(was,&RulesShip::water),sum(b,&RulesShip::water),sum(was,&RulesShip::food),sum(b,&RulesShip::food),was.fatigue,b.fatigue);[NSApp terminate:nil];step=9;return;
    }
    if(!step&&!n.berthed){[self enter];WANT(n.berthed)since=0;return;}                                       // 自己的港：直接靠，不问村庄那一套
    if(static int turned=0;!step&&hud->doors<5&&turned++<20){[self look:.3];since=i-90;return;}                                             // 续航回来船头不一定朝着城：转头去找
    if(!step){
        at=n.pos;signs=list();fprintf(stderr,"DOORS signs %s\n",signs.UTF8String);WANT(n.berthed&&n.last==sea->home.site)WANT(hud->doors>=4)WANT(b.home>0)
        engaged=true;[self visit:1];engaged=false;WANT(idle())                  // 海战中
        townAsleep=NO;[self visit:1];townAsleep=YES;WANT(idle())                // 内核没睡着
        duty.up=true;[self visit:1];duty.up=false;WANT(idle())                  // 内核正在说话
        [self visit:16];WANT(hud->room&&halted)[self leaveRoom];WANT(!hud->room&&!halted&&idle())      // 自己家：推门进屋，再出来
    }else{
        const int date=int(n.time/90.*48+1e-6);NSString *now=list();
        fprintf(stderr,"DOORS back %d gold %lld/%lld date %d/%d crew %d/%d ships %d/%d fatigue %d/%d signs %s\n",all[(step-1)%4],sea->gold103,(long long)b.gold,date,b.date,sea->hands103(),crew,int(sea->hold103.size()),b.nShips,sea->tired103,b.fatigue,now.UTF8String);
        WANT(n.berthed&&n.last==sea->home.site)WANT(n.pos.x==at.x&&n.pos.y==at.y)WANT([now isEqualToString:signs])WANT(!halted&&!frozen)
        WANT(sea->gold103==b.gold&&sea->hands103()==crew&&int(sea->hold103.size())==b.nShips&&sea->tired103==b.fatigue)WANT(date>=b.date&&date<=b.date+1)
    }
    if(step==4){[self enter];WANT(!n.berthed)[self signDoors];WANT(!hud->doors)[self visit:1];WANT(!townTask&&!duty.then)fprintf(stderr,"DOORS PASS four in, four out\n");[NSApp terminate:nil];step=9;return;}      // 离泊了：没有牌子，也进不去
    if(step>4)return;fprintf(stderr,"DOORS tap %d\n",all[step]);WANT(tap(all[step]))WANT(townTask)step++;since=0;
}
