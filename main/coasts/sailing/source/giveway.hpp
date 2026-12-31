#pragma once
// Traffic gives way. A vessel under way keeps her timetable, and a plan of how
// far she stands off it and how late she runs: marks half a second apart, for
// the last seconds and the next twenty. The flagship's way ahead is laid out the
// same way. Where the two would come too close she looks all round for the
// easiest way past and turns aside in good time; where the water is too narrow
// she takes off her way and waits. The next marks are never touched, so she
// always moves on along a curve she has begun. All in chart units and seconds.
#include "pilot.hpp"
#include <unordered_map>
namespace passage{
struct Hull{V at,axis;double half,beam;};
// Clear water between two hulls, taken as capsules; `off` points from a to b.
inline double hullGap(const Hull& a,const Hull& b,V* off=nullptr){
    V r=rel(b.at,a.at);double A=a.half-a.beam,B=b.half-b.beam,best=1e18;V n;
    auto foot=[](V p,V axis,double half){return axis*clamp(p.dot(axis),-half,half);};
    auto take=[&](V d){double l=d.dot(d);if(l<best){best=l;n=d;}};
    for(int k=-1;k<=1;k+=2){
        V p=r+b.axis*(k*B);take(p-foot(p,a.axis,A));
        V q=a.axis*(k*A)-r;take(foot(q,b.axis,B)-q);
    }
    double x=a.axis.x*b.axis.y-a.axis.y*b.axis.x;
    if(abs(x)>1e-6){
        double s=(r.x*b.axis.y-r.y*b.axis.x)/x,t=(r.x*a.axis.y-r.y*a.axis.x)/x;
        if(abs(s)<=A&&abs(t)<=B){best=0;n={0,0};}
    }
    double l=sqrt(best);
    if(off)*off=l>1e-6?n*(1/l):V{0,0};
    return l-a.beam-b.beam;
}
struct GiveWay{
    static constexpr double beat=.5,fine=.125,room=6.5,pace=3.2,yaw=1.5;
    static constexpr int past=26,ahead=42,marks=past+ahead,look=int(ahead*beat/fine)+8,open=past+3;
    static constexpr double flagHalf=13,flagBeam=4;
    struct Line{const float* table;double phase,rate;V road,axis;double half,beam;};
    struct Mark{V off;double late=0;};
    using Plan=array<Mark,marks>;
    struct Vessel{
        Line line;long first=0;double seen=-1e9,review=0;
        Plan plan{};V side;bool away=false,fresh=true,waits=false;double brake=0;    // brake: 0 under way, 1 stopped short of a hull that is suddenly there
        double turn=0,heel=0,tip=0; // shouldered: her bow off its course, and the roll that is on her
        vector<Hull> way;     // on her own course from now on; worked out afresh every frame, so only a vessel in sight holds the room for it
        vector<double> shore; // and the room that leaves her
    };
    struct Neighbour{Hull hull;int id;int key=0;Hull home{};};   // hull: where she lies now; home: her berth
    vector<Vessel> fleet;
    vector<Neighbour> moored;
    // How far a vessel at anchor has been shouldered off her berth, how she still
    // drifts, and the roll that is on her. Drawn and collided with by the same numbers.
    struct Shove{V off,way;double turn=0,heel=0,tip=0;};
    unordered_map<int,Shove> shoves;
    double ease=1;                 // what is left of the flagship's way while she shoulders through
    const Shove* shoved(int key)const{auto i=shoves.find(key);return i==shoves.end()?nullptr:&i->second;}
    static V turned(V a,double by){const double c=cos(by),s=sin(by);return {a.x*c-a.y*s,a.x*s+a.y*c};}
    void lie(int key,Hull home){
        Hull h=home;if(auto s=shoved(key))h.at=h.at+s->off,h.axis=turned(h.axis,s->turn);
        moored.push_back({h,0,key,home});
    }
    // Whom she gives way to: the flagship first, then every ship in company or in a fight.
    struct Guest{Hull hull;V way;};
    vector<array<Hull,look>> hosts=vector<array<Hull,look>>(1);
    vector<double> haste;          // how far each of them, but the flagship, can shift against a vessel from one place to the next
    vector<const array<Hull,look>*> about; // those that come anywhere near the vessel in hand
    double now=-1e9;V stood;
    // Two seas, one harbour: what a vessel has begun goes on in the other.
    struct Memory{vector<pair<int,Vessel>> fleet;double now=-1e9;V stood;unordered_map<int,Shove> shoves;};
    bool recalled=false;
    Memory remember()const{Memory m{{},now,stood,shoves};for(size_t i=0;i<fleet.size();i++)if(fleet[i].seen>now-1)m.fleet.push_back({int(i),fleet[i]});return m;}
    // The other sea may hold fewer: off a shore still for sale the voyage has that
    // town's own boats at the end of the list, and the sea a fight is raised on has not.
    void recall(const Memory& m){
        shoves=m.shoves;
        if(m.fleet.empty())return;
        for(const auto& [i,was]:m.fleet){if(size_t(i)>=fleet.size())continue;auto line=fleet[i].line;fleet[i]=was;fleet[i].line=line;}
        now=m.now;stood=m.stood;recalled=true;
    }
    static V world(V v,V axis){return {v.x*axis.x+v.y*axis.y,v.x*axis.y-v.y*axis.x};}
    // Place, heading and speed by the timetable alone.
    static void scheduled(const Line& l,double t,V& at,V& dir,double& speed){
        double u=l.phase+t*l.rate;u=(u-floor(u))*512;
        int i=int(u)&511,j=(i+1)&511;double f=u-floor(u);
        double q[4];for(int k=0;k<4;k++)q[k]=l.table[4*i+k]+(double(l.table[4*j+k])-l.table[4*i+k])*f;
        V h{q[2],q[3]};double len=max(1e-6,h.len());
        at=l.road+world({q[0],q[1]},l.axis);dir=world(h*(1/len),l.axis);speed=max(0.,len-1);
    }
    static Mark blend(const Vessel& v,double t,Mark& rate){
        double x=clamp(t/beat-double(v.first),1.,double(marks)-3.001);
        int i=int(x);double u=x-i,w=1-u;
        double b[4]={w*w*w/6,(3*u*u*u-6*u*u+4)/6,(-3*u*u*u+3*u*u+3*u+1)/6,u*u*u/6};
        double d[4]={-w*w/2,(3*u*u-4*u)/2,(-3*u*u+2*u+1)/2,u*u/2};
        Mark m;rate={};
        for(int k=0;k<4;k++){
            const auto& q=v.plan[i-1+k];
            m.off=m.off+q.off*b[k];m.late+=q.late*b[k];
            rate.off=rate.off+q.off*(d[k]/beat);rate.late+=q.late*d[k]/beat;
        }
        return m;
    }
    // Where she really is, in the harbour's own axes; heading carries 1+speed.
    void sailed(int id,double t,double& x,double& y,double& hx,double& hy)const{
        const auto& v=fleet[id];V at,dir;double speed;Mark rate,m=blend(v,t,rate);
        scheduled(v.line,t-m.late,at,dir,speed);speed*=max(0.,1-rate.late)*(1-v.brake);
        // She carries her bow into the new course, but never turns on the spot.
        double along=rate.off.dot(dir);V aside=rate.off-dir*along,way=dir*speed+rate.off;
        V head=dir*(max(speed+along,.4*aside.len())+1.2)+aside;head=turned(head*(1/head.len()),v.turn);
        V p=world(at+m.off-v.line.road,v.line.axis),h=world(head,v.line.axis)*(1+max(0.,way.dot(head)));
        x=p.x;y=p.y;hx=h.x;hy=h.y;
    }
    // How far behind her timetable, for whoever reads it directly.
    double late(int id,double t)const{Mark r;return blend(fleet[id],t,r).late;}
    Hull hull(int id,double t)const{
        double x,y,a,b;sailed(id,t,x,y,a,b);const auto& l=fleet[id].line;
        V h=world({a,b},l.axis);return {l.road+world({x,y},l.axis),h*(1/h.len()),l.half,l.beam};
    }
    // The flagship, as she will run on: her route when she keeps one, else her helm.
    void foresee(const Pilot& nav,const vector<Guest>& guests){
        hosts.resize(1+guests.size());haste.assign(hosts.size(),0);auto& flag=hosts[0];
        for(size_t i=0;i<guests.size();i++)haste[i+1]=(guests[i].way.len()+12)*fine;
        for(size_t i=0;i<guests.size();i++)for(int m=0;m<look;m++){auto h=guests[i].hull;h.at=h.at+guests[i].way*(m*fine);hosts[i+1][m]=h;}
        nav.foresee(look,fine,[&](int m,V at,double yaw){flag[m]={at,unit(yaw),flagHalf,flagBeam};});
    }
    // Which of her coming places she has reached at a mark, `back` of a beat before it.
    int reached(const Vessel& v,const Plan& p,int i,double back=0)const{
        double late=p[i].late+(p[i-1].late-p[i].late)*back,when=(v.first+i-back)*beat-now;
        Mark r;return clamp(int(lround((when-late+blend(v,now,r).late)/fine)),0,look-1);
    }
    double crowded(const Vessel& v,const Neighbour& b,int i,int c,const Hull& me,V* n=nullptr)const{
        Hull him=b.hull,his=b.hull;
        if(b.id>0){
            const auto& w=fleet[b.id];if(w.way.empty())return 0;int k=int(clamp(v.first+i-w.first,1L,long(marks-1)));
            him=his=w.way[reached(w,w.plan,k)];him.at=him.at+w.plan[k].off;
        }
        if(rel(him.at,me.at).len()>him.half+me.half+3.5)return 0;
        double allow=min(3.5,hullGap(his,v.way[c])),g=hullGap(him,me,n);
        if(n&&n->dot(*n)<.5){*n=rel(me.at,him.at);double l=n->len();*n=l>1e-3?*n*(1/l):v.side;}
        return max(0.,allow-g);
    }
    // What a plan costs: water lacking to the flagship, the shore and the other
    // vessels, and a little for leaving her course, turning hard, or waiting.
    double judge(const Vessel& v,int id,const Plan& p,const Ocean& sea,double limit=1e18)const{
        double sum=0;
        for(int i=open;i<marks&&sum<limit;i++){
            V o=p[i].off;
            for(int k=0;k<3;k++){
                int m=clamp(int(lround(((v.first+i-k/3.)*beat-now)/fine)),0,look-1);
                Hull me=v.way[reached(v,p,i,k/3.)];me.at=me.at+o+(p[i-1].off-o)*(k/3.);
                for(auto one:about){
                    const auto& flag=*one;if(rel(me.at,flag[m].at).len()>me.half+flag[m].half+room)continue;
                    double g=hullGap(flag[m],me);if(g<room)sum+=(room-g)*(room-g)+(g<1.5?150:0);
                }
            }
            V bend=p[i].off-p[i-1].off*2.+p[i-2].off;
            sum+=bend.dot(bend)*6+max(0.,p[i].late-p[i-1].late)*14;
            int c=reached(v,p,i);Hull me=v.way[c];me.at=me.at+o;
            for(const auto& b:moored)if(b.id!=id){double d=crowded(v,b,i,c,me);sum+=d*d*4+(d>2.5?60:0);}
            if(o.dot(o)<.04)continue;
            double lack=min(v.shore[c],15.+me.half)-sea.distance(me.at);
            if(lack>0)sum+=lack*lack*3+(lack>3?60:0);
            sum+=o.dot(o)*.01;
        }
        return sum;
    }
    // Making up time at a slightly smarter pace, once nothing holds her.
    static double regain(double late){return max(0.,late-.16*beat);}
    void choose(Vessel& v,int id,int until,const Ocean& sea){
        double best=judge(v,id,v.plan,sea);if(best<15)return;
        best=best*.7-3;
        Plan pick;bool found=false;
        const int from=v.fresh?1:open;const Mark m0=v.fresh?Mark{}:v.plan[from-1];
        const V d0=v.fresh?V{}:m0.off-v.plan[from-2].off;
        const double l0=v.fresh?0:m0.late-v.plan[from-2].late;
        const int stop=int(ceil((now+until*fine)/beat)-v.first)+1;
        auto weigh=[&](const Plan& q,V side,bool waits){
            double c=judge(v,id,q,sea,best);
            if(c<best){best=c;pick=q;v.side=side;v.waits=waits;found=true;}
        };
        for(int a=0;a<12;a++)for(double reach:{7.,12.,18.,25.,33.}){
            V m=unit(a*M_PI/6),aim=m*reach;Plan q=v.plan;
            double ramp=max(4.,(aim-m0.off).len()/(pace*beat)*1.5),back=max(7.,reach/(pace*.6*beat)*1.5);
            for(int i=from;i<marks;i++){
                double n=i-from+1,u=v.fresh?1:smooth(0,ramp,n),w=smooth(0,back,i-stop);
                // Run out the way she already has on, then swing over.
                V carried=m0.off+d0*(2.5*(1-exp(-n/2.5)));
                q[i].off=(carried+(aim-carried)*u)*(1-w);q[i].late=regain(q[i-1].late);
            }
            if(v.fresh)q[0]=q[1];
            weigh(q,m,false);
        }
        for(double slack:{1.,.6})for(int hold:{0,1})for(int more:{0,6}){
            Plan q=v.plan;double slip=l0;
            for(int i=from;i<marks;i++){
                double n=i-from+1,w=hold?0:smooth(0,14,n);
                q[i].off=(m0.off+d0*(2.5*(1-exp(-n/2.5))))*(1-w);
                double want=i<stop+more?slack*beat:-.16*beat;
                slip+=clamp(want-slip,-.11,.11);q[i].late=max(0.,q[i-1].late+slip);
                if(q[i].late<=0)slip=0;
            }
            if(v.fresh)q[0]=q[1];
            weigh(q,v.side,true);
        }
        if(found)v.plan=pick;
    }
    // Trim the plan as the flagship's own course unfolds.
    void trim(Vessel& v,int id,const Ocean& sea){
        auto& p=v.plan;
        for(int i=open;i<marks;i++){
            int c=reached(v,p,i),f=clamp(int(lround(((v.first+i)*beat-now)/fine)),0,look-1);
            V o=p[i].off;
            if(!v.waits){
                double most=0;
                for(auto one:about)for(int m=-2;m<=2;m++){
                    const auto& flag=*one;int a=clamp(f+m,0,look-1);Hull me=v.way[clamp(c+m,0,look-1)];me.at=me.at+o;
                    if(rel(me.at,flag[a].at).len()>me.half+flag[a].half+room)continue;
                    double s=0;
                    for(int k=0;k<10&&s<8;k++){
                        double g=hullGap(flag[a],me);if(g>=room-.05)break;
                        double d=max(.8,.8*(room-g));s+=d;me.at=me.at+v.side*d;
                    }
                    most=max(most,s);
                }
                o=o+v.side*(most*.3);
            }
            if(o.dot(o)>.04){
                Hull me=v.way[c];me.at=me.at+o;
                double lack=min(v.shore[c],15.+me.half)-sea.distance(me.at);
                if(lack>0){
                    V g{sea.distance(me.at+V{1.5,0})-sea.distance(me.at-V{1.5,0}),sea.distance(me.at+V{0,1.5})-sea.distance(me.at-V{0,1.5})};
                    double l=g.len();if(l>1e-4)o=o+g*(lack*.4/l);
                }
                for(const auto& b:moored)if(b.id!=id){V n;double d=crowded(v,b,i,c,me,&n);if(d>0)o=o+n*(d*.3);}
            }
            p[i].off=o;
        }
        for(int i=open;i<marks;i++){
            V next=p[min(i+1,marks-1)].off;
            p[i].off=(p[i].off*.6+(p[i-1].off+next)*.2)*.992;
        }
        // A pace and a turn that a hull under sail can hold.
        for(int i=marks-1;i>open;i--){V d=p[i-1].off-p[i].off;double l=d.len();if(l>pace*beat)p[i-1].off=p[i].off+d*(pace*beat/l);}
        for(int i=open;i<marks;i++){
            V was=p[i-1].off-p[i-2].off,d=p[i].off-p[i-1].off,turn=d-was;
            double l=turn.len();if(l>yaw*beat*beat)d=was+turn*(yaw*beat*beat/l);
            l=d.len();if(l>pace*beat)d=d*(pace*beat/l);
            p[i].off=p[i-1].off+d;
        }
    }
    // The flagship shoulders the small craft of a harbour out of her way and holds
    // on; only the shore and what is built on it stop her. Whoever is pressed is set
    // aside along the line of contact and swung by it, sets aside in turn whoever lies
    // behind her, and slips along the shore when that is as far as she can go. What a
    // vessel under way is set off goes into her plan, which brings her back to her
    // course; one at anchor drifts home once the flagship is well clear.
    static constexpr double touch=.5,soft=1.4;     // clear water that is always kept, and where the pressing begins
    struct Body{Hull hull;int at;double floor[3];V was;double yaw=0;bool pressed=false,adrift=false;};
    static V foot(const Hull& h,int k){return h.at+h.axis*((k-1)*(h.half-h.beam));}
    // Set her off by d, taken at arm p: a push on the bow swings her more than it moves her.
    static void set(Body& b,V d,V arm,double share=1){
        const double r=clamp((arm.x*d.y-arm.y*d.x)/(b.hull.half*b.hull.half)*share,-.05,.05);
        b.hull.at=b.hull.at+d;b.hull.axis=turned(b.hull.axis,r);b.yaw+=r;b.pressed=true;
    }
    // Where on b's keel, from her middle, the hull a bears.
    static V arm(const Hull& a,const Hull& b){
        const V r=rel(a.at,b.at);const double A=a.half-a.beam,B=b.half-b.beam;double best=1e18,at=0;
        auto take=[&](double u,V p){const V q=b.axis*u-p;if(const double l=q.dot(q);l<best)best=l,at=u;};
        for(int k=-1;k<=1;k++){const V p=r+a.axis*(k*A);take(clamp(p.dot(b.axis),-B,B),p);}
        for(int k=-1;k<=1;k+=2){const V q=b.axis*(k*B)-r;take(k*B,r+a.axis*clamp(q.dot(a.axis),-A,A));}
        return b.axis*at;
    }
    static V apart(const Hull& a,const Hull& b,V n){
        if(n.dot(n)>.5)return n;
        const V side{-b.axis.y,b.axis.x};return side*(rel(b.at,a.at).dot(side)<0?-1:1);    // keel over keel: out by the beam
    }
    void shoulder(Pilot& nav,double dt){
        if(dt<=0)return;
        const Ocean& sea=nav.sea;const Hull flag{nav.pos,unit(nav.course),flagHalf,flagBeam};
        vector<Body> near;double weight=0;
        for(size_t i=0;i<moored.size();i++){
            auto& b=moored[i];const bool off=b.id?false:shoves.count(b.key)>0;
            if(b.id&&fleet[b.id].seen<now-1)continue;
            Body q{b.id?hull(b.id,now):b.hull,int(i)};
            if(!off&&rel(q.hull.at,flag.at).len()>80)continue;
            Hull home=b.home;if(b.id){home=q.hull;double s;scheduled(fleet[b.id].line,now-late(b.id,now),home.at,home.axis,s);}
            for(int k=0;k<3;k++)q.floor[k]=min(sea.distance(foot(home,k)),q.hull.beam+1.);
            q.was=q.hull.at;near.push_back(q);
        }
        // Left to herself: she carries on a little, then finds her way back.
        for(auto& q:near)if(auto& b=moored[q.at];!b.id)if(auto i=shoves.find(b.key);i!=shoves.end()){
            auto& s=i->second;const double free=smooth(8,26,hullGap(flag,q.hull));
            q.adrift=true;s.way=s.way*exp(-dt/1.2);
            const double l=s.off.len(),go=min(l,min(1.3,.12*l+.05)*free*dt);
            q.hull.at=q.hull.at+s.way*dt;if(l>1e-6)q.hull.at=q.hull.at-s.off*(go/l);
            const double back=clamp(-s.turn,-.07*free*dt,.07*free*dt);q.hull.axis=turned(q.hull.axis,back);q.yaw+=back;
        }
        const int all=int(near.size());V slip;
        for(int pass=0;pass<14;pass++){
            bool still=true;
            auto bear=[&](const Hull& a,Body& b,bool own){
                if(rel(b.hull.at,a.at).len()>a.half+b.hull.half+soft)return;
                V n;const double g=hullGap(a,b.hull,&n);if(g>=soft)return;
                n=apart(a,b.hull,n);if(own)weight=max(weight,min(1.,b.hull.half*b.hull.beam/30));
                double d=max(0.,touch-g);if(!pass)d=max(d,(soft-g)*(1-exp(-dt*1.5)));if(d<1e-4)return;
                still=false;
                const V at=arm(a,b.hull);set(b,n*d,at);
                // Right ahead she would be carried along on the stem: she sheers off to the side she lies on.
                if(const double ahead=n.dot(a.axis);ahead>.5&&!pass){const V port{-a.axis.y,a.axis.x},t{-n.y,n.x};
                    b.hull.at=b.hull.at+t*((t.dot(port)<0?-1:1)*(rel(b.hull.at,a.at).dot(port)<0?-1:1)*(ahead-.5)*8*dt);}
            };
            for(auto& b:near)bear(flag,b,true);
            for(size_t h=1;h<hosts.size();h++)for(auto& b:near)bear(hosts[h][0],b,false);
            for(int i=0;i<all;i++)for(int j=i+1;j<all;j++){
                auto &a=near[i],&b=near[j];if(!a.pressed&&!b.pressed&&!a.adrift&&!b.adrift)continue;
                if(rel(b.hull.at,a.hull.at).len()>a.hull.half+b.hull.half+1)continue;
                const auto &p=moored[a.at],&q=moored[b.at];V n;const double g=hullGap(a.hull,b.hull,&n);
                const double room=p.id||q.id?.3:min(.3,hullGap(p.home,q.home));if(g>=room-1e-3)continue;   // alongside each other from the first: as close as they were
                n=apart(a.hull,b.hull,n);still=false;const double d=room-g,part=a.pressed==b.pressed?.5:a.pressed?.85:.15;
                const V x=arm(b.hull,a.hull),y=arm(a.hull,b.hull);set(a,n*(-d*(1-part)),x);set(b,n*(d*part),y);
            }
            for(auto& b:near)if(b.pressed||b.adrift)for(int k=0;k<3;k++){
                const V q=foot(b.hull,k);const double lack=b.floor[k]-sea.distance(q);if(lack<=1e-3)continue;
                V g{sea.distance(q+V{1.5,0})-sea.distance(q-V{1.5,0}),sea.distance(q+V{0,1.5})-sea.distance(q-V{0,1.5})};
                const double l=g.len();if(l<1e-4)continue;
                g=g*(1/l);still=false;set(b,g*min(lack,1.5),q-b.hull.at);
            }
            // Held fast between the flagship and the shore, she squeezes out along the ship's side.
            if(pass>=4)for(auto& b:near){
                V n;const double g=hullGap(flag,b.hull,&n);if(g>=touch-.05)continue;n=apart(flag,b.hull,n);
                V t{-n.y,n.x};const V r=rel(b.hull.at,flag.at);double side=r.dot(t);
                const double p=sea.distance(b.hull.at+t*6),m=sea.distance(b.hull.at-t*6);if(abs(side)<2)side=p-m;if(side<0)t=t*-1;
                still=false;b.hull.at=b.hull.at+t*(dt*6);              // only as far as it takes: too slow, and a ship coming on at speed runs in under her
            }
            if(still)break;
        }
        // Found lying under the ship (a voyage taken up, a harbour come into sight): out she goes, but not in one leap.
        const double most=2.2*nav.speed*nav.haste*dt+8*dt;
        for(auto& b:near){const V d=rel(b.hull.at,b.was);if(const double l=d.len();l>most)b.hull.at=b.was+d*(most/l);}
        // No room at all: the ship gives what is left, never by losing her way.
        if(!nav.riding()&&!nav.berthed)for(auto& b:near){
            V n;const double g=hullGap({nav.pos,flag.axis,flagHalf,flagBeam},b.hull,&n);if(g>=touch-.05)continue;
            n=apart(flag,b.hull,n);const double by=min(touch-g,8*dt),along=n.dot(flag.axis);     // straight off her, or back the way the ship came
            for(const V& way:{n,flag.axis*(along<0?-1:1)}){const V to=nav.pos-way*by;if(sea.distance(to)>=min(keel,sea.distance(nav.pos))){nav.pos=to;break;}}
        }
        for(auto& q:near){
            auto& b=moored[q.at];const V d=rel(q.hull.at,q.was),port{-q.hull.axis.y,q.hull.axis.x};
            auto roll=[&](double& heel,double& tip,double jolt){tip+=(-5.3*heel-.75*tip)*dt+jolt;tip=clamp(tip,-.35,.35);heel=clamp(heel+tip*dt,-.16,.16);};
            if(b.id){
                auto& v=fleet[b.id];
                if(q.pressed){for(auto& m:v.plan)m.off=m.off+d;v.turn=remainder(v.turn+q.yaw,2*M_PI);v.away=true;v.fresh=false;}
                else v.turn*=exp(-dt/2.5);
                roll(v.heel,v.tip,.05*d.dot(port));
                continue;
            }
            auto i=shoves.find(b.key);if(i==shoves.end()){if(!q.pressed)continue;i=shoves.emplace(b.key,Shove{}).first;}
            auto& s=i->second;const V was=s.way;s.off=s.off+d;s.turn=remainder(s.turn+q.yaw,2*M_PI);
            if(q.pressed){V w=d*(1/dt);const double l=w.len();if(l>5)w=w*(5/l);s.way=s.way+(w-s.way)*(1-exp(-dt/.15));}
            roll(s.heel,s.tip,.055*(s.way-was).dot(port));
            if(s.off.len()<.02&&abs(s.turn)<.004&&abs(s.heel)+abs(s.tip)<.002&&!q.pressed){shoves.erase(i);b.hull=b.home;continue;}
            b.hull=q.hull;
        }
        const double want=nav.riding()||nav.berthed?1:1-.35*weight;ease+=(want-ease)*(1-exp(-dt/(want<ease?.45:1.1)));
    }
    // Her next second and a half is laid down and never replanned, which is too late
    // for a ship that shoots in ahead of her and sticks fast. Then she simply loses
    // her way, waits, and the plan takes her round. Lateness is added to the marks
    // she is on and all that follow, so she eases to a stop on her own track.
    void check(Vessel& v,int id,double t,double dt){
        const Hull me=hull(id,t),next=hull(id,t+.5);bool stop=false;
        for(const auto& h:hosts){
            if(rel(h[0].at,me.at).len()>h[0].half+me.half+12)continue;
            const double g=hullGap(h[4],next);stop|=g<1.5&&g<hullGap(h[0],me)-.01;
        }
        v.brake=clamp(v.brake+clamp((stop?1:0)-v.brake,-dt/.8,dt/.25),0.,1.);
        if(v.brake>0)for(int i=past-1;i<marks;i++)v.plan[i].late+=v.brake*dt;
    }
    // Once a frame, for the vessels of the harbours in sight.
    void update(double t,const Pilot& nav,const vector<int>& ids,const vector<Guest>& guests={}){
        const Ocean& sea=nav.sea;
        bool jumped=t<now||t>now+3.||rel(nav.pos,stood).len()>90.;
        if(recalled&&abs(t-now)<10)jumped=false;recalled=false;
        if(jumped)shoves.clear();
        const double dt=jumped?0:max(0.,t-now);now=t;stood=nav.pos;
        for(auto& v:fleet)if(v.seen<t-3.&&v.way.capacity())vector<Hull>().swap(v.way),vector<double>().swap(v.shore);
        if(ids.empty())return;
        foresee(nav,guests);
        long base=long(floor(t/beat))-past;
        for(int id:ids){
            auto& v=fleet[id];
            if(jumped||v.seen<t-3.){v.plan={};v.first=base;v.away=v.waits=false;v.fresh=true;v.review=v.brake=v.turn=v.heel=v.tip=0;}
            v.seen=t;if(v.way.empty())v.way.resize(look),v.shore.resize(look);
            for(;v.first<base;v.first++){
                for(int i=0;i+1<marks;i++)v.plan[i]=v.plan[i+1];
                v.plan[marks-1].off=v.plan[marks-2].off*.9;v.plan[marks-1].late=regain(v.plan[marks-2].late);
            }
            // A whole round late is on time again.
            if(double round=1/v.line.rate;v.plan[0].late>round)for(auto& m:v.plan)m.late-=round;
            Mark r;double from=t-blend(v,t,r).late;
            for(int m=0;m<look;m++){
                V at,dir;double s;scheduled(v.line,from+m*fine,at,dir,s);
                v.way[m]={at,dir,v.line.half,v.line.beam};
            }
        }
        for(int id:ids){
            auto& v=fleet[id];
            check(v,id,t,dt);
            int until=-1;
            about.clear();
            for(size_t h=0;h<hosts.size();h++){
                const auto& flag=hosts[h];double least=1e18;
                for(int m=0;m<look;){
                    const double far=rel(flag[m].at,v.way[m].at).len()-(flag[m].half+v.line.half+room);least=min(least,far);
                    if(far<0&&hullGap(flag[m],v.way[m])<room)until=max(until,m);
                    m+=haste[h]>0?max(1,int(far/haste[h])):1;             // far apart there is no need to look at every step
                }
                if(!h||least<120)about.push_back(&flag);
            }
            v.away=false;for(auto& o:v.plan)v.away|=o.off.dot(o.off)>.01||o.late>.01;
            if(until<0&&!v.away){v.fresh=v.waits=false;continue;}
            for(int m=0;m<look;m++)v.shore[m]=sea.distance(v.way[m].at);
            if(t>=v.review||v.fresh){v.review=t+.5;choose(v,id,until<0?0:until,sea);}
            v.fresh=false;
            trim(v,id,sea);
            if(until<0){
                bool still=true;for(int i=past;i<marks;i++)still&=v.plan[i].off.dot(v.plan[i].off)<.01;
                if(still)for(int i=open;i<marks;i++)v.plan[i].off={};
            }
        }
    }
};
}
