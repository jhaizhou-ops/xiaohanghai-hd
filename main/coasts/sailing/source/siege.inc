    // ---------- 敌对港口开炮 ----------
    // The town says which hostile harbour lies nearest and how it is armed; the
    // voyage sees when she comes under its guns; the battle stands it on its shore.
    struct Siege104 {int port=-1,arms=0,nerve=0;bool armed=true,on=false,raid=false;} siege104of;
    int fortMet=-1,fortArms=0,fortNerve=0;bool raidMet=false;            // in the battle's own sea
    // In the original a harbour opens fire at two thirds of the battle's field.
    // 128 of its units, and 200 to come clear; in the chart's.
    double sight104()const{return 128*grid104()*.699;}
    double away104()const{return 200*grid104()*.699;}
    double reach104()const{const int k=siege104of.port;return k<0||k>96||!batteries104[k].stands?1e9:passage::rel(batteries104[k].at,nav.pos).len();}
    bool under104(){                                  // once driven off she has to stand out before it starts again
        const double d=reach104();if(d>away104())siege104of.armed=true;
        if(struckAt104>=0&&struckAt104<97&&passage::rel(batteries104[struckAt104].at,nav.pos).len()>away104())struckAt104=-1;
        return siege104of.armed&&d<sight104();
    }
    simd_float2 toward104(passage::V q)const{const auto e=passage::seaEye(q,nav.view);return {float(e.x),float(e.y)};}
    // 出来守港的船队摆在哪：离炮台不远的外侧，水够深，整列离我们每条船都有段距离；船头顺着岸，后头排得下
    bool guard120(simd_float2 &at,double &toward){
        if(siege104of.port<0||siege104of.port>96)return false;using namespace passage;const auto &b=batteries104[siege104of.port];const V fort=rel(b.at,nav.pos);const double out=b.out.angle();double best=1e9;
        vector<V> ours{{0,0}};for(int j=0;j<mine97();j++)ours.push_back(rel(chart97(escorts[j].at),nav.pos));
        for(int a=-9;a<=9;a++)for(double r:{60.,85.,110.,140.,175.}){
            const V d=fort+passage::unit(out+a*10*rad)*(r*sea97);if(nav.sea.distance(nav.pos+d,true)<keel+14||d.len()/sea97<100)continue;
            for(int s=-1;s<=1;s+=2){
                const double c=out+a*10*rad+s*M_PI_2;double bad=2*abs(a)+.3*r;
                for(int k=0;k<200;k+=50){const V q=d-passage::unit(c)*(k*sea97);const double deep=nav.sea.distance(nav.pos+q,true);if(deep<keel+14)bad+=8*(keel+14-deep);for(auto &o:ours)if(const double gap=(q-o).len()/sea97;gap<130)bad+=130-gap;}
                if(bad<best){best=bad;const auto o=seaEye(d*(1/sea97),nav.view);at={float(o.x),float(o.y)};toward=c;}
            }
        }
        if(getenv("STREAM_LOG"))fprintf(stderr,"GUARD120 %.0f\n",best);
        return best<1e8;
    }
    void siege104(){                                  // as the battle begins
        auto &g=*fight;if(fortMet<0||fortMet>96)return;
        g.open104(theirs97?fleet97()-1:1,fortArms,fortArms,fortNerve);g.shore104.raid=raidMet;
    }
    void stand104(float dt){
        if(fortMet<0||fortMet>96)return;auto &g=*fight;auto &b=batteries104[fortMet];static simd_float2 was;
        const auto at=track+toward104(passage::rel(b.at,nav.pos))/sea97;
        auto drift=dt>0&&fleetFrame>1?(at-was)/dt:groundVelocity*0-current;if(simd_length(drift)>9)drift=-current;was=at;drift/=hurry112;
        g.shore104.along=simd_normalize(toward104({b.out.y,-b.out.x}));g.shore104.inland=simd_normalize(toward104(b.out*-1.));
        g.b[g.shore104.seat]={at,drift,atan2f(-g.shore104.inland.y,-g.shore104.inland.x),1.25f};
    }
    // The dispatch shows the moment that has most of the battery in it.
    bool frameFort104(){
        auto &g=*fight;if(!g.shore104.on||!g.pose||g.clock<g.pose)return false;g.pose=0;const float wide=p.width/p.height;
        float x0=1,x1=0,y0=1,y1=0;int seen=0,all=0;
        auto see=[&](Duel::P q,bool fort){
            auto xz=p.focus+(simd_float2{q.x,q.z}-track)*p.scale;const float y=q.y*p.scale-p.eye;all+=fort;if(xz.y<10)return;
            const auto at=onGlass(xz,y);const float u=at.x,v=at.y;if(u<.02f||u>.98f||v<0||v>.98f)return;
            x0=min(x0,u);x1=max(x1,u);y0=min(y0,v);y1=max(y1,v);seen+=fort;
        };
        for(float x:{-19.f,0.f,19.f})for(float z:{-13.f,13.f})for(float y:{0.f,17.f})see(g.stone104({x,y,z}),true);
        if(seen<all)return false;
        const float near=x1-x0,score=near*(g.result==1?.8f:1.f)+.02f*g.clock/60;if(score<=framedBest)return false;
        for(float x:{-14.f,0.f,14.f})see(g.place51(0,Duel::P{x,x?9.f:17.f,0}),false);framedBest=score;
        const float shape=972.f/336.f/wide;float w=clamp((x1-x0)*1.16f,.5f,1.f),h=w/shape;if(h>1)h=1,w=shape;
        framedAt={clamp(.5f*(x0+x1)-.5f*w,0.f,1-w),clamp(.5f*(y0+y1)-.5f*h,0.f,1-h),w,h};return true;
    }
