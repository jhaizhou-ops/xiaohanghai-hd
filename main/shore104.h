// A harbour's battery in the enemy flagship's seat, or in the last one when a
// fleet has come out to hold the harbour. Nobody sails it: the host
// lays it where it stands on the shore, and here it fires, takes and gives in
// by the original's rules (dccc0, df2f0, ddea0, d5280). Its strength is the
// harbour's armament. Lengths are the chart's, as the masonry is drawn.
struct Shore104 {
 bool on=false,raid=false;int seat=1;   // raid: we came to attack it, and are let draw up first
 int whole=0,mark=0,nerve=0,target=0,fired=99; // armament as it opened; the point below which the garrison asks itself; what holds it to its guns
 V along{1,0},inland{0,1};                     // on the water, in the battle's axes
 float due=0,smoulder=0;
} shore104;
static constexpr int pieces104=6;
static constexpr float chart104=1/.699f;
bool walled(int k)const{return shore104.on&&k==shore104.seat;}
int down120()const{return shore104.on&&lost[shore104.seat]?shore104.seat:1;}      // 打赢了，倒下的是谁：炮台，还是敌旗舰
bool shipless(int k)const{return finned(k)||walled(k);}
P stone104(P q)const{return lift(b[shore104.seat].at+(shore104.along*q.x+shore104.inland*q.z)*chart104,q.y*chart104);}
// One interval for the whole battery, shorter the better the harbour is armed.
float loads104()const{return .11f*max(1,(549-points102(shore104.seat)/20)/10);}
void open104(int seat,int arms,int whole,int nerve){
 shore104=Shore104{};shore104.seat=seat;shore104.on=true;shore104.whole=max(1,whole);shore104.mark=whole-whole/10;shore104.nerve=nerve;
 hp[seat].hull=100.f*arms/shore104.whole;
}
// Its guns are one shot of the original's, at the first of ours within reach.
void man104(float dt,V wind){
 auto &f=shore104;if(!f.on)return;const int w=f.seat;
 captain[w].gunnery=points102(w)/20+1;
 // Where shot has got in it goes on burning.
 const float hurt=1-hp[w].hull*.01f;f.smoulder-=dt;
 if(hurt>.3f&&f.smoulder<=0){
   f.smoulder=.30f-.12f*hurt;const int at=int(draw84()*(hurt>.55f?3:hurt>.42f?2:1));const float x[3]={9.4f,-11.4f,1.5f};
   puff84(Soot84,stone104({x[at]+1.6f*skew84(),10.2f,5+skew84()}),lift(wind*.16f+nose(6.283f*draw84())*(1.4f*draw84()),3.6f+2.8f*draw84()),6.5f+5.f*draw84(),1.2f,5.2f+2.2f*draw84(),.30f+.42f*hurt);
 }
 if(result||lost[w])return;
 if(f.due<=0)f.due=loads104();
 if(f.fired>=pieces104&&war>=f.due){
   int at=-1;for(int k=0;k<n&&at<0;k++)if(!side[k]&&!lost[k]&&ranged102(w,len(b[k].at-b[w].at)))at=k;
   if(at<0)return;
   charge101=charge101*1664525u+1013904223u;
   const int points=shot101(w,points102(w)/3000,true,(charge101>>16)%3);
   f.fired=0;f.target=foe[w]=at;laid101[w]=float(war);lay111(w,at,points,false,pieces104);f.due=float(war)+loads104();pose=clock+.42f;
   if(log)fprintf(stderr,"SHORE104 %.3f at %d points=%d arms=%d range=%.1f next=%.2f\n",clock,at,points,points102(w),len(b[at].at-b[w].at),f.due-float(war));
 }
 while(f.fired<pieces104&&war>=laid101[w]+.13f*f.fired)shoot104(f.fired++);
}
void shoot104(int i){
 const int k=shore104.target,w=shore104.seat;if(count>=int(balls.size())||lost[k])return;
 const auto &dst=b[k];const float seed=(i+1)*3.73f+laid101[w]*5.319f;
 const P start=stone104({(i-2.5f)*4.9f,7.12f,-13.1f});
 const float x=(i-2.5f)*4.4f+1.8f*sinf(seed),top=top34(k,x);
 P mark=dst.scale*toWorldG(k,P{x,top*(.51f+.164f*cosf(seed*2.89f)),0});mark.y=max(mark.y,.5f*dst.scale-heave(k));
 const P rel=lift(dst.at,heave(k))+mark-start;const V drift=dst.vel-b[w].vel;
 float t=len(rel.xz)/muzzle102();for(int j=0;j<3;j++)t=len(rel.xz+drift*t)/muzzle102();
 const V lead=rel.xz+drift*t;const float flight=max(.08f,t-3.f*dst.scale/muzzle102());
 const P go=simd_normalize(lift(lead*(muzzle102()/max(.01f,len(lead))),rel.y/flight+.5f*fall102()*flight))*muzzle102();
 const auto &round=salvo111[laid111[w]];
 balls[count++]={start,send111(w,i,start,go+lift(b[w].vel,0)),w,0,round.points/round.pieces,round.to,laid111[w]};
 record56(0,w,i,start,1);
 const P dir=simd_normalize(go),beam=simd_normalize(simd_cross(dir,P{0,1,0}));muzzle84(w,start,dir);
 unsigned saved=dice;dice=cosmetic51;
 for(int s=0;s<9;s++)fx(Ember,start,dir*(9.f+random()*17.f)+beam*(signedRandom()*3.2f)+P{0,signedRandom()*4.4f,0},.126f+random()*.15f,.022f+random()*.024f);
 cosmetic51=dice;dice=saved;hp[w].flash=.12f;++hp[w].fired;
}
// A ball against the stone: the body, a bastion at each corner, the houses on it.
bool strikeWall104(Ball &shot,P old){
 const int w=shore104.seat;if(lost[w])return false;
 auto in=[&](P p){
   const V r=(p.xz-b[w].at)/chart104;const float x=fabsf(dot(r,shore104.along)),z=dot(r,shore104.inland),y=p.y/chart104;
   if(y<-1||y>14.6f)return false;
   return y<8?(x<17&&fabsf(z)<12.2f)||fabsf(x-15.4f)+fabsf(fabsf(z)-10.4f)<6.9f:fabsf(z-4.6f)<4.4f&&(x<7||(x<15&&y<11));
 };
 const P go=shot.pos-old;const int n=1+int(simd_length(go)/.4f);
 for(int i=1;i<=n;i++){
   const P p=old+go*(float(i)/n);if(!in(p))continue;
   ++hp[shot.from].hits;auto &wall=hp[w];if(home111(shot)){const int left=points102(w);wall.hull=max(0.f,wall.hull-100.f*salvo111[shot.salvo].points/shore104.whole);chip115(w,left);}wall.hit=.52f;
   record56(1,w,0,p,shot.from);
   const V back=-simd_normalize(shot.vel.xz);dust84(w,p,back,1.7f,true);dust84(w,p,back,1.2f,false);
   unsigned saved=dice;dice=cosmetic51;
   for(int s=0;s<10;s++)fx(Ember,p,lift(back*(4.f+9.f*random())+across(back)*signedRandom()*8.f,2.f+9.f*random()),.22f+.4f*random(),.03f+.04f*random());
   cosmetic51=dice;dice=saved;
   // Each time another tenth is gone they may haul down their flag.
   const int left=points102(w);if(log)fprintf(stderr,"STONE %.3f from=%d bite=%.2f left=%d\n",clock,shot.from,shot.bite,left);
   if(!left)yield104();
   else if(left<shore104.mark){shore104.mark=left-left/10;const int roll=cast102(100);if(log)fprintf(stderr,"ASK104 %.3f left=%d nerve=%d roll=%d\n",clock,left,shore104.nerve,roll);if(shore104.nerve<=roll)yield104();}
   return true;
 }
 return false;
}
void yield104(){const int w=shore104.seat;lost[w]=true;fate102[w]=4;say102(Struck102,w);if(log)fprintf(stderr,"YIELD104 %.3f left=%d of %d\n",clock,points102(w),shore104.whole);}
