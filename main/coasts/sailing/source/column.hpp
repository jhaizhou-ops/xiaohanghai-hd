#pragma once
// 僚舰一字长蛇：旗舰走过的水记成一条航迹，后头的船就骑在上面，第几条落后几个船位。位置和船头都从线上读，
// 所以倍率再高也不掉队、不横着走，也不用自己认路：旗舰走得过的水，她们一定走得过。
// 还没在线上的（刚打完一仗散在各处）先沿自己那条弯并进来，旗舰慢着等。单位同海图。
#include "giveway.hpp"
namespace passage{
struct Column{
    struct Mark{V at;double s,yaw,bend=0;double top=0,told=-1e9;};      // top：这一处后头的船最多赶多快，told：旗舰走到哪儿时算的
    struct Hand{
        double idle=0;                                             // 归队时没在走、也没并上线，歇了几秒：先等几秒那种排法等够了就不许再等；旗舰走远了还没动身的，接回队尾
        double x=0,lag=0,way=0,yaw=0,rudder=0;V at;                  // x：在航迹上走到哪儿；way 是她自己的船速
        shared_ptr<const Rail> own;double join=0;size_t hint=0;      // 并进来的那一段：join 是接上航迹的地方
        double gear=1,scan=0,gone=0;int cast=0;double out=0,calm=0,wait=0,ahead=0,hold=0,pace=9.5;                              // 离泊：0 在线上 1 还躺着 2 在掉头 3 转好了，等着并到旗舰身后
        double half=13;int seat=0;bool fresh=true,bare=false;vector<double> path;double base=0,foot=0,beat=0,tow=1,gait=0;int go=0;V shy;                 // seat：她是第几条僚舰。line 里按前后排
    };
    // 船身中点隔多远：战场上的长蛇（Duel::Fight::room111）是船身加 12，那儿要紧凑；赶路时放宽到 26，斜桅才不会伸到前船的船尾上
    static double room(double a,double b){return .699*(18/13.*(a+b)+26);}
    void space(){double d=0,last=13;for(auto &h:line){d+=room(last,h.half);last=h.half;h.lag=d;}}
    const Hand *of(int seat)const{for(auto &h:line)if(h.seat==seat)return &h;return nullptr;}
    vector<Mark> trail;double s=0,head=0;bool astern=false;      // astern：旗舰正倒着走
    V now;vector<Hand> line;
    vector<V> ahead97;                                       // 旗舰接下来要走过的地方。画面那边每帧报来
    static Hull hull(V at,double yaw,double half){return {at,unit(yaw),half,half*GiveWay::flagBeam/GiveWay::flagHalf};}
    // 身后这条队伍占着的水：旗舰选路时当停船绕开，不从自己人身上开过去
    void bulk(vector<Hull> &out)const{
        double last=0;for(auto &h:line){const auto m=pose(h);out.push_back(hull(m.at,h.yaw,h.half));if(!h.cast&&h.x>=h.join)last=max(last,s-h.x);}
        for(double d=30;d<last;d+=16){const auto m=read(s-d);out.push_back(hull(m.at,m.yaw,10));}      // 后船还要走过的那一段
    }
    static constexpr double Free=9;                          // 选路时离自己人的船身至少空这么宽（seek.hpp）
    // ---------- 跟着走，别压上自己人 ----------
    // 平常各在各的船位上。航线绕回来、要从队伍身上过的时候，船位就不能只按落后几个船身算了：把旗舰接下来那段路接在航迹后头，
    // 一步一步往前推，每一步拿船身量。照船位跟下去谁也不碰，就照旧；碰得着，就从头到尾排一遍：哪一段等、哪一段走、哪一段往后退。
    // 前头的先排，后头的让前头的。排到旗舰停住为止，所以停稳了也不叠。
    static constexpr double Foot=5,Cell=2.5,Clear=4,Snug=2,Tick=1.2;static constexpr int Settle=36;      // Foot：旗舰一步走多远；Cell：僚舰的位置分多细；Clear：重排时船身之间想空多宽；Snug：照船位跟下去也有这么宽就不重排（高倍速收船时前后本来只隔 3）；旗舰停住以后一步算 Tick 秒
    static double post(const Hand &h,double speed){return h.lag*(.96+.04*smooth(.3,6,abs(speed)));}      // 船位落后旗舰多远：起步时前头的先走，停船时后头的多滑一段，靠拢一点再停
    static double trim(double haste){return min(.6,.9/max(1.,haste));}      // 差一格补多快：倍率越高、一秒走的路越多，补得越轻，不然来回冲过头
    double spry=1;                                                     // 赶路时转头快放几倍，和旗舰一样（Pilot::Spry）
    double pinched=0,sailed=0,jam=1e9;                                 // sailed：旗舰一共走了多远；jam：走到那儿之前得先等等
    double scout=0;                                          // 离下回再推一遍还有几秒
    vector<V> route;vector<Mark> soon;double beat=0;         // 旗舰接下来的路：骑着航线的是一串点；亲自掌舵的是每 beat 秒她在哪儿（会顶岸、会倒船）
    // 每帧看一眼旗舰要往哪儿走
    template<class P>void watch(const P &p){
        spry=p.riding()?p.brisk():p.spry();easy=p.riding()&&spry>1?Easy:0;
        if(leaving||p.bound)p.coming(ahead97);else ahead97.clear();
        if(scout>0||line.empty())return;route.clear();soon.clear();
        if(p.riding())p.coming(route);else if(!p.swing&&(p.speed>.05||p.sail>0)){beat=clamp(Foot/(max(p.speed,3.)*max(1.,p.haste)),.08,1.2);p.foresee(17,beat,[&](int,V at,double yaw){soon.push_back({at,0,yaw});});}
    }
    void foresee(double speed,double haste){
        vector<Mark> way{trail.back()};way.back().yaw=head;double cut=s,end=s;int K=Settle,go=0;vector<double> S{s},pace{speed},took{Foot/clamp(speed,.6,7.4)};vector<Hull> flag{hull(now,head,13)};      // S：旗舰每一步在航迹的哪儿；cut 往前的航迹还没铺
        auto at=[&](double x){if(x<=cut)return read(x);size_t j=1;while(j+1<way.size()&&way[j].s<x)j++;if(way.size()<2)return way[0];const auto &p=way[j-1],&q=way[j];const double u=clamp((x-p.s)/max(1e-6,q.s-p.s),0.,1.);return Mark{p.at+rel(q.at,p.at)*u,x,p.yaw+delta(q.yaw,p.yaw)*u};};
        const bool helm=soon.size()>2;const double s0=sailed;jam=1e9;
        if(helm){                                            // 亲自掌舵：一步一拍，倒船的时候往回走
            K=go=int(soon.size())-1;for(int k=1;k<=K;k++){const V d=rel(soon[k].at,soon[k-1].at);const double l=d.len()*(d.dot(unit(soon[k-1].yaw))<-1e-6?-1:1);S.push_back(S.back()+l);took.push_back(beat*haste);pace.push_back(l/took[k]);flag.push_back(hull(soon[k].at,soon[k].yaw,13));}
            const int low=int(min_element(S.begin(),S.end())-S.begin());cut=min(s,S[low]);way.clear();for(int k=low;k<=K;k++)if(way.empty()||S[k]>way.back().s+.2)way.push_back({flag[k].at,S[k],k?soon[k].yaw:head});end=way.back().s;
        }else{
            for(auto &q:route){const V d=rel(q,way.back().at);const double l=d.len();if(l<1)continue;way.push_back({q,way.back().s+l,way.back().yaw+delta(d.angle(),way.back().yaw)});}
            for(size_t j=1;j+1<way.size();j++)way[j].yaw+=.5*delta(way[j+1].yaw,way[j].yaw);
            end=way.back().s;go=int((end-s)/Foot);K=go+(end-s>140?0:Settle);      // 航线还没到头的，不用排停稳以后
            for(int k=1;k<=K;k++){S.push_back(s+min(k,go)*Foot);pace.push_back(k>go?0:clamp(sqrt(speed*speed+1.2*Foot*(k-.5)),.6,7.4));took.push_back(k>go?Tick:Foot/pace[k]);const auto m=at(S[k]);flag.push_back(hull(m.at,m.yaw,13));}      // 旗舰刚起步时一步要好几秒，僚舰来得及多挪几格
        }
        // 弯急的地方船头要扫一圈，船身当方的量
        auto broad=[](Hull h,double turn){if(turn>.9)h.beam=max(h.beam,h.half*min(1.,.2+.5*turn));return h;};
        vector<vector<vector<Hull>>> laid(1,vector<vector<Hull>>(K+1));      // 每条排好的船、每一步：船身在哪儿。旗舰一步里转得多的，中间多量几下
        for(int k=0;k<=K;k++){auto &l=laid[0][k];l.push_back(flag[k]);if(!k)continue;
            if(helm){const V d=rel(flag[k].at,flag[k-1].at);const double y=flag[k-1].axis.angle(),w=delta(flag[k].axis.angle(),y);const int n=int(abs(w)/.3);for(int a=1;a<=n;a++)l.push_back(hull(flag[k-1].at+d*(double(a)/(n+1)),y+w*a/(n+1),13));if(k<K)l.push_back(flag[k+1]);}
            else{const double x0=S[k-1],x1=min(end,S[k]+(k<go?.5*Foot:0));const int n=x1>x0?1+min(6,int(abs(at(x1).yaw-at(x0).yaw)/.3)):0;for(int a=1;a<=n;a++){const auto m=at(x0+(x1-x0)*a/n);l.push_back(hull(m.at,m.yaw,13));}}}
        for(size_t i=0;i<line.size();i++){
            auto &h=line[i];h.path.clear();h.foot=0;h.beat=helm?beat*haste:0;const Hull self=hull(h.at,h.yaw,h.half);
            if(h.cast||s-h.x>700){laid.push_back(vector<vector<Hull>>(K+1,{self}));continue;}
            const bool own=h.x<h.join;const int back=own?0:int(min(60.,max(0.,h.x-trail.front().s-1))/Cell),M=back+int(max(0.,end-h.lag*.96+10-h.x)/Cell)+1;
            vector<Hull> spot(M+1);vector<char> made(M+1,0);
            auto on=[&](int m)->const Hull&{if(!made[m]){made[m]=1;const double x=h.x+(m-back)*Cell;if(m==back)spot[m]=self;else if(x<h.join){const auto n=h.own->at(h.own->length()-(h.join-x),h.hint);spot[m]=hull(n.at,n.yaw,h.half);}else{const auto n=at(x);spot[m]=broad(hull(n.at,n.yaw,h.half),abs(at(x+4).yaw-at(x-11).yaw));}}return spot[m];};
            auto live=[&](const vector<double> &walk){                 // 照这个走法开，每一步船身怎么摆：船头跟不上急弯，会斜着晚几秒
                vector<vector<Hull>> r(K+1);r[0]={self};double yaw=h.yaw,turn=h.rudder/haste;
                for(int k=1;k<=K;k++){const int n=max(1,int(took[k]/.25+.5));for(int a=1;a<=n;a++){const double x=walk[k-1]+(walk[k]-walk[k-1])*a/n,go=(walk[k]-walk[k-1])/took[k];Mark m,q;
                    if(x<h.join){const auto w=h.own->at(h.own->length()-(h.join-x),h.hint);m={w.at,x,w.yaw,w.bend};}else m=at(x),q=at(x+1),m.bend=delta(q.yaw,m.yaw);
                    tend(yaw,turn,m.yaw,m.bend*go,took[k]/n,1/15.);if(a==n||(a%2==0&&abs(turn)>.3))r[k].push_back(hull(m.at,yaw,h.half));}}
                return r;};
            auto meets=[&](int k,const Hull &me){double g=1e9;for(auto &l:laid)for(auto &o:l[k]){const V d=rel(o.at,me.at);const double r=me.half+o.half+Clear;if(d.dot(d)<r*r)g=min(g,hullGap(me,o));}return g;};
            auto tight=[&](int k,int m){return meets(k,on(m));};
            vector<double> face(M+1,1e9);auto heading=[&](int m){if(face[m]>1e8){const double x=h.x+(m-back)*Cell;face[m]=x<h.join?h.own->at(h.own->length()-(h.join-x),h.hint).yaw:at(x).yaw;}return face[m];};      // 倒着穿过急弯，船头要原样再甩一遍：宁可在弯前等
            auto berth=[&](int k){return clamp(int(floor((S[k]-post(h,pace[k])-h.x)/Cell+.5))+back,0,M);};
            // 照船位跟下去是什么样：和 drive 里平常那一支同一个算法
            vector<double> walk(K+1,h.x);bool clean=true;const double g0=tight(0,back);double x=h.x,way=h.way;
            for(int k=1;k<=K;k++){for(double rest=took[k];rest>1e-9;){const double t=min(rest,.2),miss=S[k-1]+(S[k]-S[k-1])*(1-rest/took[k])-post(h,pace[k])-x,v=pace[k]<0?clamp(miss*.6,-3.,5.):pace[k]+clamp(miss*trim(haste),-pace[k],2.8);rest-=t;way=max(pace[k]<0?-3.:0.,way+clamp((v-way)*(v<way?3.2:2.6),-2.4,1.9)*t);x+=way*t;}walk[k]=x=min(x,end);}
            auto run=live(walk);for(int k=1;k<=K&&clean;k++)for(auto &o:run[k])if(const double g=meets(k,o);g<Snug&&(g<g0-.01||(k>6&&g<1)))clean=false;
            if(!clean){
                // 一格一格排：走到哪儿、这一步走了几格（就是多快），一步之内快不了也慢不了多少
                constexpr int Low=6,Many=16;const int W=M+1;auto id=[&](int q,int d){return q*Many+d+Low;};vector<float> cost(W*Many,1e30f),next(W*Many);vector<signed char> from((K+1)*W*Many,0);
                cost[id(back,clamp(int(floor(h.way*took[0]/Cell+.5)),-Low,Many-Low-1))]=0;int lo=back,hi=back;
                for(int k=1;k<=K;k++){fill(next.begin(),next.end(),1e30f);const int want=berth(k);const double beat=.5*(took[k-1]+took[k]);int a=M,b=0;vector<float> pay(W,-1);
                    for(int q=lo;q<=hi;q++)for(int d=-Low;d<Many-Low;d++){const float c0=cost[id(q,d)];if(c0>=1e29f)continue;const double v=d*Cell/took[k-1],e=.5*Cell/took[k-1];
                        const int d0=max(-Low,int(ceil(max(-3.,v-e-2.4*beat)*took[k]/Cell-.5))),d1=min(Many-Low-1,int(floor(min(max(pace[k],0.)+2.8,max(v,0.)+e+1.9*beat)*took[k]/Cell+.5)));
                        for(int n=d0;n<=max(d0,d1);n++){const int to=q+n;if(to<0||to>M)continue;
                            if(pay[to]<0){const double g=tight(k,to);pay[to]=(to<want?.02f*(want-to):.25f*(to-want))+(g>=Clear?0.f:float(g<.5?300+60*(.5-g):6*(Clear-g)));}
                            const float c=c0+pay[to]+(n<0?.1f-.2f*n+3*float(abs(heading(to)-heading(q))):0.f)+.03f*abs(n-d);if(c<next[id(to,n)]){next[id(to,n)]=c;from[k*W*Many+id(to,n)]=d;a=min(a,to);b=max(b,to);}}}
                    if(a>b){a=lo;b=hi;next=cost;for(int q=lo;q<=hi;q++)for(int d=-Low;d<Many-Low;d++)from[k*W*Many+id(q,d)]=d;}      // 不会走到：总能原地不动
                    lo=a;hi=b;cost.swap(next);}
                int at_=int(min_element(cost.begin(),cost.end())-cost.begin()),q=at_/Many,d=at_%Many-Low;for(int k=K;k>=1;k--){walk[k]=h.x+(q-back)*Cell;const int was=from[k*W*Many+id(q,d)];q-=d;d=was;}walk[0]=h.x;
                h.path=walk;h.base=s;h.go=go;run=live(walk);
            }
            if(!clean)for(int k=1;k<=min(go,K)&&jam>1e8;k++)for(auto &o:run[k]){bool hit=false;for(auto &f:laid[0][k])if(const double g=hullGap(o,f);g<.5&&g<hullGap(self,laid[0][0][0])-.01)hit=true;if(hit){jam=s0+abs(S[k]-s);break;}}      // 怎么排都要碰着旗舰：旗舰到那儿之前先收住
            laid.push_back(run);
        }
    }
    // 照排好的走：这会儿该在哪儿、该多快
    double follow(Hand &h,double speed,double dt)const{
        const int K=int(h.path.size())-1;double u=(s-h.base)/Foot;if(h.beat>0){h.foot+=dt/h.beat;u=h.foot;}else if(u>=h.go-.2){h.foot+=dt/Tick;u=h.go+h.foot;}u=clamp(u,0.,double(K));
        const int k=min(int(u),K-1);const double a=h.path[k],b=h.path[k+1],x=a+(b-a)*(u-k),pace=h.beat>0?1/h.beat:k<h.go?clamp(sqrt(speed*speed+.6*Foot),.6,7.4)/Foot:1/Tick;
        return clamp((b-a)*pace+clamp((x-h.x)*.8,-3.,2.8),-3.,speed+4);
    }
    static constexpr double step=2;
    bool laid()const{return trail.size()>1;}
    // 最后一条还差多远才到位
    double behind()const{double d=0;for(auto &h:line)if(!h.cast)d=max(d,s-h.lag-h.x);return d;}
    bool gathering()const{for(auto &h:line)if(h.cast||h.x<h.join)return true;return false;}
    Mark read(double x)const{
        if(x<=trail.front().s){auto m=trail.front();m.at=m.at+unit(m.yaw)*(x-m.s);return m;}
        size_t a=0,b=trail.size()-1;while(b-a>1){const size_t m=(a+b)/2;(trail[m].s<=x?a:b)=m;}
        const auto &p=trail[a],&q=trail[b];const double d=max(1e-6,q.s-p.s),u=clamp((x-p.s)/d,0.,1.),w=1-u,turn=delta(q.yaw,p.yaw);
        const V to=rel(q.at,p.at);
        // 弧长参数的三次曲线；两头的朝向就是船头，倒车留下的那一点点反着的不管
        return {p.at+unit(p.yaw)*(u*w*w*d)+to*(u*u*(3-2*u))-unit(q.yaw)*(u*u*w*d),x,p.yaw+turn*u,p.bend*w+q.bend*u};
    }
    Mark pose(const Hand &h)const{
        if(h.cast)return {h.at,h.x,h.yaw,0};
        if(h.x>=h.join||!h.own)return read(h.x);
        const auto n=h.own->at(h.own->length()-(h.join-h.x),h.hint);return {n.at,h.x,n.yaw,n.bend};
    }
    // 旗舰这一拍走到 at。倒车时把走回头的那一段收起来
    void lay(V at,double yaw){
        if(pivot){now=at;head=yaw;return;}
        if(!laid()){now=at;head=yaw;return;}
        const V d=rel(at,now);const double go=d.len(),ahead=d.dot(unit(yaw));sailed+=go;now=at;head=yaw;
        astern=ahead<-1e-6;if(astern){                                            // 倒着走不一定沿原路：尾巴上一直收到她身后那一格为止，路程照实际隔多远算，不留断口
            s-=go;auto past=[&]{const auto &p=trail[trail.size()-2];return p.s>s-12&&(p.s>=s-.01||rel(at,p.at).dot(unit(p.yaw))<.01);};while(trail.size()>2&&past())trail.pop_back();
            const auto &p=trail[trail.size()-2];s=p.s+max(.01,rel(at,p.at).len());trail.back()={at,s,yaw};return;}
        s+=go;
        // 最后一格总是旗舰自己；够长了再添新的
        if(s-trail[trail.size()-2].s>=step){trail.push_back({at,s,yaw});bent(trail.size()-2);bent(trail.size()-3);}else trail.back()={at,s,yaw,trail.back().bend};
        double keep=60;for(auto &h:line)keep=max(keep,s-h.x+40);
        if(trail.size()>1200||(trail.size()>64&&trail[32].s<s-keep-64)){size_t n=0;while(n+3<trail.size()&&trail[n+1].s<s-keep)n++;trail.erase(trail.begin(),trail.begin()+n);}
    }
    // 弯度要平：隔开几格量
    void bent(size_t i){if(i>=trail.size())return;const size_t a=i>3?i-3:0,b=min(trail.size()-1,i+3);if(b>a)trail[i].bend=delta(trail[b].yaw,trail[a].yaw)/max(1e-6,trail[b].s-trail[a].s);}
    // 整条队伍都还没转完弯，就先别赶：后头的船也得转得过来。返回地上最多走多快
    // 看弯和旗舰一个看法（rail.hpp 的 glide）：看一秒里走过的那一段，航迹上零点几度的细抖不算。原来是逐点看，外海上也被细抖压到两三成（内测 某位玩家）
    static constexpr double Helm=.27;
    double nimble()const{return spry>1?min(6.,Nimble*spry):1;}           // 赶路时后头的船转得比旗舰再快一点。船头跟线的那副舵也得按这个快慢走，不然船身来不及转，就横着出去了
    static constexpr double Nimble=1.3;
    static constexpr double Easy=360;double easy=0;bool coast=false;      // 照航迹赶路时，僚舰最多落下多远旗舰才等；0 是照旧寸步不离
    double limit(Mark &m,size_t i){
        if(s-m.told<(s-m.s<80?1:12)||(m.told>0&&m.told-m.s>400))return m.top;m.told=s;      // 旗舰刚走过的地方弯度还在变，勤算
        const size_t u=i>2?i-3:0,w=min(trail.size()-1,i+3);const double twist=abs(trail[w].bend-trail[u].bend)/max(1.,trail[w].s-trail[u].s);
        m.top=min(Helm/max(1e-9,abs(m.bend)),sqrt(.22/max(1e-12,twist)));
        auto yaw=[&](double x){size_t a=0,b=trail.size()-1;x=clamp(x,trail[a].s,trail[b].s);while(b-a>1){const size_t k=(a+b)/2;(trail[k].s<=x?a:b)=k;}const double d=max(1e-6,trail[b].s-trail[a].s);return trail[a].yaw+delta(trail[b].yaw,trail[a].yaw)*(x-trail[a].s)/d;};
        for(double g=24;g<=Rail::Fast;g*=1.3)if(g>m.top){double y[7];y[0]=yaw(m.s-.75*g);for(int k=1;k<7;k++)y[k]=y[k-1]+delta(yaw(m.s+(k-3)*g/4),y[k-1]);
            if(abs(y[5]-y[1])>Helm||abs(y[6]+y[0]-2*y[3])>.22*.5625)continue;bool even=true;for(int k=2;k<5;k++)even&=abs(y[k]-(y[1]+(y[5]-y[1])*(k-1)/4))<Rail::Stray;if(even)m.top=g;}
        return m.top;
    }
    // 照航迹赶路时，在线上的一条眼下最多走多快：前头那几道弯她自己转得过来、来得及收
    double reach(const Hand &h){
        const double quick=nimble();double top=1e9;size_t a=0,b=trail.size()-1;while(b-a>1){const size_t m=(a+b)/2;(trail[m].s<=h.x?a:b)=m;}
        for(size_t i=a;i<trail.size();i+=3){const double lead=quick*Rail::Fall*max(0.,trail[i].s-h.x);if(lead>top||lead>2600)break;top=min(top,max(3.4,quick*limit(trail[i],i))+lead);}return top;
    }
    double leash(double ground){
        double top=1e9;if(!laid())return top;if(!muster.on&&soon.size()<2)top=guard();
        if(muster.on){top=guard();                              // 归队：排好了要等的几秒；前头横着船也慢下来（guard），别压上去
            if(muster.t<muster.wait)return 0;
            if(muster.alone&&muster.idle<(lenient()?6:2))return 0;            // 路上没人了，只剩还没动身的：打完仗、拖着船的停下等她六秒，平常赶路两秒。等四十秒一样收不拢，倒把旗舰钉在原地
        }
        const double quick=nimble();                            // 离港时泊位上那道弯不算：后头的船各按自己拐得过来的快慢出来，旗舰不等（drive 里的 most）
        for(auto &h:line){if(h.cast||h.x<h.join)continue;
            if(easy>0){top=min(top,reach(h)+2*max(0.,easy-(s-h.lag-h.x)));continue;}      // 赶路时队伍可以拉开：她落下还不到 easy，旗舰就先走，她过了弯自己赶上来
            size_t a=0,b=trail.size()-1;while(b-a>1){const size_t m=(a+b)/2;(trail[m].s<=h.x?a:b)=m;}
            for(size_t i=a;i<trail.size()&&trail[i].s<h.x+ground*4+20;i+=3)if(!leaving||trail[i].s>0)top=min(top,max(3.4,quick*limit(trail[i],i))+quick*Rail::Fall*max(0.,trail[i].s-h.x));}
        return top;
    }
    // 刚打完，俘来的船躺在跟前：她先让（Tow::yield）。贴着岸、夹在别的船当中让不开，拦了旗舰 Through 秒，就许旗舰从她身上过去，走出 70 步再照旧。不许把旗舰锁死（内测 某位玩家：两条俘船在岸边围住，手动、自动都走不出去）
    static constexpr double Through=2.5;double thru=0;V thruAt;mutable bool held=false;
    void past(double dt,double speed){
        if(hulks.empty())thru=0;else if(thru>=Through){if(rel(now,thruAt).len()>70)thru=0;}
        else if(rel(now,thruAt).len()>5)thru=0,thruAt=now;else if(held&&speed<.5)thru+=dt;
        held=false;
    }
    // 亲自掌舵时前头横着自家的船：和前头有岸一样早早收住，让她先挪开。返回地上最多走多快
    double guard()const{
        double top=jam<1e8?sqrt(2*max(0.,jam-sailed-5)):1e9;const Hull me=hull(now,head,13);const double near=muster.on&&max(muster.idle,muster.block)>4?.4:2.5;double run=0;V last=now;      // near：等了四秒还让不开，就贴着慢慢挤过去，还是不碰

        auto shut=[&](V at,double yaw){run+=rel(at,last).len();last=at;const Hull m=hull(at,yaw,13);for(auto &h:line){const Hull o=hull(h.at,h.yaw,h.half);const double g=hullGap(m,o);if(g<near&&g<hullGap(me,o)-.01)return true;}if(thru<Through)for(auto &o:hulks){const double g=hullGap(m,o);if(g<.4&&g<hullGap(me,o)-.01)return held=true;}return false;};
        for(size_t k=1;k<soon.size()&&run<26;k++)if(shut(soon[k].at,soon[k].yaw))return min(top,sqrt(1.4*max(0.,run-4)));
        if(muster.on)for(size_t k=1;k<route.size()&&run<26;k++){const V d=rel(route[k],now);if(d.dot(unit(head))<0&&k<4)continue;if(shut(route[k],rel(route[k],route[k-1]).angle()))return min(top,sqrt(1.4*max(0.,run-4)));}
        return top;
    }
    // 船头再往哪边转就扫着自家的船：1 左 2 右，先别往那边转；4 前 8 后，再走半步就碰上
    int cramp()const{const Hull me=hull(now,head,13);int r=0;for(int e:{1,-1}){const Hull m=hull(now,head+e*.06,13);for(auto &h:line){const Hull o=hull(h.at,h.yaw,h.half);const double g=hullGap(m,o);if(g<.8&&g<hullGap(me,o)-1e-6)r|=e>0?1:2;}}
        for(int e:{1,-1})for(auto &h:line){const Hull o=hull(h.at,h.yaw,h.half);const double g=hullGap(hull(now+unit(head)*(e*.6),head,13),o);if(g<.35&&g<hullGap(me,o)-1e-6)r|=e>0?4:8;}return r;}
    // 每帧告诉旗舰：能开多快、往哪边转得动、要不要等人
    template<class P>void tell(P &p){p.guard=guard();p.cramp=cramp();p.leash=leash(p.speed*p.haste);p.mustering=mustering();}
    // 航迹打了结，后船前后都堵着：第 i 条起都不跟了，按归队那套重新排弯接回来
    void unravel(size_t i,double speed){for(size_t j=i;j<line.size();j++)if(!line[j].cast)park(line[j]);for(auto &h:line)h.path.clear(),h.calm=0;leaving=false;pinched=0;jam=1e9;muster={};muster.on=muster.fresh=true;muster.way=speed;}
    // 停在港里或刚到一处：身后先铺一条看得见的水。wet(at,yaw,half) 答一条船躺在那儿行不行，越小越好，0 是宽敞
    template<class Wet>bool moor(V at,double yaw,const vector<double> &halves,Wet wet,const Rail *way=nullptr,const vector<V> *shun=nullptr,double cap=1e18){
        pivot=leaving=out=false;s=0;now=at;head=yaw;line.assign(halves.size(),{});for(size_t i=0;i<line.size();i++)line[i].half=halves[i],line[i].seat=int(i);space();if(line.empty()){trail={{at-unit(yaw)*10,-10,yaw},{at,0,yaw}};return true;}
        const double need=line.back().lag+line.back().half+12;double best=cap;vector<Mark> pick;
        auto turn=[](int i){const int n=(i+1)/2;return (i&1?1:-1)*(n*.0036+n*n*.0004);};      // 从直的试起，最急的半径二十上下：窄港里要拐出去，才排得到开阔的水面上
        for(int i=0;i<17;i++)for(int j=0;j<17;j++){
            const double k0=turn(i),k1=turn(j);
            double cost=9*(abs(k0)+abs(k1)+abs(k1-k0))/.0042*.12,a=yaw;V p=at;vector<Mark> back{{at,0,yaw}};size_t next=0;Hull laid[6]{hull(at,yaw,13)};int n=1;
            for(double d=4;d<=need&&cost<best;d+=4){
                const double k=k0+(k1-k0)*smooth(need*.25,need*.65,d);p=p-unit(a+.5*k*4)*4;a+=k*4;back.push_back({p,-d,a});
                if(shun)for(auto &b:*shun)if(const V q=rel(b,p);abs(q.x)<17&&abs(q.y)<17)cost+=max(0.,17-q.len());      // 后头的船要从这儿过，别压着停着的小船
                if(shun){const V q=rel(p,at);const double go=q.dot(unit(yaw)),off=abs(q.dot(unit(yaw+M_PI_2)));if(go>-4&&go<260&&off<44)cost+=.25*(44-off);}      // 尾巴别兜到旗舰前头去
                if(next<line.size()&&d>=line[next].lag){
                    cost+=wet(p,a,line[next].half);const Hull me=hull(p,a,line[next].half);for(int k=0;k<n;k++)if(hullGap(me,laid[k])<4)cost+=60;if(n<6)laid[n++]=me;      // 弯过来别压着自己人
                    if(way)for(double u=0;u<240;u+=12){const double gap=rel(way->at(u).at,p).len();if(gap<30)cost+=(30-gap)*.35;}      // 别躺在要出去的路上
                    next++;
                }
            }
            if(cost<best)best=cost,pick=back;
        }
        if(pick.empty()){poor=1e18;return false;}reverse(pick.begin(),pick.end());trail=pick;for(size_t i=0;i<trail.size();i++)bent(i);
        for(size_t i=0;i<line.size();i++){auto &h=line[i];h.x=-h.lag;const auto m=read(h.x);h.at=m.at;h.yaw=m.yaw;h.join=-1e9;}
        poor=best;return best<60;
    }
    double poor=0;bool out=false;                             // poor：上回摆得多挤，越小越好；out：整队是朝外停的，尾巴还没全出来
    // 看不见的时候把整队摆成朝外：旗舰在头里，船头冲着前头水面最长、最宽的那边，僚舰在后头沿一条弯着的水排开，起锚就顺着它出去，谁也不用掉头（作者 2026-12-27）。
    // 宽的港船还停在泊位二十以内，窄的往外让一截，把水留给后头的船。boats 是港里停着的小船，别冲着她们。wish 是选好的航线往哪边出去，没选就不给。返回真表示摆好了，at、yaw 是旗舰的新位置
    template<class Wet>bool face(const Ocean &sea,V road,const vector<double> &halves,Wet wet,const vector<V> &boats,V &at,double &yaw,const double *wish=nullptr){
        vector<V> shun;for(auto &b:boats)if(rel(b,road).len()<420)shun.push_back(b);
        struct Pick{double cost;V at;double yaw;};vector<Pick> all;const double tight=keel+3;
        for(double shift:{0.,10.,18.,35.,55.,80.,110.,145.,185.})for(int i=0;i<72;i++){
            const double a=i*5*rad;const V u=unit(a),n{-u.y,u.x},p=road+u*shift;if(sea.distance(p)<tight||!sea.clear(p,road,keel))continue;
            auto reach=[&](V from,double w,double most){const V d=unit(w);double far=0;while(far<most&&sea.distance(from+d*(far+8))>=tight)far+=8;return far/most;};
            const double lead=reach(p,a,600);if(lead<.2)continue;
            double cost=30*(1-lead)+60*max(0.,.5-lead)+(shift<20?-.15*shift:.2*(shift-20));for(double k:{-20.,20.})cost+=8*(1-reach(p+n*k,a,400));for(double k:{-30.,-15.,15.,30.})cost+=4*(1-reach(p,a+k*rad,400));
            for(auto &b:shun){const V d=rel(b,p);const double go=d.dot(u),off=abs(d.dot(n));if(go>-10&&go<320&&off<26)cost+=(26-off)*(go<160?1.:.4)+(off<14&&go<220?40:0);}
            if(wish)cost+=26*abs(delta(a,*wish));all.push_back({cost,p,a});}
        sort(all.begin(),all.end(),[](const Pick &a,const Pick &b){return a.cost<b.cost;});
        double best=1e18;Pick pick{};int tried=0;vector<Pick> seen;
        for(auto &q:all){if(tried>=14||q.cost>=best)break;bool twin=false;for(auto &o:seen)twin|=abs(delta(o.yaw,q.yaw))<9*rad&&rel(o.at,q.at).len()<12;if(twin)continue;seen.push_back(q);tried++;
            moor(q.at,q.yaw,halves,wet,nullptr,&shun,best-q.cost);if(const double c=q.cost+poor;c<best)best=c,pick=q;}
        if(best>1e17)return false;
        moor(at=pick.at,yaw=pick.yaw,halves,wet,nullptr,&shun);out=true;return true;
    }
    // 船数变了、身后的水还在：照新的名册重新站位
    bool enlist(const vector<double> &halves){
        vector<Hand> was;was.swap(line);for(size_t i=0;i<halves.size();i++){Hand h;h.half=halves[i];h.seat=int(i);line.push_back(h);}space();
        if(!laid()||(line.size()&&trail.front().s>s-line.back().lag))return false;
        for(auto &h:line){h.x=s-h.lag;h.join=-1e9;const auto m=read(h.x);h.at=m.at;h.yaw=m.yaw;}return true;
    }
    // ---------- 归队 ----------
    // 打完仗，各船散在各处。旗舰照直慢慢开，几秒以后在哪儿是知道的，所以并到她航迹上哪一处、多快、等不等，都按时间排：
    // 从现在往后推一遍，每四分之一秒拿船身量一次，碰得着就换一处、换快慢、换先后，还不行就请旗舰先等几秒。排出来就是不碰的。
    // 旗舰没照直开（玩家打了舵、前头有岸），从眼下重排。
    // 秒都是“赶路的秒”（真实的秒 × 倍率）：旗舰的路和船速本来就按它走，归队的船也按它，倍率变了照样对得上。
    static constexpr double Beat=.25,Room=3.5,Pace=5.4;static constexpr int Look=260;        // Room：船身之间至少空这么宽；Pace：有人没归队时旗舰的船速（pilot.hpp 的 mustering）
    struct Course{shared_ptr<const Rail> own;double join=0,hold=0,pace=9.5,eta=1e9;vector<Hull> at;};
    struct Muster{bool on=false,still=false,fresh=false,shut=false,alone=false,fought=false;double top=Pace,t=0,wait=0,way=0,next=0,idle=0,clock=0,held=0,block=0;int stuck=0;V at;double yaw=0,s=0;} muster;        // top：旗舰眼下的风能开到多快，顶风只有一两节，照满帆排就永远对不上；fought：刚打完仗归队，不是平常队伍打了结重排。 排的那一刻：旗舰在哪儿、多快、要等几秒
    // 旗舰停下来等人归队，前后加起来最多几秒。平常赶路、出湾打了结的只等五秒：玩家看着就是船停着不走（内测 某位玩家），没排好的落在后头，自己赶上来。刚打完仗的、拖着俘船的多等：催急了，拖着的那条会压上别人（qa/海峡/船队.cpp 的 TOW=1）
    bool lenient()const{return muster.fought||towed.size()||hulks.size();}
    double patience()const{return lenient()?18:5;}
    double sail(double v,bool wait)const{return wait?max(0.,v-1.6*Beat):v+(muster.top-v)*.21;}      // 旗舰一拍以后的船速，照 pilot.hpp 量的
    // 归队路上这一拍想开多快：弯急就慢；轮不到她、船位还没到并线点，就在路口外刹住。推演和真开都用它
    static double canter(double left,double berth,double top,double pace,bool hold){return hold?0:min({pace,top,berth<0?sqrt(4.2*max(0.,left-5)):1e9});}
    Mark along(double x)const{return x<=s?read(x):Mark{now+unit(head)*(x-s),x,head};}
    // 一条船照这条弯、这个快慢走：每拍在哪儿。others 是已经排好的，lie 是还没排的躺在原处
    bool rehearse(const Hand &h,double lag,Course &c,const vector<double> &run,const vector<const vector<Hull>*> &others,const vector<Hull> &lie,const vector<Hull> &flag,double least,double x0,double room=Room)const{
        c.at.clear();c.eta=1e9;double way=h.way,x=x0;size_t hint=0;const Hull from=hull(h.at,h.yaw,h.half);
        for(int i=0;i<Look;i++){
            const double t=i*Beat,ship=s+run[i],v0=i?(run[i]-run[i-1])/Beat:muster.way;Mark m;
            if(x<c.join){const auto n=c.own->at(x-c.join+c.own->length(),hint);m={n.at,x,n.yaw,0};hint=c.own->find(x-c.join+c.own->length(),hint);}else{m=along(x);if(ship-lag-x<7&&c.eta>1e8)c.eta=t;}
            const Hull me=hull(m.at,m.yaw,h.half);c.at.push_back(me);
            auto foul=[&](const Hull &o,const Hull &o0,double room){const V q=rel(o.at,me.at);const double far=me.half+o.half+room;if(q.dot(q)>far*far)return false;const double g=hullGap(me,o);return g<room&&g<hullGap(from,o0)-.05;};      // 一开头就挨着的，只要是在离开就行
            if(foul(flag[i],flag[0],room))return false;for(auto *o:others)if(foul((*o)[i],(*o)[0],room))return false;for(size_t k=0;k<lie.size();k++)if(foul(lie[k],lie[k],k<hulks.size()?.4:room))return false;
            if(t>least&&c.eta>1e8)return false;
            double v;if(x<c.join)v=canter(c.join-x,ship-lag-c.join,c.own->at(x-c.join+c.own->length(),hint).top,c.pace,t<c.hold);else v=v0+clamp((ship-lag-x)*.6,-v0,2.8);
            way=max(0.,way+clamp((v-way)*(v<way?3.2:2.6),-2.4,1.9)*Beat);x+=way*Beat;
        }
        if(c.eta>1e8&&x>=c.join&&rel(h.at,now).len()>240)c.eta=Look*Beat+max(0.,s+run[Look-1]-lag-x)/2.8;      // 真离得远（近处的别拿它凑合，会越拖越久），这一分钟里赶不到船位：上了航迹、一路没碰着谁就行
        return c.eta<1e8;
    }
    void gather(const Ocean &sea,V at,double yaw,const vector<Hand> &lies){
        pivot=leaving=false;s=0;now=at;head=yaw;trail={{at-unit(yaw)*10,-10,yaw},{at,0,yaw}};line=lies;
        for(auto &h:line){h.fresh=false;h.rudder=0;h.cast=4;h.own.reset();h.join=-1e9;h.x=-9e3;}
        muster={};muster.on=muster.fresh=muster.fought=true;(void)sea;            // 第一拍再排：那时才知道旗舰多快
    }
    // 给还没并上线的排弯。已经在线上的照旧跟着，正在路上、往后推一遍还是谁也不碰的也不动她；排不出的原地等，站到队尾，过一会儿再排
    void arrange(const Ocean &sea){
        const double told=muster.t;muster.on=true;muster.t=muster.wait=0;muster.at=now;muster.yaw=head;muster.next=muster.clock+.6;
        stable_partition(line.begin(),line.end(),[](const Hand &h){return h.cast!=4;});const size_t n=line.size();
        vector<double> run(Look);vector<Hull> flag(Look);const bool idle=muster.way<.05&&soon.empty()&&route.empty();muster.still=idle;auto steam=[&](double w){double v=muster.way;run[0]=0;for(int i=1;i<Look;i++){v=idle?0:sail(v,(i-1)*Beat<w);run[i]=run[i-1]+v*Beat;}for(int i=0;i<Look;i++)flag[i]=hull(now+unit(head)*run[i],head,13);};steam(0);
        // 照旧的
        vector<vector<Hull>> kept;kept.reserve(n+4);vector<const vector<Hull>*> others;double d0=0,last0=13;size_t ok0=0;
        for(;ok0<n&&!line[ok0].cast;ok0++){auto &h=line[ok0];const double d=d0+room(last0,h.half);vector<Hull> lie=hulks;for(size_t j=ok0+1;j<n;j++)if(line[j].cast)lie.push_back(hull(line[j].at,line[j].yaw,line[j].half));
            if(h.x<h.join){Course c;c.own=h.own;c.join=h.join;c.hold=max(0.,h.hold-told);c.pace=h.pace;if(astray(h)||!rehearse(h,d,c,run,others,lie,flag,1e9,h.x,Room-1))break;h.hold=c.hold;kept.push_back(c.at);}
            else{vector<Hull> q;for(int k=0;k<Look;k++){const auto m=along(max(h.x,min(h.x+run[k]*1.3,s+run[k]-d)));q.push_back(hull(m.at,m.yaw,h.half));}kept.push_back(q);}
            others.push_back(&kept.back());d0=d;last0=h.half;}
        // 前头有一条得重排，她后头还在弯上的也一起；已经在线上的不会断在中间
        vector<size_t> out;for(size_t i=ok0;i<n;i++)out.push_back(i);if(out.empty())return;
        // 每条船往航迹上各处各排一条弯
        // 刚打完、旗舰还没走出一条整队长：排在后头的，船位在她起头那处的再后头，照她起头的朝向往后接一段直的，只要那段水够宽
        double back=1e18;if(muster.fought){double lag=20,last=13;for(auto &h:line)lag+=room(last,h.half),last=h.half;const double front=trail.front().s;if(s-lag<front){back=front;for(double x=front;x>=s-lag;x-=8){const auto m=read(x);if(min(sea.distance(m.at+unit(m.yaw)*13),sea.distance(m.at-unit(m.yaw)*13))<12)break;back=x;}}}
        vector<vector<Course>> ways(n);for(size_t i:out){auto &h=line[i];const double floor_=min(sea.distance(h.at+unit(h.yaw)*h.half),sea.distance(h.at-unit(h.yaw)*h.half));      // 船头船尾也别蹭着岸
            double x0=s,near=1e18;for(double x=s;x>trail.front().s;x-=12)if(const double d=rel(read(x).at,h.at).len();d<near)near=d,x0=x;
            for(double J=min(x0-75,back);J<=min(s,x0+60)+165;J+=15){if(back<1e17&&J<back-1&&J<trail.front().s)continue;const auto m=along(J);auto r=Rail::join(sea,h.at,h.yaw,m.at,m.yaw,h.way/Rail::Helm);if(!r||r->length()>420)continue;
                bool dry=false;for(double u=0;u<=r->length()&&!dry;u+=8){const auto m=r->at(u);for(int e:{-1,1})dry|=sea.distance(m.at+unit(m.yaw)*(e*h.half))<min(10.,floor_-.5);}if(!dry){Course c;c.own=r;c.join=J;ways[i].push_back(c);}}}
        for(size_t i:out)line[i].bare=ways[i].empty();
        double best=1e18,wait=0;int looks=0;vector<Course> pick(n);vector<size_t> rank;
        for(double w:{0.,4.,9.,16.}){
            if(best<900||(best<1e17&&looks>600)||(w>0&&muster.held+w>patience()))break;steam(w);      // 旗舰总共最多等这么久：她自己在拐弯时一遍遍重排，别越等越久
            vector<size_t> order=out;int tries=0;const V aft=now-unit(head)*20;auto close=[&](size_t a,size_t b){return rel(line[a].at,aft).len()<rel(line[b].at,aft).len();};sort(order.begin(),order.end(),close);
            do{                                                // 近的先来；排得出来的先后有三种就够挑了
                vector<Course> got(n);double d=d0,last=last0,sum=0;vector<vector<Hull>> mine;mine.reserve(n);auto all=others;bool ok=true;
                for(size_t m=0;m<order.size()&&ok;m++){
                    const size_t i=order[m];const auto &h=line[i];const double lag=d+room(last,h.half);vector<Hull> lie=hulks;for(size_t k=m+1;k<order.size();k++)lie.push_back(hull(line[order[k]].at,line[order[k]].yaw,line[order[k]].half));
                    Course top;for(auto &c:ways[i])for(double pace:{9.5,6.,3.6})for(double hold:{0.,3.,7.,13.}){
                        if(hold+c.own->length()/pace>top.eta||(muster.fought&&hold>0&&h.idle+hold>15))continue;Course q=c;q.pace=pace;q.hold=hold;looks++;if(rehearse(h,lag,q,run,all,lie,flag,top.eta,q.join-q.own->length(),muster.fought&&h.idle>12?1.2:Room)&&q.eta<top.eta)top=q;}      // 刚打完并排躺着，中间就一两格缝：照平常的宽窄，谁先动都算蹭着。干躺了一阵，就许贴近些离开
                    if(top.eta<1e8)d=lag,last=h.half,sum=floor(sum/1000)*1000+max(fmod(sum,1000),top.eta);
                    else{                                      // 排不出：先原地等，只要别挡着旗舰和排好的
                        const Hull still=hull(h.at,h.yaw,h.half);for(int k=0;k<Look&&ok;k++){ok=hullGap(still,flag[k])>=min(Room,hullGap(still,flag[0])-.05);for(auto *o:all)ok=ok&&hullGap(still,(*o)[k])>=min(Room,hullGap(still,(*o)[0])-.05);}
                        if(!ok)break;top={};top.at.assign(Look,still);sum+=1000;}
                    if(sum>=best)ok=false;got[i]=top;mine.push_back(top.at);all.push_back(&mine.back());
                }
                if(ok&&sum<best)best=sum,pick=got,rank=order,wait=w;if((ok&&sum<1000&&++tries>=3)||(best<1e17&&looks>600)||looks>2400)break;      // 费工夫的封个顶：有得用就先用，不够好的过一会儿还会重排
               
            }while(next_permutation(order.begin(),order.end(),close));
        }
        if(best>1e17){for(size_t i:out)if(line[i].x>=line[i].join&&!line[i].cast)return;for(size_t i:out)park(line[i]);muster.wait=(muster.stuck^=1)&&muster.held<patience()?3:0;return;}      // 谁都排不出：都停住，旗舰停三秒、开三秒，换个局面再排
        muster.wait=wait;vector<Hand> then(line.begin(),line.begin()+ok0),stay;
        for(size_t i:rank){Hand h=line[i];auto &c=pick[i];if(!c.own){park(h);stay.push_back(h);continue;}h.own=c.own;h.join=c.join;h.x=c.join-c.own->length();h.hint=0;h.cast=0;h.hold=c.hold;h.pace=c.pace;then.push_back(h);}
        then.insert(then.end(),stay.begin(),stay.end());line=then;space();
    }
    // 她这条弯的尽头还在不在航迹上：旗舰拐了弯，就不在了
    bool astray(const Hand &h)const{if(!h.own)return false;const auto e=h.own->at(h.own->length());const auto m=along(h.join);return rel(e.at,m.at).len()>2||abs(delta(e.yaw,m.yaw))>.35;}
    static void park(Hand &h){h.path.clear();h.cast=4;h.own.reset();h.join=-1e9;h.x=-9e3;h.way=h.rudder=h.hold=0;}
    // 旗舰起锚掉头：她身后那条水作废，僚舰各在原处躺着，等前一条走过去了再依次掉头、并到后头。out 是出去的方向
    vector<Hull> hulks;                                       // 刚打完，俘来的还躺在原处（Tow 的 adrift）：归队的排弯绕开她，平时是空的。画面那边每拍报来
    vector<Hull> towed;                                       // 缆已经拴好、正拖着的船。她让开只有那么快：谁要从她跟前过，先慢下来（drive 的 easy 那支）。画面那边每拍报来
    vector<V> boats;                                          // 近处停着的船，并线时绕开。画面那边每帧报来
    bool pivot=false,leaving=false;double since=0;            // leaving：离泊以来还有人没接上；since 旗舰走了几秒
    double lane=0;                                           // 旗舰朝哪边出去
    void unmoor(double out){pivot=leaving=true;since=0;lane=out;for(auto &h:line){h.cast=1;h.out=out;h.calm=h.wait=0;h.own.reset();h.join=-1e9;h.x=0;h.way=h.rudder=0;h.fresh=false;}}
    // 旗舰转好了：航迹从这儿重新铺起。谁靠外谁排前头：旗舰从她们身边开出去，刚过了谁，谁就接在后头
    void underway(V at,double yaw,double out){
        pivot=false;lane=out;s=0;now=at;head=yaw;trail={{at-unit(yaw)*10,-10,yaw},{at,0,yaw}};
        for(auto &h:line){const V d=rel(h.at,at);h.ahead=d.dot(unit(out));h.lag=h.ahead-.7*abs(d.dot(unit(out+M_PI_2)));}
        sort(line.begin(),line.end(),[](const Hand &a,const Hand &b){return a.lag>b.lag;});space();
    }
    // 旗舰要不要慢着等：有人正往线上并，或者她已经开过去一截而人家还没跟上
    // 离港时有人没接上就先不快进，最多二十五秒：再久玩家就嫌了，后头的自己赶上来
    bool mustering()const{if(leaving&&since*spry>25)return false;for(auto &h:line)if(h.cast?!pivot:h.x<h.join)return true;return false;}
    // 还没上线的一条这一拍做什么；返回真表示她已经排好弯，可以走了
    bool ready(size_t i,const Ocean &sea,double dt){
        auto &h=line[i];h.calm+=dt;
        const V off=rel(h.at,now);const double ahead=off.dot(unit(h.out)),side=off.dot(unit(h.out+M_PI_2)),wide=abs(side);
        if(h.cast<3&&ahead>0&&wide<25){const V to=h.at+unit(h.out+M_PI_2)*((side<0?-1:1)*1.1*dt);if(sea.distance(to)>=min(17.,sea.distance(h.at)))h.at=to;}      // 正挡在旗舰出去的水道上：一边等一边往旁边让
        if(h.cast==1&&h.calm>1+1.2*h.seat&&(wide>20||ahead<-20)){h.cast=2;h.calm=0;}      // 一条接一条，差一秒多动
        if(h.cast!=1)h.wait+=dt;
        double x0=0;
        if(h.cast>1&&!pivot&&s>30){                            // 旗舰已经走出一段：船头对着航迹上离自己最近那处再往前六十，并过去才顺
            double near=1e18;x0=0;for(double x=0;x<s;x+=8)if(const double d=rel(read(x).at,h.at).len();d<near)near=d,x0=x;
            const V d=rel(read(x0+60).at,h.at);if(rel(now,h.at).dot(unit(lane))<22)h.out=lane;else if(x0+60<s+30&&d.len()>25)h.out=d.angle();      // 旗舰还没过去：先跟她朝一个方向，她一过就能跟
        }
        if(h.cast>=2){                                         // 和旗舰同一副转法：一边往前走一边转，走的是弧线
            const double left=delta(h.out,h.yaw),want=left>0?1.:-1.,cap=min(.42,sqrt(2*.16*abs(left)));
            h.rudder+=clamp((want*cap-h.rudder)*5,-.55,.55)*dt;h.yaw+=h.rudder*dt;
            h.way=max(0.,h.way+clamp((h.cast==2&&abs(left)>.5?5.:0.)-h.way,-2.5*dt,2.*dt));const V to=h.at+unit(h.yaw)*(h.way*dt);
            bool free=sea.distance(to)>=min(keel+2,sea.distance(h.at)-.01);auto hold=[&](V p){const double g=rel(p,to).len();if(g<27&&g<rel(p,h.at).len())free=false;};      // 前头有船就先只转不走
            for(double u:{-.8,0.,.8})hold(now+unit(head)*(13*u));
            {auto side=[&](V p){return abs(rel(p,now).dot(unit(lane+M_PI_2)));};if(rel(to,now).dot(unit(lane))>-18&&side(to)<24&&side(to)<side(h.at))free=false;const double g=rel(now,h.at).len();if(g<46&&g<h.gone+.01)free=false;h.gone=g;}      // 旗舰还没过去，别抢进她的水道
for(auto &b:boats)if(rel(b,to).len()<22&&rel(b,to).len()<rel(b,h.at).len())free=false;
            for(size_t j=0;j<line.size();j++)if(j!=i)for(double u:{-.8,0.,.8})hold(line[j].at+unit(line[j].yaw)*(line[j].half*u));
            for(auto &p:ahead97)if(rel(p,to).len()<34)for(double u:{-1.,-.5,0.,.5,1.}){const V me=unit(h.yaw)*(h.half*u);const double g=rel(p,to+me).len();if(g<17&&g<rel(p,h.at+me).len())free=false;}
            if(free)h.at=to;else h.way=0;
            if(h.cast==2&&abs(left)<.12&&abs(h.rudder)<.05)h.cast=3;
        }
        if(h.cast==3||(h.cast==2&&abs(delta(h.out,h.yaw))<1.6)){      // 差不多顺了就找地方并
            if(i&&line[i-1].cast)return false;
            vector<V> shun{now};for(size_t j=0;j<line.size();j++)if(j!=i)for(double u:{-.7,0.,.7})shun.push_back(line[j].at+unit(line[j].yaw)*(line[j].half*u));
            for(auto &b:boats)if(rel(b,h.at).len()<260)shun.push_back(b);
            const double from=max(12.,x0-30),to=min(s-6,x0+(h.wait>45?600.:230.));if(h.scan<from||h.scan>=to)h.scan=from;int looks=2;      // 找位置费工夫，一帧只看两处，接着上回的往前看
            for(double x;looks-->0&&(x=h.scan)<to;){h.scan+=9;                       // 并到航迹上离得最近、弯得最顺的那一处；一定在前一条的身后
                const auto m=read(x);const V d=rel(m.at,h.at);if(d.dot(unit(m.yaw))<34)continue;
                auto r=Rail::join(sea,h.at,h.yaw,m.at,m.yaw,0,shun);if(!r||r->length()>(h.wait>45?2.6:1.25)*d.len()+10||(i&&x-r->length()>line[i-1].x-line[i-1].half-h.half-8))continue;
                bool foul=false;for(double u=18;u<r->length()-6&&!foul;u+=6)for(size_t j=1;j<shun.size()&&!foul;j++)foul=rel(shun[j],r->at(u).at).len()<14;
                if(!foul&&i)for(double u=0;u<=r->length()&&!foul;u+=6){const V q=r->at(u).at;      // 这条弯碰到航迹的地方，前一条得已经过去了
                    for(double y=line[i-1].x-20;y<=x&&!foul;y+=6)foul=rel(read(y).at,q).len()<15&&line[i-1].x+3.2*u/5<y+30;}
                if(foul)continue;
                h.own=r;h.join=x;h.x=x-r->length();h.hint=0;h.cast=0;return true;
            }
        }
        return false;
    }
    // 这条船挪到这个样子，会不会碰着谁。挨着的只要是在离开就行
    bool brush(size_t i,const Hull &to,const Hull &from,double want)const{double least=want;      // 旗舰停下来要多滑一点，离她再宽 1
        auto hit=[&](const Hull &o){const double g=hullGap(to,o);return g<least&&g<hullGap(from,o)-1e-9;};
        least+=1;if(hit(hull(now,head,13)))return true;least=min(.35,least-1);for(auto &o:hulks)if(hit(o))return true;if(muster.on?line[i].idle<8:i+1<line.size()&&line[i].calm<4)for(auto &o:towed)if(hit(o))return true;least=want;      // 也别往拖着的船身上靠：归队时等了八秒她还让不开，就先走；平常跟着走，四秒。队尾那条自己拽着她，不算。平常那半句是就地掉头时补的：航迹折成发卡弯，前头的回来正好从她身上压过去
        for(size_t j=0;j<line.size();j++)if(j!=i&&hit(hull(line[j].at,line[j].yaw,line[j].half)))return true;return false;
    }
    // 原地慢慢挪一步：十六个方向（沿着斜岸滑，少了不够用）、连着转头，挑 score 最高的，不碰谁、不搁浅
    template<class F>void nudge(size_t i,const Ocean &sea,double dt,F score){
        auto &h=line[i];auto dry=[&](const Hull &m){return min({sea.distance(m.at),sea.distance(m.at+m.axis*(m.half*.8)),sea.distance(m.at-m.axis*(m.half*.8))});};
        const Hull was=hull(h.at,h.yaw,h.half);const double w0=dry(was);double best=score(was,w0)+1e-5;V to=h.at;double yaw=h.yaw;
        for(int a=-1;a<16;a++)for(int e:{0,1,-1}){const V p=a<0?h.at:h.at+unit(h.yaw+a*M_PI/8)*(2.2*dt);const double y=h.yaw+e*.22*dt;const Hull m=hull(p,y,h.half);const double w=dry(m),f=score(m,w);if(f<=best||w<min(9.5,w0)||brush(i,m,was,.35))continue;best=f;to=p;yaw=y;}
        h.at=to;h.yaw=yaw;
    }
    // 挤了十几秒还让不开：照旗舰接下来要走的那条线让，离那条线越远越好
    void squeeze(size_t i,const Ocean &sea,double dt){
        const auto lane=fairway();
        nudge(i,sea,dt,[&](const Hull &m,double){double g=1e9,d=1e9;for(auto &o:lane)g=min(g,hullGap(m,o)),d=min(d,rel(o.at,m.at).len());return min(g,12.)+.2*min(d,60.);});
    }
    // 旗舰接下来要走的那条线，头一个是她自己
    vector<Hull> fairway()const{
        vector<Hull> l{hull(now,head,13)};double run=0;V last=now;auto add=[&](V at,double yaw){const double d=rel(at,last).len();if(d<4||run>70)return;run+=d;last=at;l.push_back(hull(at,yaw,13));};
        for(size_t k=1;k<soon.size();k++)add(soon[k].at,soon[k].yaw);for(size_t k=1;k<route.size();k++)add(route[k],rel(route[k],route[k-1]).angle());return l;
    }
    // 离最近那条僚舰空多宽
    double beside(size_t i)const{double g=1e9;const auto &h=line[i];const Hull m=hull(h.at,h.yaw,h.half);for(size_t j=0;j<line.size();j++)if(j!=i&&rel(line[j].at,h.at).len()<40)g=min(g,hullGap(m,hull(line[j].at,line[j].yaw,line[j].half)));return g;}
    // 船头冲着岸、转不出弯，或者两条挨得太近：退到宽处，彼此挪开，掉头对着旗舰
    void ease(size_t i,const Ocean &sea,double dt){const double want=rel(now,line[i].at).angle();nudge(i,sea,dt,[&](const Hull &m,double w){double g=6;for(size_t j=0;j<line.size();j++)if(j!=i)g=min(g,hullGap(m,hull(line[j].at,line[j].yaw,line[j].half)));return min(w,34.)+12*cos(delta(want,m.axis.angle()))+10*g;});}
    // 归队这一拍：照排好的开，算法和 rehearse 一个样。底线：再挪就碰上了，停住，马上重排
    void rally(double all,double speed,double haste,const Ocean &sea){
        if(muster.fought){steady=abs(speed-steadyWas)<.12*all&&muster.t>=muster.wait&&guard()>speed+1?steady+all:0;steadyWas=speed;if(steady>1.5)muster.top=clamp(speed,.6,Pace);}      // 船速稳住一秒半，那就是她这会儿走得到的
        muster.clock+=all/haste;if(muster.t<muster.wait)muster.held+=all;
        for(double rest=all;rest>1e-9;){const double dt=min(rest,1/30.),ship=s-speed*(rest-dt);rest-=dt;muster.t+=dt;
            for(size_t i=0;i<line.size();i++){auto &h=line[i];const Hull was=hull(h.at,h.yaw,h.half);h.idle=h.cast||h.x<h.join?h.way<.3?h.idle+dt:h.idle:0;
                if(h.cast&&(h.bare||beside(i)<2.5)&&!(rel(h.at,now).len()<h.half+19)){ease(i,sea,dt);continue;}
                if(h.cast){                                    // 原地等的：挡在旗舰前头、或者挨得太近，往旁边让
                    const V d=rel(h.at,now);const double ahead=d.dot(unit(head)),side=d.dot(unit(head+M_PI_2));const bool beside=d.len()<h.half+19;if(!beside&&(ahead<0||ahead>75||abs(side)>h.half*abs(sin(h.yaw-head))+17))continue;
                    if(max(muster.idle,muster.block)>12){squeeze(i,sea,dt);continue;}
                    const double off=beside&&d.len()>1?d.angle():head+(side<0?-M_PI_2:M_PI_2);const Hull me=hull(now,head,13);
                    for(double e:{0.,.7,-.7,1.4,-1.4}){const V to=h.at+unit(off+e)*(2.2*dt);const Hull next=hull(to,h.yaw,h.half);if(sea.distance(to)<min(17.,sea.distance(h.at))||brush(i,next,was,1)||(beside&&hullGap(next,me)<hullGap(was,me)))continue;h.at=to;break;}      // 正着让不开（贴岸、有人）就斜着让
                    continue;}
                h.calm=h.way<.3&&(h.x<h.join?muster.t>h.hold+1:ship-h.lag-h.x>14||hullGap(was,hull(now,head,13))<1)?h.calm+dt:0;if(h.calm>5&&(speed<.5||beside(i)<2)){park(h);h.calm=0;continue;}      // 她等旗舰过、旗舰等她让：她先不排了，往旁边让开再说
                const auto keep=h;double r=h.rudder/haste,v;const bool own=h.x<h.join,lost=own&&astray(h);
                if(own)v=lost?0:canter(h.join-h.x,ship-h.lag-h.join,h.own->at(h.own->length()-(h.join-h.x),h.hint).top,h.pace,muster.t<h.hold);else v=speed+clamp((ship-h.lag-h.x)*.6,-speed,2.8);
                if(lost)v=min(6.,sqrt(4.2*max(0.,h.join-h.x-8))),muster.next=min(muster.next,muster.clock+.25);
                h.way=max(0.,h.way+clamp((v-h.way)*(v<h.way?3.2:2.6),-2.4,1.9)*dt);h.x+=h.way*dt;
                if(h.x>=h.join&&h.own){if(lost)h.x=h.join-.01,h.way=0;else{h.own.reset();h.join=-1e9;}}
                if(h.own)h.hint=h.own->find(h.own->length()-(h.join-h.x),h.hint);
                const auto m=pose(h);h.at=m.at;const double swing=m.bend*(h.x-keep.x)/dt;tend(h.yaw,r,m.yaw,swing,dt,dt,spry>1?min(Spin,Whip/max(1.,haste)):Spin);h.rudder=r*haste;
                if(brush(i,hull(h.at,h.yaw,h.half),was,h.calm>2?.35:1)){const double calm=h.calm;h=keep;h.calm=calm;h.way=h.rudder=0;muster.next=min(muster.next,muster.clock+.25);muster.shut=true;}
            }
        }
        // 旗舰要走、前头是自家人、自家人又在等旗舰：互等两秒，挨着旗舰的那条先不排了，往旁边让开
        pin(all,speed);if(pinched>0){const double was=muster.block;muster.block=pinched;if(floor(muster.block/2)>floor(was/2)){Hand *by=nullptr;double g=6;for(auto &h:line)if(!h.cast)if(const double q=hullGap(hull(h.at,h.yaw,h.half),hull(now,head,13));q<g)g=q,by=&h;if(by)park(*by),muster.next=muster.clock+min(20.,3+muster.block*.4);}}else muster.block=0;
        bool lag=false,busy=false,lost=false;for(auto &h:line)lag|=h.cast==4,busy|=!h.cast&&h.x<h.join,lost|=astray(h);
        if((muster.alone=lag&&!busy))muster.idle+=all;
        for(size_t i=0;i<line.size();i++){auto &h=line[i];if((h.idle<20&&(muster.fought||muster.idle<40))||(h.cast!=4&&h.x>=h.join))continue;          // 她自己歇了二十秒（只看全队的话，两条互相别着的一直算“在动”，落下几千格也没人管，内测 某位玩家）。四面是岸，实在排不出弯：旗舰走远，画面里看不见了，在航迹上同样看不见的地方上线，再赶上来。前一条还没到位的，接在她身后，别插到她前头
            if(rel(h.at,now).len()<300)continue;double x=s-h.lag;if(i&&line[i-1].cast!=4)x=min(x,line[i-1].x-room(line[i-1].half,h.half));while(x>trail.front().s&&rel(read(x).at,now).len()<260)x-=6;if(x<=trail.front().s)break;const auto m=read(x);if(brush(i,hull(m.at,m.yaw,h.half),hull(h.at,h.yaw,h.half),1))break;h.own.reset();h.join=-1e9;h.idle=h.cast=0;h.x=x;h.at=m.at;h.yaw=m.yaw;h.way=speed;h.rudder=0;}
        muster.on=gathering();if(!muster.on||muster.clock<muster.next)return;
        double v=muster.way,d=0;for(double u=0;u+Beat<=muster.t;u+=Beat){v=muster.still?0:sail(v,u<muster.wait);d+=v*Beat;}
        if(lag||lost||muster.shut||rel(now,muster.at+unit(muster.yaw)*d).len()>6){muster.shut=false;muster.way=speed;arrange(sea);}
    }
    double steady=0,steadyWas=0;
    // 船头跟着线转的那套舵：yaw 是船头，r 是转速，to 是线上的朝向，swing 是线在转多快。推演和实开共用
    static constexpr double Whip=1.8;                       // 赶路时船头真实的一秒最多转这么多弧度，合 103 度
    static constexpr double Spin=.6;                        // 船头一秒最多转这么多弧度：大船急不得
    static void tend(double &yaw,double &r,double to,double swing,double all,double beat,double most=Spin){for(double rest=all;rest>1e-9;){const double t=min(rest,beat);rest-=t;r+=clamp(16*delta(to,yaw)+8*(swing-r),-.42,.42)*t;r=clamp(r,-most,most);yaw+=r*t;}}
    // 旗舰想走、叫自家的船别着，别了多久。只看人挪没挪开：蹭前蹭后不算脱身
    V stood;double faced=0;
    void pin(double all,double speed){
        if(rel(now,stood).len()>6||abs(delta(head,faced))>.35)stood=now,faced=head,pinched=0;
        else if((soon.size()||route.size())&&speed<2.2&&(cramp()||guard()<1))pinched+=all;
    }
    // 从 from 挪到了 x：船身摆到线上，船头跟过去
    void steer(Hand &h,double from,double all,double haste){
        if(h.x>=h.join&&h.own){h.own.reset();h.join=-1e9;}
        const auto m=pose(h);h.at=m.at+h.shy;
        if(h.fresh)h.yaw=m.yaw,h.rudder=0,h.fresh=false;
        else{const double swing=m.bend*(h.x-from)/all;double r=h.rudder/haste;tend(h.yaw,r,m.yaw,swing,all,1/60.,spry>1?min(Spin,Whip/max(1.,haste)):Spin);h.rudder=r*haste;}      // 赶路时按真实的秒封顶
        if(h.own)h.hint=h.own->find(h.own->length()-(h.join-h.x),h.hint);
    }
    // 比旗舰长出一截的，跟着同一条航迹过弯，船头船尾会扫到画出来的岸和礁石：整条往宽的那边横着让，过去了再收回来。和旗舰差不多长的不用
    static constexpr double Long=16;
    static constexpr double Shy=2.5;                          // 离岸、离礁石不到这么远就开始让。看不见的矮石头不挡船以后旗舰贴得更近，原来 1.2 才让、每秒 3，长船甩尾来不及（内测 某位玩家 那笔带出来的）
    void shun(size_t i,const Ocean &sea,double dt){
        auto &h=line[i];if(h.half<=Long||h.cast||h.x<h.join){h.shy={};return;}
        const V u=unit(h.yaw),n{-u.y,u.x};auto side=[&](V at,double s){double d=99;for(int k=-5;k<=5;k++){const double t=k/5.*.97;d=min(d,sea.drawn(at+u*(h.half*t)+n*(s*h.half*(GiveWay::flagBeam/GiveWay::flagHalf)*sqrt(max(0.,1-pow(abs(t),5))))));}return d;};
        const double a=side(h.at,1),b=side(h.at,-1),low=min(a,b);V to=h.shy;
        if(low<Shy){const double s=a>b?1:-1,go=min({Shy-low,.5*abs(a-b),6*dt});to=to+n*(s*go);}else if(const double l=to.len();l>1e-6&&low>Shy+.6)to=to*(1-min(1.,min(low-Shy-.2,1.5*dt)/l));else return;
        if(to.len()>18)return;const V at=h.at+to-h.shy;if(low<Shy&&(brush(i,hull(at,h.yaw,h.half),hull(h.at,h.yaw,h.half),.35)||sea.distance(at)<min(9.5,sea.distance(h.at))))return;h.at=at;h.shy=to;
    }
    void drive(double dt,double speed,double haste,const Ocean *sea=nullptr){
        if(sea){double most=0;for(auto &h:line)most=max(most,h.half);sea->girth=Ocean::swells(most);sea->tail=float(line.empty()||trail.empty()?0:min(6000.,max(0.,s-line.back().x)));}
        if(!laid()||dt<=0)return;past(dt,speed);
        if(muster.on&&muster.fresh&&sea){muster.way=speed;arrange(*sea);muster.fresh=false;}
        if(muster.on){if(scout<=0)scout=.25;scout-=dt;if(sea)rally(dt*haste,speed,haste,*sea);return;}
        if(!pivot){pin(dt*min(haste,6.),speed);if(pinched>3){unravel(0,speed);return;}}      // 离港头几十秒也算：有人还躺着等旗舰先过，旗舰又叫她横着挡死，谁也不动（内测 某位玩家）
        if(!pivot&&(!leaving||since>40)){
            for(size_t i=0;i<line.size();i++){auto &h=line[i];h.calm=!h.cast&&abs(h.way)<.5&&s-post(h,speed)-h.x>20?h.calm+dt*min(haste,6.):0;if(h.calm>(easy>0&&h.path.size()?18:6)){unravel(i,speed);return;}      // 照排好的在等旗舰过去，不算卡住，多容她一会儿
            }}
        if(out){leaving=true;if(pivot||line.empty()||line.back().x>0)out=false;}
        if(leaving){if(!pivot)since+=dt;leaving=pivot||gathering()||behind()>16||out;}const double rush=leaving?haste:1;if(scout<=0)scout=.25,foresee(speed,haste);scout-=dt*max(1.,haste/4);      // 倍率高，一秒里走得远，推得也勤
        coast=easy>0||(coast&&speed<.01);                         // 照航迹赶到了、旗舰停稳了，后头的还带着赶路的速度：照原来的收法滑到位，不当场掐掉
        for(size_t i=0;i<line.size();i++){
            auto &h=line[i];if(h.cast&&!(sea&&ready(i,*sea,dt*min(spry,3.))))continue;
            const double miss=s-post(h,speed)-h.x;const bool own=h.x<h.join;
            double v=speed+clamp(miss*(own?.6:trim(haste)),-speed,2.8);
            if(h.x<h.join){                                       // 自己那一段：弯急就慢，近了旗舰的航迹再合上速度
                const double left=h.join-h.x,top=h.own->at(h.own->length()-left,h.hint).top;v=min({max(v,miss>4?3.2:0.),top,9.5});
            }
            // 前头有船挡着，或者那片水排在她前头的人等下还要开过去（航迹绕了回来），就在外头刹住等
            if(astern&&!own)v=clamp(miss*.6,-3.,5.);              // 旗舰倒车：贴得近的跟着往后退，还在后头追的照追
            const double cap=(i?line[i-1].x-line[i-1].half-h.half-3:s-13-h.half-3);auto bound=[&](double from){if(h.x>cap&&h.x>h.join-60&&h.x>from)h.x=max(from,cap);};      // 别冲到前一条船尾上
            const Hull was=hull(h.at,h.yaw,h.half);const auto keep=h;auto halt=[&]{if(!brush(i,hull(h.at,h.yaw,h.half),was,h.x<h.join?.35:.6))return;const double foot=h.foot;h=keep;h.foot=foot;h.way=h.rudder=0;};      // 底线：再挪就碰上了，这一步不迈
            if(h.path.size()){                                    // 航线要压着自己人：照排好的等、走、退
                for(double rest=dt*haste;rest>1e-9;){             // 赶路时一拍是好几秒的路，一步算完，快慢会来回甩：一会儿倒退几十步，一会儿从别人身上穿过去
                    const double all=min(rest,.1),from=h.x;rest-=all;const Hull was=hull(h.at,h.yaw,h.half);const auto keep=h;v=follow(h,speed,all);if(own)v=clamp(v,0.,h.own?h.own->at(h.own->length()-(h.join-h.x),h.hint).top:1e9);
                    h.way+=clamp((v-h.way)*4,-4.,2.4)*all;h.x+=h.way*all;bound(from);steer(h,from,all,haste);if(brush(i,hull(h.at,h.yaw,h.half),was,h.x<h.join?.35:.6)){const double foot=h.foot;h=keep;h.foot=foot;h.way=h.rudder=0;}if(h.path.empty())break;}
                continue;
            }
            const bool glide=coast&&!easy&&!leaving&&h.gait>1;
            if((easy>0||glide)&&!own&&!astern){                   // 照航迹赶路：各按自己眼前那段路能走多快走，落下的赶上来，赶上了就和旗舰一样快
                const Hand *fore=i&&!line[i-1].cast&&line[i-1].x>=line[i-1].join?&line[i-1]:nullptr;const double gap=fore?fore->x-(post(h,speed)-post(*fore,speed))-h.x:miss;      // 跟的是自己前头那条，船距不挤
                bool near=false;for(auto &o:towed){const V d=rel(o.at,h.at);near|=d.len()<60+.3*h.gait&&d.dot(unit(h.yaw))>-10;}
                const double from=h.x,aim=max(0.,min(reach(h),min((fore?fore->gait:speed*haste)+2*gap,near?min(speed*haste+2*gap,min(speed,5.)*haste):glide?h.gait:(speed+22)*haste))),now_=max(h.gait,max(6.,h.way));h.gait=min(aim,now_*exp(1.3*Rail::Rise*spry*dt));h.x+=h.gait*dt;h.way=speed;h.tow=1;
                bound(from);const double pace=max(1.,h.gait/max(1.,speed));steer(h,from,dt*pace,pace);halt();continue;
            }
            // 船速是匀着加、匀着减的；人已经在线上时跟旗舰同进退，差的那点自己补
            h.way+=clamp((v-h.way)*(v<h.way?3.2:2.6),-2.4,1.9)*dt;h.way=max(astern&&!own?-3.:0.,h.way);
            // 在线上的只有「比旗舰快多少、慢多少」按真实的秒算，路是一起赶的，所以快进时队形不变
            const double from=h.x,base=own?0:speed*haste,extra=own?h.way:h.way-speed;double by=leaving?max(rush,(miss-150)/12):haste,most=1e9;      // by：后头的追赶快几倍；落下一百五以外（画面里看不见了）落得越远追得越快。快进只加快赶路，弯上转多快照旧按真实的秒
            if(leaving){const double go=max(8.,base+max(0.,extra)*h.gear);for(double k:{0.,8.,.3*go,.6*go}){Hand q=h;q.x+=k;const double bend=abs(pose(q).bend);if(bend>1e-6)most=min(most,.36*nimble()/bend);}
                if(extra>0)by=min(by,max(1.,(most-base)/extra));h.gear=by<h.gear?by:h.gear+(by-h.gear)*(1-exp(-dt*3));by=h.gear;if(extra>0)by=min(by,max(own?(speed*haste+max(0.,miss)*1.2)/extra:max(0.,miss)*1.2/extra,own?.25:0.));}      // 越近追得越慢，别冲到前一条船尾上
            const double pull=min(max(0.,base+extra*by),max(most,h.way));h.tow=own?0:min(1.,h.tow+dt/1.5);h.gait=own||h.tow>=1?pull:min(pull,h.gait+(pull-h.gait)*min(1.,dt*4)*h.tow);      // 刚从自己那条弯并上航迹：旗舰的速度是一点点接上的，不是一张画面里就快二十倍
            h.x+=astern&&!own?h.way*dt:h.gait*dt;
            bound(from);
            const double pace=max(leaving?min(clamp(h.gear,1.,haste),4.):haste,nimble());steer(h,from,dt*pace,pace);halt();if(sea)shun(i,*sea,dt*min(max(1.,haste),4.));      // 出港时各赶各的：舵照她自己的快慢转，不照旗舰的倍率，不然船头那几度偏差一两帧就甩完
        }
    }
};
}
