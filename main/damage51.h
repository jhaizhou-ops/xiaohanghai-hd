#pragma once
// Included inside Duel. Hits and flooding stay in ship coordinates. Cosmetic
// events use a separate stream so particle counts cannot change shot spread.
inline float ease51(float a,float b,float t){float u=sat((t-a)/(b-a));return u*u*(3-2*u);}
struct Casualty {
 struct Cell {
   float breach=0,water=0,heat=0,point=0;
   float stress=0,moment=0,wash=0,intake=0,burn=0;
 } cell[2][3]; // left/right, stern/waist/bow
 Q holes[16]{};
 int used=0;
 float strain[3]{},fall[3]{},sign[3]{};
 float roll=0,pitch=0,sink=0,load=0,flame=0,down=0;
 float sideMoment=0,foreMoment=0,fallSide=0,fallEnd=0;
 float kick=0,rate=0;
 int broken=0;
 #include "founder.inc"
 // Gravity and retained stays rotate the broken spar. Distinct distributed
 // support and drag from pole and yard probes arrest the fall at the wave.
 struct Hinge52 {
    float theta=0,omega=0,buoy=0,wet=0,peak=0;
    void integrate(float dt,float age,float sink){
       if(age<=.12f)return;
       int n=std::max(1,int(ceilf(120.f*dt)));
       float h=dt/n;
       for(int i=0;i<n;i++){
          float pull=.57f+2.75f*sinf(theta);
          // A deeply submerged heel ultimately carries the rig under.
          float support=1.f-ease51(4.7f,12.f,sink);
          // Torn stays allow a short rebound, never a return to the
          // upright position when the parent section floods.
          // Buoyancy acts through the horizontal moment arm. A
          // nearly upright mast on a sinking bow has little leverage.
          float restraint=max(ease51(.12f,.37f,peak-theta),1.f-ease51(.4f,1.23f,theta));
          float restoring=buoy*support*(1.f-restraint);
          float drag=.29f+wet*(4.f+support*(3.25f+5.7f*fabsf(omega)));
          float accel=pull-restoring-52.f*max(0.f,theta-1.91f);
          omega=clamp((omega+h*accel)/(1+h*drag),-1.3f,2.9f);
          theta+=omega*h;
          if(theta>2.06f){theta=2.06f;omega=min(0.f,omega);}
          peak=max(peak,theta);
          float floor=max(0.f,peak-.4f);
          if(theta<floor){theta=floor;omega=max(0.f,omega);}
       }
    }
 } hinge[3];
 void strike(P local,float side,bool frame=false){
    int slot=local.x>5?0:local.x< -5?2:1;
    recordFrame(local,side,frame);
    auto &c=cell[side>0][2-slot];
    float z=sat((3.5f-local.y)*.32f);
    c.breach+=.06f+.54f*z*z;
    sideMoment+=side*(.42f+z);
    foreMoment+=clamp(local.x/12.f,-1.f,1.f)*(.55f+z);
    c.point=c.heat>0?.76f*c.point+.24f*local.x:local.x;
    c.heat=sat(c.heat+.064f+.068f*(1-z));
    open54(local,side,frame?2:1,(frame?.89f:.74f)+.16f*z);
 }
 // Signed face, then damage class: direct shot, shattered gunport, exit.
 // Retain the fixed 16-record GPU budget. Never let a shot enlarge a
 // distant hole simply because the list is full.
 void open54(P local,float side,int category,float radius){
    int nearest=-1;
    float shortest=1.37f;
    for(int i=0;i<used;++i){
       if(holes[i].z*side<=0)continue;
       float r=hypotf(holes[i].x-local.x,1.36f*(holes[i].y-local.y));
       if(r<shortest){shortest=r;nearest=i;}
    }
    if(nearest>=0){
       auto &h=holes[nearest];
       h.w=min(1.68f,max(radius,h.w+.21f));
       h.z=side*max(fabsf(h.z),float(category));
    }else if(used<16){
       lowerZ[used]=local.z;
       holes[used++]={local.x,local.y,side*category,radius};
    }
 }
 void shock(float impulse){rate=clamp(rate+impulse,-.52f,.52f);}
 void step(float dt,float elapsed,bool dead,float wind,float wave,float hull,float reserve=1.f,const Q* lips=nullptr,const Q* decks=nullptr){
    float torque=0,trim=0,total=0,hot=0;
    float fires[2][3]{};
    for(auto &bank:cell)for(auto &c:bank)c.intake=0;
    for(int i=0;i<used;i++){
       const Q h=holes[i];
       auto &c=cell[h.z>0][h.x>5?2:h.x< -5?0:1];
       float low=h.y-.59f*h.w;
       // With no fresh surface sample, use the local mean water plane.
       float head=wave+sink-h.x*sinf(pitch)+cosf(pitch)*(lowerZ[i]*sinf(roll)-low*cosf(roll));
       if(lips && lips[i].w> -100 && fabsf(lips[i].x-h.x)<.01f &&
          fabsf(lips[i].y-low)<.01f && lips[i].z*h.z>0)head=lips[i].w;
       if(head<=0)continue;
       float wet=sat(head/(h.w*1.18f));
       c.intake+=h.w*h.w*wet*sqrtf(min(2.4f,head))*(.063f+.044f*load);
    }
    for(int side=0;side<2;side++)for(int j=0;j<3;j++){
       auto &c=cell[side][j];
       float sideDir=side?1.f:-1.f;
       float pump=dead?0:.0014f;
       c.water=sat(c.water+dt*((1-c.water)*c.intake-pump));
       // Temporary green water on deck is never recorded as a new breach.
       float over=decks?ease51(.08f,.68f,decks[side*3+j].w):0.f;
       c.wash+=(over-c.wash)*(1-expf(-dt*(over>c.wash?1.3f:2.6f)));
       c.burn+=dt*max(0.f,c.heat-.5f)*.26f;
       // A short strike cannot ignite the opposite battery. Only sustained
       // deck fire can cross the aisle, and it never opens a plank there.
       auto &opposite=cell[1-side][j];
       float neighbor=.034f*opposite.heat*ease51(.25f,1.4f,opposite.burn);
       for(int n:{j-1,j+1})if(n>=0&&n<3)
         neighbor+=cell[side][n].heat*(.061f+.045f*clamp((j-n)*wind,-1.f,1.f));
       float exposure=(neighbor+.079f*c.heat)*(1-c.heat);
       float extinguish=.042f+.17f*c.water+1.9f*ease51(4.6f,7.5f,sink);
       fires[side][j]=sat(c.heat+dt*(exposure-c.heat*extinguish));
       float weight=(c.water+.18f*c.wash)*(j==1?1.f:.78f);
       total+=weight;torque+=sideDir*weight;trim+=(j-1)*weight;
    }
    for(int i=0;i<2;i++)for(int j=0;j<3;j++){
      auto &c=cell[i][j];c.heat=fires[i][j];hot+=c.heat;
      strain[2-j]+=dt*.005f*max(c.heat-.36f,0.f);
    }
    load=sat(total/5.12f);flame=hot/6.f;
    buoyancy(dt,elapsed,dead,torque,trim,reserve,hull);
    float age=dead?elapsed:0.f;
    float accel=-31.f*kick-4.65f*rate;
    rate+=dt*accel;kick=clamp(kick+rate*dt,-.135f,.135f);
    for(int m=0;m<3;m++){
      int zone=2-m;
      float distress=cell[0][zone].stress+cell[1][zone].stress;
      bool attachedEnd=m!=1 && (cuts&(1<<(m==0?1:0)));
      bool tear=attachedEnd&&cutClock(age)>((m==0)==(fallEnd>0)?1.44f:2.8f);
      // A sound rig heels with the hull. Only a weakened step parts.
      bool buckle=loss!=RollOver && distress>7.5f && age>4.9f+1.5f*m;
      if(!fall[m] && (strain[m]>=1.f || (dead && (tear||buckle)))){
         fall[m]=.001f;broken++;if(!sign[m])sign[m]=fallSide?-fallSide:1.f;
      }
      if(fall[m]>0){
         fall[m]=min(4.f,fall[m]+dt);
         hinge[m].integrate(dt,fall[m],sink);
      }
    }
 }
 float angle(int m)const{
   return sign[m]*hinge[m].theta;
 }
};
