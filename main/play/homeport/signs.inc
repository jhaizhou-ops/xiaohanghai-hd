// 大本营房子上的牌子摆在哪：窗口里和离屏出图共用。z 是画布大小，返回几块
static int signsNow(Sea &sea,NSSize z,double u,int hot,SVCall *call,CGPoint *at,int *kind){
    static NSString *const names[8]={@"交易所",@"造船厂",@"酒馆",@"旅馆",@"自己家",@"",@"看看这片岸",@"动工"};struct Spot {CGPoint at;int kind;};vector<Spot> to;auto &p=sea.p;
    const auto &h=sea.home;const bool near=h.on&&passage::rel(sea.nav.sea.ports[h.site].road,sea.nav.pos).len()<=2*passage::cell;
    if(!h.building&&(h.mine||getenv("HOMEPORT")?sea.nav.berthed&&sea.nav.last==h.site:near))for(auto &d:sea.doorsNow())if(d.eye.y>1){      // 还没买的岸，船到了跟前就挂。式子同 gesture.inc 的 glass
        const CGPoint a=CGPointMake(z.width/2+MIDDLE_H*1.015*d.eye.x/d.eye.y,(z.height-MIDDLE_H)/2+MIDDLE_H*(p.horizon+(p.eye-d.eye.z)*1.015/d.eye.y));
        if(a.x>90*u&&a.x<z.width-90*u&&a.y>110*u&&a.y<z.height-60*u)to.push_back({a,d.kind});}
    sort(to.begin(),to.end(),[](auto &a,auto &b){return a.at.y>b.at.y;});if(to.size()>6)to.resize(6);const int n=int(to.size());
    // 每块牌子试一圈位置（往上、往两旁）：不压工具条、别的牌子、别人家的房顶，线不相交，左右次序和房子一样，挑离自己那栋最近的。先由近到远摆一遍，再来回调几轮。上回的位置占点便宜，免得镜头一晃就跳
    struct Tag {double half;int side=0,up=0;bool on=false;CGRect box{};CGPoint foot{};}tag[6];static int last[129][2];const CGRect tool=CGRectInset(sv_frame(SV_TOOLS),14*u,8*u);
    auto cross=[](CGPoint a,CGPoint b,CGPoint c,CGPoint d){auto turn=[](CGPoint o,CGPoint p,CGPoint q){return (p.x-o.x)*(q.y-o.y)-(p.y-o.y)*(q.x-o.x);};return turn(a,b,c)*turn(a,b,d)<0&&turn(c,d,a)*turn(c,d,b)<0;};
    auto through=[&](CGPoint a,CGPoint b,CGRect r){for(int q=1;q<24;q++)if(CGRectContainsPoint(CGRectInset(r,-4*u,-4*u),CGPointMake(a.x+(b.x-a.x)*q/24,a.y+(b.y-a.y)*q/24)))return true;return false;};
    for(int k=0;k<n;k++){const int i=__builtin_ctz(to[k].kind);tag[k].half=([names[i] length]>3?112:[names[i] length]>2?80:62)*u;}
    Tag blank[6],top[6];copy_n(tag,6,blank);double least=1e18;      // 从谁摆起结果不一样：由近到远、由远到近、自己家打头，各来一回，取总分最低的
    for(int way=0;way<3;way++){copy_n(blank,6,tag);double sum=0;int order[6];for(int k=0;k<n;k++)order[k]=way==1?n-1-k:k;if(way==2)stable_sort(order,order+n,[&](int a,int b){return to[a].kind==16&&to[b].kind!=16;});
    for(int round=0;round<5;round++){sum=0;for(int i=0;i<n;i++){const int k=order[i];auto &me=tag[k];const auto &s=to[k];double best=1e9;Tag pick=me;pick.on=false;
        for(int up=-110;up<=150;up+=up<0?110:30)for(int off=-210;off<=210;off+=30){      // -110：上头让工具条占了，挂到房子下面
            Tag t=me;t.side=off;t.up=up;t.on=true;t.box=CGRectMake(s.at.x+off*u-t.half,s.at.y-(85+up)*u,t.half*2,52*u);t.foot=CGPointMake(s.at.x+off*u,s.at.y-(33+up-(up<0?52:0))*u);double cost=1.1*fabs(off)+off*off/110.+(up<0?120:up);
            if(t.box.origin.y<8*u||t.box.origin.x<8*u||CGRectGetMaxX(t.box)>z.width-8*u||CGRectIntersectsRect(t.box,tool))continue;
            for(int j=0;j<n;j++)if(j!=k){auto &o=tag[j];if(CGRectContainsPoint(CGRectInset(t.box,-6*u,-10*u),to[j].at))cost+=130;if(!o.on)continue;
                if(CGRectIntersectsRect(CGRectInset(t.box,-6*u,-5*u),o.box))cost+=1e4;if(cross(s.at,t.foot,to[j].at,o.foot))cost+=400;if(through(s.at,t.foot,o.box)||through(to[j].at,o.foot,t.box))cost+=300;
                if(fabs(t.box.origin.y-o.box.origin.y)<60*u&&(s.at.x-to[j].at.x)*(t.foot.x-o.foot.x)<0)cost+=250;}
            if(last[s.kind][0]==off&&last[s.kind][1]==up)cost-=20;
            if(cost<best)best=cost,pick=t;}
        me=pick;me.on=best<9e3;sum+=best;}}                      // 实在没地方，这块先不挂
        if(sum<least)least=sum,copy_n(tag,6,top);}
    copy_n(top,6,tag);
    int m=0;for(int k=0;k<n;k++)if(tag[k].on){last[to[k].kind][0]=tag[k].side;last[to[k].kind][1]=tag[k].up;SVCall c;memset(&c,0,sizeof c);strlcpy(c.text,names[__builtin_ctz(to[k].kind)].UTF8String,sizeof c.text);c.big=2|tag[k].up<<4;c.side=tag[k].side;c.flip=hot==to[k].kind;call[m]=c;at[m]=to[k].at;kind[m++]=to[k].kind;}
    return m;
}
