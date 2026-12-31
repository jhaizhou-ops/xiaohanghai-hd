// 大本营不用指的那套：键盘、手柄拿方向键挑，确定就办。选中的样子就用本来指着时的样子（牌子变朱字，凹槽填朱，宝物亮起来），不另画框。
// 海湾里挑牌子；整页上挑先不买、改名、领取、买下；屋里挑架上的东西。点一下就清掉选中的
-(int)step:(int)cur page:(int)page by:(CGPoint)way{           // 从 cur 那一处往 way 走，最近的一处（pick）；没有就还是它；cur 不在，挑靠左上的头一处
    const SVHit *h;const int n=sv_hits(page,&h);const SVHit *me=nullptr;int first=-1;double top=1e18;
    for(int i=0;i<n;i++)if(h[i].pick>=0){if(h[i].pick==cur)me=h+i;const double s=CGRectGetMidY(h[i].r)*3+CGRectGetMidX(h[i].r);if(s<top)top=s,first=h[i].pick;}
    if(!me)return first;int best=cur;double least=1e18;
    for(int i=0;i<n;i++)if(h[i].pick>=0&&h+i!=me){const double x=CGRectGetMidX(h[i].r)-CGRectGetMidX(me->r),y=CGRectGetMidY(h[i].r)-CGRectGetMidY(me->r),on=x*way.x+y*way.y,off=fabs(x*way.y)+fabs(y*way.x);if(on<8)continue;const double d=on+2*off;if(d<least)least=d,best=h[i].pick;}
    return best;
}
// 海湾：靠在自己的港，左右挑牌子
-(BOOL)roveDoor:(int)by{
    if(!sea->nav.berthed||!hud->doors)return NO;std::vector<std::pair<double,int>> row;for(int k=0;k<hud->doors;k++)row.push_back({hud->doorAt[k].x+hud->door[k].side*sv_scale(),k});std::sort(row.begin(),row.end());
    int at=-1;for(size_t i=0;i<row.size();i++)if(doorKind[row[i].second]==doorPick)at=int(i);const int n=int(row.size());at=at<0?by>0?0:n-1:(at+by+n)%n;const int k=row[at].second;doorPick=doorKind[k];[self signDoors];
    [hud say:[NSString stringWithFormat:@"⟦%@⟧ 进去",@(hand_word(ACT_OK))] at:CGPointMake(row[at].first,hud->doorAt[k].y-(150+(hud->door[k].big>>4))*sv_scale()) mark:0 of:0];return YES;
}
-(BOOL)enterDoor{                                            // 挑着一块牌子：进去
    if(!doorPick||!sea->nav.berthed)return NO;const int k=doorPick;doorPick=0;for(int i=0;i<hud->doors;i++)if(doorKind[i]==k){[self visit:k];return YES;}[self signDoors];return NO;
}
// 整页和屋里。还回 YES 就是这一下用掉了
-(BOOL)focusKey:(int)code{
    const BOOL ok=code==36||code==76||code==49,esc=code==53;const CGPoint way=code==123?CGPointMake(-1,0):code==124?CGPointMake(1,0):code==126?CGPointMake(0,-1):CGPointMake(0,1);const BOOL arrow=code>=123&&code<=126;
    if(hud->room){
        int &look=hud->parlour.look;if(esc){if(look>=0)look=-1,hud.needsDisplay=YES;else [self leaveRoom];}
        else if(ok){if(look>=0)look=-1,hud.needsDisplay=YES;else if(hud->parlour.table)[self sitDown];}
        else if(arrow){look=[self step:look page:6 by:way];hud.needsDisplay=YES;}return YES;}
    if(hud->deed){
        if(deed.pen){if(ok||esc)[self penDown:nil];return YES;}if(esc){[self shutDeed];return YES;}if(!ok&&!arrow)return YES;
        const SVHit *h;const int n=sv_hits(7,&h);const SVHit *me=nullptr,*main=nullptr;for(int i=0;i<n;i++){if(1001+h[i].pick==hud->hot)me=h+i;if(h[i].pick==2)main=h+i;}
        if(!me){hud->hot=1001+(main?2:1);hud.needsDisplay=YES;}      // 头一下只亮出来，花钱的不会一按就办
        else if(ok){const CGPoint c=CGPointMake(CGRectGetMidX(me->r),CGRectGetMidY(me->r));[self deedTap:NSMakePoint(c.x,c.y) hits:h count:n];}
        else{hud->hot=1001+[self step:me->pick page:7 by:way];hud.needsDisplay=YES;}return YES;}
    return NO;
}
