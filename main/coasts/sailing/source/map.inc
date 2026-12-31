// ---------- 航线图：选哪个港、怎么走、不能自动走的缘由 ----------
-(int)seaOf:(int)i {                                       // 这一处归哪片海，7 是七海之外
    using namespace passage;auto &n=*snapshot;if(i>=SEA_HEAD)return i-SEA_HEAD;if(i<97&&n.home[i]>=0)return n.home[i];
    return seaHere(n,[self placeOf:i]);
}
-(passage::V)placeOf:(int)i {return i>=CHART_SITES?passage::Pilot::markAt(i-CHART_SITES):snapshot->sea.ports[i].road;}
// 名册按海域分组，次序同图上那一排海名；组里先港、再补给站、再名胜奇观，各按从船这儿走海路多远排。海路远近用核过的航线加，没有航线的从最近一座港再量过去
-(void)openChart{
    if(!snapshot)return;using namespace passage;auto &n=*snapshot;links.clear();listAt=-1;cachedSelection=0;
    for(int i=0;i<CHART_SITES;i++)if((i!=n.last||!n.berthed)&&(!n.unseen(i)||(leaps&&i<97&&!n.shut[i])))links.push_back(i);      // 瞬间移动开着，没到过的小港也列出来，另有记号
    for(int k=0;k<MARKN;k++)if(n.charted[k])links.push_back(CHART_SITES+k);
    int here=0;for(int i=1;i<86;i++)if(rel(n.pos,n.sea.ports[i].road).len()<rel(n.pos,n.sea.ports[here].road).len())here=i;
    std::vector<double> sail(86,1e12);sail[here]=0;for(int i=0;i<86;i++)if(i!=here){double all=0;int at=here;for(int k:n.sea.itinerary(here,i)){const double d=n.sea.lengths[at*86+k];all+=d<0?rel(n.sea.ports[at].road,n.sea.ports[k].road).len():d;at=k;}if(at==i)sail[i]=all;}
    struct Row{int sea,kind,id;double far;};std::vector<Row> row;
    for(int i:links){const V at=[self placeOf:i];double d=i<86?sail[i]:1e12;if(const int a=[self seaOf:i];d>1e11)for(int k=0;k<86;k++)if(a>6||[self seaOf:k]==a)d=min(d,sail[k]+rel(at,n.sea.ports[k].road).len());const double line=rel(at,n.pos).len();if(line<60*cell)d=line;row.push_back({[self seaOf:i],i>=CHART_SITES?2:i>=97&&i!=n.hearth,i,d});}
    std::sort(row.begin(),row.end(),[](const Row &a,const Row &b){return a.sea!=b.sea?(a.sea==7?99:a.sea)<(b.sea==7?99:b.sea):a.kind!=b.kind?a.kind<b.kind:a.far<b.far;});
    links.clear();for(auto &r:row){if(links.empty()||[self seaOf:links.back()]!=r.sea)links.push_back(SEA_HEAD+r.sea);links.push_back(r.id);}
    // 照原版：在港里看这座城归的那片海（503f0 靠港时记下，1163f0 出港照它翻），在海上看船在的这片，出了七海才是全世界。两片海叠着的地方不照原版的次序，见 app/link.h 的 sea_here（内测 某位玩家）
    const bool home=n.berthed||n.outward;      // 码头上点“自动移动”，是先起锚再摊开海图：刚出港、还没走出两格半，也算在港里
    area=lastArea=home?[self seaOf:n.last]:seaHere(n,n.pos);drift=asea=leapDry=NO;selected=0;slim=NO;sv_chartSlim(0);[self turn:area];
    const int to=n.landmark>=0?CHART_SITES+n.landmark:n.goal!=n.last||!n.berthed?n.goal:-1;if(auto at=std::find(links.begin(),links.end(),to);to>=0&&at!=links.end())selected=at-links.begin();
    chart=YES;self.needsDisplay=YES;
}
// 右边那张纸收、放：图不动，只是露多少。点了城、船队、图上一处，自己放出来，选中的那处不许又被纸盖住
-(void)fold:(BOOL)on{if(slim==on)return;slim=on;sv_chartSlim(on);if(on){const Screen s=self.screen;sv_chartShy(&s);}self.needsDisplay=YES;}
-(void)unfold{if(slim){[self fold:NO];turnKey=0;}}
-(void)wholeChart{zoom=1;tx=ty=0;}
-(void)grow:(double)by at:(CGPoint)u{const Screen on=self.screen;if(!(zoom>=1))[self wholeChart];sv_chartGrow(&on,u.x,u.y,by,&zoom,&tx,&ty);self.needsDisplay=YES;}      // 手指底下那一处不动
-(void)grow:(double)by{                                     // 没有手指、光标可认的：手柄、键盘，照着选中的那处放大
    const Screen on=self.screen;if(!(zoom>=1))[self wholeChart];const passage::V at=asea?seaAt:[self placeOf:links[selected]];CGPoint u=sv_chartSpot(&on,area,turn,at.x/passage::cell,at.y/passage::cell,zoom,tx,ty);if(!sv_chartOver(&on,u.x)||u.x<0||u.y<0||u.y>on.h)u=CGPointMake(on.w*.35,on.h/2);[self grow:by at:u];
}
-(void)drag:(CGPoint)d{                                     // 世界图左右是接着的：横着拖就转，没放大也行
    const Screen on=self.screen;if(area==7){turn=remainder(turn-sv_chartTurns(&on,d.x,max(1.f,zoom)),2500.);d.x=0;self.needsDisplay=YES;}if(!(zoom>1))return;sv_chartDrag(&on,d.x,d.y,&zoom,&tx,&ty);self.needsDisplay=YES;
}
// 世界图转到哪儿：船、去处、整条航线都看得见。转多少见 canvas.h 的 worldTurn。换了去处才重算，手拖过的不抢
-(void)face:(SVChart*)c{
    if(c->area==7){const int key=1+(c->sail?90000+c->sail:c->sea?100000+seaTick:c->to)*2+(c->ok&&c->path>1);
        if(key!=turnKey){turnKey=key;double lo=0,hi=0,to=remainder((c->sea?c->sx:[self placeOf:links[selected]].x/passage::cell)-c->x,2500.);
            if(c->sail){double at[69][3];const int n=sv_sails(7,at);for(int i=0;i<n;i++)if(int(at[i][0])==c->sail-1)to=remainder(at[i][1]-c->x,2500.);}
            else if(c->ok&&c->path>1){double d=0;for(int i=1;i<c->path;i++)d+=remainder(double(c->px[i])-c->px[i-1],2500.),lo=min(lo,d),hi=max(hi,d);if(hi-lo<=1800)to=d;else lo=hi=0;}
            lo=min(lo,to);hi=max(hi,to);turn=sv_chartFace(turn,c->x,lo,hi);
            if(zoom>1){const Screen on=self.screen;sv_chartShow(&on,7,turn,c->x+to,c->sea?c->sy:[self placeOf:links[selected]].y/passage::cell,&zoom,&tx,&ty);c->tx=tx;c->ty=ty;}}}
    c->turn=c->area==7?turn:0;
}
-(void)turn:(int)a {                                       // 翻到哪片海；手上选的不在那儿，就选那片海里最近的一座
    area=a;[self wholeChart];turn=0;turnKey=0;if(area!=7)lastArea=area;drift=asea=leapDry=NO;sail=0;listAt=-1;self.needsDisplay=YES;if(links.empty())return;selected=clamp(int(selected),0,int(links.size())-1);
    if(links[selected]>=SEA_HEAD||(area!=7&&[self seaOf:links[selected]]!=area)){auto at=std::find(links.begin(),links.end(),SEA_HEAD+area);if(at!=links.end())selected=at-links.begin()+1;else if(links[selected]>=SEA_HEAD)selected++;}
}
-(void)choose:(NSInteger)k {                               // 选名册上第几行：图跟着翻到它那片海。看着全世界的，不翻
    k=clamp(int(k),0,int(links.size())-1);if(links[k]>=SEA_HEAD){[self turn:links[k]-SEA_HEAD];return;}
    asea=leapDry=NO;sail=0;selected=k;self.needsDisplay=YES;const int a=[self seaOf:links[k]];if((area!=7||drift)&&a!=area&&!(links[k]>=97&&area!=7&&sv_inArea([self placeOf:links[k]].x/passage::cell,[self placeOf:links[k]].y/passage::cell,area))){area=a;[self wholeChart];drift=a==7;if(a!=7)lastArea=a;}
    const Screen on=self.screen;const passage::V at=[self placeOf:links[k]];sv_chartShow(&on,area,turn,at.x/passage::cell,at.y/passage::cell,&zoom,&tx,&ty);      // 放大着的时候，名册上选的那处要看得见
}
-(void)taste:(int)k {const int id=links[selected];good=goodAt==id&&good==k+1?0:k+1;goodAt=id;self.needsDisplay=YES;}      // 点特产的第几格：写出分类和等级，再点一下收起来
// 图上的舰队：点谁看谁的牌子，-1 收起来。选着的港不动，牌子收了还是它
-(void)look:(int)id {
    double at[69][3];const int n=sv_sails(area,at);asea=leapDry=NO;sail=0;self.needsDisplay=YES;for(int i=0;i<n;i++)if(int(at[i][0])==id){sail=id+1;const Screen on=self.screen;sv_chartShow(&on,area,turn,at[i][1],at[i][2],&zoom,&tx,&ty);}
}
-(void)nextSail {double at[69][3];const int n=sv_sails(area,at);if(!n)return;int k=0;for(int i=0;i<n;i++)if(int(at[i][0])==sail-1)k=(i+1)%n;[self look:int(at[k][0])];}      // 没有手指、光标的：一支支往下看
-(void)step:(int)by {const int n=int(links.size());int k=clamp(int(selected)+by,0,n-1);if(links[k]>=SEA_HEAD)k+=by<0&&k>0&&by>-2?-1:1;[self choose:k];}      // 跳过题头；头一行是题头，上到顶停在它下面那座
-(int)listFrom:(int)rows {                                 // 名册从第几行摆起：一页一页翻。从这一组头一座摆起，题头那行的海名写在名册顶上
    int head=int(selected);while(head>0&&links[head]<SEA_HEAD)head--;head++;const int off=int(selected)-head,top=head+max(0,off)/rows*rows;return max(0,min(top,int(links.size())-rows));
}
-(void)tellChart {                                         // CHART_LOG=1：走查用，翻到哪片海、选着谁变了就写一行
    static const bool on=getenv("CHART_LOG");if(!on||links.empty())return;using namespace passage;auto &n=*snapshot;const int id=links[selected];char t[160];snprintf(t,sizeof t,"CHART 海=%d 选=%d 归=%d 船=%d 见过=%d",area,id,[self seaOf:id],seaHere(n,n.pos),int(count(n.discovered.begin(),n.discovered.begin()+97,true)));if(sail)snprintf(t+strlen(t),sizeof t-strlen(t)," 舰队=%d",sail-1);if(asea||leapDry)snprintf(t+strlen(t),sizeof t-strlen(t)," 点%s=%.2f,%.2f,%d",asea?"海":"陆",seaAt.x/cell,seaAt.y/cell,seaTick);
    if(slim)snprintf(t+strlen(t),sizeof t-strlen(t)," 收=1");
    static std::string was;if(was==t)return;const bool anew=was.empty();was=t;fprintf(stderr,"%s\n",t);if(anew){fprintf(stderr,"CHARTLIST");for(int i:links)i>=SEA_HEAD?fprintf(stderr," [%d]",i-SEA_HEAD):i<CHART_SITES?fprintf(stderr," %s",n.sea.ports[i].name.c_str()):fprintf(stderr," #%d",i-CHART_SITES);fprintf(stderr,"\n");}
}
static dispatch_queue_t sv_plotter(void){static dispatch_queue_t q=dispatch_queue_create("plotter",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));return q;}      // 排路排在一条队上，草稿只占一份
-(SVChart)chartNow{SVChart c=[self chartDraft];[self face:&c];return c;}
-(SVChart)chartDraft{
    using namespace passage;auto &n=*snapshot;SVChart c;[self tellChart];memset(&c,0,sizeof c);for(int &r:c.row)r=-1;
    static struct{V at{1e9,0};int last=-1,gates=0;std::map<int,std::vector<int>> to;std::shared_ptr<const Pilot::Nearby> told;} kept;      // 海图摊开时船不动，每座港的走法算一回就够；名册一页十来行都要问
    const int gates=std::accumulate(n.gate.begin(),n.gate.end(),0)*4+n.known(n.last)*2+n.berthed;if(rel(kept.at,n.pos).len()>1||kept.last!=n.last||kept.gates!=gates||kept.told!=n.chartered)kept={n.pos,n.last,gates,{},n.chartered},cachedSelection=cachedSelection>0&&cachedSelection<=CHART_SITES?0:cachedSelection;
    auto route=[&](int to)->const std::vector<int>&{auto at=kept.to.find(to);return at!=kept.to.end()?at->second:kept.to[to]=n.verdict(to)==4?std::vector<int>{}:n.route(to);};
    int desired=links[selected];const bool spot=asea||leapDry||desired>=CHART_SITES;const int key=asea||leapDry?-1-seaTick:desired+1;auto chain=spot?std::vector<int>{desired}:route(desired);const int no=spot?n.crewGate:n.verdict(desired);const bool eligible=!no;
    const bool bare=leapDry||(asea&&!leaps);if(bare&&cachedSelection!=key)cachedSelection=key,points.clear();      // 图上随手点的一处只立方位标，不排航线
    if(spot&&!bare&&cachedSelection!=key){                           // 名胜、奇观、图上点的海面：全程现排，放后台，排好了再画上去
        cachedSelection=key;points.clear();const V from=n.pos,to=asea?seaAt:Pilot::viewAt(desired-CHART_SITES);auto water=n.atlas;const int want=cachedSelection;__weak PilotHUD *view=self;
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{const std::vector<Hull> none;auto way=std::make_shared<std::vector<V>>(Seek{*water,none}.route(from,to));Ocean::tidy();way->insert(way->begin(),from);dispatch_async(dispatch_get_main_queue(),^{PilotHUD *me=view;if(me&&me->chart&&me->cachedSelection==want&&way->size()>1){me->points=*way;me.needsDisplay=YES;}});});
    }
    const bool homeward=!spot&&n.hearth>=97&&desired==n.hearth;if(homeward&&eligible&&cachedSelection!=desired+1){cachedSelection=desired+1;points.assign(1,n.pos);points.insert(points.end(),n.chartered->homeward.begin(),n.chartered->homeward.end());}      // 回大本营：问的时候已经排好了
    if(!spot&&!homeward&&cachedSelection!=desired+1&&(!n.berthed||n.last==n.hearth)){      // 船在海上、停在大本营：头一段得现排，放后台，排好了再画上去
        cachedSelection=desired+1;points.clear();const V from=n.pos;const int origin=n.last,want=cachedSelection;auto water=n.atlas;__weak PilotHUD *view=self;
        if(eligible)dispatch_async(sv_plotter(),^{auto way=std::make_shared<std::vector<V>>(1,from);std::vector<std::vector<V>> legs;V tail=from;int at=origin;for(int node:chain){auto leg=water->track(tail,at,node);at=node;if(leg.empty()){legs.clear();break;}tail=leg.back();legs.push_back(std::move(leg));}if(legs.size())*way=Rail::sketch(*water,from,std::move(legs));Ocean::tidy();
            dispatch_async(dispatch_get_main_queue(),^{PilotHUD *me=view;if(me&&me->chart&&me->cachedSelection==want&&rel(me->snapshot->pos,from).len()<1&&way->size()>1){me->points=*way;me.needsDisplay=YES;}});});
    }
    if(!spot&&!homeward&&cachedSelection!=desired+1){
        cachedSelection=desired+1;points.clear();points.push_back(n.pos);int origin=n.last;std::vector<std::vector<V>> legs;V tail=n.pos;
        for(int node:chain){
            auto path=n.sea.track(tail,origin,node);origin=node;
            if(path.empty()){legs.clear();break;}
            tail=path.back();legs.push_back(std::move(path));
        }
        if(legs.size())points=Rail::sketch(n.sea,n.pos,std::move(legs));
    }
    c.leap=leaps;c.slim=slim;c.quay=quay;c.lost=lost;if(goodAt!=desired)good=0;c.good=good;if(asea||leapDry){c.sea=asea?1:2;c.sx=seaAt.x/cell;c.sy=seaAt.y/cell;strlcpy(c.name,seaName,sizeof c.name);}c.from=n.last;c.moored=n.berthed;c.to=desired;c.ok=eligible;c.wait=!spot&&no==4;c.book=diary;c.legs=int(chain.size());c.area=area;c.at=int(selected);c.count=int(links.size());c.tick=seaTell;c.group=[self seaOf:links[c.at]];const Screen on=[self screen];const int rows=sv_rows(&on);if(listAt!=selected)c.first=[self listFrom:rows];else c.first=max(0,min(listTop,c.count-rows));for(int i=0;i<c.count;i++)if(links[i]<SEA_HEAD)c.all++,c.nth+=i<=selected;c.hull=fame?100+fame:hull;c.x=n.pos.x/cell;c.y=n.pos.y/cell;c.sail=sail;c.zoom=max(1.f,zoom);c.tx=tx;c.ty=ty;
    for(int i=0;i<c.legs-1&&i<28;i++)c.via[i]=chain[i];
    for(int j=0;j<min(rows+1,10);j++){int k=c.first+j;if(k>=c.count)continue;c.row[j]=links[k];c.far_[j]=links[k]>=SEA_HEAD?0:links[k]>=CHART_SITES?!n.crewGate:n.verdict(links[k])==4?-1:n.verdict(links[k])?0:int(route(links[k]).size());}
    if(eligible&&points.size()>1){
        double voyage=0;for(size_t j=1;j<points.size();j++)voyage+=rel(points[j],points[j-1]).len();c.length=float(round(voyage/cell*10)/10);
        size_t all=points.size(),step=max<size_t>(1,(all+SV_PATH-2)/(SV_PATH-1));for(size_t j=0;j<all;j+=step){c.px[c.path]=points[j].x/cell;c.py[c.path++]=points[j].y/cell;}
        if((all-1)%step&&c.path<SV_PATH){c.px[c.path]=points[all-1].x/cell;c.py[c.path++]=points[all-1].y/cell;}
    }
    static NSString *const need[5]={@"",@"两头和沿途的城，都要有自家份额才能自动航行。",@"要有舰长才能自动航行。",@"甲板上派一位测量员，才能自动航行。",@""};
    NSString *said=n.known(n.last)&&no<4&&desired<97?@(routeSay[no]):@"";if(spot){put97(c.why,no?[(n.ruled?@(routeSay[no]):@"") stringByAppendingString:need[no]]:@"");return c;}put97(c.why,desired==n.hearth&&n.hearth>=97?no==1?@"回大本营的水路没排出来，只能自己开过去。":[(n.ruled&&no<4?@(routeSay[no]):@"") stringByAppendingString:need[no]]:desired>=97?@"村庄和补给站只能自己开过去。":no==1&&n.last==n.hearth?@"从大本营出发，要去的城和沿途的城都要有自家份额，才能自动航行。":no?[said stringByAppendingString:need[no]]:@"");return c;
}
