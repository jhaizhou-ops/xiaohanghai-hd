// 僚舰一字长蛇（算法在 column.hpp，海图坐标）。这里管三件事：谁在哪个座位、停船时身后躺哪儿、换成画面里的位置给 fleet.inc。
passage::Column line97;
passage::Tow tugs104[Tows104];                              // 俘来拖着的，排在队尾，见 tug104.inc
vector<passage::Column::Hand> lies97;                       // 打完一仗各船散在哪儿，归队从那里起
bool scattered97=false,seated97=true;
double half97(int j)const{if(made112(j+1))return passage::GiveWay::flagHalf*long112(j+1);return passage::GiveWay::flagHalf*unit(Chart::slot[roll97[j]])/unit(p.hull);}
double lying97(passage::V at,double yaw,double h)const{      // 一条船停在这儿碍不碍事，0 是宽敞
    const passage::Hull me{at,passage::unit(yaw),h,h*passage::GiveWay::flagBeam/passage::GiveWay::flagHalf};
    const double room=beach114(me)-Shore114-2;return (room<0?40-6*room:0.)+(clear112(me,2)?0.:45.);
}
// 躺在跟前的船，起锚挑方向、掉完头选路都要避开，所以掉头期间也得报；叫她们堵死了往后倒的时候也报，倒完重排的航线才绕得开
void lies120(){
    nav.lies.clear();line97.boats.clear();if(nav.berthed||nav.swing||line97.leaving||nav.back>0){for(auto &h:line97.line)nav.lies.push_back({h.at,h.yaw,h.half});for(auto &o:giveWay.moored)if(!o.id&&passage::rel(o.hull.at,nav.pos).len()<560){nav.lies.push_back({o.hull.at,o.hull.axis.angle(),o.hull.half});for(double u:{-.7,0.,.7})line97.boats.push_back(o.hull.at+o.hull.axis*(o.hull.half*u));}}
}
// 海面还没露出来（从城里出来、读档停在港里），或者海图正盖着：整队摆成船头朝外，起锚直着就走。to 是选好的去处，没选是 -1
bool veiled97=false;
void faceOut97(int to=-1){
    veiled97=false;if(nav.last>=97||(!nav.berthed&&!line97.out))return;      // 自家大本营和村子不动：那儿的镜头、店门照泊位排的
    vector<double> half;for(int j=0;j<int(wanted97.size())&&j<mates97;j++)half.push_back(passage::GiveWay::flagHalf*unit(Chart::slot[wanted97[j]])/unit(p.hull));
    vector<passage::V> boats;for(auto &o:giveWay.moored)if(!o.id)boats.push_back(o.hull.at);
    const double began=CACurrentMediaTime(),wish=to<0?0:nav.heads(to);passage::V at;double yaw;
    if(!line97.face(nav.sea,nav.sea.ports[nav.last].road,half,[&](passage::V q,double a,double h){return lying97(q,a,h);},boats,at,yaw,to<0?nullptr:&wish))return;
    nav.face(at,yaw);seated97=false;lies120();
    fprintf(stderr,"[朝外] %s 朝 %.0f 度，离泊位 %.0f，僚舰 %zu 条，挤 %.0f，小船 %zu，%.1f 毫秒\n",nav.sea.ports[nav.last].id.c_str(),yaw*57.29578,passage::rel(at,nav.sea.ports[nav.last].road).len(),half.size(),line97.poor,boats.size(),1000*(CACurrentMediaTime()-began));
}
void lineUp97(){
    const bool out=line97.out&&!leapt97();
    vector<double> half;for(int j=0;j<mine97();j++)half.push_back(half97(j));
    if(scattered97&&lies97.size()==half.size()&&half.size()){
        for(size_t j=0;j<half.size();j++)lies97[j].half=half[j],lies97[j].seat=int(j);
        line97.gather(nav.sea,nav.pos,nav.course,lies97);
    }else if(leapt97()||!line97.enlist(half))line97.moor(nav.pos,nav.course,half,[&](passage::V at,double yaw,double h){return lying97(at,yaw,h);},nav.automatic?nav.rail.get():nullptr);
    line97.out=out;scattered97=false;lies97.clear();
}
// 旗舰换了地方，或在原地换了朝向（进港、出城、读档、排航线）：身后那条水重铺
bool leapt97()const{return !line97.laid()||passage::rel(nav.pos,line97.now).len()>20+3*nav.speed*nav.haste*p.dt||fabs(passage::delta(nav.course,line97.head))>.35;}
void follow97(float dt){
    if(seated97||leapt97()||int(line97.line.size())!=mine97()){lineUp97();seated97=false;}
    else{
        if(nav.swing&&!line97.pivot&&nav.speed<=.5)line97.unmoor(nav.order);
        if(line97.pivot&&nav.speed>.5)line97.underway(nav.pos,nav.course,nav.order);
        line97.hulks.clear();for(int i=0;i<tows104;i++)if(tugs104[i].adrift)line97.hulks.push_back(passage::Column::hull(tugs104[i].h.at,tugs104[i].h.yaw,tugs104[i].h.half));
        line97.towed.clear();for(int i=0;i<tows104;i++)if(tugs104[i].laid&&!tugs104[i].adrift)line97.towed.push_back(passage::Column::hull(tugs104[i].h.at,tugs104[i].h.yaw,tugs104[i].h.half));
        line97.watch(nav);line97.lay(nav.pos,nav.course);line97.drive(dt*hold104,nav.speed,nav.haste,&nav.sea);
    }
    lies120();
    line97.tell(nav);tug104(dt*hold104);
    static const bool tell=getenv("LINE_LOG")!=nullptr;       // 旗舰和每条僚舰：海图位置、朝向、转速、在不在画面里
    if(tell){fprintf(stderr,"LINE97 %.3f %.3f %.5f %.3f %.3f",nav.pos.x,nav.pos.y,nav.course,nav.speed,nav.haste);for(auto &h:line97.line)fprintf(stderr," | %d %.3f %.3f %.5f %d %.2f",h.seat,h.at.x,h.at.y,h.yaw,int(!unseen97(rideAt97(h)-track,-8.f)),h.half);fputc('\n',stderr);}
}
// 第 j 条僚舰此刻在画面里的位置和朝向；敌船、友军、战场里的船不归这儿
const passage::Column::Hand *rides97(int j)const{return duel?nullptr:towed104(j)?&tugs104[j-trail97].h:j>=mine97()?nullptr:line97.of(j);}
simd_float2 rideAt97(const passage::Column::Hand &h)const{const auto q=passage::seaEye(passage::rel(h.at,nav.pos),nav.view);return track+simd_float2{float(q.x),float(q.y)}/sea97;}
void ride97(Escort &s,const passage::Column::Hand &h,float dt)const{     // 只差这一步没转：调用的地方接着加 turn*dt
    s.turn=float(-h.rudder);s.yaw+=remainderf(float(nav.view-h.yaw)-s.yaw,6.2831853f)-s.turn*dt;
}
