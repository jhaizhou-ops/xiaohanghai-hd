// 一轮齐射是原版的一发炮弹：瞄着目标此刻的位置打，落在四周一个方块里，横竖各偏出距离的八分之三以内（97030）。
// 飞到时谁离落点近过自己的身量，就打中谁，不分敌我；谁都不挨着就是落水（d4d48）。中了，整轮的伤害一次算清。
// 所以中不中在开炮那一刻就定了；炮弹一颗颗飞过去，只是把这个结果演出来。
struct Salvo111 {int from=0,at=0,to=-1,pieces=1;float points=0;bool home=false,telling=false;V rel{};};   // at 瞄着谁；to 会打中谁，-1 落水；rel 落点离目标多远，到时候量
static constexpr int salvos111=128;                // 装填再快、飞得再久，也绕不完一圈
Salvo111 salvo111[salvos111]{};
unsigned volley111=0,lots111=0x2b41u;int laid111[Ships]{};       // 每条船最近一轮是哪一格
float even111(){lots111=lots111*1664525u+1013904223u;return 2*((lots111>>8)*(1.f/16777216.f))-1;}
int breadth111(int k)const{const int s=finned(k)?2:hulls101[code[k]].size;return s==1?100:s?121:81;}     // 身量，原版单位的平方（12d700）
void lay111(int k,int at,int points,bool telling,int pieces){
 const float range=len(b[at].at-b[k].at)/span102;const int beats=int(range)/4;const float half=1.5f*beats*span102,t=.11f*beats;
 const float x=even111(),y=even111();const V spot=b[at].at+V{x,y}*half;
 Salvo111 s{k,at,-1,max(1,pieces),float(points),false,telling,spot-(b[at].at+b[at].vel*t)};
 float least=24*24;
 if(const int w=shore104.seat;shore104.on&&!side[k]&&!lost[w]){const V gap=(spot-b[w].at)/span102;if(dot(gap,gap)<=least)least=dot(gap,gap),s.to=w;}
 for(int j=0;j<n;j++){
   if(j==k||lost[j]||walled(j))continue;
   const V gap=(spot-b[j].at-b[j].vel*t)/span102;const float own=breadth111(j);
   if(dot(gap,gap)<=own&&own<=least)least=own,s.to=j;
 }
 laid111[k]=volley111%salvos111;salvo111[volley111++%salvos111]=s;
 if(log)fprintf(stderr,"SPOT111 %.4f %d at=%d to=%d range=%.1f points=%d%s\n",clock,k,at,s.to,range*span102,points,telling?" telling":"");
}
// 这一轮的头一颗打到了：记战功，整轮的伤害归它。后面几颗只留弹孔。
bool home111(const Ball &shot){
 auto &s=salvo111[shot.salvo];if(s.home)return false;s.home=true;
 if(log)fprintf(stderr,"HOME111 %.4f %d to=%d points=%.0f\n",clock,s.from,shot.to,s.points);
 deeds[s.from].hits++;deeds[s.from].tells+=s.telling;return true;
}
// 一颗炮弹怎么飞出去。打中瞄着的那条船，就照炮口的方向；不然往该落的地方送。
P send111(int k,int gun,P start,P straight)const{
 const auto &s=salvo111[laid111[k]];const int aim=s.at;if(s.to==foe[k])return straight;
 const float seed=(gun+1)*3.73f+clock*5.319f;
 const auto go=[&](P to,V drift,float slow){float t=slow*len(to.xz-start.xz)/muzzle102();for(int j=0;j<3;j++)t=slow*len(to.xz+drift*t-start.xz)/muzzle102();t=max(.08f,t);return lift((to.xz+drift*t-start.xz)/t,(to.y-start.y)/t+.5f*fall102()*t);};
 if(s.to>=0){                                      // 偏到旁边那一条身上
   if(walled(s.to))return go(stone104(P{10.5f*sinf(seed),4.6f+1.8f*cosf(seed*2.89f),-11}),V{},1);
   auto &d=b[s.to];P mark=lift(d.at,heave(s.to))+(finned(s.to)?P{0,.6f,0}:d.scale*toWorldG(s.to,P{11.f*sinf(seed),top34(s.to,0)*.55f,0}));
   return go(mark,d.vel,1);
 }
 // 落水：离船身留出空，落在远处的要从桅上越过去，越不过去就落在近处
 auto &d=b[aim];const V f=walled(aim)?shore104.along:d.f(),r=across(f);
 const float half=walled(aim)?34.f:finned(aim)?.55f*fish.span:19.f*d.scale,wide=walled(aim)?30.f:finned(aim)?.22f*fish.span+3:7.f*d.scale;
 const float tall=walled(aim)?22.f:finned(aim)?9.f:1.2f+(top34(aim,0)+1)*d.scale;
 const V off=s.rel+f*(6.f*sinf(seed)*d.scale)+r*(2.5f*sinf(seed*2.17f));const V from=start.xz-d.at;
 float x=dot(off,f),y=dot(off,r);const float u=dot(from,f),v=dot(from,r);
 const auto nearer=[&]{if(fabsf(v)*half>fabsf(u)*wide)y=copysignf(wide+3.f+2.f*fabsf(sinf(seed*1.3f)),v);else x=copysignf(half+3.f+2.f*fabsf(sinf(seed*1.3f)),u);};
 if(fabsf(x)<half&&fabsf(y)<wide)nearer();
 for(float slow=1;;slow*=1.12f){
   const P way=go(lift(d.at+f*x+r*y,0),d.vel,slow);const float t=max(.08f,(way.y+sqrtf(way.y*way.y+2*fall102()*start.y))/fall102());
   bool clear=true;for(int i=1;i<24&&clear;i++){const float a=t*i/24;const V q=from+(way.xz-d.vel)*a;if(fabsf(dot(q,f))<half&&fabsf(dot(q,r))<wide)clear=start.y+way.y*a-.5f*fall102()*a*a>tall;}
   if(clear)return way;
   if(t>2.6f){x=dot(off,f),y=dot(off,r);nearer();return go(lift(d.at+f*x+r*y,0),d.vel,1);}
 }
}
