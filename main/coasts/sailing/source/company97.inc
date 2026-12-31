    // Who sails with us, and whom we meet. The company keeps station on the
    // flagship. Strangers keep a course of their own over the same chart; come
    // close under your own helm and the two fleets fight right there.
    // Everybody in sight is a full ship of the fleet renderer. Nobody appears or
    // vanishes in the picture: they come and go outside the lens, or far out in
    // the haze, where shipHaze45 has already taken them.
    static constexpr float sea97=.699f;               // chart units to one of ours
    vector<unsigned> wanted97;                        // codes of the ships that belong to us
    uint64_t style97=0;                               // who usually sails with this flagship
    unsigned roll97[crowd97-1]{};                       // code in each seat
    struct Entry97{simd_float2 at;float yaw,way,set[3]{-1,-1,1};} entry97[trail97]{};
    double foeCourse97=0,lull97=26,open97=0;
    bool hunt97=false,spared97=false,engaged97=false,roving97=getenv("ROVERS")!=nullptr;
    static inline const bool ashore114=getenv("TEST_ASHORE")!=nullptr;       // 只在测试里：贴着岸也叫得来一队，见 qa/岸/遇敌.py
    int summon97=0;                                   // tests and films only: 1 brings a fleet, 2 chases it too
    unsigned dice97=20470927;
    float rate97=1,range97=1e6f,closest97=1e6f,lens97=0;
    simd_float2 ground97{};
    float chance97(){dice97=dice97*1664525u+1013904223u;return float(dice97>>8)/16777216.f;}
    static vector<unsigned> codes97(const char* s){
        vector<unsigned> v;
        while(s&&*s&&v.size()<5){char* t;long n=strtol(s,&t,10);if(t==s||n<0||n>33)throw runtime_error("ship codes run from 0 to 33");v.push_back(unsigned(n));s=*t==','?t+1:t;}
        return v;
    }
    passage::V chart97(simd_float2 at)const{
        auto d=(at-track)*sea97;return nav.pos+passage::seaEye({d.x,d.y},nav.view);
    }
    #include "moored.inc"
    #include "aground.inc"
    #include "cityhit.inc"
    simd_float2 eye97(double chartAngle)const{
        auto u=passage::seaEye(passage::unit(chartAngle),nav.view);return {float(u.x),float(u.y)};
    }
    // Every hull keeps off the land: the nearer, the more she gives way.
    simd_float2 offing97(simd_float2 at,simd_float2 go)const{
        float pace=simd_length(go);
        if(nav.lastGap>1200||pace<.05f)return go;
        auto ahead=at+go*(9.f/max(3.f,pace)*pace*.5f);
        auto here=chart97(ahead);double room=nav.sea.distance(here,true);
        constexpr double wide=78;
        if(room>wide)return go;
        double x=nav.sea.distance(here+passage::V{9,0},true)-nav.sea.distance(here+passage::V{-9,0},true),
               y=nav.sea.distance(here+passage::V{0,9},true)-nav.sea.distance(here+passage::V{0,-9},true);
        auto out=passage::seaEye({x,y},nav.view);simd_float2 n={float(out.x),float(out.y)};
        float l=simd_length(n);if(l<1e-4f)return go;n/=l;
        float press=float(1-passage::smooth(passage::keel+6,wide,room)),in=min(0.f,simd_dot(go,n));
        go+=n*(press*(.7f*pace-1.3f*in));
        return go*(pace/max(.1f,simd_length(go)));
    }
    // Outside the lens, with her masts and her wake.
    // What the last fight left on each of us, and how it is put right. At sea
    // the pumps clear her; holes, spars and canvas wait for a harbour, where
    // the yard makes them good while she lies there.
    bool crewed98=false;uint64_t shelf98=0;              // another company is wanted; hulls kept ready
    dispatch_group_t yard98=dispatch_group_create();
    // Our own ships, present or lying off: seat k is the k-th mate.
    int fleet98()const{return crewed98?0:int(wanted97.size());}
    // Who is aboard the k-th of us, in company or lying off.
    Roster crew100(int k)const{
        const unsigned code=!k?Muster::catalogue[caravel]:k<=mine97()?roll97[k-1]:wanted97[k-1],h=Chart::slot[code];
        Roster c;auto &b=books[k][h];
        if(k<=mine97()&&b.hull==int(h))c=b.crew;
        else c=Muster::assign(standardCrew[code],standardCrew[code].required,1);
        if(k<int(hold103.size()))c.required=hold103[k].need,c.capacity=hold103[k].cap;
        if(int men=wounds98[k].men)c.current=min(men,c.capacity);
        return c;
    }
    int joined102=0;                                  // out of the prizes
    long long extra=0,paid=0;int saved[5]={},towed=0;                // what the treasures aboard added, and whom they spared
    int fallen100=0;                                  // of ours, in the last fight
    void wear98(float dt){
        uint64_t used=shelf98;
        for(int k=0;k<crowd97;k++){
            auto &s=wounds98[k];const bool tug=k>trail97,here=tug?k<=trail97+tows104:k<=count;
            if(!here&&k>fleet98())s=Duel::Scars98{};       // a stranger long gone
            if(s.any){
                // The pumps gain on the water. Nothing else mends at sea.
                auto &w=s.wreck;const float dry=expf(-dt/9.f);
                w.sink*=dry;w.roll*=dry;w.pitch*=dry;w.load*=dry;for(auto &side:w.cell)for(auto &c:side)c.water*=dry;
            }
            const bool was=worn98[k];worn98[k]=s.any&&here&&(k<seats97||(tug&&!light104()));
            if(!here)continue;
            if(worn98[k]||was||(k&&worn98[0]))Sea::wear98(view97(k),k);
            if(worn98[k])used|=1ull<<view97(k).hull;
        }
        // Anything the fight's own thread has not made ready is made now.
        if(used){dispatch_group_wait(yard98,DISPATCH_TIME_FOREVER);scarYard98(used);}
        if(!shelf98)scarBerths98(used);
    }
    // None, two or four ships beside the flagship.
    int company97(int n){
        wanted97.clear();crewed98=true;
        for(int j=0;j<n;j++)wanted97.push_back(Muster::catalogue[style97>>(6*j)&63]);
        return n;
    }
    // 望见敌队：了望手喊话，玩家点「迎敌布阵」就在这个距离上停住列阵；不点照常走，可以绕开，真贴上了自动停住（交接/早发现.md）。
    // 开战放在 1700 年舰炮有效射程的外沿；打不打得着、中不中仍照原版的射程和命中。
    static constexpr float Open104=450;                    // 米
    float open104()const{return Open104/p.stow.z;}
    float grid104()const{return Duel::grid102(p.stow.z);}      // 原版一格合我们几个单位
    // 打散的残船：谁的、还看得见几条、多远；没有就是 0
    int fled104()const{return strangers97&&spared97&&foe104.broken?foes104():0;}
    string remnant104()const{return foe104.crest>=0&&foe104.crest/2<25?clans103[foe104.crest/2]:foe104.name;}
    // 撤走的往哪开：离我们远、又不冲着岸
    // 她甩没甩掉：开出 2.4 倍开战距离；追了半天，反倒远出一成二；往后每追满一天看一回，这一天没再近就算甩掉。按船走的天数，不按秒，三档倍速一样。
    // 不看在不在开战距离里头：碰上的时候多半已经在里头了，一样快的两支船队会一直拖到撞上岸（2026-12-30 量过，同一局三档结果不一样）
    bool away104of(float dt){
        if(asking104()){parley104-=dt;return false;}if(rushing104()||hush104)return false;auto &f=foe104;const float open=open104();if(!f.gap){f.gap=range97;static const char *const flee=getenv("FLEE104");if(flee){const auto d=(escorts[mine97()].at-track)*sea97;nav.manual();nav.sail=1;const double c=passage::seaEye({d.x,d.y},nav.view).angle()+M_PI;nav.order=c;for(int i=0;i<13;i++){const double b=c+(i+1)/2*(i%2?1:-1)*15*passage::rad;bool wet=true;for(double s=100;s<4000&&wet;s+=60)wet=nav.sea.distance(nav.pos+passage::unit(b)*s,true)>90;if(wet){nav.order=b;break;}}if(atof(flee)>0)f.legs=nav.urge*atof(flee);}}      // FLEE104：走查用，背着她、挑前头有水的那边跑；给了数，她的脚程就是我们的这么多倍
        f.spent+=dt*nav.haste*passage::Pilot::Tempo/90;
        const int day=int(f.spent+.5);bool gone=range97>2.4f*open;if(day!=f.day)gone|=range97>(day==1?1.12f:.97f)*f.gap,f.day=day,f.gap=range97;return gone;
    }
    double away104(simd_float2 at)const{
        const auto away=simd_normalize(at+simd_float2{.01f,0});float best=-9;double to=0;
        for(int h=0;h<24;h++){
            double c=h*15*passage::rad;auto go=eye97(c);float good=simd_dot(go,away)+1.4f*reach97(c);
            if(nav.sea.distance(chart97(track+at+go*150.f),true)<48)good-=3;
            if(good>best){best=good;to=c;}
        }
        return to;
    }
    double fledAt104=0;                                    // 残船上回挑方向是什么时候
    bool fledFar104()const{return range97>560;}            // 远得只剩天边一点：纸条和叉都撤，点着还答得上
    bool hostile104()const{return strangers97&&!spared97&&(foe104.sworn||foe104.id<0||foe104.kind==0);}
    bool rushed104=false;bool rushing104()const{return foe104.sworn&&nav.haste>nav.cruise()*1.2;}
    // 碰上以后逃不逃得掉（内测 某位玩家：好船没用，想跑跑不掉）。她照自己那支船队在原版里的脚程追（Foe104::legs），我们快就甩得掉，她快就追得上。原版没有这一段，碰上当场开战；先望见、再布阵是作者定的。
    // 快慢、几天都按航程的钟算，倍速调到哪一档，结果一样
    bool chased104()const{return foe104.sworn&&!foe104.accept&&!spared97;}
    float parley104=0;unsigned asked104=0;bool asking104()const{return parley104>0&&chased104()&&nav.deeds==asked104&&!engaged97;}      // 自动航行着碰上的，海停住等玩家一句话；动了舵、点了海面、过了八秒就接着走
    bool sighted104()const{return hostile104()&&!(joined97&~(1u<<31))&&!nav.berthed&&range97<1.9f*open104();}
    // 倍速遇事自己让一让，过了自己升回去：望见敌队、说好了要打、正追着谁，落到海战那个钟；岸上有古迹（glimpse97，由画面那边报）、难得一见的海豚和美人鱼，只落到 1 倍。有人说话不在里头：那时船本来就停着等人点（hold104），再把倍速打回平常，关掉话还得重新爬，白等（内测 某位玩家）
    bool glimpse97=false,twain104=false;                  // twain104：望见了名胜、画还没摊开，旁边又有一处等着，或者眼看要进港（play/landmark/wonder.inc）
    void heed97(){const auto &o=omen104;const bool rare=(o.state==0xe&&o.since<17)||(o.state==0xc&&o.since<15);      // 旁边有路过的船队也照样慢；敌对的走 wary，更慢
       
        nav.wary=hostile104();nav.abroad=strangers97>0||also104.size()||o.since<4;nav.glimpse=glimpse97||rare;nav.heed=opening97>=0||twain104||hunt97||o.hunt||foe104.accept||(foe104.sworn?range97<1.1f*open104():sighted104());nav.chased=chased104();}
    void accept104(){nav.manual();foe104.accept=true;if(foe104.id>=0&&!foe104.sworn)foe104.ask=true;}      // 原程序里还没翻脸的，先由它宣战
    string call104()const{                                 // 了望手的原话，只到「发现了谁」；后半句「进入战斗状态」等真要打
        static const char *const way[8]={"北","东北","东","东南","南","西南","西","西北"};const auto d=(escorts[mine97()].at-track)*sea97;const double a=passage::seaEye({d.x,d.y},nav.view).angle();   // 海图上 x 往东、y 往南
        string who=name102();if(auto at=who.rfind("·");at!=string::npos)who=who.substr(at+strlen("·"));string s=foe104.call.empty()?"在%s发现"+who+"的舰队！":foe104.call;size_t from=0;if(auto at=s.find("%s");at!=string::npos)s.replace(at,2,way[int(lround(a/(M_PI/4)))+2&7]),from=at;
        if(auto at=s.find(who,from);at!=string::npos)from=at;size_t end=s.size();for(const char *stop:{"！","。"})end=min(end,s.find(stop,from));return s.substr(0,end)+"！";      // 有的口吻先叫一声“啊！”，要说到名字才算完
    }
    // The order to engage a fleet in sight: give chase, or let her go again.
    const char* call97(){
        if(battle97Late())return "两边正在布阵，稍等片刻";
        if(nav.berthed||open97<=0)return "离港太近 · 驶到外海再迎战";
        if(spared97)return "";      // 撤走的那几条由纸条自己说（fled104），这里不留话：以前留的那句，船走光了还挂着
        hunt97=!hunt97;return hunt97?"全队追击 · 靠近即开战":"停止追击";
    }
    // 别家的船队（敌船、友军）两两分列在各自旗舰的后侧
    static simd_float2 berth97(int k){return k?simd_float2{k<3?-26.f:-66.f,(k&1?-1.f:1.f)*(k<3?38.f:35.f)}:simd_float2{};}
    void enter97(int j,bool stranger){
        auto &s=escorts[j];
        if(!stranger){if(auto h=rides97(j)){s.at=rideAt97(*h);s.yaw=s.signal=s.tangent=float(nav.view-h->yaw);s.headway=float(h->way/sea97);s.velocity=bearing(s.yaw)*s.headway;s.drift=0;}return;}
        if(!(joined97>>j&1))return;
        auto &e=entry97[j];auto last=track-p.move;
        s.at=last+e.at;s.yaw=s.signal=s.tangent=e.yaw;s.velocity=bearing(e.yaw)*e.way;s.headway=e.way;s.drift=0;
        s.watch.found[0]=e.set[0];s.watch.found[1]=e.set[1];s.sail=e.set[2];
        s.station=e.at;
    }
    // What a course is worth in this wind: close-hauled she hardly moves.
    float reach97(double c)const{return clamp(.72f+.42f*simd_dot(eye97(c),bearing(wind)),.35f,1.f);}
    bool astern97[trail97]{};                                 // 这条僚舰正排在领头的正后面
    simd_float2 trail104(int j,int k,const Escort &flag,const Escort &s){      // 跟着自家旗舰：第 k 条
        auto a=bearing(flag.yaw),b=berth97(k)/unit(p.hull);
        bool &file=astern97[j];file=nav.lastGap<1600&&nav.sea.distance(chart97(flag.at+a*b.x+across(a)*b.y),true)<passage::keel+(file?34:12);if(!file||!hunt97){float gap=simd_length(track-flag.at);for(int i=0;i<mine97();i++)gap=min(gap,simd_length(escorts[i].at-flag.at));file|=gap<(file?330.f:270.f)&&!foe104.sworn;}      // 从我们旁边过也收成一串，不然两翼的船要从我们队里穿
        if(file)b={-46.f*k/unit(p.hull),0};      // 水道窄，两边摆不开：排成一串跟着
        const bool lie=flag.headway<1.5f;auto go=a*clamp(flag.headway,lie?0.f:3.f,12.f)+(flag.at+a*b.x+across(a)*b.y-s.at)*.16f;
        const float fore=clamp(simd_dot(go,a),lie?0.f:1.6f,12.f),side=clamp(simd_dot(go,across(a)),-.45f*fore,.45f*fore);return a*fore+across(a)*side;      // 归位也得往前开着归，差得再多也不横着挪、不倒着退
    }
    // Where a stranger wants to go, in the picture's axes.
    simd_float2 roam97(int j){
        const auto &s0=escorts[j];
        if(const int party=party104(j);party>=0)return pass104(party,j)+clear97(j+1,s0.at,s0.velocity,s0.yaw,size97[j]);
        const bool friends=j>=end97()-friendly104;const int lead=friends?end97()-friendly104:mine97();auto &flag=escorts[lead],&s=escorts[j];
        simd_float2 go;
        if(j==lead&&friends&&!spared97){                   // coming up on the side away from the enemy
            auto from=foes104()?simd_normalize(escorts[mine97()].at-track+simd_float2{.01f,0}):-across(bearing(p.yaw));
            go=velocity*bearing(p.yaw)+(track-from*96.f-s.at)*.10f;const float l=simd_length(go);if(l>9.5f)go*=9.5f/l;
        }else if(j==lead&&friends)go=eye97(allyCourse104)*6.1f;
        else if(j==lead&&guided104())go=guide104(s,foe104,foeCourse97,shift104,marked104,hostile104(),-1);
        else if(j==lead&&foe104.lost&&!spared97&&!hunt97&&!foe104.sworn&&moor104(foe104,chart97(s.at),foeCourse97))go={0,0};
        else if(j==lead)go=eye97(foeCourse97)*(fled104()?8.4f:foe104.sworn&&!spared97?float(foe104.legs/sea97)*hold104:hunt97&&range97<420?7.2f:6.1f);
        else go=trail104(j,j-lead,flag,s);
        if(j==lead&&fled104()&&elapsedVoyage-fledAt104>5){fledAt104=elapsedVoyage;foeCourse97=away104(s.at-track);}      // 只挑一回的话，湾里会给岸挡回来，绕着我们走不掉
        return go+clear97(j+1,s.at,s.velocity,s.yaw,size97[j]);
    }
    bool ashore97(simd_float2 at)const{return nav.lastGap<700&&nav.sea.distance(chart97(at),true)<passage::keel+1.;}
    // 别家的船和我们一个钟
    void carry97(int j,simd_float2 &at){
        if(duel)return;
        auto &s=escorts[j];
        at=s.at+s.velocity*(p.dt/.82f*rate97)+ground97;
        if(ashore97(at)&&nav.sea.distance(chart97(at),true)<=nav.sea.distance(chart97(s.at+ground97),true))at=s.at+ground97;      // 往外走的不拦，不然贴着岸就钉死了
    }
    // Each hull rides the waves under herself, not those under the flagship.
    void rebase97(Params &v,simd_float2 off)const{
        simd_float2 d={(off.x*p.world.z+off.y*p.world.w)*sea97,(off.y*p.world.z-off.x*p.world.w)*sea97};
        for(auto &band:v.waveBase)band.xy+=d*band.zw;
    }
    double port97()const{double best=1e9;for(int i=0;i<CHART_SITES;i++)if(!nav.shut[i])best=min(best,passage::rel(nav.sea.ports[i].road,nav.pos).len());return best;}
    uint64_t hulls97()const{uint64_t v=0;for(int j=0;j<wets104();j++)v|=uint64_t(Chart::slot[roll97[wet104(j)]])<<(6*j);return v;}
    void seats(int n){joined97|=1u<<31;count=n;}
    // 座位照名册坐满：靠着港、在海上都在，不藏起来也不从画面外补。队形见 line97.inc
    void company97(){
        const int want=int(wanted97.size());if(strangers97)return;
        bool same=mine97()==want;for(int j=0;j<want&&same;j++)same=roll97[j]==wanted97[j];if(same)return;
        for(int j=0;j<want;j++){roll97[j]=wanted97[j];dress98(j+1,roll97[j],false);joined97|=1u<<j;}
        if(crewed98)for(int k=1;k<crowd97;k++)wounds98[k]=Duel::Scars98{};
        crewed98=false;seats(want);seated97=true;
    }
#include "line97.inc"
#include "tug104.inc"
    // A fleet of our own strength under sail somewhere near, on a course that
    // passes ours: well clear of it, unless we have asked for a fight.
    bool muster97(bool asked){
        using namespace passage;
        const int n=min(5,int(mates97-count));
        static const auto named=codes97(getenv("ENEMIES"));const auto &fixed=named;
        const int many=fixed.size()?min(n,int(fixed.size())):min(n,1+mine97());
        V own=passage::unit(nav.course)*(nav.speed);double best=1e9;V place;double course=0;
        const double aim=(asked?80:110)*grid104();
        for(double far:{380.,470.,600.,760.,960.,1260.})for(int a=-9;a<=9;a++){
            if(far<1.45*open104())continue;               // 先望见，再走到能布阵的距离
            double from=nav.course+a*20*rad;V d=passage::unit(from)*(far*sea97);
            auto off=seaEye(d*(1/sea97),nav.view);
            if(!unseen97(simd_float2{float(off.x),float(off.y)},120.f))continue;
            V at=nav.pos+d;if(nav.sea.distance(at,true)<(ashore114?30:70))continue;
            for(int h=0;h<24;h++){
                double c=h*15*rad;const float reach=reach97(c);V v=passage::unit(c)*(6.1*reach*sea97)-own;double vv=max(1e-4,v.dot(v)),t=-d.dot(v)/vv;
                if(t<8||t>190)continue;
                double miss=(d+v*t).len()/sea97;
                double score=abs(miss-aim)+.5*abs(t-(asked?28:46))+.05*far+18*abs(cos(delta(c,nav.course)))+70*(1-reach);
                // Best where we can watch them go by.
                for(double s:{.8,1.,1.25}){auto by=seaEye((d+v*(t*s))*(1/sea97),nav.view);if(unseen97(simd_float2{float(by.x),float(by.y)},-14.f))score+=45;}
                if(score>=best)continue;
                bool clear=true;V way=passage::unit(c)*(6.1*reach*sea97);
                for(double s=0;s<t+45&&clear;s+=5)clear=nav.sea.distance(at+way*s,true)>(ashore114?16:48);
                if(clear){best=score;place=d;course=c;}
            }
        }
        if(best>1e8)return false;
        auto off=seaEye(place*(1/sea97),nav.view);auto a=eye97(course);
        // Junks and Japanese ships keep to the Far East, dhows to the Indian
        // Ocean and the Levant. Europeans have been everywhere.
        const double east=nav.pos.x*360/period-180;
        vector<unsigned> home={2,4,5,6,8,13,14,15,17,18,19,22,23};
        if(east>98)home={27,28,29,30,31,32,33,28,29,31,14,15,6};
        else if(east>32)home={24,25,26,25,26,5,6,14,15};
        const int from=count;foeCourse97=course;
        for(int k=0;k<many;k++){
            unsigned code=0;
            if(fixed.size())code=fixed[k];
            else for(int tries=0;tries<40;tries++){
                // Ships of about the size we bring ourselves.
                unsigned mine=k&&k<=mine97()?Chart::slot[roll97[k-1]]:unsigned(p.hull);
                code=home[int(chance97()*home.size())%home.size()];
                if(fabsf(unit(Chart::slot[code])-unit(mine))<.16f+.02f*tries)break;
            }
            roll97[from+k]=code;dress98(from+k+1,code,true);kit111[from+k+1]={};wounds98[from+k+1]=Duel::Scars98{};auto b=berth97(k)/unit(p.hull);
            entry97[from+k]={simd_float2{float(off.x),float(off.y)}+a*b.x+across(a)*b.y,atan2f(a.y,a.x),6.1f};
            joined97|=1u<<(from+k);
        }
        nav.notice.clear();strangers97=many;spared97=false;seats(from+many);range97=simd_length(entry97[from].at);
        if(getenv("STREAM_LOG"))fprintf(stderr,"SAIL97 %d ships range=%.0f course=%.2f score=%.1f gap=%.0f\n",many,range97,course,best,nav.lastGap);
        return true;
    }
    // A beast that keeps a treasure. While it is up there are no strangers.
    int prowler=0;bool adrift=false;string carvedHere;
    void strike97(){ // everyone out of the seats of the strangers
        count-=strangers97+passing104;strangers97=passing104=0;also104.clear();joined97|=1u<<31;range97=1e6f;hunt97=spared97=engaged97=false;summon97=0;lull97=75+80*chance97();foe104={};ally104={};friendly104=0;
    }
    void sail97(float dt,unsigned frame,float turn,simd_float2 axis,simd_float2 transport,simd_float2 headway,float physical){
        if(!frame){
            foe104={};ally104={};count=strangers97=friendly104=passing104=0;also104.clear();soon104.clear();joined97=0;hunt97=engaged97=spared97=false;summon97=0;lull97=26;range97=1e6f;lens97=0;
            static const bool named=getenv("MATES")!=nullptr;if(named&&wanted97.empty()){wanted97=codes97(getenv("MATES"));if(wanted97.size()>4)wanted97.resize(4);}
            if(getenv("FACE97"))nav.dock(),veiled97=true;          // 出图：停在港里、朝外摆好的样子
            open97=nav.lastGap>86&&port97()>190?2:0;company97();haul104();follow97(0);
        }
        ground97=p.move-transport;rate97=physical>0?1.f/physical:1.f;
        if(turn!=0&&count){
            // The lens has swung. Everyone's place swings with the picture.
            auto last=track-p.move;
            auto r=[&](simd_float2 v){return simd_float2{axis.x*v.x-axis.y*v.y,axis.y*v.x+axis.x*v.y};};
            for(int j=0;j<count;j++){
                auto &s=escorts[j];s.at=last+r(s.at-last);s.velocity=r(s.velocity);s.station=r(s.station);
                s.yaw+=turn;s.signal+=turn;s.tangent+=turn;
            }
            course+=turn;
        }
        if(frame>=45){
            if(frame==60&&getenv("HUNT"))summon97=2;if(static const char *const crowd=getenv("CROWD104");crowd){static int from=0;static const int full=5*clamp(atoi(crowd),0,3);if(!from&&sscanf(crowd,"%*d,%*f,%d",&from)<1)from=60;if(frame==unsigned(from)||(from>60&&frame>unsigned(from)&&count-mine97()<full))drill104();}if(static const bool shells=getenv("SHELLS104");shells&&frame>=60&&frame%12==0)shells104(frame/12);
            open97=port97()>(open97>0?150:190)&&!nav.berthed?open97+dt:0;
            company97();haul104();if(frame==45&&veiled97){const char *to=getenv("FACE97")?getenv("DEST"):nullptr;faceOut97(to?atoi(to):-1);if(to&&!nav.select(atoi(to)))nav.manual(),nav.sail=1;}else if(frame==45&&nav.speed<.5&&!line97.out)seated97=true;      // 港里的停船这时才认全
            if(static const char *const laps=getenv("LAPS");laps&&frame>60){      // 走查：几座港来回跑，逗号隔开。停稳一秒就摆好朝外去下一座；带着内核时一到港就进城了，所以离泊位一百五十步就转去下一座
                static double rest=0;static int leg=1;rest=nav.automatic||nav.speed>.05?0:rest+dt;
                const bool near=ledger103&&nav.automatic&&nav.goal>=0&&passage::rel(nav.sea.ports[nav.goal].road,nav.pos).len()<150;
                if(near||(!ledger103&&rest>1&&nav.nearby>=0)){vector<int> tour;for(const char *s=laps;s;s=strchr(s,','),s=s?s+1:s)tour.push_back(atoi(s));rest=0;const int to=tour[++leg%tour.size()];if(!near){nav.dock();faceOut97(to);}nav.select(to);fprintf(stderr,"LAPS %d 去 %d 第 %.0f 秒\n",leg,to,frame/60.);}
            }
            if(static const char *const guard=getenv("GUARD104");guard&&frame==unsigned(atoi(guard)))garrison130();
            follow97(dt);
            if(!strangers97){
                bool room=open97>3&&nav.lastGap>105&&!line97.gathering()&&mine97()==int(wanted97.size())&&nav.speed>1.;
                room|=ashore114&&summon97&&frame>200;
                if(foe104.come&&!rushing104()&&(foe104.sworn||(foe104.heard>1&&open97>3&&!line97.gathering()&&mine97()==int(wanted97.size())))&&fitted104()){foe104.come=false;const auto rest=liftAlso104();const bool up=board104();behind104(rest);if(up)foe104.wait=0;else{if(siege104of.on)engaged97=true,foe104={},ally104={};else if(foe104.sworn){if((foe104.wait+=dt)<8)foe104.come=true;else foe104.missed=true,ally104={};}else foe104={},ally104={};}}      // 说好要打的，眼下这一带摆不开就往前走走再试，八秒还不成才算各走各的
                if(strangers97&&ally104.come&&fitted104()){const auto rest=liftAlso104();rally104();behind104(rest);}
                if(room&&((roving97&&!ledger103)||summon97))lull97-=dt;
                if(room&&(summon97||lull97<0)){
                    if(!muster97(summon97))lull97=6;
                    else hunt97=summon97==2;
                    summon97=0;
                }
            }else{
                if(ally104.come&&foe104.sworn&&!foe104.come&&fitted104()){const auto rest=liftAlso104();rally104();behind104(rest);}
                const int from=mine97(),foes=foes104()?from+foes104():end97();range97=1e6f;bool gone=true;
                for(int j=from;j<end97();j++){auto d=escorts[j].at-track;if(j<foes)range97=min(range97,simd_length(d));gone&=unseen97(d);}
                auto d=(escorts[from].at-track)*sea97;auto to=passage::seaEye({d.x,d.y},nav.view);
                if(foe104.sworn&&!hunt97&&!spared97)foeCourse97=atan2(-to.y,-to.x);      // 找上门来的朝我们开，我们照自己的航向走
                if(hunt97&&!spared97){
                    if(range97<420&&!guided104())foeCourse97=atan2(-to.y,-to.x);
                    // Steer for where she will be.
                    auto v=passage::unit(foeCourse97)*(6.1*sea97);double t=min(40.,to.len()/max(4.,nav.speed+4.));
                    auto aim=to+v*t;
                    if(nav.riding())nav.manual();nav.sail=1;nav.order=nav.course+passage::delta(aim.angle(),nav.course);
                    if(nav.sea.distance(nav.pos+passage::unit(nav.course)*34,true)<passage::keel+5){hunt97=false;nav.notice="前方近岸 · 停止追击";}
                }
                const bool wide=foe104.accept&&foe104.sworn&&!foe104.seated&&foe104.id>=0&&foe104.id<0x45&&range97>1.1f*open104();      // 离得还远就点了迎敌：在开战距离上重新摆开，摆好才打
                const bool met=range97<72*grid104()&&!nav.berthed,near=range97<open104();
                static const bool drill=getenv("LAMP_DRILL");if(drill&&!joined97&&!spared97)hunt97=true;      // 测试用：遇上谁都自己追上去打，见 play/lantern/door.h
                if(foe104.sworn&&!joined97&&!spared97){                                            // 说好要打的：点了、追上了、贴上了就开；甩掉了算各走各的
                    const bool dark=foe104.id>=LAMP_FOE;if((dark||foe104.now)&&foe104.wait==0)hunt97=true;                                  // 黑市那条船是我们自己要截的：船自己追上去
                    foe104.wait+=dt;if(ally104.come){}      // 友军的船还没备好，等它上了座再开打，晚不了几拍
                    else if((foe104.accept&&!wide)||met||((hunt97||dark||foe104.now)&&near&&(!foe104.now||foe104.wait>2.5)))engaged97=true;
                    else if(dark?foe104.wait>60&&range97>2.4f*open104():away104of(dt))foe104.missed=spared97=foe104.shaken=true;
                }else if(hostile104()&&!foe104.ask&&!foe104.accept&&hunt97&&near)accept104();
                else if(foe104.id<0&&!spared97&&(foe104.accept||(met&&!nav.automatic&&nav.speed>.2)))engaged97=true;
                else if(met&&!hostile104()&&!spared97&&!nav.automatic&&nav.speed>.2&&hunt97)foe104.ask=true;
                // Alongside at last: hold on, gun ports to gun ports.
                if(engaged97){hunt97=false;foeCourse97=nav.course;}
                closest97=joined97?1e6f:min(closest97,range97);
                // 赶路时被找上门：船要冲出去一截才收得住。收住以前不算走散；收住了离得太远，就在眼前重新摆
                auto anew=[&]{const auto f=foe104,a=ally104;const auto rest=liftAlso104();strike97();foe104=f;ally104=a;foe104.come=true;behind104(rest);gone=false;};
                if(wide&&!joined97&&!engaged97)foe104.seated=true,anew();
                else if(foe104.sworn&&!spared97&&!joined97&&!engaged97){if(rushing104())foe104.wait=0,rushed104=true,closest97=range97,gone=false;else if(rushed104){rushed104=false;if(range97>1.8f*open104()&&foe104.id>=0)foe104.gap=foe104.spent=0,foe104.day=0,anew();}}else rushed104=false;
                if(gone&&!joined97&&!ashore114&&!guided104()&&!chased104()&&range97>330&&(foe104.lost||range97>closest97+30)){if(foe104.sworn&&foe104.id>=0&&foe104.id<0x45)foe104.missed=spared97=true;else shed104();}      // 说好要打的走散了，照“各走各的”报回去：剧情等着这一仗的结果
            }
            step104();
        }
        static const bool filming=getenv("MEET97_OUT")||getenv("PART97");if(filming)filmed97(frame);
        nav.foes=foes104()?foes104():strangers97;nav.mates=mine97()+tows104;nav.hunting=hunt97;nav.sight=strangers97&&!spared97?range97*sea97:1e9;
        for(int j=mine97(),k=0;j<end97();j++,k++)nav.foeAt[k]=joined97>>j&1?nav.pos:chart97(escorts[j].at-p.move);
        huntWhale();
        if(count)p.escortHulls=hulls97();
        if(getenv("STREAM_LOG")&&frame%60==0&&guided104()&&strangers97&&!joined97){const auto a=shown104(foe104),b=passage::rel(chart97(escorts[mine97()].at),nav.pos);fprintf(stderr,"GUIDE104 真方位 %.0f 画面 %.0f 该远 %.0f 实远 %.0f 原版 %.0f,%.0f\n",a.angle()/passage::rad,b.angle()/passage::rad,a.len()/sea97,b.len()/sea97,foe104.off.x*16/passage::cell,foe104.off.y*16/passage::cell);}
        static const bool trail=getenv("NPC_LOG")!=nullptr;if(trail&&strangers97&&!joined97&&frame%15==0)overlap104();if(trail&&strangers97&&!joined97)for(int j=mine97();j<count;j++){      // 别家每条船：真钟、在海图哪里、船头朝哪、我船在哪、我船朝哪、倍率。尺子见 qa/海峡/别家船.py
            const auto c=chart97(escorts[j].at-p.move);const auto h=bearing(escorts[j].yaw);fprintf(stderr,"NPC %.3f %d %d %.3f %.3f %.4f %.3f %.3f %.4f %.2f %.2f %.0f\n",elapsedVoyage,party104(j)<0?j-mine97():j-first104(party104(j)),party104(j)<0?foe104.id:also104[party104(j)].f.id,c.x,c.y,passage::seaEye({h.x,h.y},nav.view).angle(),nav.pos.x,nav.pos.y,nav.course,nav.haste,nav.speed,nav.sea.distance(c,true));}
        if(getenv("STREAM_LOG")&&frame>=45&&frame%30==0&&count)fprintf(stderr,"FLEET97 %u n=%d foes=%d range=%.0f lens=%.2f gather=%d open=%.1f rate=%.2f v=%.1f yaw=%.2f sail=%.2f last=%.1f/%.2f\n",frame-45,count,strangers97,range97,lens97,int(line97.gathering()),open97,rate97,velocity,p.yaw,nav.sail,escorts[count-1].headway,escorts[count-1].yaw);
    }
    // One lens for a ship alone and a wider one for a fleet, or a meeting.
    void frame97(float dt,unsigned frame){
        bool wide=mine97()||tows104||(strangers97&&range97<250&&!spared97);
        lens97=frame?clamp(lens97+(wide?dt:-dt)/(steadyView?10.f:5.f),0.f,1.f):float(wide);
        frameWide97();
        lensOmen(dt);
    }
    void frameWide97(){
        if(lens97<=0)return;
        // Step back rather than shrink the ships: their scale is that of the
        // sea and the coast, which would slide away under them.
        const float turn=steadyView?0.f:14.f;float far=121.f+turn*sinf(p.yaw);      // 少晃：不跟着船头朝向挪近挪远
        lensTo97({turn*cosf(p.yaw),far,63.4f,.057f},lens97*lens97*(3-2*lens97)*(1-homeHold()));      // 靠在自己家、盖城的时候听那边的镜头（play/homeport/home.inc）
    }
    // A lens: where the flagship stands from the eye, and how high it is, in
    // ship units. The voyage and the battle hand it to each other.
    simd_float4 seenBy97()const{return {p.focus.x/p.scale,p.focus.y/p.scale,p.eye/p.scale,p.horizon};}
    void lensTo97(simd_float4 to,float k){
        auto a=seenBy97();a+=(to-a)*k;
        p.focus={a.x*p.scale,a.y*p.scale};p.distance=p.focus.y;p.eye=a.z*p.scale;p.horizon=a.w;
    }
    int mode97=0;                                     // the weather asked for
    // One weather through a voyage and the battles in it: squalls and
    // lightning neither start over nor skip.
    void skyOut97(float *s,float lead)const{s[0]=elapsedVoyage+lead;for(int i=0;i<4;i++){s[1+i]=spectrumMix[i];s[5+i]=skyState[i];}}
    void skyIn97(const float *s){driftAt=1;gentle=s[2]<.7f;for(int i=0;i<4;i++){spectrumMix[i]=s[1+i];skyState[i]=s[5+i];}}
    // The other fleet's admiral: of all who sail the opening world, whoever is
    // based nearest. His whole fleet fights by his skill. Ours is Raphael's as
    // he starts out: nobody at the guns of the flagship, his own eye elsewhere.
    // The town has sent word of a fleet: who she really is, where, and whether
    // it has come to blows. id -1 is a stranger by the rule below.
    // 别家的船是原程序里那条真船：炮、炮位、装甲、撞角、船首像、耐久、水手。没说的照标准图纸。
    struct Kit111{Duel::Fit103 fit;int hp=0,crew=0;string name;} kit111[crowd97];
    struct Foe104{int id=-1,day=0,tie=0,lord[6]{},crest=-1,bust=-1;string name;vector<unsigned> hulls;vector<Kit111> kits;int tired=0;passage::V off{};bool tale=false,now=false,shaken=false,seated=false,sworn=false,come=false,ask=false,missed=false,accept=false,cleared=false,broken=false;int kind=0,heard=0;string call;float wait=0;double legs=7,spent=0,gap=0;vector<Soul105> soul;
        passage::V at{},way{};double when=0;bool lost=false;} foe104,ally104;      // 原程序里那支船队此刻在海图哪里、走多快（按航程的钟）、哪一刻报来的；它已经看不见了
    void equip111(int slot,const Foe104 &f,int k){
        kit111[slot]=k<int(f.kits.size())?f.kits[k]:Kit111{};auto &q=kit111[slot];auto &s=wounds98[slot]=Duel::Scars98{};if(!q.fit.any())return;
        if(q.hp<q.fit.stout){s.any=true;s.hp.hull=100.f*q.hp/q.fit.stout;}s.men=max(1,q.crew);
    }
    vector<Soul105> ours105,met105;                  // the town says who may cross swords; in the battle's sea, both sides
    bool hush104=false;float hold104=1;               // somebody speaks; 1 under way, 0 hove to
    int fleet102()const{return int(lord102()-lords102[0])/6;}
    int crest102()const{return foe104.id>=0?foe104.crest:-1;}
    int bust102()const{return foe104.id>=0?foe104.bust:faces102[fleet102()].bust;}
    string name102()const{return foe104.id>=0?foe104.name:faces102[fleet102()].name;}
    // 别家船队在原程序里有真位置，每班报一次。露面时照这个方位和远近摆，敌队以后还照它一点点靠拢；远近按比例收：原程序望得见的边是我们看得见的边，
    // 原程序碰上、宣战的那条线，正好是开战距离。
    static constexpr double Edge104=191,Meet104=95;       // 原版单位，见 8be70
    bool guided104()const{return foe104.id>=0&&!foe104.sworn&&!foe104.lost&&!spared97;}
    void news104(const Foe104 &q){told104(foe104,shift104,q);}
    void told104(Foe104 &f,passage::V &shift,const Foe104 &q){                     // 又报来一次
        const double dt=q.when-f.when;if(dt>.4){auto v=passage::rel(q.at,f.at)*(1/dt);if(dt<40&&v.len()<40)f.way=f.way.len()<1?v:f.way+(v-f.way)*.35;else shift=shift+passage::rel(f.at+f.way*clamp(nav.time-f.when,0.,8.),q.at);f.at=q.at;f.when=q.when;}f.heard++;f.off=q.off;static const bool grudge=getenv("NPC_FOE")!=nullptr;f.kind=grudge?0:q.kind;      // NPC_FOE：测试用，过路的都当敌队
        f.call=q.call;f.lost=false;
        static const bool trail=getenv("NPC_LOG")!=nullptr;if(trail)fprintf(stderr,"NEWS104 %d 类 %d 钟 %.2f 在 %.0f,%.0f 走 %.2f 朝 %.0f 离 %.0f,%.0f\n",f.id,f.kind,f.when,f.at.x,f.at.y,f.way.len(),f.way.angle()/passage::rad,f.off.x*16/passage::cell,f.off.y*16/passage::cell);
    }
    vector<Foe104> near104;                             // 原程序记着的附近船队，最多三支，露没露面都在；它除名就没了
    std::map<int,vector<passage::V>> lane104;                // 每支船队在原程序里真走过的路，照它的规矩一定走得通。隔得太开就是换了一趟，重记
    void trace104(const Foe104 &q){auto &v=lane104[q.id];if(v.size()&&passage::rel(q.at,v.back()).len()>900)v.clear();if(v.empty()||passage::rel(q.at,v.back()).len()>24)v.push_back(q.at);if(v.size()>96)v.erase(v.begin());}
    void heard104(const vector<Foe104> &all,bool meet){      // meet：撞上了一支，这一班只报它（和赶来助战的），别的照旧留着
        auto was=std::move(near104);near104=all;for(auto &q:all)trace104(q);
        for(auto &q:near104)for(auto &f:was)if(f.id==q.id){const double dt=q.when-f.when;q.way=f.way;if(dt<=.4){q.at=f.at;q.when=f.when;break;}const auto v=passage::rel(q.at,f.at)*(1/dt);if(dt<40&&v.len()<40)q.way=f.way.len()<1?v:f.way+(v-f.way)*.35;break;}
        if(meet)for(auto &f:was)if(near104.size()<3&&none_of(near104.begin(),near104.end(),[&](const Foe104 &q){return q.id==f.id;}))near104.push_back(f);
    }
    struct Mark104{passage::V at;double head;int tie,id;bool front;};
    vector<Mark104> marks104()const{                    // 记到小海图上：露着面的就是海面上那条旗舰，没露面的在她要露面的地方，海图和海面对得上
        vector<Mark104> to;if(nav.berthed)return to;
        static const char *const drawn=getenv("NEAR_TEST");if(drawn){int t,at=0,n;float x,y,a;for(const char *c=drawn;sscanf(c,"%d,%f,%f,%f;%n",&t,&x,&y,&a,&n)==4;c+=n)to.push_back({nav.pos+passage::V{x*passage::cell,y*passage::cell},a,t,at,at==1}),at++;return to;}      // 出图用：关系,东几格,南几格,船头;
        const Foe104 *first=nullptr;const auto far=[](const Foe104 &q){return worth104(q,max(abs(q.off.x),abs(q.off.y)));};for(auto &f:near104)if(!first||far(f)<far(*first))first=&f;      // 下一支露面的，和 watch.inc 挑的一样
        for(auto &f:near104){const int also=found104(f.id);int j=also>=0?first104(also):strangers97?f.id==foe104.id?mine97():f.id==ally104.id&&friendly104?end97()-friendly104:-1:-1;if(j>=0&&joined97>>j&1)j=-1;
            if(j<0&&f.kind&&lone104()&&(strangers97||&f!=first))continue;      // 只露一支的机器：别的不露面，图上也不标，不让人照着记号扑空。敌对的照标
            const auto at=j>=0?chart97(escorts[j].at):nav.pos+shown104(f);to.push_back({at,j>=0?(also>=0?also104[also].course:f.id==foe104.id?foeCourse97:allyCourse104):f.way.len()>.5?f.way.angle():NAN,f.tie,f.id,strangers97&&f.id==foe104.id});}
        return to;
    }
    passage::V shown104(const Foe104 &f)const{            // 海面上该在的地方，从我船量，海图单位
        auto d=passage::rel(f.at+f.way*clamp(nav.time-f.when,0.,8.),nav.pos);const double m=max(abs(d.x),abs(d.y))*16/passage::cell,near=open104()*.96;
        const double room=hunt97?40:130;      // 擦肩而过也不从我们队里穿，追上去的时候除外
        const double far=m<Meet104?room+(near-room)*m/Meet104:near+(1240-near)*(m-Meet104)/(Edge104-Meet104);return passage::unit(d.angle())*(far*sea97);
    }
    // 露面以后她就是海上一条自己走的船：照原程序的真航向、真脚程走，我船怎么开、怎么转都不牵动她。以前每格从我船量她该在哪儿，
    // 我一动她就跟着动，差的整队平移补上，看着就是打转、横滑、倒着开。shift：露面的地方比她真在的地方偏了多少，整段路带着它走
    passage::V shift104{};double marked104=-1;
    passage::V true104()const{const auto &f=foe104;return f.at+f.way*clamp(nav.time-f.when,0.,8.);}
    simd_float2 guide104(const Escort &s,const Foe104 &f,double &course,passage::V &shift104,double &marked104,bool foe,int party){                 // 领头的照它走，僚舰跟着领头的。party：另外第几支，-1 是主队
        using namespace passage;const V here=chart97(s.at),at=f.at+f.way*clamp(nav.time-f.when,0.,8.);const V way=f.way.len()*Pilot::Tempo<1?passage::unit(course)*2.:f.way*Pilot::Tempo;const double gone=(nav.time-marked104)/Pilot::Tempo,pace=clamp(way.len(),2.,8.4);
        const bool fresh=marked104<0||gone<0||gone>8*max(1.,nav.haste);const double dt=fresh?0:gone;marked104=nav.time;if(fresh)shift104=rel(here,at);      // 刚露面、刚打完仗：从眼下这儿算起
        if(foe&&dt>0){V aim=nav.pos+shown104(f);
            if(party>=0)for(int k=-1;k<party;k++){const int lead=k<0?mine97():first104(k);const V by=rel(aim,chart97(escorts[lead].at));if(by.len()<150*sea97)aim=chart97(escorts[lead].at)+passage::unit(rel(aim,nav.pos).angle()+(party&1?-M_PI_2:M_PI_2))*(150*sea97);}      // 几支敌队往同一处凑：各占一边
            const V to=rel(aim,at+shift104);const double l=to.len(),most=.7*pace*dt;shift104=shift104+to*(l>most?most/l:1);}      // 敌队要在开战的距离上碰面，路上一点点让过来
        if(!foe)return seaway104(here,at,way,pace,course,shift104,fresh,dt,!(party<0&&(hunt97||foe104.sworn)),f,party);
        // 前头横着我们的船队或另一支船队：早早往她本来就在的那一边让，从旁边过，不从队里穿。追上去的、要来打的不让
        bool wide=false;if(!(party<0&&(hunt97||foe104.sworn||foe))&&dt>0){
            const V along=passage::unit(way.angle()),beam=passage::unit(way.angle()+M_PI_2);const double reach=(200+70*clamp(nav.haste/max(.1,nav.pace)-1,0.,3.))*sea97;double lean=0;
            auto shun=[&](V o,double room){const V r=rel(o,here);const double fore=r.dot(along),side=r.dot(beam);if(fore<-60*sea97||fore>reach*3||abs(side)>room)return;const double w=(1-abs(side)/room)*(1-max(0.,fore)/(reach*3));if(w>abs(lean))lean=side>0?-w:w;};
            shun(nav.pos,reach);for(int j=0;j<mine97();j++)shun(chart97(escorts[j].at),reach);
            for(int k=-1;k<int(also104.size());k++)if(k!=party)shun(chart97(escorts[k<0?mine97():first104(k)].at),reach);
            if(abs(lean)>.02)wide=true,shift104=shift104+beam*(copysign(min(1.,.35+abs(lean)),lean)*.42*pace*dt);
        }
        V off=rel(at+shift104,here);if(off.len()>260)shift104=shift104-off*(1-260/off.len()),off=off*(260/off.len());      // 绕岸绕远了：就从这儿接着走，不折回去追
        const V side=off*.12;const double l=side.len(),most=(foe?.7:wide?.42:.35)*pace;V go=way+side*(l>most?most/l:1);course=go.angle();const double g=go.len();go=go*(clamp(g,2.,8.4)/max(.01,g)/sea97);
        const V e=seaEye(go,nav.view);return {float(e.x),float(e.y)};
    }
    // 前头这一段水开不开得过去：开得过去是大数，不然是离岸还有多远
    double clear104(passage::V from,passage::V along)const{for(double u=30;u<=260;u+=30)if(nav.sea.distance(from+along*u,true)<passage::keel+4)return u;return 1e9;}
    // 她要进的港就在跟前：原版的船一直开进城，我们这儿那一段是地，到了岸边就停着，不在港口里兜圈
    bool haven104(const Foe104 &f)const{for(auto &p:nav.sea.ports){const auto d=passage::rel(p.town,f.at);if(d.len()<60||(d.len()<150&&(f.lost||d.dot(f.way)>0)))return true;}return false;}      // 真到了城跟前、往里开的才算；路过的、刚出港的不算
    bool moor104(const Foe104 &f,passage::V here,double course)const{return f.kind&&haven104(f)&&passage::rel(here,f.at).len()<450&&(clear104(here,passage::unit(course))<120||nav.sea.distance(here,true)<40);}
    bool pent104(passage::V here,double course)const{for(int k:{0,1,-1,2,-2,3,-3})if(clear104(here,passage::unit(course+k*M_PI/12))>1e8)return false;return true;}      // 前头左右四十五度里都没有路
    // 过路的：露面时离真位置差多少，一路就差多少，跟它平行着走。aside 是给别人让路让出去的那一段，让完收回来，不再带着它走一辈子——
    // 以前就是这样偏出去几百格，到了海峡口对不上，撞进旁边的死角打转（内测 某位玩家）。
    // 平行着走前头叫岸挡住了，才改认原程序那支真走过的路 lane104：找得到直着开得到的一处就过去；她已经走在真位置前头、四面又没路，就停下等它过来
    std::map<int,passage::V> leeway104;
    simd_float2 seaway104(passage::V here,passage::V at,passage::V way,double pace,double &course,passage::V &base,bool fresh,double dt,bool shy,const Foe104 &f,int party){
        using namespace passage;V &aside=leeway104[f.id];if(fresh)aside={0,0};
        const V along=passage::unit(way.angle()),beam=passage::unit(way.angle()+M_PI_2);bool wide=false,stop=false;
        if(dt>0){
            const double reach=(200+70*clamp(nav.haste/max(.1,nav.pace)-1,0.,3.))*sea97;double lean=0,near=1e9;bool close=false;      // 前头横着我们的船队或另一支船队：早早往她本来就在的那一边让，从旁边过，不从队里穿。追上去的不让
            auto shun=[&](V o){const V r=rel(o,here);near=min(near,r.len());const double fore=r.dot(along),side=r.dot(beam);if(fore<-60*sea97||fore>reach*3||abs(side)>reach)return;close|=fore>0&&fore<150*sea97&&abs(side)<50*sea97;const double w=(1-abs(side)/reach)*(1-max(0.,fore)/(reach*3));if(w>abs(lean))lean=side>0?-w:w;};
            if(shy){shun(nav.pos);for(int j=0;j<mine97();j++)shun(chart97(escorts[j].at));for(int k=-1;k<int(also104.size());k++)if(k!=party)shun(chart97(escorts[k<0?mine97():first104(k)].at));}
            if(abs(lean)>.02){aside=aside+beam*(copysign(min(1.,.35+abs(lean)),lean)*.42*pace*dt),wide=true;if(close&&pent104(here,way.angle()))stop=true;}      // 让的那边是岸，绕岸那一步会贴着岸走；四面都没路、人又到了跟前，就停下等人过去
            else if(const double l=aside.len();near>900&&l>0)aside=aside*max(0.,1-.3*pace*dt/l);      // 走出看得见的地方才收回来，收早了又迎面碰上；还没收、前头就是岸的，下面认航迹那一步会带她回去
        }
        V off=rel(at+base+aside,here);if(off.len()>260)base=base-off*(1-260/off.len()),off=off*(260/off.len());      // 绕岸绕远了：就从这儿接着走，不折回去追
        const V side=off*.12;const double l=side.len(),most=(wide?.42:.35)*pace;V go=way+side*(l>most?most/l:1);course=go.angle();
        if(clear104(here,passage::unit(course))<1e8){
            const auto &P=lane104[f.id];V foot=at;size_t next=P.size();double gap=rel(here,at).len();      // 航迹上离她最近的一处，next 是它后面那一点；没有更近的就是眼下的真位置
            for(size_t k=0;k<P.size();k++){const V a=P[k],b=rel(k+1<P.size()?P[k+1]:at,a);const double l=b.dot(b),t=l>0?clamp(rel(here,a).dot(b)/l,0.,1.):0;const V q=a+b*t;if(const double d=rel(here,q).len();d<gap)gap=d,foot=q,next=k+1;}
            const double ahead=next==P.size()?max(0.,rel(here,at).dot(along)):0;double left=max(120.,2*gap);V goal=foot;
            for(size_t k=next;k<=P.size()&&left>0;k++){const V q=k<P.size()?P[k]:at,d=rel(q,goal);const double l=d.len();if(l>=left)goal=goal+d*(left/l),left=0;else goal=q,left-=l;}
            if(left>0)goal=goal+along*(left+ahead);
            bool found=nav.sea.clear(here,goal,keel+6,true);if(!found&&abs(rel(here,foot).dot(beam))>150)for(size_t k=P.size()+1;k-->0&&!found;){goal=k<P.size()?P[k]:at;found=rel(goal,here).len()>30&&nav.sea.clear(here,goal,keel+6,true);}      // 左右偏得远，斜着并不回去：航迹上从近的往回找。只是走快了的不掉头
            if(found){go=passage::unit(rel(goal,here).angle())*go.len();course=go.angle();base=rel(here,at);aside={0,0};}
            else if(ahead>0&&pent104(here,course)&&clear104(here,passage::unit(course))<150)stop=true;
        }
        if(stop||moor104(f,here,course))return {0,0};
        const double g=go.len();go=go*(clamp(g,2.,8.4)/max(.01,g)/sea97);const V e=seaEye(go,nav.view);return {float(e.x),float(e.y)};
    }
    // 前头是岸就提前绕：从想去的方向往两边找，头一条开得出去的就是；认准一边绕，不来回换
    int side97[trail97]{};
    simd_float2 coast97(int j,simd_float2 at,simd_float2 go,float headway){
        using namespace passage;const float pace=simd_length(go);if(pace<.05f||nav.lastGap>1600)return go;
        const double look=max(70.,6.*max(double(headway),5.)*max(1.,rate97/max(1.,nav.pace))),edge=keel+3;if(nav.sea.distance(chart97(at),true)>look*sea97+edge)return go;
        const float a0=atan2f(go.y,go.x);auto run=[&](float a){const auto d=bearing(a);double u=10;while(u<look){const double gap=nav.sea.distance(chart97(at+d*float(u)),true)-edge;if(gap<0)break;u+=max(5.,.8*gap/sea97);}return min(u,look);};
        int &keep=side97[j];double best=-1e9;float to=a0;
        const double least=max(60.,look*.35);for(double far=look;;far=max(least,far*.6)){      // 倍速高时看得远，窄水里四面都不够远，就看近些再找，至少留两秒的路；不然每拍换个方向，原地打转
            for(int k=0;k<=11;k++)for(int s=0;s<(k?2:1);s++){
                const int hand=(keep?keep:1)*(s?-1:1);const float a=a0+hand*k*float(M_PI)/12;const double r=run(a);
                if(r>=far){keep=k?hand:0;return bearing(a)*pace;}if(const double q=r-3*k-(s&&keep?12:0);q>best)best=q,to=a;}
            if(far<=least)break;
        }
        return bearing(to)*pace;
    }
    // 另外几支：露着的照报来的走，没报的记下除名；还没露的排队等着露
    void others104(const vector<Foe104> &seen,int shown){
        for(auto &a:also104){a.f.lost=true;for(auto &q:seen)if(q.id==a.f.id)told104(a.f,a.shift,q);}
        auto was=std::move(soon104);soon104.clear();
        for(auto &q:seen)if(q.id!=foe104.id&&q.id!=shown&&found104(q.id)<0&&q.hulls.size()){Foe104 f=q;for(auto &w:was)if(w.id==q.id){f=w;passage::V none;told104(f,none,q);f.hulls=q.hulls;f.kits=q.kits;}soon104.push_back(f);}
    }
    // 照原程序的真方位摆下。平时还远在看不见的地方；一上来就近的（刚离港、说打就打），在那个方位上往外挪，挪不动才在眼前露面。
    // 那个方位上是岸，就在左右二十度里找水，再没有就等下一班，不往别的方向摆。
    // 要露面的船队，船模备齐了没有。它这时还在视野外，晚个几拍看不出；离线出图不等，当场装
    bool fitted104(){
        if(!NSApp)return true;uint64_t hulls=0,plain=0;unsigned fame=0;
        for(const Foe104 *f:{&foe104,&ally104})if(f==&foe104||f->come)for(size_t k=0;k<f->hulls.size()&&k<5;k++){const uint64_t h=1ull<<Chart::slot[f->hulls[k]];const unsigned s=k<f->kits.size()?unsigned(shellOf(f->kits[k].fit.flags)):0;hulls|=h;if(s)fame|=1u<<s;else plain|=h;}
        return foreFleet(hulls,plain,fame);
    }
    bool board104(){
        using namespace passage;const int from=count,many=min(int(mates97)-count-int(siege104of.on),min(5,int(foe104.hulls.size())));if(many<1)return false;      // 打港口时留一个座给炮台
        const auto want=shown104(foe104);const double to=want.angle(),far=want.len()/sea97;double best=1e9,toward=0;simd_float2 at{};
        if(siege104of.on)best=guard120(at,toward)?0:1e9;
        // 剧情说好当场就打的（靠港前拦下的奴隶船）：不从远处开过来，就摆在布阵的距离上，绕着自己找一处水面敞亮的
        else if(foe104.now||foe104.accept)for(int a=0;a<36;a++)for(int k=0;k<5;k++){
            const double c=to+((a+1)/2)*(a&1?10:-10)*rad,r=open104()*(.95-.1*k);const V d=passage::unit(c)*(r*sea97);auto o=seaEye(d*(1/sea97),nav.view);bool wet=true;for(double q=.2;wet&&q<=1.21;q+=.2)wet=nav.sea.distance(nav.pos+d*q,true)>(q<.9?keel+6:46);
            if(const double score=3*a+30*k;wet&&score<best)best=score,at={float(o.x),float(o.y)},toward=c+M_PI;
        }
        if(best>1e8&&!siege104of.on)for(int a=0;a<9;a++)for(int k=0;k<22;k++){
            const double c=to+((a+1)/2)*(a&1?5:-5)*rad,r=k?200.+50*k:far;const V d=passage::unit(c)*(r*sea97);auto o=seaEye(d*(1/sea97),nav.view);const simd_float2 v{float(o.x),float(o.y)};
            if(foe104.sworn&&r>2*open104())continue;
            if(nav.sea.distance(nav.pos+d,true)<46||(foe104.sworn&&(nav.sea.distance(nav.pos+d*.66,true)<keel+6||nav.sea.distance(nav.pos+d*.33,true)<keel+6)))continue;
            const double score=60*((a+1)/2)+abs(r-far)+(unseen97(v,60.f)?0:foe104.sworn?1200-1.5*r:1500);if(score<best)best=score,at=v,toward=c+M_PI;
        }
        if(best>1e8)return false;
        foeCourse97=foe104.sworn?toward:foe104.way.len()>1?foe104.way.angle():toward;marked104=-1;fill(begin(side97),end(side97),0);fill(begin(astern97),end(astern97),false);auto a=eye97(foeCourse97);
        for(int k=0;k<many;k++){
            roll97[from+k]=foe104.hulls[k];dress98(from+k+1,foe104.hulls[k],true);equip111(from+k+1,foe104,k);auto b=berth97(k)/unit(p.hull);
            entry97[from+k]={at+a*b.x+across(a)*b.y,atan2f(a.y,a.x),6.1f};joined97|=1u<<(from+k);
        }
        nav.notice.clear();strangers97=many;spared97=hunt97=false;seats(from+many);range97=closest97=simd_length(at);
        if(getenv("STREAM_LOG"))fprintf(stderr,"SAIL104 %d %d ships range=%.0f want=%.0f\n",foe104.id,many,range97,far);return true;
    }
    // Another fleet comes in on our side: from where she has been seen, or up
    // from outside the lens, behind us as we face the enemy.
    float allyCourse104=0;vector<Entry97> kept104;struct After104{Parting97::Ship ship;unsigned code;Kit111 kit;};vector<After104> after104;
    void rally104(){
        using namespace passage;ally104.come=false;const int from=count,many=min(int(mates97)-count-int(siege104of.on),min(5,int(ally104.hulls.size())));      // 打港口时留一个座给炮台
        if(many<1||friendly104){fprintf(stderr,"ALLY %d no room, %d seats taken\n",ally104.id,count);ally104={};kept104.clear();return;}
        simd_float2 at{};const int lead=mine97();const auto d0=joined97>>lead&1?entry97[lead].at:escorts[lead].at-track;const V foe=seaEye({d0.x,d0.y},nav.view);
        double best=1e9,toward=0;const double to=ally104.off.angle();      // 友军也从原程序说的那个方位来
        for(double far:{130.,160.,190.,220.,260.,310.,370.})for(int a=-12;a<=12;a++){
            const double c=to+a*15*rad;const V d=passage::unit(c)*(far*sea97);auto o=seaEye(d*(1/sea97),nav.view);const simd_float2 v{float(o.x),float(o.y)};
            if(nav.sea.distance(nav.pos+d,true)<46||nav.sea.distance(nav.pos+d*.66,true)<keel+6||nav.sea.distance(nav.pos+d*.33,true)<keel+6)continue;
            if((d-foe).len()<90*sea97)continue;            // 别叠在敌队身上
            const double score=60*abs(a)+.5*far+(unseen97(v,50.f)?0:300);if(score<best)best=score,at=v,toward=c+M_PI;
        }
        if(best>1e8&&int(kept104.size())<many){ally104={};return;}
        auto a=eye97(toward);
        for(int k=0;k<many;k++){
            roll97[from+k]=ally104.hulls[k];dress98(from+k+1,ally104.hulls[k],true);equip111(from+k+1,ally104,k);auto b=berth97(k)/unit(p.hull);
            entry97[from+k]=k<int(kept104.size())?kept104[k]:Entry97{at+a*b.x+across(a)*b.y,atan2f(a.y,a.x),6.1f};joined97|=1u<<(from+k);
        }
        kept104.clear();friendly104=many;strangers97+=many;seats(from+many);
        fprintf(stderr,"ALLY %d %s ships=%d of %d at %.0f,%.0f\n",ally104.id,ally104.name.c_str(),many,int(ally104.hulls.size()),entry97[from].at.x,entry97[from].at.y);
    }
#include "party104.inc"
    bool gone104()const{for(int j=mine97();j<end97();j++)if(joined97>>j&1||!unseen97(escorts[j].at-track))return false;return true;}
    // One already in sight keeps her place while the others are dealt theirs.
    void keep104(){kept104.clear();for(int j=mine97();j<end97();j++){auto &s=escorts[j];kept104.push_back({s.at-track,s.yaw,s.headway,{s.watch.work,s.watch.upper,s.sail}});}}
    // What the battle hands back is dealt as if they had never been there; the
    // ships that came to help are put by.
    void aside104(Parting97 &q){
        after104.clear();const int mine=mine97(),a=q.allies;if(a<1)return;
        for(int i=0;i<a;i++)after104.push_back({q.ship[2+mine+i],roll97[mine+foes104()+i],kit111[1+mine+foes104()+i]});
        for(int k=2+mine;k+a<10;k++)q.ship[k]=q.ship[k+a];q.allies=0;
    }
    const int* lord102()const{
        if(foe104.id>=0)return foe104.lord;
        const int *lord=nullptr;double least=1e18;
        for(auto &l:lords102){double d=passage::rel(nav.pos,nav.sea.ports[l[0]].road).len();if(d<least)least=d,lord=l;}
        return lord;
    }
    void commission102(){
        auto &g=*fight;const int *lord=lord102();
        const int *a=ally104.lord;
        for(int k=0;k<g.n;k++){auto &m=metMaster111[k];const int *who=allied97(k)?a:lord;g.captain[k]=allied97(k)||g.side[k]?Duel::Fight::Captain102{who[1],who[2],who[3],who[4],who[5]}:Duel::Fight::Captain102{m.gunnery,m.fight,m.luck,0,0,m.steer,m.lead};g.captain[k].who=m.who;memcpy(g.names119[k].text,m.name,40);g.order111b[k]=!g.side[k]&&!allied97(k)?m.order:0;}
        g.tale103=metTale103;g.solo105.fought=metDuels103;g.lookout111=metLookout111;copy_n(metTired111,3,g.tired111);
        if(fortMet>=0)g.captain[g.shore104.seat]={};
        if(g.log)fprintf(stderr,"SIDES102 %d %d\n",int(count_if(g.side+2,g.side+g.n,[](int s){return !s;})),g.n);
        if(g.log)fprintf(stderr,"CAPTAIN102 port=%d gunnery=%d fight=%d luck=%d way=%d prey=%d\n",lord[0],lord[1],lord[2],lord[3],lord[4],lord[5]);
    }
    // 打着仗换了岗（原版一样，当场算数）：船上的名单、管炮、掌舵、管扑火的、了望手，照内核新给的重抄。僚舰的船长顺手也抄
    void restaff118(const vector<Soul105> &souls,const vector<Duel::Master111> &masters,int look){
        auto &g=*fight;auto &a=g.solo105.all;vector<Duelist105> hands;int me=-1;
        for(auto &s:souls){a.faces[s.d.id]={s.bust,s.name};if(s.d.post<0)continue;if(s.me)me=int(hands.size());hands.push_back(s.d);}
        if(me<0||g.result)return;g.restaff105(hands,me);
        for(int k=0;k<2+ours97-allies97;k++)if(k!=1&&(k?k-1:0)<int(masters.size())){const auto &m=masters[k?k-1:0];auto &c=g.captain[k];c.gunnery=m.gunnery;c.fight=m.fight;c.luck=m.luck;c.steer=m.steer;c.lead=m.lead;c.who=m.who;}
        if(g.captain[0].gunnery>0)for(auto &s:g.said119)if(s.line==Duel::Slack119)s.who=-1;      // 炮手派上了，“旗舰没派炮手”还没说出口的就不说了
        g.lookout111=metLookout111=look;if(g.log)fprintf(stderr,"STAFF118 %.3f 炮术 %d 掌舵 %d 扑火 %d 了望 %d\n",g.clock,g.captain[0].gunnery,g.captain[0].steer,g.captain[0].lead,look);
    }
    // The other fleet, as the battle takes her over.
    // `lead` seconds ahead of now: the time it takes to put the battle up.
    Meeting97 meeting97(int weather,float lead=0)const{
        Meeting97 m{};const int mine=mine97(),foes=foes104(),aid=foe104.sworn||ally104.id>=0?friendly104:0;
        auto f=bearing(p.yaw),r=across(f);const float war=float(nav.haste/helm120::brisk());      // 我们这边的一秒换成战钟的秒
        auto put=[&](int k,unsigned code,const Escort *s){
            m.ship[k].way=(s?s->headway:float(nav.speed/sea97))*war;
            m.ship[k].code=code;const int seat=s?int(s-escorts)+1:0;m.ship[k].scars=wounds98[seat];m.ship[k].scars.men=books[seat][Chart::slot[code]].crew.current;m.ship[k].fit=gear111(seat);if(seat<=mine)m.ship[k].master=seat<int(masters111.size())?masters111[seat]:seat?Duel::Master111{82,80,61,0,80}:Duel::Master111{0,80,0,0,80};
            else{auto &t=m.ship[k].master;const auto &f=seat>mine+foes?ally104:foe104;strlcpy(t.name,kit111[seat].name.c_str(),sizeof t.name);t.who=f.soul.empty()?-1:f.soul[0].d.id;}
            if(!s)return;
            auto d=s->at-track+(bearing(s->yaw)*s->headway-f*float(nav.speed/sea97))*float(lead*nav.haste);m.ship[k].ahead=simd_dot(d,f);m.ship[k].abeam=simd_dot(d,r);m.ship[k].turn=remainderf(s->yaw-p.yaw,6.2831853f);
        };
        put(0,Muster::catalogue[p.hull],nullptr);
        if(strangers97)put(1,roll97[mine],&escorts[mine]);
        if(prowler){
            // It rises off whichever beam has the deeper water.
            m.beast=prowler;m.adrift=adrift;snprintf(m.figure,sizeof m.figure,"%s",carvedHere.c_str());auto &s=m.ship[1];s.scars=Duel::Scars98{};
            double room[2];for(int i=0;i<2;i++)room[i]=nav.sea.distance(chart97(track+f*18.f+r*(i?-66.f:66.f)),true);
            s.ahead=18;s.abeam=room[1]>room[0]?-66:66;s.turn=0;
        }
        const bool guard=siege104of.on&&foes>0;      // 出来守的坐平常敌队的座，炮台坐末座
        if(siege104of.on)m.fort=siege104of.port+1,m.arms=siege104of.arms,m.nerve=siege104of.nerve,m.raid=siege104of.raid;
        for(int j=0;j<mine;j++)put(2+j,roll97[j],&escorts[j]);
        for(int j=0;j<aid;j++)put(2+mine+j,roll97[mine+foes+j],&escorts[mine+foes+j]);
        for(int j=1;j<foes;j++)put(1+mine+aid+j,roll97[mine+j],&escorts[mine+j]);
        m.allies=aid;copy_n(ally104.lord,6,m.ally);m.friends=mine+aid;m.enemies=max(0,foes-1)+guard;if(guard)m.ship[1+mine+aid+foes].ahead=3000;m.weather=weather;m.hour=dayLength>0&&!dayRests?hour+lead*24.f/dayLength:hour;skyOut97(m.sky,lead);
        auto on=nav.pos+passage::unit(nav.course)*(nav.speed*nav.haste*lead);m.x=on.x;m.y=on.y;m.view=nav.view;m.course=nav.course;m.speed=float(nav.speed/sea97*war);
        m.told=foe104.id>=0&&!prowler&&(!m.fort||guard);copy_n(foe104.lord,6,m.lord);m.tired[0]=tired103;m.tired[1]=foe104.tired;m.tale=foe104.tale;m.tired[2]=ally104.tired;m.lookout=lookout111;m.duels=duels103;m.identity=identity;auto lens=seenBy97();for(int i=0;i<4;i++){m.lens[i]=lens[i];m.air[i]=p.airOffset[i];m.ripple[i]=p.waveOffset[i];}
        // 没有城（单独试海、走查自己叫来的船队）才用开场世界的人：拉斐尔和那支队的提督。打炮台、打海怪时对面本来就没有船队编号，不能拿它当“没有城”：
        // 以前这么认，我方的人整个换成了拉斐尔，玩谁都是他喊“我们胜利了”（内测 某位玩家）；船上的真人也不在，炮击一个都伤不着
        auto souls=ours105;souls.insert(souls.end(),foe104.soul.begin(),foe104.soul.end());
        if(foe104.id<0&&(!life103||(!prowler&&!m.fort))){souls.clear();for(int k=0;k<2;k++){int id=k?chief105[fleet102()]:0;if(id<0||id>=People105)continue;Soul105 s{roster105[id],face105[id].bust,!k,{}};s.d.post=-k;strlcpy(s.name,face105[id].name,sizeof s.name);souls.push_back(s);}}
        for(auto &s:souls)if(m.souls<64&&(s.d.post>=0||(!prowler&&(!m.fort||guard))))m.soul[m.souls++]=s;      // 打海怪、打炮台时对面没有提督
        m.tide=p.t+phase97+.82f*lead;
        m.wind=wind;m.gust=windGain;m.sail=float(clamp(nav.sail,.55,1.));hush112();
        return m;
    }
    // Our own ships as the town's yard left them, by seat: guns and batteries,
    // plating, chase pieces, ram, figurehead, yards and berths. Strangers, and
    // a voyage that has not been in a town, are fitted as before.
    Duel::Fit103 fits103[crowd97]{};int shaped103[crowd97]{};
    // 我方各船谁管着，了望手枪法如何。城里没说的时候空着
    vector<Duel::Master111> masters111;int lookout111=0;
    const Duel::Fit103& gear111(int slot)const{return !duel&&stranger97(slot)?kit111[slot].fit:fits103[slot];}
    bool wears103(int figure)const{for(auto &b:hold103)if(b.fit.any()&&b.fit.figure==figure)return true;return false;}
    void refit103(){for(auto &f:fits103)f={};for(int k=0;k<min(seats97,int(hold103.size()));k++)fits103[k]=hold103[k].fit;}
    void fitOut103(int slot,int h){
        auto &f=gear111(slot);int &was=shaped103[slot];
        if(was&&(!f.any()||was!=h+1)){books[slot][was-1].input.read(slot);was=0;}
        if(!f.any())return;
        auto &in=books[slot][h].input;in.banks=f.banks;in.required=f.need;in.capacity=f.cap;was=h+1;
        ends97[slot]=f.ends();
        if(Yard::enabled(h)){
            // Yards the model cannot show give way to her stock ones; the guns stay.
            auto rig=f.rig();if(!Yard::legal(h,rig))rig=(Yard::stock(h)&0xfff)|(rig&~0xfffu);
            locker.item[slot][Yard::key(h)]=Yard::legal(h,rig)?rig:Yard::ends(Yard::stock(h),f.ends());
        }
    }
    // In the battle's own sea: take over the voyage's place, wind and ships.
    // She is given three seconds to gather way, so start that much astern.
    Duel::Master111 metMaster111[seats97]{};float metWay97[seats97]{};int metTired111[3]{},metLookout111=0,metDuels103=0;bool metTale103=false;
    passage::V goal97;simd_float2 seen97[seats97]{};
    void meet97(const Meeting97 &m){
        elapsedVoyage=m.sky[0];hour=m.hour;skyIn97(m.sky);
        beastMet=m.beast;adriftMet=m.adrift;carvedMet=m.figure;fortMet=m.fort-1;fortArms=m.arms;fortNerve=m.nerve;raidMet=m.raid;
        beastShore=[this](simd_float2 at){
            const double near=nav.sea.distance(chart97(at),true);if(near>30)return simd_float2{};
            simd_float2 out{};for(int i=0;i<12;i++){auto go=bearing(i*.5236f);out+=go*float(nav.sea.distance(chart97(at+go*16.f),true)-near);}
            const float l=simd_length(out);return l>.01f?out*(Duel::sat(float(30-near)/18.f)/l):simd_float2{};
        };
        beastRoom=[this](simd_float2 at,simd_float2 *out){
            const auto q=chart97(at);const double d=sound114(q);if(!out||d>40)return float(d);
            const auto e=passage::seaEye({sound114(q+passage::V{3,0})-sound114(q-passage::V{3,0}),sound114(q+passage::V{0,3})-sound114(q-passage::V{0,3})},nav.view);
            const simd_float2 v{float(e.x),float(e.y)};const float l=simd_length(v);*out=l>1e-6f?v/l:simd_float2{0,0};return float(d);
        };
        metTale103=m.tale;metLookout111=m.lookout;metDuels103=m.duels;copy_n(m.tired,3,metTired111);
        met97=true;if(m.told){foe104.id=0;copy_n(m.lord,6,foe104.lord);}ours97=m.friends;allies97=m.allies;copy_n(m.ally,6,ally104.lord);enemy34=m.ship[1].code;theirs97=m.enemies;
        nav.view=m.view;nav.course=nav.order=m.course;nav.cameraRig.reset(m.view);
        met105.assign(m.soul,m.soul+m.souls);if(fight)fight->solo105={};
        goal97={m.x,m.y};nav.pos=goal97-passage::unit(m.course)*(3.*m.speed*sea97);
        nav.lastGap=nav.minimum=nav.sea.distance(nav.pos,true);nav.nearby=-1;
        metYaw97=float(remainder(m.view-m.course,2*M_PI));metMark97=m.identity;metLens97={m.lens[0],m.lens[1],m.lens[2],m.lens[3]};metWind97=m.wind;
        phase97=metTide97=m.tide;metAir97={m.air[0],m.air[1],m.air[2],m.air[3]};metRipple97={m.ripple[0],m.ripple[1],m.ripple[2],m.ripple[3]};metGust97=m.gust;metSail97=m.sail;
        for(int k=0;k<fleet97();k++){
            auto &s=m.ship[k];seen97[k]={s.ahead,s.abeam};metWay97[k]=s.way;wounds98[k]=s.scars;fits103[k]=s.fit;metMaster111[k]=s.master;
            if(s.scars.men)muster.sailors[k][Chart::slot[s.code]]=s.scars.men;
            berths97[k]={s.code,{},s.turn};
        }
        if(m.beast)bear128(m);recall112();lines111(m);
        for(int k=0;k<fleet97();k++)berths97[k].at=seen97[k]-3.f*m.speed*(bearing(berths97[k].turn)-simd_float2{1,0});
    }
    // 海怪仗开场：船头正对着风就走不动，只有挨咬的份。把开场的朝向挪到刚跑得起来的地方，两边挑水宽的；只管开场摆位，开打以后不替玩家转
    void bear128(const Meeting97 &m){
        const auto rig=Duel::Fight::rigOf112(m.ship[0].code,m.ship[0].fit);const int size=Duel::hulls101[m.ship[0].code].size;const Duel::Air112 air{128,max(0,int(lroundf(m.gust*7))-3),0,0};
        auto runs=[&](float yaw){return Duel::flagship112(rig,size,128+int(lroundf(remainderf(yaw-metWind97-float(m.view),2*float(M_PI))*128/float(M_PI))),air,1,1);};
        auto room=[&](float yaw){double near=1e9;for(float d:{40.f,90.f,150.f}){const auto g=bearing(yaw)*(d*sea97);near=min(near,nav.sea.distance(goal97+passage::seaEye({g.x,g.y},m.view),true));}return near;};
        const float was=metYaw97;if(runs(was)>=80)return;
        for(int i=1;i<=64;i++){const float d=i*float(M_PI)/128;const bool l=runs(was+d)>=80,r=runs(was-d)>=80;if(!l&&!r)continue;metYaw97=l&&(!r||room(was+d)>=room(was-d))?was+d:was-d;break;}
        fprintf(stderr,"BEAR128 每拍 %d，挪 %.0f 度，每拍 %d\n",runs(was),remainderf(metYaw97-was,2*float(M_PI))*180/M_PI,runs(metYaw97));
    }
    // Both fleets as the original brings them into a fight: in line ahead, each
    // behind its flagship. The flagships stay where they met. A line bends as
    // little as it must to keep off the land and out of the other one.
    void lines111(const Meeting97 &m){
        auto way=bearing(metYaw97),beam=across(way);
        auto deep=[&](simd_float2 at){auto d=(way*at.x+beam*at.y)*sea97;return nav.sea.distance(goal97+passage::seaEye({d.x,d.y},m.view),true);};
        const int aid=2+ours97-allies97,foes=2+ours97;                  // 友军自成一队，领头的就在它来时的地方
        for(int s=0;s<3;s++){
            const int flag=s==2?aid:s,from=s==2?aid+1:s?foes:2,to=s==1?fleet97()-(m.fort>0):s?foes:aid;if(from>=to||(s==2&&!allies97))continue;
            float best=1e9;simd_float2 at[seats97];float turn[seats97];
            for(int i=0;i<17;i++){
                const float bend=(i+1)/2*(i&1?.0012f:-.0012f);float bad=80*fabsf(bend)*100;simd_float2 q=seen97[flag];float a=m.ship[flag].turn,run=0;simd_float2 w[seats97];float t[seats97];
                for(int k=from;k<to;k++){
                    const float d=astern111(k);for(;run<d;run+=2){q-=bearing(a)*2.f;a+=bend*2;}w[k]=q;t[k]=a;
                    const double room=deep(q);if(room<passage::keel+14)bad+=300+10*float(passage::keel+14-room);
                    for(int j=0;s&&j<fleet97();j++)if((j<from||j>=to)&&j!=flag&&!(s==1&&j>=aid&&j<foes))if(float gap=simd_length(q-seen97[j]);gap<64)bad+=6*(64-gap);
                    if(!s)if(float gap=simd_length(q-seen97[1]);gap<64)bad+=6*(64-gap);
                }
                if(bad<best){best=bad;copy(w+from,w+to,at+from);copy(t+from,t+to,turn+from);}
            }
            for(int k=from;k<to;k++)seen97[k]=at[k],berths97[k].turn=turn[k];
        }
        if(getenv("DUEL_TRACE"))for(int k=0;k<fleet97();k++)fprintf(stderr,"LINE111 %d at=%.1f,%.1f turn=%.2f 岸%.0f\n",k,seen97[k].x,seen97[k].y,berths97[k].turn,deep(seen97[k]));
    }
    // Back from the fight: the same spot, and whoever is still afloat.
    // In the battle's sea: how things stand, for the voyage to go on from.
    Parting97 parting97()const{
        Parting97 q{};auto &g=*fight;
        q.allies=allies97;q.fort=fortMet+1;q.beast=beastMet;q.eaten=g.eaten>0;q.gone=g.departed;q.nips=g.nips;q.was=g.whole<0?g.points102(0):g.whole;
        q.seconds=g.clock;q.result=g.result;q.fate102=g.fate102[g.result==1?g.down120():0];if(q.fort){const int w=g.shore104.seat;q.arms=g.points102(w);q.armsWas=g.stout101(w);q.struck=g.lost[w];q.guard=w>1;}q.x=nav.pos.x;q.y=nav.pos.y;q.course=nav.course;q.speed=velocity;
        for(auto &d:g.solo105.fallen)if(q.hurts<32)q.hurt[q.hurts++]={d.id,d.hp,d.health,d.dazed};copy_n(g.solo105.tired,2,q.tired105);q.duels=g.solo105.played;
        for(int i=0;i<4;i++){q.air[i]=p.airOffset[i];q.ripple[i]=p.waveOffset[i];}
        q.tide=p.t+phase97;q.hour=hour;skyOut97(q.sky,0);hush112();
        auto f=bearing(heading),r=across(f);
        for(int k=0;k<g.n;k++){
            // Prizes go to the side that won the field, and home again if nobody
            // did, or if the beaten flagship got away. The hands found aboard
            // ours join the fleet, with what is in her storerooms.
            auto &s=q.ship[k];const bool fish=g.shipless(k),prize=!fish&&g.fate102[k]==4&&g.result==1+(g.side[k]?0:1)&&!(g.result==1&&g.fate102[1]==6);
            s.lost=g.sinking(k)||prize||fish;s.left=g.points102(k);s.full=g.stout101(k);s.face=g.face102(k);
            s.fate=g.sinking(k)?1:prize?2:g.fate102[k]==6||(g.side[k]&&g.result==1)?3:0;if(g.walled(k))s.fate=g.lost[k]?2:0;s.aided=g.aided102[k];s.order=g.signed111&&g.mine111(k)?order_pack(g.plan111[k].way,g.plan111[k].prey):0;if(static const bool tell=getenv("STREAM_LOG");tell&&s.order){const int to=g.choose111(k);fprintf(stderr,"ORDER111 收场 第 %d 条 签 %d/%d 照着走 %d 找 %d 离她 %.0f 离旗舰 %.0f\n",k-1,g.plan111[k].way,g.plan111[k].prey,g.way111(k),to,to<0?0.f:simd_length(g.b[to].at-g.b[k].at),simd_length(g.b[0].at-g.b[k].at));}   // the beaten stand away
            if(prize&&g.side[k]){q.hands102+=g.men[k];q.purse103|=k==1;}
            s.deeds[0]=g.deeds[k].hits;s.deeds[1]=g.deeds[k].tells;s.deeds[2]=g.deeds[k].sunk;s.deeds[3]=g.outs117[k];
            if(!s.lost){s.scars=Duel::scars98(g,k);s.scars.men=max(1,g.men[k]);}
            const auto &sails=k?escorts[k-1].watch:plan;s.set[0]=sails.work;s.set[1]=sails.upper;s.set[2]=k?escorts[k-1].sail:1;if(!k)continue;
            auto &e=escorts[k-1];auto d=e.at-track;
            s.ahead=simd_dot(d,f);s.abeam=simd_dot(d,r);s.turn=remainderf(e.yaw-heading,6.2831853f);s.way=e.headway;
        }
        return q;
    }
    // Films and checks without a window: the voyage writes the meeting down,
    // the battle starts from it and writes the parting, and the same voyage
    // sailed once more goes on from that.
    template<class T> static bool file97(const char *key,T &v,bool out){
        const char *path=getenv(key);FILE *f=path?fopen(path,out?"wb":"rb"):nullptr;if(!f)return false;
        // One written by an older build is no meeting at all: say so, rather than fight some other battle.
        fseek(f,0,SEEK_END);const long held=ftell(f);rewind(f);if(!out&&held!=long(sizeof(T))){fprintf(stderr,"%s %s 有 %ld 字节，现在的格式是 %zu\n",key,path,held,sizeof(T));exit(2);}
        bool ok=(out?fwrite(&v,sizeof(T),1,f):fread(&v,sizeof(T),1,f))==1;fclose(f);return ok;
    }
    void filmed97(unsigned frame){
        static bool done=false;if(done||!engaged97||roving97)return;done=true;
        auto m=meeting97(mode97);m.demo=true;file97("MEET97_OUT",m,true);
        Parting97 q;if(file97("PART97",q,false)){parted97(q);if(!wiped103)nav.time+=q.seconds;tick103();write103();}
        fprintf(stderr,"MEET97 frame=%d\n",int(frame)-45);
    }
    // Nobody is left. The original ends here and one loads a save: back to the
    // last sailing. Without books there is nothing to go back to but the port.
    bool wiped103=false;
    void sunk103(){
        for(auto &s:wounds98)s=Duel::Scars98{};
        wiped103=true;if(restore103())return;
        nav.pos=nav.sea.ports[nav.last].road;nav.view=nav.sea.ports[nav.last].phi;nav.course=nav.order=nav.view+M_PI;nav.cameraRig.reset(nav.view);
        nav.nearby=nav.last;nav.lastGap=nav.sea.distance(nav.pos,true);nav.dock();
    }
    void parted97(Parting97 q){
        const int mine=mine97(),all=2+mine+max(0,foes104()-1);
        const bool beaten=q.result==2;wiped103=false;
        const float war=nav.beat;nav.pos={q.x,q.y};nav.course=nav.order=q.course;nav.speed=max(0.f,q.speed)*sea97*war;nav.haste=nav.offing();      // 战钟的秒换回来，眼前的快慢接得上
        for(auto &s:q.ship)s.way*=war;nav.lastGap=nav.sea.distance(nav.pos,true);
        nav.manual();nav.sail=1;nav.settled=0;takeTrim(handTrim());lookRound112(true);      // 海战里贴岸能贴得更近（炮击港口），交回来先挪到航行站得住的地方，僚舰跟着她摆
        hunt97=engaged97=false;back98=true;prowler=0;siege104of.on=false;if(q.fort){siege104of.armed=false;if(q.struck)struckAt104=q.fort-1;}
        joined102=0;fallen100=0;for(int k=0;k<=mine;k++){auto &s=q.ship[k?k+1:0];if(!s.lost)fallen100+=max(0,crew100(k).current-s.scars.men);}
        settle103(q,mine,all);
        prizes104(q,mine,all);for(int k=0;k<=trail97;k++)wounds98[k]=Duel::Scars98{};shelf98=0;
        clockBase+=q.sky[0]-elapsedVoyage;elapsedVoyage=q.sky[0];hour=q.hour;skyIn97(q.sky);
        scattered97=true;lies97.clear();
        {const float was=float(remainder(nav.view-nav.course,2*M_PI));auto f=bearing(was),r=across(f);bool led=!beaten;
        for(int k=2;k<2+mine;k++)if(auto &s=q.ship[k];!s.lost){
            if(!led){led=true;continue;}                            // 旗舰没了，她接替
            passage::Column::Hand h;h.at=chart97(track+f*s.ahead+r*s.abeam);h.yaw=nav.course-s.turn;h.way=max(0.f,s.way)*sea97;lies97.push_back(h);
        }
        cast104(q,track,f,r);}
        if(beaten){
            // Her own ship is gone. The next of those still afloat takes the
            // lead and goes on from where she lies. The victors let them go.
            foe104={};ally104={};count=strangers97=friendly104=passing104=0;also104.clear();joined97=1u<<31;range97=1e6f;lull97=60;crewed98=false;
            vector<unsigned> left;int next=-1;
            for(int k=2;k<2+mine;k++)if(!q.ship[k].lost){if(next<0)next=k;else left.push_back(roll97[k-2]);wounds98[next==k?0:left.size()]=q.ship[k].scars;}
            wanted97=left;if(next<0){sunk103();return;}
            const auto &s=q.ship[next];const float was=float(remainder(nav.view-nav.course,2*M_PI));auto f=bearing(was),r=across(f);
            nav.pos=chart97(track+f*s.ahead+r*s.abeam);nav.lastGap=nav.sea.distance(nav.pos,true);
            nav.course=nav.order=nav.course-s.turn;nav.speed=max(0.f,s.way)*sea97;nav.view=nav.course;nav.cameraRig.reset(nav.view);lookRound112(true);
            caravel=Chart::slot[roll97[next-2]];
            return;
        }
        yaw=heading=float(remainder(nav.view-nav.course,2*M_PI));p.yaw=heading;
        unsigned codes[10];for(int k=0;k<all;k++)codes[k]=k==1?roll97[mine]:k<2+mine?roll97[max(0,k-2)]:roll97[k-1];
        Kit111 kits[10]{};for(int k=1;k<all;k++)if(k==1||k>=2+mine)kits[k]=kit111[k==1?mine+1:k];
        int n=0,foes=0;joined97=1u<<31;for(int i=0;i<tows104;i++)joined97|=1u<<(trail97+i);vector<unsigned> left;wounds98[0]=q.ship[0].scars;
        plan.work=q.ship[0].set[0];plan.upper=q.ship[0].set[1];plan.rate[0]=plan.rate[1]=0;
        auto seat=[&](int k){
            auto &s=q.ship[k];auto f=bearing(heading),r=across(f);
            roll97[n]=codes[k];wounds98[n+1]=s.scars;kit111[n+1]=kits[k];dress98(n+1,codes[k],k==1||k>=2+mine);entry97[n]={f*s.ahead+r*s.abeam,heading+s.turn,s.way,{s.set[0],s.set[1],s.set[2]}};joined97|=1u<<n;n++;
        };
        for(int k=2;k<2+mine;k++)if(!q.ship[k].lost){left.push_back(codes[k]);seat(k);}
        for(int k=1;k<all;k++)if((k==1||k>=2+mine)&&!q.ship[k].lost){seat(k);foes++;}
        if(foes)foe104.sworn=foe104.ask=false,foe104.broken=q.result==1&&foe104.id>=0;else foe104={};      // broken：旗舰没了，剩下的散了。原版到这儿就从海上消失，不能再打（cf1a0）；我们让它们自己开走，看得见、点得着，不给开打
        // Those who came to help part company as well, on a course of their own.
        int aid=0;for(auto &a:after104)if(!a.ship.lost&&n<int(trail97)){q.ship[1]=a.ship;codes[1]=a.code;kits[1]=a.kit;seat(1);aid++;}
        if(aid&&!foes){foe104=ally104;foe104.sworn=foe104.come=false;}ally104={};friendly104=foes?aid:0;after104.clear();
        if(aid){float best=-9;auto away=foes?-simd_normalize(entry97[n-aid-foes].at+simd_float2{.01f,0}):simd_normalize(entry97[n-aid].at+simd_float2{.01f,0});for(int h=0;h<24;h++){const double c=h*15*passage::rad;auto go=eye97(c);float good=simd_dot(go,away)+1.4f*reach97(c);if(nav.sea.distance(chart97(track+entry97[n-aid].at+go*150.f),true)<48)good-=3;if(good>best)best=good,allyCourse104=c;}}
        wanted97=left;count=n;passing104=0;also104.clear();strangers97=foes+aid;spared97=strangers97>0;if(!foes)foeCourse97=allyCourse104;range97=1e6f;lull97=75+80*chance97();
        if(foes){
            // They have had enough and stand away.
            foeCourse97=away104(entry97[n-aid-foes].at);fledAt104=elapsedVoyage;
        }
        lens97=float(wanted97.size()>0);                  // 中间隔着一张战报，镜头直接按剩下的船队摆好：带着战场的镜头慢慢移回来，会先露一片空海
        recall112();phase97=q.tide-p.t;for(int i=0;i<4;i++){p.airOffset[i]=q.air[i];p.waveOffset[i]=q.ripple[i];}
        priorCount=max(1,priorCount);
    }
#include "ledger.inc"
