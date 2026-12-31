// 航迹：把海图上折来折去的航线磨成一条能开的曲线，再算好这条线上每一处最多能赶多快。由 pilot.hpp 在 Ocean 之后收进来。
// 船就骑在这条线上走：位置、朝向、转弯快慢都从线上读，所以快进不会漂出去，也不会一步转过头；僚舰跟在后头走的也是同一条水。
struct Rail{
    // 转弯按真实的秒算：每秒最多转这么多，转起来和收住每秒最多变这么多
    static constexpr double Helm=.23,Ease=.10,Berth=130;           // Berth：外头够宽的话，绕岬角让出这么多
    // 快进每秒最多加、减几成（对数）。弯还没到先把速度放下来，靠的是这个数往回推
    static constexpr double Rise=.60,Fall=.95;
    struct Node{V at;double s=0,yaw=0,bend=0,top=1e9;};           // at 不折回（过了日界线也连着），bend 是弯度（左正）
    vector<Node> line;vector<double> calls;                       // calls：每一程走到哪儿算到
    double length()const{return line.empty()?0:line.back().s;}
    size_t find(double s,size_t hint=0)const{
        const size_t last=line.size()-2;size_t i=min(hint,last);
        if(line[i].s<=s&&(i==last||line[i+1].s>s))return i;
        if(i<last&&line[i+1].s<=s&&(i+1==last||line[i+2].s>s))return i+1;
        size_t a=0,b=last;while(a<b){size_t m=(a+b+1)/2;(line[m].s<=s?a:b)=m-(line[m].s<=s?0:1);}return a;
    }
    Node at(double s,size_t hint=0)const{
        s=clamp(s,0.,length());const auto &a=line[find(s,hint)],&b=*(&a+1);const double d=max(1e-9,b.s-a.s),u=clamp((s-a.s)/d,0.,1.),w=1-u;
        const double h00=(1+2*u)*w*w,h10=u*w*w*d,h01=u*u*(3-2*u),h11=-u*u*w*d;Node n;n.s=s;
        n.at=a.at*h00+unit(a.yaw)*h10+b.at*h01+unit(b.yaw)*h11;n.yaw=a.yaw*h00+a.bend*h10+b.yaw*h01+b.bend*h11;
        n.bend=(a.yaw-b.yaw)*(6*u*u-6*u)/d+a.bend*(3*u*u-4*u+1)+b.bend*(3*u*u-2*u);n.top=a.top*w+b.top*u;return n;
    }
    // a 到 b 一路离岸都不小于 margin：岸线数据在港口拼图边上很陡，一格能差七，所以离得近就问得密，离得远才跨大步
    template<class Sea>static bool probe(const Sea &sea,V a,V b,double margin){const V d=b-a;const double l=d.len();for(double u=0;;){const double room=sea.distance(a+d*(l>1e-9?u/l:0))-margin;if(room<0)return false;if(u>=l)return true;u=min(l,u+max(.7,room/7));}}
    // 从 at 朝 yaw 起步，先掉头再上路：水面容得下多大的弯就掉多大。line 是去的路，头一点就是 at；回来时已经接好，掉头的那几点记进 pins
    template<class Sea>static void cast(const Sea &sea,double yaw,vector<V> &line,vector<V> &pins,double least=0){
        const V at=line[0];vector<V> pick;double best=1e9;size_t join=1;V onto=line[1];
        size_t k=1;double s=0;
        const double start=sea.distance(at);
        for(double tight:{keel+.65,min(keel,start-.1)}){if(best<1e8)break;k=1;s=0;      // 本来就贴着岸的，不更贴近就行
        for(double ahead:{30.,60.,100.,150.,220.,300.}){
            while(k+1<line.size()&&s+(line[k]-line[k-1]).len()<ahead){s+=(line[k]-line[k-1]).len();k++;}
            const V d=line[k]-line[k-1];const double l=d.len(),u=min(1.,(ahead-s)/max(1e-9,l));const V mark=line[k-1]+d*u;const size_t next=u<1?k:min(k+1,line.size()-1);
            const double turn=delta((mark-at).angle(),yaw);
            for(double r:{200.,130.,85.,58.,44.,34.,26.,20.,15.,11.,8.,6.,5.25})for(int sign:{turn>0?1:-1,turn>0?-1:1}){
                V p=at;double a=yaw,swept=0,room=1e9;vector<V> way;
                for(int j=0;j<160;j++){
                    const V aim=mark-p;double rest=delta(aim.angle(),a)*sign;if(rest<-1e-5)rest+=2*M_PI;
                    if(rest<.001||aim.len()<4){
                        if(aim.len()<4||!sea.clear(p,mark,min(keel+3,sea.distance(mark)-.1)))break;
                        const double after=abs(delta(d.angle(),aim.angle())),score=swept+.8*after+2.4*max(0.,1-r/32)+.05*max(0.,24-room)+5*max(0.,1-r/max(1.,least));
                        if(score<best){best=score;pick=way;join=next;onto=mark;}break;
                    }
                    const double step=min(4/r,rest);p=p+unit(a+sign*.5*step)*(step*r);a+=sign*step;swept+=step;way.push_back(p);
                    room=min(room,sea.distance(p));if(room<tight||swept>5.2)break;
                }
            }
            if(k+1>=line.size()&&u>=1)break;
        }}
        if(best>1e8)return;
        line.erase(line.begin()+1,line.begin()+join);pick.push_back(onto);pins.insert(pins.end(),pick.begin(),pick.end()-1);line.insert(line.begin()+1,pick.begin(),pick.end());
    }
    // 中转港不必开到锚地里再掉头：进来的和出去的两条线在港外接上，接口越顺、离港越近越好
    template<class Sea>static void splice(const Sea &sea,vector<V> &in,vector<V> &out,vector<V> &pins){
        auto lay=[](const vector<V> &p,bool back){vector<double> s(p.size());if(back)for(int i=int(p.size())-2;i>=0;i--)s[i]=s[i+1]+(p[i+1]-p[i]).len();else for(size_t i=1;i<p.size();i++)s[i]=s[i-1]+(p[i]-p[i-1]).len();return s;};
        const auto a=lay(in,true),b=lay(out,false);
        auto cut=[](const vector<V> &p,const vector<double> &s,double r,bool back,size_t &i,double &yaw){
            if(back){i=p.size()-1;while(i>1&&s[i-1]<r)i--;const V d=p[i-1]-p[i];yaw=(d*-1).angle();return p[i]+d*((r-s[i])/max(1e-9,d.len()));}
            i=0;while(i+2<p.size()&&s[i+1]<r)i++;const V d=p[i+1]-p[i];yaw=d.angle();return p[i]+d*((r-s[i])/max(1e-9,d.len()));
        };
        // 比的是接好以后前后总共要转多少度：只看接口那一折，会接出之字弯来
        auto bends=[](const vector<V> &p){vector<double> t(p.size());for(size_t i=1;i+1<p.size();i++)t[i]=t[i-1]+abs(delta((p[i+1]-p[i]).angle(),(p[i]-p[i-1]).angle()));if(p.size()>1)t.back()=t[p.size()-2];return t;};
        const auto ta=bends(in),tb=bends(out);
        double best=1e9,far=0;size_t I=0,O=0;V A,B;
        for(double r:{0.,45.,70.,100.,140.,190.,250.,330.,430.,560.,720.,950.,1250.,1650.,2200.,3000.}){
            if(r>.45*min(a.front(),b.back()))break;
            size_t i,o;double u,v;const V p=cut(in,a,r,true,i,u),q=cut(out,b,r,false,o,v),d=q-p;const double gap=d.len();
            double bend=abs(delta(v,u));const double kept=ta[i-1]+tb.back()-tb[o];if(r>0){if(gap<30||!sea.clear(p,q,keel+7))continue;bend=abs(delta(d.angle(),u))+abs(delta(v,d.angle()))+.6*max(0.,1-gap/110);}else if(bend>1.6)bend+=1;
            const double score=bend+kept+r/1500;if(score<best)best=score,far=r,I=i,O=o,A=p,B=q;
        }
        // 进来和出去是同一条水道：上面两头一样远地找，接在哪儿都是原地掉头，迎着自己的船队出来，打成一团（内测 某位玩家：克里特去拉古札，路过雅典，泊位在半岛东北的湾里头）。
        // 路过的港不停靠，不用进去：两头各挑各的远近，在两条线分开的地方就接过去。省得下一个大弯才换，别的港照旧
        {
            static constexpr double R[]={70.,140.,250.,330.,430.,560.,720.,950.,1250.,1650.,2200.,3000.};double fine=1e9;size_t fi=0,fo=0;V fa,fb;
            for(double r:R)if(r<.8*a.front())for(double w:R)if(w<.8*b.back()){
                size_t i,o;double u,v;const V p=cut(in,a,r,true,i,u),q=cut(out,b,w,false,o,v),d=q-p;const double gap=d.len();if(gap<110||!sea.clear(p,q,keel+7))continue;
                const double score=abs(delta(d.angle(),u))+abs(delta(v,d.angle()))+ta[i-1]+tb.back()-tb[o]+(r+w)/3000;if(score<fine)fine=score,fi=i,fo=o,fa=p,fb=q;}
            if(fine<best-1)far=1,I=fi,O=fo,A=fa,B=fb;
        }
        if(far>0){in.resize(I);in.push_back(A);out.erase(out.begin(),out.begin()+O+1);out.insert(out.begin(),B);}
        else if(const V d=in.back()-in[in.size()-2];abs(delta((out[1]-out[0]).angle(),d.angle()))>1.6){cast(sea,d.angle(),out,pins);}      // 绕不开，只能在港里掉头
    }
    // 这条直线一路离岸都在 margin 以外。离岸多远就跨多大步，外海几步就看完
    template<class Sea>static bool open(const Sea &sea,V a,V b,double margin){
        const V d=b-a;const double l=d.len();
        for(double u=0;;){const double r=sea.distance(a+d*(min(1.,u/max(1e-9,l))));if(r<margin)return false;if(u>=l)return true;u=min(l,u+max(3.,(r-margin)*.8));}
    }
    // 航线是在格子上找出来的，外海也带着一串小折。能一眼望过去的就直着去；离港近的那一截照原样
    template<class Sea>static void straighten(const Sea &sea,vector<V> &q,vector<size_t> &marks,const vector<V> &pins){
        vector<char> keep(q.size());for(size_t k:marks)keep[k]=1;
        for(auto &v:pins)for(size_t i=0;i<q.size();i++)if((q[i]-v).len()<.5)keep[i]=1;      // 掉头的弯是挑好的
        for(size_t i=0;i<q.size();i++)if(!keep[i])for(auto &h:sea.ports)if(rel(h.road,q[i]).len()<420){keep[i]=1;break;}
        vector<V> out;vector<size_t> at(q.size());
        for(size_t i=0;i<q.size();){
            at[i]=out.size();out.push_back(q[i]);if(i+1==q.size())break;
            size_t end=i+1;while(end<q.size()-1&&!keep[end])end++;
            size_t j=end;while(j>i+1&&!open(sea,q[i],q[j],min({60.,sea.distance(q[i])-1,sea.distance(q[j])-1})))j--;
            i=j;
        }
        for(auto &k:marks)k=at[k];q.swap(out);
    }
    // legs：一程一程的折线，头一程从 at 出发
    // 每一程都从上一程的尾巴起头，过了图边也不断
    static void level(V at,vector<vector<V>> &legs){V last=at;for(auto &l:legs){vector<V> p{last};for(V v:l){const V d=rel(v,last);if(d.len()<.5)continue;last=last+d;p.push_back(last);}l=p;}}
    template<class Sea>static vector<V> join(const Sea &sea,vector<vector<V>> &legs,vector<V> &pins,vector<size_t> &marks){
        vector<V> q;for(size_t k=0;k<legs.size();k++){
            if(k+1<legs.size()&&legs[k].size()>1&&legs[k+1].size()>1)splice(sea,legs[k],legs[k+1],pins);
            for(size_t i=0;i<legs[k].size();i++)if(q.empty()||(legs[k][i]-q.back()).len()>.4)q.push_back(legs[k][i]);
            marks.push_back(q.size()-1);
        }
        return q;
    }
    // 海图上画的那条线，头一点是船：和船真走的同一个接法，路过的港不画进去再画出来
    template<class Sea>static vector<V> sketch(const Sea &sea,V at,vector<vector<V>> legs){
        level(at,legs);vector<V> pins;vector<size_t> marks;auto q=join(sea,legs,pins,marks);for(auto &v:q)v.x-=floor(v.x/period)*period;return q;
    }
    template<class Sea>static shared_ptr<const Rail> lay(const Sea &sea,V at,double yaw,vector<vector<V>> legs,double least=0,double ease=1){
        auto rail=make_shared<Rail>();if(legs.empty()||legs[0].empty())return nullptr;
        level(at,legs);if(legs[0].size()<2)return nullptr;
        vector<V> pins;cast(sea,yaw,legs[0],pins,least);
        vector<size_t> marks;auto q=join(sea,legs,pins,marks);
        if(q.size()<2)return nullptr;
        straighten(sea,q,marks,pins);
        // 弯的前后撒密点，直路只留两头
        constexpr double ds=5;vector<double> s(q.size());for(size_t i=1;i<q.size();i++)s[i]=s[i-1]+(q[i]-q[i-1]).len();
        vector<pair<double,double>> dense;
        auto want=[&](double a,double b){a=max(0.,a);dense.push_back({a,min(s.back(),b)});};
        want(0,60);
        for(size_t i=1;i+1<q.size();i++){const double t=abs(delta((q[i+1]-q[i]).angle(),(q[i]-q[i-1]).angle()));if(t>.004){const double w=clamp(3000*t,150.,2400.);want(s[i]-w,s[i]+w);}}      // 弯越大摊得越长：快进时一秒走四五百，弯摊开了才不用慢下来
        want(s.back()-60,s.back());
        sort(dense.begin(),dense.end());
        for(size_t i=1;i<dense.size();)if(dense[i].first<dense[i-1].second+60){dense[i-1].second=max(dense[i-1].second,dense[i].second);dense.erase(dense.begin()+i);}else i++;
        size_t j=0;auto place=[&](double u){while(j+2<q.size()&&s[j+1]<=u)j++;return q[j]+(q[j+1]-q[j])*((u-s[j])/max(1e-9,s[j+1]-s[j]));};
        vector<V> p;double done=0;
        for(auto [a,b]:dense){
            if(p.size())for(int i=1,n=max(1,int(ceil((a-done)/45)));i<n;i++)p.push_back(place(done+(a-done)*i/n));      // 直路上也留几点，快进的坡才推得开
            vector<V> run;const int n=max(6,int(ceil((b-a)/ds)));for(int i=0;i<=n;i++)run.push_back(place(a+(b-a)*i/n));
            if(p.empty()){const V bow=unit(yaw);const double l=(run[1]-run[0]).len();if((run[1]-run[0]).dot(bow)>.7*l)for(double k:{1.,.6,.35,.15})if(probe(sea,run[0],run[0]+bow*(l*k),min(keel,sea.distance(run[0])-.1))){run[1]=run[0]+bow*(l*k);break;}}      // 头两点钉死，朝向才接得上；船头冲着岸就伸短一点
            const auto raw=run;
            for(double part:{1.,.4,.12,.03}){const double loose=part*ease;                   // 磨过以后逐段再问一遍岸：港口那张细图边上岸线很陡，点上够远、两点当中不一定够
                run=raw;fair(sea,run,pins,192,55*loose,loose,p.empty(),b>s.back()-1);even(run,ds);fair(sea,run,pins,12,12*loose,loose);even(run,ds);
                bool wet=true;for(size_t i=1;i<run.size()&&wet;i++)wet=probe(sea,run[i-1],run[i],keel);
                if(wet)break;
            }
            p.insert(p.end(),run.begin(),run.end());done=b;
        }
        for(size_t i=1;i<p.size();)if((p[i]-p[i-1]).len()<.5)p.erase(p.begin()+i);else i++;
        vector<size_t> call;                                     // 每一程算到哪一点：离接口最近的那点
        for(size_t k:marks){size_t at=call.empty()?0:call.back();double near=1e18;for(size_t i=at;i<p.size();i++){const double d=(p[i]-q[k]).len();if(d<near)near=d,at=i;}call.push_back(at);}
        if(!survey(*rail,p,yaw))return nullptr;
        for(size_t c:call)rail->calls.push_back(rail->line[c].s);
        rail->calls.back()=rail->length();return rail;
    }
    // 从一个样子（位置加船头）开到另一个样子：半径 r 的弧、直路、弧，四种走法里挑最短又不碰岸的
    template<class Sea>static shared_ptr<const Rail> join(const Sea &sea,V at,double yaw,V to,double end,double least,const vector<V> &shun={}){
        const V d=rel(to,at),goal=at+d;double best=1e18;vector<V> pick;
        for(double r:{44.,32.,24.,18.,13.}){
            if(r<least*.8&&best>1e17&&r>13.5)continue;
            for(int a:{1,-1})for(int b:{1,-1}){
                const V c0=at+unit(yaw+a*M_PI_2)*r,c1=goal+unit(end+b*M_PI_2)*r,m=c1-c0;const double l=m.len();double dir;
                if(a==b)dir=m.angle();else{if(l<2*r+1e-6)continue;dir=m.angle()+a*asin(2*r/l);}
                auto swept=[](double from,double to,int s){double t=remainder(to-from,2*M_PI)*s;return t<-1e-9?t+2*M_PI:max(0.,t);};
                const double t0=swept(yaw,dir,a),t1=swept(dir,end,b),run=a==b?l:sqrt(max(0.,l*l-4*r*r)),base=r*(t0+t1)+run+(t0>4?60:0)+(t1>4?60:0)+(r<least?80:0)+(44-r)*.6;
                if(base>=best)continue;double all=base;
                vector<V> p;const V e0=c0+unit(dir-a*M_PI_2)*r;
                for(int i=0,n=max(1,int(ceil(r*t0/4)));i<n;i++)p.push_back(c0+unit(yaw+a*t0*i/n-a*M_PI_2)*r);
                for(int i=0,n=max(1,int(ceil(run/5)));i<n;i++)p.push_back(e0+unit(dir)*(run*i/n));
                for(int i=0,n=max(1,int(ceil(r*t1/4)));i<=n;i++)p.push_back(c1+unit(dir+b*t1*i/n-b*M_PI_2)*r);
                bool wet=true;for(auto &q:p)if(!(wet=sea.distance(q)>=min(keel,sea.distance(at)-.1)))break;
                if(!wet)continue;
                for(auto &q:shun)for(auto &v:p)if((v-at).len()>16&&(goal-v).len()>40&&rel(q,v).len()<13){all+=250;break;}      // 别从停在那儿的船身上过
                if(all<best)best=all,pick=p;
            }
        }
        if(pick.size()<4)return nullptr;
        even(pick,4);const auto pins=pick;fair(sea,pick,pins,3,3,1);auto rail=make_shared<Rail>();if(!survey(*rail,pick,yaw))return nullptr;
        rail->calls={rail->length()};return rail;
    }
    // 弯度和限速
    static bool survey(Rail &rail,const vector<V> &p,double yaw){
        if(p.size()<4)return false;
        // 弧长、朝向、弯度
        const size_t n=p.size();auto &L=rail.line;L.resize(n);
        for(size_t i=0;i<n;i++){L[i].at=p[i];L[i].s=i?L[i-1].s+(p[i]-p[i-1]).len():0;}
        for(size_t i=0;i<n;i++){
            double a;if(!i)a=yaw;else if(i+1==n)a=(p[i]-p[i-1]).angle();
            else{const V u=p[i]-p[i-1],v=p[i+1]-p[i];const double lu=u.len(),lv=v.len(),t=delta(v.angle(),u.angle());a=u.angle()+t*lu/max(1e-9,lu+lv);}
            L[i].yaw=i?L[i-1].yaw+delta(a,L[i-1].yaw):a;
        }
        if(abs(delta((p[1]-p[0]).angle(),yaw))>.2)L[0].yaw=L[1].yaw+delta((p[1]-p[0]).angle(),L[1].yaw);
        for(int k=0;k<10;k++){double was=L[0].yaw;for(size_t i=1;i+1<n;i++){const double a=.25*was+.5*L[i].yaw+.25*L[i+1].yaw;was=L[i].yaw;L[i].yaw=a;}}      // 弯度从磨匀了的朝向上求，两样才对得上
        for(size_t i=1;i+1<n;i++)L[i].bend=(L[i+1].yaw-L[i-1].yaw)/max(1e-9,L[i+1].s-L[i-1].s);
        L[0].bend=L[n-1].bend=0;
        // 每一处最多赶多快：转得过来、转得匀；再往两头推，留出加减的路
        for(size_t i=0;i<n;i++){
            const double k=abs(L[i].bend),d=max(i?abs(L[i].bend-L[i-1].bend)/(L[i].s-L[i-1].s):0,i+1<n?abs(L[i+1].bend-L[i].bend)/(L[i+1].s-L[i].s):0);
            L[i].top=max(.5,min(Helm/max(1e-9,k),sqrt(Ease/max(1e-12,d))));
        }
        glide(L);
        for(size_t i=n-1;i-->0;)L[i].top=min(L[i].top,L[i+1].top+Fall*(L[i+1].s-L[i].s));
        for(size_t i=1;i<n;i++)L[i].top=min(L[i].top,L[i-1].top+Rise*(L[i].s-L[i-1].s));
        return true;
    }
    // 磨过的线上还带着零点几度的细抖，一处处按它限速，外海上也只跑得到两三成。船头本来就隔着一副舵，跟不上也用不着跟：
    // 赶多快，就拿一秒里走过的那一段去看弯。这一段里船头匀着转过去、转得不比 Helm 快、起止不比 Ease 急（一秒半里总共折 Kink 弧度以内），线又没有哪处歪出 Stray，就许这么快。
    // Stray、Kink 都是六度上下：泊位口、航线接头常有四五度的小折，原来按急弯收，整队从一千多掉到几十再爬回来（内测 某位玩家 等七位）
    static constexpr double Stray=.10,Kink=.12,Fast=520;
    static void glide(vector<Node> &L){
        const size_t n=L.size();const double end=L[n-1].s;
        for(double g=24;g<=Fast;g*=1.14){
            size_t c[7]={};auto yaw=[&](int k,double s){s=clamp(s,0.,end);size_t &i=c[k];while(i+2<n&&L[i+1].s<=s)i++;while(i&&L[i].s>s)i--;const double d=max(1e-9,L[i+1].s-L[i].s);return L[i].yaw+(L[i+1].yaw-L[i].yaw)*(s-L[i].s)/d;};
            for(size_t i=0;i<n;i++)if(L[i].top<g){const double s=L[i].s;double y[7];for(int k=0;k<7;k++)y[k]=yaw(k,s+(k-3)*g/4);      // 前后共一秒半，四分之一秒一点
                if(abs(y[5]-y[1])>Helm||abs(y[6]+y[0]-2*y[3])>Kink)continue;
                bool even=true;for(int k=2;k<5;k++)even&=abs(y[k]-(y[1]+(y[5]-y[1])*(k-1)/4))<Stray;if(even)L[i].top=g;}
        }
    }
    // 沿弧长重新匀着撒点：磨过以后点会挤在弯里
    static void even(vector<V> &p,double ds){
        vector<double> s(p.size());for(size_t i=1;i<p.size();i++)s[i]=s[i-1]+(p[i]-p[i-1]).len();
        const int n=max(6,int(ceil(s.back()/ds)));vector<V> out;size_t j=0;
        for(int i=0;i<=n;i++){const double u=s.back()*i/n;while(j+2<p.size()&&s[j+1]<=u)j++;out.push_back(p[j]+(p[j+1]-p[j])*clamp((u-s[j])/max(1e-9,s[j+1]-s[j]),0.,1.));}
        p.swap(out);
    }
    // 离港虽近、水面却宽：停船都挨着泊位和岸，这儿碰不着。中转港进来的和出去的两条线就在这种地方接头，放开了磨，不然开阔水面上留一道急弯
    static double wide(double port,double room){return smooth(100,300,port)*smooth(80,160,room);}
    // 先大步后小步地把折角摊开。离港近的地方不许偏出原线太多（停船就是照着航线避开的），离岸不许比原来更近
    template<class Sea>static void fair(const Sea &sea,vector<V> &q,const vector<V> &pins,int widest,double near,double loose,bool head=true,bool tail=true){      // head、tail：这一段的头尾就是整条线的头尾。接着直路的那头要缓，不然弯会挤在接口上
        const int n=int(q.size());if(n<6)return;const vector<V> home=q;vector<float> tube(n),room(n);
        for(int i=0;i<n;i++){double port=1e9;if(i%8==0){for(auto &h:sea.ports)port=min(port,rel(h.road,home[i]).len());for(int k=i;k<min(n,i+8);k++)tube[k]=float(port);}room[i]=float(sea.distance(home[i]));tube[i]=float(near+345*loose*max(smooth(432,700,tube[i]),wide(tube[i],room[i])));}
        for(auto &v:pins)for(int i=0;i<n;i++)if((home[i]-v).len()<5)tube[i]=1.5f;
        auto move=[&](int i,V to,double most){
            V d=to-home[i];const double l=d.len();if(l>most)to=home[i]+d*(most/l);
            if(room[i]-3*l<keel+60&&l>0){const double r=sea.distance(to);if(r<keel+12&&r<sea.distance(q[i])-.01)return;}
            q[i]=to;
        };
        // 找路找的是最短的，绕岬角都贴着岸，弯就急。磨的时候顺手往开阔处推，推的劲先沿线抹匀；窄水道里两边一样推，自然走正中
        vector<V> out(n);vector<double> sx(n+1),sy(n+1);
        auto swell=[&](int k){
            for(int i=0;i<n;i++){out[i]={};if(tube[i]<near+40||i<2||i>n-3)continue;const double r=sea.distance(q[i]);if(r>=Berth)continue;constexpr double e=20;
                out[i]=V{sea.distance(q[i]+V{e,0})-sea.distance(q[i]-V{e,0}),sea.distance(q[i]+V{0,e})-sea.distance(q[i]-V{0,e})}*((Berth-r)*.5/e);}
            for(int pass=0;pass<2;pass++){sx[0]=sy[0]=0;for(int i=0;i<n;i++)sx[i+1]=sx[i]+out[i].x,sy[i+1]=sy[i]+out[i].y;for(int i=0;i<n;i++){const int w=min({k,i,n-1-i}),a=i-w,b=i+w+1;out[i]=V{sx[b]-sx[a],sy[b]-sy[a]}*(1./(b-a));}}
        };
        for(int k:{192,96,48,24,12,6,3,1})if(k<=widest&&k<=max(6,n/10))for(int t=0;t<(k>6?10:16);t++){const bool berth=k>=12&&widest>12;if(berth&&t%5==0)swell(max(16,k/2));      // 窗口宽过这一段的十分之一，整段会拉成一根弦，两头各剩一个急折
        for(int u=2;u<n-2;u++){
            const int i=t&1?n-1-u:u,w=min({k,head?i-1:(i+2)/4,tail?n-2-i:(n+1-i)/4});if(w<1)continue;V to=q[i]*.45+(q[i-w]+q[i+w])*.275;if(berth)to=to+out[i]*.12;move(i,to,tube[i]);
        }}
        // 收尾：弯度也要匀，入弯出弯都缓
        for(int k:{8,4,2,1})for(int t=0;t<20;t++)for(int u=2;u<n-2;u++){
            const int i=t&1?n-1-u:u,w=min({k,(i-1)/2,(n-2-i)/2});if(w<1)continue;
            const V aim=(q[i-w]+q[i+w])*(4/6.)-(q[i-2*w]+q[i+2*w])*(1/6.);move(i,q[i]*.5+aim*.5,tube[i]*1.3);
        }
    }
};
