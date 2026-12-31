// 炮击伤到人（原版 de2a0）。包在 Duel::Fight 里，跟在 solorules105.inc 后面：伤记在 solo105.all 各人身上，混战、单挑都跟着弱，打完由 fallen 带回账本。
// 只伤玩家旗舰上的人。一轮炮打中、没打沉，掷 0–99 定是哪种舱，那种舱里有人就挑一个。
// 一场仗头一回：掷 0–100，不小于他的战斗等级就吓懵了（心情变成混乱，剑术略降），掉 10–14 点生命；扛住了照下面的来。
// 往后：掷 0–10，不小于运气的十分之一才伤着，掉 10–14 点生命；没伤病的成轻伤，轻伤成重伤。生命掉光是濒死。
bool shocked118=false;      // 这一仗头一回过了没有
static int cabin118(int r){                                  // 舱室的编号照原程序（12da70 那套）
 static const unsigned char at[20]={12,13,14,15,16,17,18,19,20,5,6,4,3,1,0,0,7,8,2,2};return at[clamp(r,0,99)/5];
}
void wound118(){
 auto &s=solo105;if(s.all.hands.empty()||result||lost[0]||hp[0].hull<=0||men[0]<=0)return;
 const int kind=cabin118(cast117(100));std::vector<Duelist105*> in;for(auto &d:s.all.hands)if(d.berth>=0&&d.post==kind)in.push_back(&d);
 if(in.empty())return;
 auto &d=*in[cast117(int(in.size()))];int what=0;
 if(!shocked118){shocked118=true;if(cast117(101)>=d.nerve){d.dazed=true;what=1;}}
 if(!what&&cast117(11)>=d.quick/10)what=2;
 if(what){
   d.hp=max(0,d.hp-10-cast117(5));if(!d.hp)d.health=4;else if(what==2)d.health=d.health==2?3:d.health?d.health:2;
   auto it=std::find_if(s.fallen.begin(),s.fallen.end(),[&](Duelist105 &o){return o.id==d.id;});if(it==s.fallen.end())s.fallen.push_back(d);else *it=d;
   speak119(what==1?Shock119:Hurt119,d.id);
   refit105();for(auto &q:s.all.hands)if(q.berth>=0&&q.post==5){captain[0].lead=q.command[q.health];break;}      // 管扑火的那位伤了，火也难灭些
 }
 if(log)fprintf(stderr,"WOUND118 %.3f cabin=%d id=%d quick=%d nerve=%d what=%d hp=%d health=%d\n",clock,kind,d.id,d.quick,d.nerve,what,d.hp,d.health);
}
