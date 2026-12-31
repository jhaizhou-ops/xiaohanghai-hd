// 赶路的快慢，照原程序，自己开和自动航行同一个数（作者 2026-12-24 定）。
// 原版自己开是 d1fd0：看旗舰的帆、桨、风、流、缺不缺人，不看手艺；帆平时摆在自动的角度，玩家自己调帆见 trim120.inc。自动航行是 57580：看操帆手、舵手、测量员的本事，
// 再差也有一天 192 格，顶风也走得动。两条取快的那个：船好风顺靠帆，人好靠手艺。没风的时候只剩 d1fd0 的底速。
// 1/128 格一拍 → 我们每秒几个单位：一天 48 拍，一格 cell/16，一天的钟是 90 个数，倍率是 1 时每秒走 Pilot::Tempo 个。
// 眼前的快慢和海战同一个钟（helm120.h）：海战里每拍走三分之一个 cruise112，一个真秒 Beats 拍；pace120 是照这个快慢，倍率要多少。
// 倍率同时推着日历和别家的船，所以一天走几格、吃多少水粮照原版不变，只是一天过得快。
static constexpr double stride112=48/128.*(passage::cell/16)/90*passage::Pilot::Tempo/.699;
double pace120()const{return helm120::brisk()/helm120::natural(Duel::grid102(p.stow.z));}
int times120()const{return max(1,int(lround(nav.sped(nav.gear)/nav.cruise())));}      // 眼下这一档，是 1 倍的几倍：钮上、字上写的都是它
int helm112=0;                                    // 三名操帆手和舵手的驾驶加测量员的测量，出自账本
float passage112(float heading){
    struct Hull{Duel::Rig112 rig;int size,have,need;};Hull fleet[5];const int n=clamp(int(ledger103?hold103.size():1+wanted97.size()),1,5);bool eagle=false,cursed=false;
    for(int k=0;k<n;k++){
        const unsigned c=code103(k);auto &h=fleet[k];h={Duel::rigs112[c],Duel::hulls101[c].size,1,1};if(k>=int(hold103.size()))continue;
        const auto &b=hold103[k];h.rig=Duel::Fight::rigOf112(c,b.fit);h.have=crew100(k).current;h.need=max(1,b.need);eagle|=b.fit.figure==Duel::Eagle103;cursed|=b.fit.figure==Duel::Afloat103;
    }
    const auto units=[](double a){return int(lround(a*128/M_PI));};
    double x=nav.pos.x/passage::cell;x-=2500*floor(x/2500);const uint8_t flow=seaFlow112[clamp(int(nav.pos.y/passage::cell/50),0,24)][clamp(int(x/50),0,49)];
    const float wind=reckoned?bookWind:this->wind,windGain=reckoned&&!getenv("WIND_GAIN")?bookGain:this->windGain;
    const int mark=hold103.empty()?0:hold103[0].fit.flags,fair=units(remainder(double(heading)-nav.view-wind,2*M_PI)),off=legendOf(mark)==LG_DUTCH?32:fair;      // 荷兰人号当旗舰：风从哪边来都当侧后风
    const bool calm=omen104.state==0x18,rowing=tired103<50;
    const Duel::Air112 air{128,calm?-6:max(0,int(lroundf(windGain*7))-3),(128+(flow&15)*16+64-units(wind))&255,flow>>4};
    auto under=[&](int yard){return Duel::cruise112(fleet[0].rig,fleet[0].size,128+off,air,fleet[0].have,fleet[0].need,1,eagle,cursed,yard,rowing);};
    int v=under(Duel::Best112);
    if(!calm){
        Duel::Canvas112 all{};int rowed=0,have=0,need=0;
        for(int k=0;k<n;k++){const auto &h=fleet[k];const auto w=Duel::canvas112(h.rig,h.size);const int twice=k?1:2;all.a+=w.a*twice;all.b+=w.b*twice;all.c+=w.c*twice;all.d+=w.d*twice;rowed+=h.rig.oars>0;have+=h.have;need+=h.need;}
        all={all.a/(n+1),all.b/(n+1),all.c/(n+1),all.d/(n+1)};int masts=0;for(int m:fleet[0].rig.mast)masts+=m&1;
        v=max(v,128*Duel::crewed112(all,masts,helm112,abs(off),n,rowing?rowed:0,have,need));
    }
    v=trimmed120(v,fair,off,under);
    v+=v*goodPct(mark,GD_WIND)/100;return float(v*stride112);
}
