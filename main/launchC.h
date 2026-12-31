// 该开火的先记成一份请求，显卡照这一拍的船身、炮门、炮架量出炮口，0.05 秒后和船姿一起读回来，炮弹才离膛（duel50.inc 的 landShots120）
struct RequestC {int k,i;float velocity;};
RequestC requests[60*Ships]{};
int requested=0;
bool useMesh=false;
unsigned mountedC[Ships]={15,7};
Q aimC[Ships][60]{};
float stampC[Ships][60]{};

struct Station {
 float ready=0, due=-1, expiry=-1;
 float yaw=0,pitch=0;
 int rounds=0;
 bool inArc=false,aligned=false,asked=false;       // asked：请求出去了，还没读回来
 float lid=1,since=0;char gate='0';                 // lid：炮门关了几成，全开了接着往下数到 -.5；since：请求哪一刻出去的；gate：眼下卡在哪一关，见 mute120
};
Station portG[Ships][60]{};
unsigned endsG[Ships]{};uint64_t stowG[Ships]{~0ull,~0ull};
float lastOrder[Ships]={-10,-10,-10,-10,-10,-10,-10,-10,-10,-10};
bool pursuit=false;
// All her guns together are the original's one shot, and she has one interval
// for the whole ship. The first gun of a salvo settles what it is worth and
// where it falls. Guns that look elsewhere wait out the interval with the rest.
int faceG[Ships]{};
float laid101[Ships]={-99,-99,-99,-99,-99,-99,-99,-99,-99,-99};
unsigned charge101=0x51c7u;
void salvo101(int k){
 if(float(war)-laid101[k]<reload(k)-.0001f)return;
 laid101[k]=float(war);
 const bool abeam=abs(faceG[k])==1;int pieces=0;
 for(int i=0;i<ship(k).count;i++)if(mountedG(k,i)){
   if(batteryG(k,i)==faceG[k]||portG[k][i].inArc)pieces++;
   else portG[k][i].ready=max(portG[k][i].ready,float(war)+reload(k));
 }
 charge101=charge101*1664525u+1013904223u;
 int points=shot101(clamp(gun57[k],0,5),batteries103(k),abeam,(charge101>>16)%3,temper103(k));
 // A gunner born lucky lands half as much again, once in so many.
 const bool telling=captain[k].luck/10>cast102(100);
 if(telling)points+=points>>1;if(legendOf(fit103[k].flags)==LG_KING)points*=2;
 lay111(k,foe[k],points,telling,pieces);
 if(log)fprintf(stderr,"SHOT101 %.4f %d %s %d / %d%s range=%.1f\n",clock,k,abeam?"abeam":"ends",points,pieces,telling?" telling":"",len(b[foe[k]].at-b[k].at));
}
struct Crown {Q lip,axis,local,bore;};
// 显卡读回来的数只用来修准，不作主。有的芯片着色器编成了、数却算错（骁龙 8 三代，2026-12-29：量炮口那道一错，敌我一炮不响），错了就用下面处理器自己算的
// 船姿：三根轴要是单位长、船还浮着时头朝着她走的方向、别翻过来；不对就当她平平地浮在水面上
static bool sane120(const Sample &m){for(auto *q:{&m.a,&m.b,&m.c})if(!(fabsf(simd_length(q->xyz)-1)<.2f))return false;return fabsf(m.o.y)<60;}
bool upright120(int k,const Sample &m)const{return sane120(m)&&(sinking(k)||lost[k]||(simd_dot(simd_make_float2(m.a.x,m.a.z),b[k].f())>.3f&&m.b.y>.3f));}
void level120(int k){const V f=b[k].f(),s=b[k].side();auto &m=sample[k];m.a={f.x,0,f.y,0};m.b={0,1,0,0};m.c={s.x,0,s.y,0};m.o={0,0,0,0};}
float barrel120[Ships][60]{};P nozzle120[Ships][60]{}; // 炮管多长、炮口偏在耳轴哪边，量船模得来，见 duel50.inc；barrel120 是 −1 的是捏的船，炮口直接看 nozzle120
uint8_t proof120[Ships][60]{};                       // 各门炮上一回显卡量得对不对：1 对 2 不对
P lip120(int k,int i)const{if(barrel120[k][i]<0)return nozzle120[k][i];return pinG(k,i)+nozzle120[k][i]+aimC[k][i].xyz*(barrel120[k][i]>0?barrel120[k][i]:.6f);}
P mouth120(int k,int i)const{return lift(b[k].at,heave(k))+b[k].scale*toWorldG(k,lip120(k,i));}
// 一炮没打就把每门炮卡在哪写进日志：打了十秒还没响，隔十秒再记，最多三回
float mute120=0,second120=0;int muted120=0,own120=0,bent120=0,flat120=0;      // 显卡算错、炮管打歪，各用自己算的炮口打了几炮、船姿当平浮了几回；second120：这一拍真过了几秒，战钟放慢也不跟着慢
void hush120(float dt){
 if(result||muted120>=3||hp[0].fired||clock<10)return;
 mute120-=dt;if(mute120>0)return;mute120=10;muted120++;
 for(int k=0;k<n&&k<3;k++){
   if(shipless(k))continue;
   char gates[61]{};for(int i=0;i<ship(k).count&&i<60;i++)gates[i]=portG[k][i].gate;
   const auto &h=sight[k];const auto &m=sample[k];
   fprintf(stderr,"[炮] 开战 %.0f 秒 第 %d 条打了 %d 炮，对 %d：离 %.0f 够 %.0f，船姿 %s %.2f 秒前，头 %.2f %.2f %.2f 顶 %.2f 浮 %.2f，作废 %d；各门 %s（0 没装 1 船姿旧 2 不朝敌 3 太远 4 够不着角 5 挡着 6 没对准 7 装填 8 炮门 9 等读回 .能打）\n",
     clock,k,hp[k].fired,foe[k],h.range,reach102(k),valid?"有":"没有",sampleAge,m.a.x,m.a.y,m.a.z,m.b.y,m.o.y,blocked,gates);
   for(int i=0;i<ship(k).count;i++)if(portG[k][i].gate>='4'){const auto &st=portG[k][i];const auto d=solutionG(k,i);
     fprintf(stderr,"[炮] 　第 %d 门 指 %.3f %.3f 该 %.3f %.3f 限 %.3f 炮门 %.2f 还差 %.2f 秒\n",i,st.yaw,st.pitch,d.yaw,d.pitch,traverseG(k,i),max(0.f,st.lid),max(0.f,st.ready-float(war))/brisk112());break;}
 }
}
void releaseC(RequestC ask,P start,P direction,P port){
 int k=ask.k,idx=ask.i;
 auto &h=hp[k];auto &a=b[k];auto &m=sample[k];
 if(count>=int(balls.size()))return;
 float speed=ask.velocity;
 auto &st=portG[k][idx];
 if(float(war)+.00001f<st.ready)return;
 float last=stampC[k][idx];
 float interval=reload(k);
 st.ready=float(war)+interval;st.due=-1;st.rounds++;
 if(log)fprintf(stderr,"CLOCKG %.6f %d %d %.6f %.6f %d\n",clock,k,idx,last,st.ready,st.rounds);
 P vel=direction*speed+lift(a.vel,0);
 salvo101(k);
 const auto &round=salvo111[laid111[k]];
 balls[count++]={start,send111(k,idx,start,vel),k,0,round.points/round.pieces,round.to,laid111[k]};
 record56(0,k,idx,start,k);
 if(idx<24)h.firedAt[idx/2]=clock;stampC[k][idx]=clock;h.lastGun=port;
 ++h.fired;
 if(idx<ship(k).sides)wreck[k].shock(float(idx%2?1:-1)*(side[k]?.055f:.091f));
 // The incandescent nozzle is rendered from the mesh. Only the detached
 // dust and sparks become particles. Keep ballistic spread on its own RNG.
 unsigned next=dice;
 for(int n=0;n<1+6*(6+13);n++)next=next*1664525u+1013904223u;
 dice=cosmetic51;
 P side=simd_normalize(simd_cross(direction,P{0,1,0}));
 muzzle84(k,start,direction);
 for(int i=0;i<9;i++){
   P v=direction*(9.f+random()*17.f)+side*(signedRandom()*3.2f)+P{0,signedRandom()*4.4f,0};
   fx(Ember,start,lift(a.vel,0)+v,.126f+random()*.15f,.022f+random()*.024f);
 }
 cosmetic51=dice;dice=next;
 h.flash=.12f;if(!k)kick=.39f;
 if(log)fprintf(stderr,"GUN %.4f %d %d %.4f %.4f %.4f\n",clock,k,idx,m.ports[idx].x,m.ports[idx].y,m.ports[idx].w-m.ports[idx].z);
}
int batteryG(int k,int i)const{
 auto &s=ship(k);
 return i<s.sides?(s.pins[i].z>0?1:-1):s.bank[i]==4?2:-2;
}
float traverseG(int k,int i)const{
 int face=batteryG(k,i);
 // 两舷照原版 def80：左右各 45 度，桨船一样。船头船尾炮原版也是 45 度，我们窄：clear.h 那张不许打穿自家船身的表只算到左右 16 度
 return (abs(face)==1?45.f:rowing(k)?(code[k]==23?11.f:7.f):face==2?13.f:10.f)*pi/180.f;
}
float traverseG(int i)const{return traverseG(0,i);}
P pinG(int k,int i)const{return ship(k).pins[i];}
P localAxisG(int k,int i)const{
 float d=batteryG(k,i)>0?1.f:-1.f;
 float r=ship(k).yaw[i];
 return i>=ship(k).sides?P{d*cosf(r),0,-d*sinf(r)}:P{0,0,d};
}
P rightG(int k,int i)const{return simd_cross(P{0,1,0},localAxisG(k,i));}
bool mountedG(int k,int i)const{
 auto &s=ship(k);
 if(i<0||i>=s.count)return false;
 if(i>=s.sides)return endsG[k]&(1u<<(s.bank[i]-4));
 // Bit 4: no battery, only the middle pair of the first.
 return mountedC[k]&(1u<<s.bank[i])||(mountedC[k]&16u&&(i==2||i==3));
}
// Guns have shot without end and are never knocked out. Only the time it
// takes to load again stands between two rounds.
bool available(int k,int i)const{
 if(!mountedG(k,i)||!valid||sampleAge>=.12f)return false;
 // 显卡说开了就算开；它一直不说，自己数着门早该开了，也算开
 const auto q=sample[k].ports[i];
 return (q.x<.002f&&q.y<=0)||portG[k][i].lid<=-.45f;
}
P toLocalG(int k,P v)const{
 auto &s=sample[k];
 return {simd_dot(v,s.a.xyz),simd_dot(v,s.b.xyz),simd_dot(v,s.c.xyz)};
}
P toWorldG(int k,P u)const{
 auto &s=sample[k];
 return s.a.xyz*u.x+s.b.xyz*u.y+s.c.xyz*u.z;
}
// Direction in a moving ship's frame. The target point moves with the target.
// A barrel outside its stops comes to rest at the stop, never fires there.
#include "model/naval34/clear.h"
bool passageG(int k,int i,float yaw,float pitch)const{
 if(i<ship(k).sides)return true;
 if(!std::isfinite(yaw+pitch)||fabsf(yaw)>traverseG(k,i)+.0001f)return false;
 int x=int(floorf((180.f/pi)*2*yaw))+32;
 int y=int(floorf((180.f/pi)*2*atan2f(tanf(pitch),cosf(yaw))))+32;
 if(x<0||x>=64||y<0||y>=65)return false;
 return !(cover34[code[k]][((i-ship(k).sides)*3)*65+y]&(1ull<<x));
}
struct SolutionG{float yaw,pitch,velocity; bool legal;};
// Shot flies as it does in metres, not in hulls of the flagship: a round that
// covers its reach from the 15 covers the same water from a dhow.
float muzzle102()const{return 64*lens102();}
float fall102()const{return 11.2f*lens102();}
SolutionG target34(int k,int i,float height=0,float lateral=0)const{
 const int it=foe[k];const auto &src=b[k],&dst=b[it];
 P pin=pinG(k,i);
 P rel=lift(dst.at-src.at,heave(it)-heave(k))-src.scale*toWorldG(k,pin);
 const float speed=muzzle102();
 V drift=dst.vel-src.vel;
 const auto& st=portG[k][i];
 float seed=(i+1)*3.73f+st.rounds*5.319f+k;
 // Spread the broadside along the enemy hull. End guns aim down the keel.
 float station=i<ship(k).sides?pin.x*.83f+3.25f*sinf(seed):pin.z*.45f;
 // Lay on the hull as she lies there, bow up and heeled, not on her plan.
 float top=top34(it,station);
 P mark=dst.scale*toWorldG(it,P{station,top*(height>0?height:.51f+.164f*cosf(seed*2.89f)),lateral});
 // Nobody lays a gun on planking he cannot see: never under the water.
 mark.y=max(mark.y,.5f*dst.scale-heave(it));
 // At a fish they aim where its back breaks the water.
 if(finned(it)){const P c=fish.spine(.36f+.16f*sinf(seed));mark=lift(c.xz-dst.at,.25f+.9f*sat(.5f+.5f*cosf(seed*2.89f)));}
 // And at a battery along the parapet, where its guns stand.
 if(walled(it))mark=stone104(P{10.5f*sinf(seed),4.6f+1.8f*cosf(seed*2.89f),-11})-lift(dst.at,0);
 rel+=mark;
 float t=len(rel.xz)/speed;
 for(int j=0;j<3;j++)t=len(rel.xz+drift*t)/speed;
 V lead=rel.xz+drift*t;
 float flight=max(.08f,t-(i>=ship(k).sides?10.f:3.f)*dst.scale/speed);
 float up=rel.y/flight+.5f*fall102()*flight;
 P want=lift(lead*(speed/max(.01f,len(lead))),up);
 P u=toLocalG(k,want);
 float yaw=atan2f(simd_dot(u,rightG(k,i)),simd_dot(u,localAxisG(k,i)));
 float pitch=atan2f(u.y,len(u.xz));
 float limit=traverseG(k,i);
 bool clear=passageG(k,i,yaw,pitch);
 bool ok=clear&&fabsf(yaw)<=limit&&pitch>=-.231f&&pitch<=.311f;
 return {yaw,pitch,simd_length(want),ok};
}
SolutionG solutionG(int k,int i)const{
 auto aim=target34(k,i);
 if(aim.legal||i<ship(k).sides||fabsf(aim.yaw)>traverseG(k,i)+.065f)return aim;
 // A high quarterdeck can obscure the waterline but leave the upper
 // strake in sight. Test actual points on that strake, never clamp a shot
 // onto the bearing stop. Keep both alternate points inside the beam.
 float edge=.43f*beam54(foe[k],0,ship(foe[k]).deck*.85f);
 for(float side:{0.f,-edge,edge}){
    auto alt=target34(k,i,.89f,side);
    if(alt.legal)return alt;
 }
 return aim;
}
static float approachG(float x,float y,float delta){return x+clamp(y-x,-delta,delta);}
void fireControl(float dt,bool demo){
 for(int k=0;k<n;k++){
   if(shipless(k))continue;
   auto &a=b[k],&z=b[foe[k]];auto &h=hp[k];const bool foul=side[k],over=result||lost[k];
   V gap=z.at-a.at;
   V corrected=gap+(z.vel-a.vel)*(len(gap)/muzzle102());
   int hand=dot(corrected,a.side())>=0?1:-1;
   float off=atan2f(-hand*dot(corrected,a.f()),fabsf(dot(corrected,a.side())));
   int end=dot(corrected,a.f())>0?2:-2;
   bool broad=fabsf(off)<.7853982f;
   int face=broad?hand:end;faceG[k]=face;
   float range=len(gap);
   Aim hud{off,range,face,0,false,ranged102(k,range)};
   stowG[k]=~0ull;
   // Every ship fires for herself, the player's too: the original has no such
   // order to give. Only a whale that means no harm is let be until told.
   bool order=!over&&!(beast&&!fish.roused&&(k||calmly||!(demo||bold)));
   float soon=1.e6f;
   int scheduled=0;unsigned long long mask=0;
   for(int i=0;i<ship(k).count;i++){
     Station &st=portG[k][i];
     if(!mountedG(k,i)){st.due=-1;st.inArc=st.aligned=false;st.gate='0';continue;}
     bool selected=batteryG(k,i)==face || fabsf(ship(k).yaw[i])>.4f;
     bool fresh=valid&&sampleAge<.12f&&!over;
     auto dest=solutionG(k,i);
     float lim=traverseG(k,i);
     float age=stampC[k][i]>0?clock-stampC[k][i]:100.f;
     bool tracking=fresh&&selected&&ranged102(k,range,7.f)&&fabsf(dest.yaw)<lim+.16f;
     bool prepped=tracking&&float(war)>=st.ready-1.54f*brisk112();
     if(prepped||age<.16f)stowG[k]&=~(1ull<<i);
     // 炮门开没开自己数，和 ports.inc 的 portWatch 打仗时一个走法。显卡那份晚一两拍读回来，所以自己数到 0 以后再等 0.3 秒才顶替它，见 available
     {const float past=second120/.82f;st.lid=stowG[k]>>i&1?min(1.f,max(0.f,st.lid)+1.43f*past):max(-.5f,st.lid-1.26f*past);}
     if(st.asked&&clock>st.since+.6f)st.asked=false;      // 请求出去没有回音：别一直等，重新来过
     if(age>=.16f){
       float rate=dt*(useMesh?.83f:9.f);
       float nextYaw=approachG(st.yaw,prepped?clamp(dest.yaw,-lim,lim):0,rate);
       float nextPitch=approachG(st.pitch,prepped?clamp(dest.pitch,-.231f,.311f):0,rate*.78f);
       if(passageG(k,i,nextYaw,nextPitch)){st.yaw=nextYaw;st.pitch=nextPitch;}
       else{
          // Raise clear of a rail before slewing, including on the way home.
          float safe=approachG(st.pitch,.11f,rate*.78f);
          if(passageG(k,i,st.yaw,safe))st.pitch=safe;
          if(passageG(k,i,nextYaw,st.pitch))st.yaw=nextYaw;
       }
     }
     P axis=localAxisG(k,i)*cosf(st.yaw)+rightG(k,i)*sinf(st.yaw);
     axis=axis*cosf(st.pitch)+P{0,sinf(st.pitch),0};
     aimC[k][i]={axis.x,axis.y,axis.z,0};
     st.inArc=fresh&&selected&&hud.inRange&&dest.legal&&!(n>2&&screened97(k,simd_normalize(toWorldG(k,axis).xz),range));
     st.aligned=st.inArc&&fabsf(st.yaw-dest.yaw)<.012f&&fabsf(st.pitch-dest.pitch)<.013f;
     st.gate=!fresh?'1':!selected?'2':!hud.inRange?'3':!dest.legal?'4':!st.inArc?'5':!st.aligned?'6':float(war)<st.ready?'7':!available(k,i)?'8':st.asked?'9':'.';
     if(!st.inArc){st.due=-1;continue;}
     mask|=1ull<<i;hud.bearing=true;
     soon=min(soon,max(0.f,st.ready-float(war)));
     bool clear=available(k,i);
     hud.open+=clear;
     hud.ready+=clear&&st.aligned&&float(war)>=st.ready;
     if(st.due>=0&&float(war)>st.expiry)st.due=-1;
     if(order&&st.due<0&&!st.asked&&float(war)>=st.ready){
       // Only a brief ignition ripple, no magazine lock. A new wave or
       // a turn can cancel an individual pending shot without consuming it.
       if(!clear&&!useMesh){++blocked;continue;}
       if(clear){
         float delay=i>=ship(k).sides?scheduled*.235f:(foul?.060f:.049f)*scheduled;
         st.due=float(war)+delay;st.expiry=st.due+.45f;
         scheduled++;
       }
     }
     if(st.due<0||float(war)<st.due||!st.aligned||!clear)continue;
     st.due=-1;
     RequestC req{k,i,dest.velocity};
     if(useMesh)requests[requested++]=req,st.asked=true,st.since=clock;
     else releaseC(req,lift(a.at,heave(k))+a.scale*toWorldG(k,pinG(k,i)),simd_normalize(toWorldG(k,axis)),pinG(k,i));
   }
   if(scheduled){
     if(float(war)-lastOrder[k]>.92f){h.volleys++;h.side=face;}
     lastOrder[k]=float(war);
     if(log)fprintf(stderr,"SALVO %.4f %d %d %d\n",clock,k,face,scheduled);
   }
   hud.wait=soon==1.e6f?0:soon;
   if(!hud.bearing)hud.side=face;
   sight[k]=hud;
   if(log&&int(clock*5)!=int((clock-dt)*5))
      fprintf(stderr,"SECTOR %.5f %d %.3f %d %llx %d %d %.3f\n",clock,k,atan2f(dot(corrected,a.side()),dot(corrected,a.f()))*180/pi,face,mask,hud.open,hud.ready,hud.wait);
 }
 dist=sight[0].range;
}
