// Included in Duel::Fight. Smoke is a set of moving lumps that the GPU
// melts into one density field, so overlapping puffs self-shadow and cost
// the same however many layers the eye looks through. Presentation only,
// with its own random stream: nothing here reaches the gunnery.
enum Smog84 {Powder84,Soot84,Dust84,Vapour84};
struct Puff84 {P pos{},v{};float age=0,span=1,near=1,far=1,mass=1,seed=0;int kind=0;};
static constexpr int puffLimit84=1600;
int puffs97()const{return n==2?720:puffLimit84;}
std::array<Puff84,puffLimit84> puffs84;
int haze84=0,hazePeak84=0;
unsigned smokeSeed84=90533;
// A short list of things bright enough to light the smoke from inside.
struct Flare84 {P pos{};float born=-10,power=0,decay=12;};
static constexpr int flares97=64,press97=40;
Flare84 flares84[flares97]{};
unsigned flareCursor84=0;
struct Press84 {V at{};float born=-10,power=0;};
Press84 press84[press97]{};
unsigned pressCursor84=0;
float draw84(){smokeSeed84=smokeSeed84*1664525u+1013904223u;return (smokeSeed84>>8)*(1.f/16777216.f);}
float skew84(){return 2.f*draw84()-1.f;}
float gale84=0;                                   // 眼下风多大，平常约 23.5
void puff84(int kind,P pos,P vel,float span,float near,float far,float mass){
   // 海风把黑烟吹散：没风活满 span，平常风活七成，风越大散得越快。船火一团没风五到九秒，平常风三秒半到六秒，烧得旺的多留两成多
   if(kind==Soot84)span/=1.f+.42f*gale84/23.5f;
   float seed=draw84();
   // A fresh broadside always gets room. When the fires have used up their
   // share, the most faded lump makes way, so no fire ever burns smokeless.
   if(haze84>=puffs97())return;
   if(kind==Soot84&&haze84>=puffs97()-150){
      int old=-1;float most=.5f;
      for(int i=0;i<haze84;i++){auto &e=puffs84[i];float u=e.age/e.span;if(e.kind==Soot84&&u>most){most=u;old=i;}}
      if(old>=0)puffs84[old]={pos,vel,0,span,near,far,mass,seed,kind};
      return;
   }
   puffs84[haze84++]={pos,vel,0,span,near,far,mass,seed,kind};hazePeak84=max(hazePeak84,haze84);
}
void flare84(P pos,float power,float decay){flares84[flareCursor84++%(n==2?24:flares97)]={pos,clock,power,decay};}
// Black powder leaves the bore as a tight, fast column. Its head runs far
// ahead, stalls and rolls up. The tail hangs at the port and is left behind.
void muzzle84(int k,P at,P dir){
   auto &a=b[k];
   float size=a.scale*(.80f+.07f*Chart::heft(gun57[k]));
   P side=simd_normalize(simd_cross(dir,P{0,1,0}));
   P up=simd_cross(side,dir);
   press84[pressCursor84++%(n==2?8:press97)]={at.xz+dir.xz*(2.6f*size),clock,size*1.05f};
   // Reach follows the bore. A light gun throws a short plume, not loose balls.
   float reach=clamp(size,.3f,1.f);
   // A quick jet that thins at once. The ships must stay readable, so a
   // broadside leaves a torn veil for a second or two and never a wall.
   for(int i=0;i<6;i++){
      float run=i/5.f;
      P v=dir*((4.f+14.f*powf(run,.8f))*(.82f+.36f*draw84()))+side*(skew84()*(.8f+2.6f*run))+up*(skew84()*(.5f+1.2f*run)+.6f);
      v*=reach;
      puff84(Powder84,at+dir*((.3f+1.3f*run)*reach),lift(a.vel*.72f,0)+v,1.4f+1.2f*draw84(),
             size*(.26f+.20f*run),size*(.78f+.42f*run+.45f*draw84()*draw84()),.60f);
   }
   flare84(at+dir*(1.7f*size),1.25f*size,17.f);
}
void dust84(int k,P at,V axis,float size,bool iron){
   auto &a=b[k];
   for(int i=0;i<(iron?3:5);i++){
      V out=axis*(3.f+8.5f*draw84())+across(axis)*(skew84()*4.2f);
      puff84(Dust84,at,lift(a.vel*.8f+out,1.6f+6.5f*draw84()),1.1f+1.2f*draw84(),
             .26f*size,size*(.72f+.62f*draw84()),iron?.45f:.70f);
   }
   flare84(at+lift(axis*.8f,.3f),(iron?.72f:.44f)*size,20.f);
}
void plume84(int k,P at,V wind,float heat){
   auto &a=b[k];
   V drift=a.vel*.62f+wind*.16f;
   // The same planks burn on a small boat: her smoke is not to scale.
   float size=.38f+.62f*a.scale;
   // The smoke tells how the ship is burning. One smouldering bed gives a
   // thin wisp; as the beds join up the trail grows thick, broad and dark.
   float blaze=0;for(int j=0;j<6;j++)blaze+=burn53[6*k+j].y;
   blaze=ease51(.25f,2.5f,blaze);size*=1.f+0.42f*blaze;
   puff84(Soot84,at+lift(a.f()*(skew84()*1.1f*a.scale),skew84()*.5f),lift(drift+nose(6.283f*draw84())*(1.9f*draw84()),3.4f+3.6f*heat+2.6f*draw84()),
          (4.9f+3.9f*draw84())*(1.f+.28f*blaze),size*(.85f+.75f*heat)*(.8f+.4f*draw84()),size*(3.3f+1.7f*heat+2.f*draw84()),(0.28f+0.92f*blaze)*(.4f+.6f*heat)*(.7f+.6f*draw84()));
}
void vapour84(P at,V drift,float size,float lifts){
   puff84(Vapour84,at,lift(drift+nose(6.283f*draw84())*(1.4f*size),lifts*(.7f+.6f*draw84())),1.2f+1.1f*draw84(),
          .40f*size,size*(1.0f+1.1f*draw84()),.24f);
}
void smoke84(float dt,V wind){
   gale84=len(wind);
   for(int i=haze84-1;i>=0;--i){
      auto &e=puffs84[i];e.age+=dt;
      if(e.age>=e.span){e=puffs84[--haze84];continue;}
      float u=e.age/e.span,high=sat(e.pos.y*.05f);
      // Smoke has no way of its own: within a breath or two it goes with the
      // wind. Heat carries it up, and as that is spent it levels off.
      float follow=e.kind==Powder84?.46f+.22f*high:e.kind==Soot84?.96f-.55f*expf(-.8f*e.age):.24f;
      float grip=e.kind==Powder84?.55f+3.1f*expf(-2.1f*e.age):e.kind==Soot84?.85f:e.kind==Dust84?2.9f:1.7f;
      float rise=e.kind==Powder84?.42f*(1-u):e.kind==Soot84?5.4f*expf(-.36f*e.age)+.35f:e.kind==Dust84?-.35f:2.6f*(1-u);
      // Neighbouring lumps share an eddy: it depends on place, not on the lump.
      float a=.21f*e.pos.x+.9f*clock+5.f*e.seed,c=.24f*e.pos.z-.7f*clock+3.7f*e.seed,h=.33f*e.pos.y;
      P curl={sinf(c+h)+.5f*sinf(2.1f*h-a),.6f*sinf(a)*cosf(c),sinf(a-h)+.5f*cosf(1.9f*c)};
      float turn=e.kind==Soot84?1.9f:e.kind==Powder84?.75f:.6f;
      P goal=lift(wind*follow,rise)+curl*turn;
      if(e.kind==Soot84){
         // Every lump strays its own way, so the trail opens like a fan.
         float stray=6.2832f*e.seed,far=1.50f*(1.f-expf(-.6f*e.age));
         goal+=lift(across(wind)*(cosf(stray)*far/max(1.f,len(wind))),.55f*far*sinf(stray));
      }
      e.v+=(goal-e.v)*(1-expf(-dt*grip));
      e.pos+=e.v*dt;
      // Smoke spreads along the water instead of sinking through it.
      float floor=.35f*radius84(e);
      if(e.pos.y<floor){e.pos.y+=(floor-e.pos.y)*(1-expf(-6.f*dt));e.v.y=max(0.f,e.v.y);}
   }
}
static float radius84(const Puff84& e){
   float swell=e.kind==Powder84?1.9f:e.kind==Soot84?.55f:3.f;
   return e.near+(e.far-e.near)*(1.f-expf(-swell*e.age))+(e.kind==Powder84?.30f:.16f)*e.age;
}
// Optical strength at the core. A lump thins as it swells, then evaporates.
static float body84(const Puff84& e){
   float u=e.age/e.span,r=radius84(e);
   float open=ease51(0.f,e.kind==Soot84?.35f:.05f,e.age)*(1.f-ease51(e.kind==Powder84?.06f:.42f,1.f,u));
   // The same soot in a bigger lump is thinner soot.
   if(e.kind==Soot84)return e.mass*ease51(0.f,.35f,e.age)*(1.f-ease51(.26f,1.f,u))*2.f/(1.f+.075f*r*r);
   return e.mass*open*min(1.7f,1.55f/(.45f+.42f*r));
}
