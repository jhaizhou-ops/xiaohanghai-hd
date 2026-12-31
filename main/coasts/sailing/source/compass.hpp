// Camera motion is integrated in display seconds, never fast-forwarded.
// Compass hold freezes both bearing and lens. The helm remains independent.
// 两种视角（作者 2026-12-24）：跟随，镜头挂在船后，船头总往画面里去，手指拖开了过一会儿自己回来；自由，手指放在哪边就是哪边。航行、海战同一个开关。
struct FollowCamera {
    double velocity=0, width=.33, lensSpeed=0, hold=0, target=0, previous=0;
    bool fixed=false;                                       // 开场、自家港这些排好的镜头，谁也不许动
    static inline bool roam=false;                          // 自由视角，见 app/options.h 的 OPTION_VIEW_FREE
    // 推拉远近：0 是平常那个距离，也是最近；1 最远，两倍半多，船队和附近的岸都在画面里。航行、海战同一个数，乘在各自排好的镜头上，所以船在画面上的位置不变，只是退远。见 app/options.h 的 OPTION_VIEW_FAR
    static constexpr double Far=2.7;
    static inline double reach=0,drawn=0;                   // 手推到哪儿；镜头跟到哪儿
    static void pull(double by){reach=clamp(reach+by,0.,1.);}
    static bool settled(){return abs(reach-drawn)<.002;}
    static float reached(double dt,float share=1){drawn+=(reach-drawn)*(1-exp(-dt/.11));return float(pow(Far,drawn*share));}      // share：排好的镜头里不推，0
    double aloft=0;                                         // 镜头升到几成高（loft.inc）：高处只慢慢跟着大方向转，不跟着船头一弯一弯地转
    double aside=0;                                         // 身后跟着僚舰时，镜头从正后方让开多少：一字长蛇正好夹在镜头和旗舰中间，会挡住旗舰
    bool gazing=false;                                      // 正转过去看一处名胜：船停着也照走着的快慢转，不然转半圈要十五秒
    double peek=0,sweep=0;                                  // 还要往别处看几秒；船转得多快
    bool still()const{return fixed||roam;}
    bool hand=false;bool byHand()const{return still()||(hand&&peek>0);}      // 眼下看的方向是玩家自己定的
    // 自己转去看别的：从船后那个位置偏开 lean，最快每秒 slow，看完照样慢慢回。只由 Pilot::look 叫，许不许看、看多偏的规矩都在那儿
    double lean=0,slow=0,soft=0;
    void nudge(double off,double most,double secs){lean=off;slow=most;peek=max(peek,secs);soft=secs+4;hand=false;}
    void touch(double view){target=view;velocity=0;lean=soft=0;peek=2.2;hand=true;}      // 手指拖的
    // 跟紧：三倍、最快档自己打舵时，镜头和船头一起转，差不出几度（内测 某位玩家：高倍速容易转过头，看着还没转够，船头早过去了）。船头转多快就跟多快，差的那点按 Track 补，补得最多 Mend 这么快：
    // 接手时镜头本来就落着一大截的，慢慢追上，不甩；上手 Catch 秒里接过来。船头稳住，或者松手过了 Long 秒（船自己贴着岸弯来弯去，不跟着晃），Calm 秒里放回原来的跟法
    static constexpr double Track=9,Mend=40*rad,Calm=.6,Long=2.5,Catch=.15;double tight=0,owed=0;Steady::Hand steered;double idle=9;
    void grip(bool allowed,double palm,double rate,double dt){idle=palm;if(!allowed)tight=0;else if(palm<.06)tight=min(1.,tight+dt/Catch);else if(palm>Long||(rate<rad*1.5&&abs(owed)<rad))tight=max(0.,tight-dt/Calm);}      // palm：手离开舵几秒；owed：镜头上一张还差多少
    int aiming=-1;
    // 出港：船头还在绕，要去哪儿已经定了。镜头直接从近的那边转过去，不追着船头绕远路：追着绕，起锚掉头加上头一个岬角同一个方向一起甩，八秒转三百多度（内测 某位玩家：哈瓦那去牙买加，天旋地转）。NAN 是平常，跟船头
    double heading=NAN;bool gentle=false;                  // gentle：刚出港的十来秒，镜头从看着城转到船后，常要转大半圈：每秒最多 Ease 度，慢慢绕过去
    static constexpr double Ease=26*rad;
    void reset(double heading){
        *this=FollowCamera{};
        target=previous=heading;
    }
    void lock(double current){
        fixed=!fixed;velocity=lensSpeed=0;target=current;aiming=-1;hold=0;
    }
    void update(double dt,double& view,double course,double order,bool autoPilot,
                bool stopped,double dockDistance,int planned,double phi,bool departing,double shoreDistance){
        if(dt<=0)return;
        const double spin=delta(course,previous)/dt;double yawRate=abs(spin);
        sweep+=(clamp(delta(course,previous)/dt,-1.2,1.2)-sweep)*(1-exp(-dt*6.));
        previous=course;const bool lead=!std::isnan(heading);if(lead)sweep=0;
        if(still())return;
        peek=max(0.,peek-dt);soft=max(0.,soft-dt);if(peek<=0)lean=0;const bool leaning=soft>0&&peek>0&&!hand;
        const bool harbour=planned>=0&&(stopped||(autoPilot&&dockDistance<150.));      // 靠着港、快到港：看着城
        if(!harbour){planned=-1;aiming=-1;if((peek<=0&&!stopped)||leaning)target=view+delta((lead?heading:course)+M_PI/2+aside+lean,view);}
        if(!autoPilot && !stopped && abs(delta(order,course))>rad*12.)planned=-1;
        if(planned>=0){
            if(planned!=aiming){
                aiming=planned;
                target=view+delta(phi,view);
            }
        }else if(aiming>=0){
            aiming=-1;
            target=view+.48*velocity;
        }
        double err=target-view;
        bool turning=abs(err)>rad*6. || abs(velocity)>rad*3. ||
                     yawRate>rad*6. || abs(delta(order,course))>rad*19.;
        hold=turning?2.4:max(0.,hold-dt);
        steered.step(steadyView&&!autoPilot&&!stopped&&!harbour&&peek<=0,idle,err,velocity,25*rad);
        double port=1.-smooth(54.,234.,dockDistance);
        // Open the lens over several chart cells. Keep the same bearing,
        // turn limits and close-berth framing, including under time scaling.
        double ocean=.39*smooth(268.,1040.,shoreDistance)*smooth(175.,625.,dockDistance);
        const bool chase=!harbour&&!stopped;
        double wide=chase?.30+ocean:(stopped&&!turning)?.30:max(.10+ocean+port*(departing?.52:.28),.99*smooth(.0,2.,hold));
        // Two critically damped controls, with bounded horizontal acceleration.
        // Lens is based on the manoeuvre, never on instantaneous broadside area.
        int steps=max(1,int(ceil(dt*120.)));
        double h=dt/steps;
        for(int j=0;j<steps;j++){
            double k=(wide>width?2.4:1.38);
            lensSpeed+=h*(k*k*(wide-width)-2.*k*lensSpeed);
            lensSpeed=clamp(lensSpeed,-.20,.33);
            width=clamp(width+lensSpeed*h,0.,1.);
            err=target-view;
            double maxV=(4.+8.*smooth(.38,.94,width))*rad;
            double requested=clamp(err*1.27,-maxV,maxV),push=rad*11.;
            if(chase||gazing){const double low=1-smooth(.15,.55,aloft);requested=(peek>0?0.:sweep)*low+clamp(err*(1.1+1.3*low),-rad*(24+16*low),rad*(24+16*low));push=rad*(45+65*low);}      // 船转多快镜头就转多快，落下的慢慢补
            if(gentle&&chase&&!hand)requested=clamp(err*1.3,-Ease,Ease),push=rad*40;
            if(soft>0&&!hand&&!harbour)requested=sweep*(1-smooth(.15,.55,aloft))+clamp(err*1.1,-slow,slow),push=rad*30;
            const bool calm=steadyView&&(chase||gazing)&&!(hand&&peek>0);if(calm)requested=Steady::pace(err),push=Steady::Push;      // 少晃，见 steady.hpp
            double surge=calm&&steered.on?Steady::haul(err,velocity,sweep)*h:clamp(requested-velocity,-push*h,push*h);
            if(chase&&tight>0&&peek<=0&&!steadyView)surge+=tight*(2*Track*h*(spin+clamp(.5*Track*err,-Mend,Mend)-velocity)-surge);
            velocity+=surge;
            view+=velocity*h;
            if(abs(err)<rad*.025&&abs(velocity)<rad*.055){
                view=target;velocity=0;
            }
        }
        owed=target-view;
    }
};
