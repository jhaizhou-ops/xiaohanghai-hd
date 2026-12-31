    // The books are the original's (app/link.h, CoreBooks): ships, hands, gold,
    // water, bread and weariness exist once, in its memory, and here lies a copy
    // to look at. Whatever a fight or a stay in the roads changes is handed over
    // as an order and read back. On disk the rules keep their own saves; `voyage`
    // is only what they do not know: where exactly she lies, how she heads, which
    // coasts are found, and what she looked like last, to raise her at once.
    struct Berth103 {int id=-1,max=0,need=0,cap=0,water=0,food=0,stores=0;Duel::Fit103 fit;};
    bool ledger103=false,own103=false;                // books are kept; the voyage outlives the program
    bool fresh103=false;                              // the rules have no save of this voyage: they have yet to be told what ships she has
    string desk103;                                   // where the voyage is kept
    vector<Berth103> hold103;                         // the flagship, then the k-th of wanted97
    string name103="拉斐尔·卡斯特罗",clan103=clans103[0];int bust103=0;   // who sails, in the original's own words
    long long gold103=30000;
    unsigned life103=0;                               // 这片海摆的是第几位主人的船（CoreBooks.life）。账换了主人就对不上：停下来不判、不记，另造一片；0 是还没跟内核对过
    int duels103=0;                                   // 这一局自己打过几场单挑，见 melee/heft.h
    unsigned cheats103=0;                             // 开着哪几样金手指，见 play/cheat/leap.inc
    int tired103=0,date103=0,day103=0;unsigned seen103=0;      // date: half hours, as the rules have it; day103: the last one written down
#include "../../../model/stocktab.h"
    static constexpr int stores103[34]=STOCK_STORES;
    unsigned code103(int k)const{return !k?Muster::catalogue[caravel]:wanted97[k-1];}
    string slip103(const char *name)const{return desk103+"/"+name;}
    // 一律交给后台写：叫它的人手里多半攥着画面的锁，不能等硬盘（scribe.h）
    void jot103(const char *name,const string &s,bool firm=true)const{static const bool plain=getenv("JOT_NOW")!=nullptr;if(plain)Scribe::one().now(slip103(name),s,firm);else Scribe::one().later(slip103(name),s,firm);}
    // Whole points of durability gone, as the yard counts them.
    int worn103(int k)const{auto &s=wounds98[k];return s.any?clamp(int(ceilf(hold103[k].max*(100.f-s.hp.hull)*.01f-.01f)),0,hold103[k].max-1):0;}
    bool keeps103()const{return ledger103&&!hold103.empty()&&opening97<0;}      // 标题底下那条船不是玩家的，不许盖掉航程
    void write103(bool firm=true)const{if(!keeps103())return;const string s=page103();jot103("voyage",s,firm);if(life103)core_course(life103,s.c_str());}      // 也交内核一份，跟着每一格存（ui/logbook/course.h）
    string page103()const{
        char line[200];string s,found;for(bool b:nav.discovered)found+=b?'1':'0';
        // 我们加的站另写一行 station，last 写最近的老港口：换回没有这一处的旧版，照样读得进，船在原地的海上
        int last=nav.last;if(last>=RULES_SITES){double least=1e9;for(int i=0;i<RULES_SITES;i++)if(const double d=passage::rel(nav.sea.ports[i].road,nav.pos).len();!nav.shut[i]&&d<least)least=d,last=i;}
        snprintf(line,sizeof line,"last %d\nat %.6f %.6f %.6f %d\ntime %.6f\ngold %lld\nfatigue %d\n",last,nav.pos.x,nav.pos.y,nav.course,int(nav.berthed),nav.time,gold103,tired103);s=line;
        for(int k=0;k<int(hold103.size());k++){
            auto &b=hold103[k];auto &f=b.fit;
            snprintf(line,sizeof line,"ship %d %u %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",b.id,code103(k),b.max-worn103(k),b.max,crew100(k).current,b.need,b.cap,b.water,b.food,b.stores,f.gun,f.banks,f.flags,f.figure,f.mast[0],f.mast[1],f.mast[2]);s+=line;
        }
        string towns;for(auto n:stages)towns+=char('0'+n);
        if(nav.last>=RULES_SITES)s+="station "+to_string(nav.last)+"\n";
        snprintf(line,sizeof line,"hour %.4f\n",hour);s+=line;      // 天色几点。旧版不认得这一行，照样读得进
        return s+"found "+found+"\ntowns "+towns+"\n";
    }
    // 每座城在第几档，账本说了算（growth.inc），0 是还没开港：靠不了岸、不算发现、海图上没有。
    // 会长的城变了档就当场重铺
    array<bool,97> ours120{};                          // 哪些城里有自家份额：不能去攻打
    using Towns103=array<unsigned char,97>;
    static Towns103 towns103(const CoreBooks &b){Towns103 a;for(int i=0;i<97;i++)a[i]=(unsigned char)stageFor(b.town[i].open,b.town[i].grown,b.town[i].arms);return a;}
    void towns103(Towns103 to){
        pinned(to);const bool laid=!plans.empty();bool anew=false;for(auto &g:grown)anew|=to[g.city]!=stages[g.city];stages=to;for(int i=0;i<97;i++)nav.shut[i]=!to[i];
        if(laid){if(anew)layTowns();else raiseBatteries104();}
        if(nav.nearby>=0&&nav.shut[nav.nearby]&&!nav.berthed)nav.nearby=-1;
    }
    // 岸上装东西之前先定下来：内核起来了问它；还没起来，接着走的看上回记的；新航程等着剧情的城都还没有
    void foresee103(){
        CoreBooks b;core_books(&b);Towns103 to=stages;const bool plain=duel||(getenv("WORLD_TEST")&&!getenv("SEA_VOYAGE"));
        if(b.seq)to=towns103(b);
        else if(!plain){
            for(auto &g:grown)to[g.city]=0;
            if(const char *keep=getenv("SEA_VOYAGE");keep&&*keep){ifstream in(string(keep)+"/voyage");for(string word;in>>word;)if(word=="towns"&&in>>word)readTowns103(word,to);}
        }
        towns103(to);
    }
    static void readTowns103(const string &s,Towns103 &to){if(s.size()==97)for(int i=0;i<97;i++)if(s[i]>='0'&&s[i]<'4')to[i]=(unsigned char)(s[i]-'0');}
    // Looks at the books anew. A ship that comes back as she was keeps her
    // scars. True if the fleet is another: its hulls are to be raised.
    void met103(const CoreBooks &b){if(b.seq)nav.spy=b.reach;for(int i=0;i<97;i++)if(b.seq){nav.big[i]=b.town[i].big;nav.home[i]=b.town[i].sea;if(b.town[i].met)nav.discovered[i]=true;}}      // 到过的港存档里本来就记着，老存档一打开就认得
    bool take103(const CoreBooks &b){
        seen103=b.seq;if(auto to=towns103(b);(pinned(to),to)!=stages)towns103(to);for(int i=97;i<CHART_SITES;i++)nav.discovered[i]=b.known>>(i-97)&1;for(int i=0;i<97;i++)ours120[i]=b.town[i].ours;nav.ours=ours120;met103(b);if(!b.nShips)return false;
        name103=b.name;clan103=b.house;bust103=b.bust>=0xd3?0xaa:b.bust;gold103=b.gold;tired103=b.fatigue;date103=b.date;cheats103=b.cheats;duels103=b.duels;lookout111=b.lookout;helm112=b.helm;
        owe104(b);masters111.clear();for(int k=0;k<b.nShips;k++){auto &s=b.ship[k];Duel::Master111 m{s.gunnery,s.fight,s.luck,s.steer,s.lead,s.captain};strlcpy(m.name,s.name,sizeof m.name);m.order=s.order;masters111.push_back(m);}
        return berths103(b.ship,b.nShips);
    }
    bool berths103(const RulesShip *in,int n){
        bool moved=n!=int(hold103.size());vector<Duel::Scars98> marks(n);vector<Berth103> now(n);vector<unsigned> codes;
        for(int k=0;k<n;k++){
            auto &s=in[k];auto &b=now[k];b.id=s.id;b.max=s.hpMax;b.need=s.need;b.cap=s.cap;b.water=s.water;b.food=s.food;b.stores=s.stores;
            b.fit.gun=s.gun;b.fit.banks=s.banks;b.fit.flags=s.flags;b.fit.figure=s.figure;copy_n(s.mast,3,b.fit.mast);b.fit.need=s.need;b.fit.cap=s.cap;b.fit.stout=s.hpMax;codes.push_back(s.type);
            if(k<int(hold103.size())&&code103(k)!=codes[k])moved=true;auto &m=marks[k];
            for(int j=0;j<int(hold103.size());j++)if((hold103[j].id==s.id||(hold103[j].id<0&&j==k))&&code103(j)==codes[k]&&hold103[j].max-worn103(j)<=s.hp&&(s.hp<s.hpMax||!worn103(j))){
                m=wounds98[j];if(worn103(j)>s.hpMax-s.hp)m.hp.hull=100.f*s.hp/s.hpMax;break;}      // 船匠一天补上几点：只涨耐久，帆和伤痕照旧；补满了才算新船
            if(s.hp<s.hpMax&&!m.any){m.any=true;m.hp.hull=100.f*s.hp/s.hpMax;}
            m.men=max(1,s.crew);
        }
        hold103=now;refit103();wanted97.assign(codes.begin()+1,codes.end());crewed98=false;caravel=Chart::slot[codes[0]];
        for(auto &s:wounds98)s=Duel::Scars98{};for(int k=0;k<n;k++)wounds98[k]=marks[k];
        gauge103();return moved;
    }
    // The last time she put out, from a port or from a landing, as it was then.
    // The rules keep a save of that moment too: a fleet lost to the last ship
    // goes back to both.
    void keep103()const{if(!keeps103())return;const string s=page103();jot103("voyage",s);jot103("voyage.port",s);if(life103)core_course(life103,s.c_str());}
    bool restore103(){return ledger103&&resume103("voyage.port")&&(write103(),true);}
    // 人进了城，这片海整片放掉，只留下面这些；出港时新造一片，照着接上。钱、船、人在规则内核里，不在这儿。
    struct Berthed103{
        passage::Pilot nav;string desk;bool own;unsigned dice;uint64_t style;decltype(caravel) hull;vector<Berth103> hold;vector<unsigned> mates;Duel::Scars98 marks[crowd97];unsigned life;
        float hour,day,wind,sky[9];bool manual,front,steered;Surge wake;};
    static inline const Berthed103 *leaving103=nullptr;                 // 正要出港的那一份，造的时候认它
    std::unique_ptr<Berthed103> berth103()const{
        std::unique_ptr<Berthed103> b(new Berthed103{nav,desk103,own103,dice97,style97,caravel,hold103,wanted97,{},life103,hour,dayLength,wind,{},manualTime,frontDemo,customWind,surge});
        copy(begin(wounds98),end(wounds98),b->marks);skyOut97(b->sky,0);return b;
    }
    void unmoor103(const Berthed103 &b){
        nav.~Pilot();new(&nav) passage::Pilot(b.nav);ledger103=true;desk103=b.desk;own103=b.own;dice97=b.dice;style97=b.style;caravel=b.hull;hold103=b.hold;wanted97=b.mates;copy(begin(b.marks),end(b.marks),wounds98);crewed98=false;refit103();life103=b.life;
        hour=b.hour;dayLength=b.day;wind=b.wind;customWind=b.steered;manualTime=b.manual;frontDemo=b.front;surge=b.wake;for(int i=0;i<97;i++)nav.shut[i]=!stages[i];elapsedVoyage=b.sky[0];skyIn97(b.sky);veiled97=true;
        day103=int(nav.time/90);date103=int(nav.time/90*48+1e-6);
    }
    // The ports are in place and the pilot stands at one of them: is there a voyage to go on with?
    void open103(){
        if(duel||(getenv("WORLD_TEST")&&!getenv("SEA_VOYAGE")))return;
        if(leaving103){unmoor103(*leaving103);return;}
        ledger103=true;const char *keep=getenv("SEA_VOYAGE");own103=keep&&*keep;
        desk103=own103?keep:string(NSTemporaryDirectory().UTF8String)+"sailing-link-"+NSUUID.UUID.UUIDString.UTF8String;
        [NSFileManager.defaultManager createDirectoryAtPath:@(desk103.c_str()) withIntermediateDirectories:YES attributes:nil error:nil];
        if(own103&&(resume103("voyage")||resume103("voyage.port"))&&access(slip103("voyage.port").c_str(),R_OK))keep103();      // 眼前这份坏了，还有上次出海那份
    }
    static constexpr double DayBreaks=14.5;            // 新开的局、没记过天色的老档，从下午两点半起
    // page103 写的那一页，读回来。末尾没有换行、缺了船位或者哪天发现过哪些地方那一行，是写到一半断掉的，不算
    struct Page103{int last=-1,berthed=0;double x=0,y=0,course=0,time=0,hour=DayBreaks;string found;vector<RulesShip> ships;long long gold=-1;int tired=0;bool built=false;Towns103 towns{};};
    static bool parse103(const string &all,Page103 &p){
        p={};bool placed=false;istringstream lines(all);
        for(string s;getline(lines,s);){const char *line=s.c_str();
            sscanf(line,"last %d",&p.last);if(int at;sscanf(line,"station %d",&at)==1&&at>=RULES_SITES&&at<CHART_SITES)p.last=at;placed|=sscanf(line,"at %lf %lf %lf %d",&p.x,&p.y,&p.course,&p.berthed)==4;sscanf(line,"time %lf",&p.time);if(double h;sscanf(line,"hour %lf",&h)==1&&h>=0&&h<24)p.hour=h;sscanf(line,"gold %lld",&p.gold);sscanf(line,"fatigue %d",&p.tired);if(!s.compare(0,6,"found "))p.found=s.substr(6);if(!s.compare(0,6,"towns "))p.built=true,readTowns103(s.substr(6),p.towns);
            RulesShip v{};v.gun=-1;v.figure=13;if(p.ships.size()<5&&sscanf(line,"ship %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",&v.id,&v.type,&v.hp,&v.hpMax,&v.crew,&v.need,&v.cap,&v.water,&v.food,&v.stores,&v.gun,&v.banks,&v.flags,&v.figure,v.mast,v.mast+1,v.mast+2)>=10&&v.type>=0&&v.type<34&&v.hpMax>0&&v.hp>0)p.ships.push_back(v);}
        return !all.empty()&&all.back()=='\n'&&placed&&!p.found.empty()&&p.last>=0&&p.last<CHART_SITES;
    }
    static string slurp103(const string &from){ifstream in(from,ios::binary);return in?string{istreambuf_iterator<char>(in),{}}:string{};}
    // 泊位后来挪过的港（泗水，2026-12-26 从北岸挪进东湾）：旧存档靠在老地方的，挪到新泊位上接着靠
    void reberth103(Page103 &p)const{if(!p.berthed||p.last<0)return;const auto &s=nav.sea.ports[p.last];if(passage::rel({p.x,p.y},s.road).len()>21)p.x=s.road.x,p.y=s.road.y,p.course=s.phi+M_PI;}
    bool resume103(const char *from){
        Scribe::one().settle();
        const string all=slurp103(slip103(from));if(all.empty()&&access(slip103(from).c_str(),R_OK))return false;
        Page103 p;if(!parse103(all,p)){fprintf(stderr,"LEDGER %s is broken, %zu bytes\n",from,all.size());return false;}
        reberth103(p);
        hold103.clear();if(p.gold>=0)gold103=p.gold;tired103=p.tired;if(p.ships.size())berths103(p.ships.data(),int(p.ships.size()));
        nav.reset(p.last);nav.pos={p.x,p.y};nav.sea.wade(nav.pos);nav.lastGap=nav.minimum=nav.sea.distance(nav.pos);nav.nearby=p.berthed?p.last:-1;
        nav.view=nav.course=nav.order=p.course;nav.cameraRig.reset(p.course);nav.time=p.time;hour=float(p.hour);day103=int(p.time/90);date103=int(p.time/90*48+1e-6);
        for(int i=0;i<int(p.found.size())&&i<CHART_SITES;i++)nav.discovered[i]=nav.discovered[i]||p.found[i]=='1';
        if(p.built){if(pinned(p.towns);p.towns!=stages)towns103(p.towns);}
        if(p.berthed)nav.dock();veiled97=p.berthed;
        fprintf(stderr,"LEDGER goes on from %s, day %d, gold %lld, %d ships\n",nav.sea.ports[p.last].id.c_str(),1+int(p.time/90),gold103,int(hold103.size()));
        return true;
    }
    // 换了主人：刚读的那份档，船摆到它存的时候那儿。out：在海上存的；不然就停在账本说的那座港。
    // 跟着那一格存的那一页（course.h）说得最细：朝向、靠没靠着、发现过哪些港。老档没有这一页，航程文件要是同一趟的就用它；都没有，照账本的船位摆，发现过的港从头记，绝不沿用上一位的。
    // 日子、船位永远以账本为准：页上写的离账本太远就只取发现过的港。差一天最多让出五十格，另留十二格给靠港时锚地和城的距离
    void place103(const CoreBooks &b,bool out){
        nav.sea.dig(canalsOpen(b));                         // 先照这份档把运河开好、关好，再看船脚下是不是水：反过来，好好停在运河里的船也会被挪走
        const passage::V at{b.x/16*passage::cell,b.y/16*passage::cell};Page103 p;char *kept=core_course_kept();const char *how="这一格自己的那一页";bool own=kept&&parse103(kept,p);free(kept);
        auto days=[&]{return fabs(p.time/90-b.date/48.);};auto near=[&]{return days()<3&&passage::rel(at,{p.x,p.y}).len()<(12+50*days())*passage::cell;};
        if(!own){how="航程文件";own=parse103(slurp103(slip103("voyage")),p)&&near();}
        const bool here=own&&near();if(here)reberth103(p);auto &n=nav;n.reset(out&&here?p.last:b.port>=0&&b.port<97?b.port:n.last);n.discovered.fill(false);n.discovered[n.last]=true;
        met103(b);if(own)for(int i=0;i<int(p.found.size())&&i<CHART_SITES;i++)n.discovered[i]=n.discovered[i]||p.found[i]=='1';
        hour=float(own?p.hour:DayBreaks);n.time=b.date/48.*90.;n.manual();n.speed=0;n.sail=1;
        if(!out)n.dock();
        else if(here){n.sea.wade({p.x,p.y});n.pos=p.berthed?passage::V{p.x,p.y}:n.sea.afloat({p.x,p.y},passage::keel);n.view=n.course=n.order=p.course;n.cameraRig.reset(p.course);n.nearby=p.berthed?p.last:-1;if(p.berthed)n.dock();}
        else{n.nearby=-1;n.pos=n.sea.afloat(at);}
        n.lastGap=n.minimum=n.sea.distance(n.pos);veiled97=n.berthed;for(auto &s:wounds98)s=Duel::Scars98{};take103(b);life103=b.life;day103=int(n.time/90);
        fprintf(stderr,"TURNED to %.0f %.0f, day %d｜%s｜船在 %.1f,%.1f %s 近 %d\n",b.x,b.y,1+b.date/48,!own?"只有账本":here?how:"页上的船位不对，只取发现过的港",n.pos.x/passage::cell*16,n.pos.y/passage::cell*16,n.berthed?"靠着":"在海上",n.last);
    }
    // A new voyage: the ships that lie here, fitted out as the original does.
    void begin103(){
        if(!ledger103||!hold103.empty()||!style97)return;
        if(wanted97.empty())for(int j=0;j<2;j++)wanted97.push_back(Muster::catalogue[style97>>(6*j)&63]);
        for(int k=0;k<=int(wanted97.size());k++){
            Berth103 b;const unsigned c=k?wanted97[k-1]:Muster::catalogue[caravel];
            b.max=Duel::durability101(c,0);b.need=standardCrew[c].required;b.cap=standardCrew[c].capacity;b.stores=stores103[c];b.water=b.food=50*b.stores;hold103.push_back(b);
            if(!wounds98[k].men)wounds98[k].men=b.need;
        }
        day103=int(nav.time/90);keep103();gauge103();
    }
    int casks103(bool bread)const{int n=0;for(auto &b:hold103)n+=bread?b.food:b.water;return n;}
    int hands103()const{int n=0;for(int k=0;k<int(hold103.size());k++)n+=crew100(k).current;return n;}
    // What the instruments show: whole days, as the harbour reckons them.
    void gauge103(){if(!ledger103||hold103.empty())return;int n=max(1,hands103());nav.casks=casks103(false)*10/n;nav.bread=casks103(true)*10/n;nav.weary=tired103;}
    void tick103(){
        begin103();if(!ledger103||hold103.empty())return;
        if(const int today=int(nav.time/90);today!=day103){day103=today;write103(false);}
        // 内核几时存档海面不知道，天色又走得快：走开不到一分钟就把这一页重交一份，不落盘
        if(static float told=-1;dayLength>0&&life103&&keeps103()&&fabs(remainderf(hour-told,24))>.0125f){told=hour;core_course(life103,page103().c_str());}
    }
    // What the fight brought, for the dispatch.
    long long loot103=0;int stock103=0;
    // Who came back, and what of it. The rules strike off, share out and book it
    // all; here only the ships that are gone are gone at once.
    void settle103(const Parting97 &q,int mine,int all){
        loot103=stock103=joined102=0;extra=paid=towed=0;fill_n(saved,5,0);if(!ledger103||hold103.empty())return;
        RulesOutcome o{};CoreSpoils got{};const bool foes=!q.beast&&(!q.fort||q.guard);o.result=q.result==1?(q.ship[1].lost||q.struck?FIGHT_WON:FIGHT_FLED):q.result==2?FIGHT_LOST:FIGHT_LEFT;o.prisoners=q.hands102;o.duels=q.duels;copy_n(q.tired105,2,o.tired);
        auto end=[](const Parting97::Ship &s){RulesEnd e{};e.fate=!s.lost?SHIP_AFLOAT:s.fate==2?SHIP_TAKEN:SHIP_SUNK;e.hp=max(1,s.left);e.hpMax=s.full;e.crew=s.scars.men;e.aided=s.aided;e.order=s.order;return e;};
        for(int k=0;k<int(hold103.size())&&k<RULES_FLEET;k++)if(k<=mine)o.mine[k]=end(q.ship[k?k+1:0]);else{auto &b=hold103[k];auto &e=o.mine[k];e.hpMax=b.max;e.hp=b.max-worn103(k);e.crew=crew100(k).current;}      // 没来得及上阵的，照旧
        if(foes)for(int k=1,n=0;k<all&&n<RULES_FLEET;k++)if(k==1||k>=2+mine)o.foe[n++]=end(q.ship[k]);
        for(int i=0;i<q.hurts;i++)o.hurt[o.nHurts++]={q.hurt[i].id,q.hurt[i].hp,q.hurt[i].health,q.hurt[i].dazed};
        if(core_settle(foes?foe104.id:-1,&o,&got)){loot103=got.gold;stock103=got.casks;joined102=got.joined;extra=got.extra;paid=got.paid;towed=got.towed;copy_n(got.saved,5,saved);}
        vector<Berth103> left;for(int k=0;k<int(hold103.size());k++)if(o.mine[k].fate==SHIP_AFLOAT)left.push_back(hold103[k]);hold103=left;refit103();
    }
