// 大本营手上那几样还没办完的（deed.inc），watch.inc 递条子时要看
// door：站在家门口，等内核把戏演完
struct Deed {int order=0,arg=0;bool wait=false,pen=false,shut=true,door=false;double since=0,born=0;std::string name;bool shown[6]{};};      // order 要递的单子；wait 递出去了等账；shut 整页收着；shown 头一回到自己摊开过没有；born 这一页什么时候摊开的
static Deed deed;
// 推门进自己家：开、关、点。屋子怎么画在 room.h。开着时海停住不画，机器歇着
-(void)enterRoom:(const CoreBooks&)b{
    if(!hud||hud->room)return;memset(&hud->parlour,0,sizeof hud->parlour);auto &q=hud->parlour;q.site=b.home-1;q.have=b.homeHave;q.look=-1;q.table=b.homeTable;q.gone=b.homeGift;static_assert(sizeof q.proof==sizeof b.proof);memcpy(q.proof,b.proof,sizeof q.proof);put97(q.name,@(b.homeName));put97(q.mate,@(b.homeMate));
    hud->room=YES;halted=frozen=YES;CATransition *t=[CATransition animation];t.type=kCATransitionFade;t.duration=.35;[hud.layer addAnimation:t forKey:@"door"];hud.needsDisplay=YES;
}
-(void)leaveRoom{hud->room=NO;halted=frozen=NO;last=0;CATransition *t=[CATransition animation];t.type=kCATransitionFade;t.duration=.35;[hud.layer addAnimation:t forKey:@"door"];hud.needsDisplay=YES;[self refreshRoute];}
-(void)sitDown{if(!deed.order&&!duty.out&&!duty.up){deed.order=HD_TABLE;deed.since=CACurrentMediaTime();fprintf(stderr,"ROOM table\n");}}      // 再打一局
-(void)roomTap:(NSPoint)u hits:(const SVHit*)hits count:(int)n{
    int look=-1;for(int i=0;i<n;i++)if(CGRectContainsPoint(hits[i].r,u)){if(hits[i].code==53){[self leaveRoom];return;}if(hits[i].code==SV_TABLE){[self sitDown];return;}look=hits[i].pick;break;}
    hud->parlour.look=look==hud->parlour.look?-1:look;hud.needsDisplay=YES;      // 点别处、再点一次：放下
}
