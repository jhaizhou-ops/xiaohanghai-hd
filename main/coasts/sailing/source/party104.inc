// 附近另外一两支船队。原程序最多记着三支，海面上都露面：眼前要打交道的那一支是主队（foe104，追击、宣战、细看说的都是它），
// 别的排在它后头的座位上，各照各的真航向走。撞上哪支、点了哪支、主队走掉了，就换那支上来当主队；换的时候各船留在原处。
struct Also104{Foe104 f;int n=0;double course=0,marked=-1;passage::V shift{};bool spared=false;};
vector<Also104> also104;                                 // 露着面的，先后同座位
vector<Foe104> soon104;                                  // 报来了、还没露面的
double turned104=-9,picked104=-999;                                     // 上回换主队是几时
int first104(int k)const{int j=end97();for(int i=0;i<k;i++)j+=also104[i].n;return j;}
int party104(int j)const{int at=end97();if(j<at)return -1;for(size_t k=0;k<also104.size();k++){at+=also104[k].n;if(j<at)return int(k);}return -1;}      // 这个座位是另外第几支的
int found104(int id)const{for(size_t k=0;k<also104.size();k++)if(also104[k].f.id==id)return int(k);return -1;}
// 连船带位置收起来，再照新的先后发下去
struct Deal104{Also104 a;vector<Entry97> at;vector<unsigned> code;vector<Kit111> kit;vector<Duel::Scars98> scars;};
void pick104(Deal104 &d,int from,int n)const{for(int j=from;j<from+n;j++){auto &s=escorts[j];d.at.push_back(joined97>>j&1?entry97[j]:Entry97{s.at-track,s.yaw,s.headway,{s.watch.work,s.watch.upper,s.sail}});d.code.push_back(roll97[j]);d.kit.push_back(kit111[j+1]);d.scars.push_back(wounds98[j+1]);}}
vector<Deal104> liftAlso104(){vector<Deal104> v;for(size_t k=0;k<also104.size();k++){Deal104 d;d.a=also104[k];pick104(d,first104(int(k)),d.a.n);v.push_back(std::move(d));}count-=passing104;passing104=0;also104.clear();return v;}
Deal104 liftFirst104(){Deal104 d;d.a={foe104,foes104(),foeCourse97,marked104,shift104,spared97};pick104(d,mine97(),foes104());count-=strangers97;strangers97=friendly104=0;foe104={};ally104={};return d;}      // 先收好另外几支再收它
void seat104(const Deal104 &d,bool first){
    const int from=count;for(size_t k=0;k<d.at.size()&&count<trail97;k++){const int j=count++;roll97[j]=d.code[k];dress98(j+1,d.code[k],true);kit111[j+1]=d.kit[k];wounds98[j+1]=d.scars[k];entry97[j]=d.at[k];joined97|=1u<<j;side97[j]=0;astern97[j]=false;}
    const int n=count-from;joined97|=1u<<31;
    if(first){foe104=d.a.f;foeCourse97=d.a.course;marked104=d.a.marked;shift104=d.a.shift;spared97=d.a.spared;strangers97=n;range97=closest97=n?simd_length(d.at[0].at):1e6f;}
    else if(n){auto a=d.a;a.n=n;also104.push_back(a);passing104+=n;}
}
void behind104(const vector<Deal104> &v){for(auto &d:v)seat104(d,false);}
// 换第 k 支上来。正追着谁、说好了要打、友军在场，就不换；force 是撞上了，不由分说
bool front104(int k,bool force=false){
    if(k<0||k>=int(also104.size())||engaged97||(!force&&(also104[k].f.lost||also104[k].spared||hunt97||friendly104||foe104.sworn||foe104.accept||foe104.ask)))return false;
    auto rest=liftAlso104();auto was=liftFirst104();auto to=std::move(rest[k]);rest.erase(rest.begin()+k);was.a.f.sworn=was.a.f.come=was.a.f.ask=was.a.f.accept=false;if(was.at.size()&&was.a.f.id>=0)rest.push_back(std::move(was));
    hunt97=false;seat104(to,true);behind104(rest);turned104=elapsedVoyage;
    static const bool tell=getenv("STREAM_LOG")!=nullptr;if(tell){fprintf(stderr,"FRONT104 %d 其余",foe104.id);for(auto &a:also104)fprintf(stderr," %d",a.f.id);fprintf(stderr,"\n");}return true;
}
// 主队走掉了：另外那几支里挑一支上来，一支也没有就是海面上没人了
void shed104(){
    auto rest=liftAlso104();strike97();if(rest.empty())return;int best=0;for(size_t k=1;k<rest.size();k++)if(worth104(rest[k].a.f,simd_length(rest[k].at[0].at))<worth104(rest[best].a.f,simd_length(rest[best].at[0].at)))best=int(k);
    auto to=std::move(rest[best]);rest.erase(rest.begin()+best);seat104(to,true);behind104(rest);turned104=elapsedVoyage;
}
static double worth104(const Foe104 &f,double range){return range+(f.kind?1e5:0);}      // 先敌对的，再近的
double apart104(simd_float2 at,int but)const{double least=1e9;for(int j=mine97();j<count;j++)if(party104(j)!=but||but==-1)least=min(least,double(simd_length((joined97>>j&1?entry97[j].at:escorts[j].at-track)-at)));return least;}
bool fits104(const Foe104 &f){if(!NSApp)return true;uint64_t hulls=0,plain=0;unsigned fame=0;for(size_t k=0;k<f.hulls.size()&&k<5;k++){const uint64_t h=1ull<<Chart::slot[f.hulls[k]];const unsigned s=k<f.kits.size()?unsigned(shellOf(f.kits[k].fit.flags)):0;hulls|=h;if(s)fame|=1u<<s;else plain|=h;}return foreFleet(hulls,plain,fame);}
// 露面：照它的真方位摆，那边是岸就左右二十度里找水；两支结伴走在一个点上的，错开一段。摆不下就等下一班
bool join104(const Foe104 &f){
    using namespace passage;const int many=min(trail97-count,min(5,int(f.hulls.size())));if(many<1)return false;
    const auto want=shown104(f);const double to=want.angle(),far=want.len()/sea97;double best=1e9,toward=0;simd_float2 at{};
    for(int a=0;a<9;a++)for(int k=0;k<22;k++){
        const double c=to+((a+1)/2)*(a&1?5:-5)*rad,r=k?200.+50*k:far;const V d=passage::unit(c)*(r*sea97);auto o=seaEye(d*(1/sea97),nav.view);const simd_float2 v{float(o.x),float(o.y)};
        if(nav.sea.distance(nav.pos+d,true)<46)continue;const double gap=apart104(v,-1);if(gap<120)continue;
        const double score=60*((a+1)/2)+abs(r-far)+(unseen97(v,60.f)?0:1500);if(score<best)best=score,at=v,toward=c+M_PI;
    }
    if(best>1e8)return false;
    Deal104 d;d.a.f=f;d.a.f.come=false;d.a.course=f.way.len()>1?f.way.angle():toward;auto a=eye97(d.a.course);
    for(int k=0;k<many;k++){auto b=berth97(k)/unit(p.hull);d.at.push_back({at+a*b.x+across(a)*b.y,atan2f(a.y,a.x),6.1f});d.code.push_back(f.hulls[k]);d.kit.push_back(k<int(f.kits.size())?f.kits[k]:Kit111{});d.scars.push_back({});}
    seat104(d,false);if(getenv("STREAM_LOG"))fprintf(stderr,"SAIL104 %d %d ships range=%.0f want=%.0f 另外第 %d 支\n",f.id,many,simd_length(at),far,int(also104.size()));return true;
}
// 量耗时、出图用：CROWD104=几支,多远，五条一支，一字排在前头，和我们同向同速。每趟都一样。真程序里规则内核起来时会把海面清一遍，再加一个数：第几帧摆，往后少了一支就全部重摆（我们停着、它们往前开，几十秒就开出去一支）
void drill104(){
    int n=0;float far=0;if(sscanf(getenv("CROWD104"),"%d,%f",&n,&far)<1)return;strike97();      // 几支,多远,第几拍,1＝头一支说好要打
    static const unsigned roll[3][5]={{15,14,8,20,4},{17,6,13,22,5},{14,23,2,15,8}};
    for(int i=0;i<n&&i<3;i++){Deal104 d;auto &f=d.a.f;f.id=900+i;f.kind=f.tie=6;f.name="走查";if(int s=0;!i&&sscanf(getenv("CROWD104"),"%*d,%*f,%*d,%d",&s)==1)f.sworn=s;const float a=float(M_PI_2)+(i?i==1?.32f:-.32f:0.f);const simd_float2 at=bearing(a)*(far+110*i);
        f.at=chart97(track+at);f.when=nav.time;f.way=passage::unit(nav.course)*(max(1.,nav.speed)/passage::Pilot::Tempo);d.a.course=nav.course;auto h=eye97(nav.course);
        for(int k=0;k<5;k++){f.hulls.push_back(roll[i][k]);auto b=berth97(k)/unit(p.hull);d.at.push_back({at+h*b.x+across(h)*b.y,atan2f(h.y,h.x),6.1f});d.code.push_back(roll[i][k]);d.kit.push_back({});d.scars.push_back({});}
        seat104(d,!i);}
}
// 打港口，守军也出来了：炮台要坐战场最后一个座。守军是新摆的，board104 只上四条，座早留好了；要是早就望见、已经坐下，满员的五条对五条就没有座了，
// 炮台写到座位外头，当场崩（内测 某位玩家）。所以攻港那一刻腾座，和新摆的一个规矩：守军末一条不上。友军也在场就照原地重坐，坐几条由 rally104 留了炮台的座再算
void yield130(){
    const int mine=mine97(),foes=foes104(),aid=friendly104;if(!siege104of.on||foes<1||mine+foes+aid<mates97)return;
    auto rest=liftAlso104();const auto help=ally104;vector<Entry97> at;for(int j=mine+foes;j<mine+foes+aid;j++){auto &s=escorts[j];at.push_back(joined97>>j&1?entry97[j]:Entry97{s.at-track,s.yaw,s.headway,{s.watch.work,s.watch.upper,s.sail}});}
    auto d=liftFirst104();d.at.resize(min(foes,mates97-1-mine));seat104(d,true);if(aid){ally104=help;kept104=at;rally104();}behind104(rest);
}
// 走查用：GUARD104=第几拍,守军几条,友军几条,哪座港。那一拍先摆好已经望见的守军、已经到场的友军，跟着就攻港（内测 某位玩家）
void garrison130(){
    int at=0,foes=5,aid=0,port=58;sscanf(getenv("GUARD104"),"%d,%d,%d,%d",&at,&foes,&aid,&port);strike97();static const unsigned roll[5]={15,14,8,20,4};
    for(int side=0;side<2;side++){const int n=side?aid:foes;if(!n)continue;Deal104 d;auto &f=d.a.f;f.id=side?901:900;f.kind=f.tie=side?0:6;f.name="走查";auto h=eye97(nav.course);const simd_float2 o=bearing(float(M_PI_2)+(side?.6f:-.2f))*(side?300.f:850.f);f.off=passage::seaEye({o.x,o.y},nav.view);
        for(int k=0;k<n;k++){f.hulls.push_back(roll[k]);auto b=berth97(k)/unit(p.hull);d.at.push_back({o+h*b.x+across(h)*b.y,atan2f(h.y,h.x),6.1f});d.code.push_back(roll[k]);Kit111 q;if(side&&forge_seq(SHELL_PEER+k)){q.fit.gun=1;q.fit.flags=shellBits(SHELL_PEER+k);q.fit.need=40;q.fit.cap=120;q.fit.stout=q.hp=80;q.crew=60;}d.kit.push_back(q);f.kits.push_back(q);d.scars.push_back({});}      // 友军：FORGE_TEST 给了图纸的是捏的
        if(!side)seat104(d,true);else{ally104=f;ally104.come=true;foe104.sworn=true;rally104();}}
    auto &q=siege104of;q.port=port;q.arms=2780;q.nerve=17;q.armed=q.on=true;foe104.sworn=foe104.accept=true;yield130();
    const auto m=meeting97(0);fprintf(stderr,"GUARD104 自家 %d 守军 %d 友军 %d｜战场上 友 %d 敌 %d，一共 %d 座，最多 %d%s\n",1+mine97(),foes,aid,m.friends,m.enemies,2+m.friends+m.enemies,seats97,m.enemies<0||2+m.friends+m.enemies>seats97?"　[RED] 坐不下":"");
}
// 走查用：SHELLS104=1，船队一支接一支换着露面，新船壳、旧船型、捏的（FORGE_TEST 摆在 24 往后五格）混着来，每支只待十二拍。船模没备好就去画的，在这儿崩
void shells104(unsigned turn){
    unsigned dice=turn*2654435761u;auto cast=[&](int n){dice=dice*1664525u+1013904223u;return int((dice>>16)%unsigned(n));};strike97();if(turn%5==4)return;
    const int many=1+cast(3);for(int i=0;i<many;i++){Deal104 d;auto &f=d.a.f;f.id=900+i;f.kind=f.tie=6;const float a=float(M_PI_2)+.3f*(i-1);const simd_float2 at=bearing(a)*float(110+cast(3)*200);f.at=chart97(track+at);f.when=nav.time;f.way=passage::unit(nav.course)*2.;d.a.course=nav.course;auto h=eye97(nav.course);
        for(int k=0,n=1+cast(5);k<n;k++){int s=(k+int(turn))%3?1+int(turn+k*5+i*7)%(KEEL_ALL-1):0;if(const int o=SHELL_PEER+(k+int(turn))%5;(k+i)%2&&forge_seq(o))s=o;Kit111 q;      // FORGE_TEST 给了图纸的，隔一条是一条捏的
            unsigned code=s?unsigned(SHELL[s].type):unsigned(cast(34));if(s){q.fit.gun=1;q.fit.flags=shellBits(s);q.fit.need=40;q.fit.cap=120;q.fit.stout=q.hp=80;q.crew=60;}
            auto b=berth97(k)/unit(p.hull);f.hulls.push_back(code);d.at.push_back({at+h*b.x+across(h)*b.y,atan2f(h.y,h.x),6.1f});d.code.push_back(code);d.kit.push_back(q);f.kits.push_back(q);d.scars.push_back({});if(s)fprintf(stderr,"SHELL104 %u %d\n",turn,s);}
        fits104(f);seat104(d,!i);}      // 后台先备一回，和真露面走同一道；不等它备好，考的就是没备好就去画
}
// 只露一支的机器。iPhone 三支量过，过线（交接/交付/附近船队.md）。老手机和安卓没量，先只露一支；THREE_FLEETS=1 量数时放开。ONE_FLEET=1 比着看
static bool lone104(){
#if defined(__ANDROID__)
    static const bool one=getenv("THREE_FLEETS")==nullptr;
#else
    static const bool one=getenv("ONE_FLEET")||(old_phone()&&!getenv("THREE_FLEETS"));
#endif
    return one;
}
void step104(){
    if(strangers97&&foe104.id>=900)return;
    if(nav.berthed||lone104()){soon104.clear();return;}
    for(size_t k=0;k<also104.size();k++)if(also104[k].f.lost){                // 原程序除了名：走出画面才收
        bool gone=true;for(int j=first104(int(k)),e=j+also104[k].n;j<e;j++)gone&=!(joined97>>j&1)&&unseen97(escorts[j].at-track);
        if(gone){auto rest=liftAlso104();rest.erase(rest.begin()+k);behind104(rest);return;}
    }
    if(!strangers97||engaged97||opening97>=0||hush104||joined97)return;      // 刚摆下一支的这一拍不去备下一支：那支的船模正要装
    for(size_t k=0;k<soon104.size();k++){auto &q=soon104[k];if(q.id==foe104.id||found104(q.id)>=0){soon104.erase(soon104.begin()+k);return;}
        if(also104.size()<2&&q.heard>1&&open97>3&&fits104(q)){const auto f=q;soon104.erase(soon104.begin()+k);join104(f);return;}}
    if(elapsedVoyage-turned104<5||also104.empty())return;const bool calm=elapsedVoyage-turned104<20||elapsedVoyage-picked104<90;      // 都不是敌对的，二十秒里不来回换；玩家点的那支留一分半
    // 主队自己换：来了敌对的，或者另一支近得多了
    int to=-1;double best=worth104(foe104,range97*.6)+(spared97||foe104.lost?1e6:0);
    for(size_t k=0;k<also104.size();k++){const auto &a=also104[k];if(a.f.lost||a.spared||(calm&&a.f.kind&&!spared97&&!foe104.lost))continue;const double w=worth104(a.f,simd_length(escorts[first104(int(k))].at-track));if(w<best)best=w,to=int(k);}
    if(to>=0)front104(to);
}
// 走查用：别家的船和谁的船身叠上了（按真船身，比让路用的框窄），叠进去多少
void overlap104(){
    const auto side=[&](int k){return !k?-3:k<=mine97()?-3:party104(k-1);};
    for(int a=0;a<=count;a++)for(int b=max(a+1,mine97()+1);b<=count;b++){
        if(joined97&&((a&&joined97>>(a-1)&1)||joined97>>(b-1)&1))continue;const auto p=hull97(a),q=hull97(b);const auto gap=p.at-q.at;if(simd_length(gap)>40*max(p.size,q.size))continue;float deep=1e9f;
        for(auto x:{p.axis,across(p.axis),q.axis,across(q.axis)}){auto half=[&](const Hull97 &h){return h.size*(13*fabsf(simd_dot(h.axis,x))+4*fabsf(simd_dot(across(h.axis),x)));};deep=min(deep,half(p)+half(q)-fabsf(simd_dot(gap,x)));}
        if(deep>0)fprintf(stderr,"OVER104 %.2f %d %d 叠 %.2f %s\n",elapsedVoyage,a,b,deep,side(a)==side(b)?"同队":"两队");}
}
string who104()const{                                    // 附近不止一支时，纸条上怎么叫它：哪一家的；同一家来了两支就叫提督的名字
    if(also104.empty()||foe104.id<0)return "";bool twin=foe104.crest<0;for(auto &a:also104)twin|=a.f.crest>=0&&a.f.crest/2==foe104.crest/2;
    return twin?foe104.name:clans103[foe104.crest/2];
}
simd_float2 pass104(int k,int j){
    auto &a=also104[k];const int lead=first104(k);auto &flag=escorts[lead],&s=escorts[j];
    if(j==lead&&a.f.lost&&!a.spared&&moor104(a.f,chart97(s.at),a.course))return {0,0};
    if(j==lead)return a.f.id>=0&&!a.f.lost&&!a.spared?guide104(s,a.f,a.course,a.shift,a.marked,a.f.kind==0,k):eye97(a.course)*6.1f;
    return trail104(j,j-lead,flag,s);
}
