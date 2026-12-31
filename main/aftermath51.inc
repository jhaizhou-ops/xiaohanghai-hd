// Cosmetic physics is separated from the gunnery random stream.
unsigned cosmetic51=18731;
#include "mast52.h"
P place51(int k,P local)const{
 auto &a=b[k];auto &s=sample[k];
 auto &w=wreck[k];
 auto state=w.fracture(went(k));
 local=section52(local,hullBand52(local.x,state),state,
           Q{w.sink,w.roll+w.kick,w.pitch,0.f});
 P basis=valid?s.a.xyz*local.x+s.b.xyz*local.y+s.c.xyz*local.z:
           lift(a.f()*local.x+a.side()*local.z,local.y);
 return lift(a.at,heave(k))+a.scale*basis;
}
#include "fire53.h"
#include "rig54.h"
#include "blast54.h"
void after51(float dt,V wind){
 unsigned saved=dice;dice=cosmetic51;
 interact52(dt);
 release54();
 glow117(dt);
 for(int k=0;k<n;++k){
    auto &w=wreck[k];auto &a=b[k];auto &h=hp[k];
    bool dead=sinking(k);const float finish=dead?gone[k]:this->finish;
    int before=w.broken;
    // A galley has much less freeboard than a full-height gun deck.
    // Scale the initial immersion, keeping the final plunge independent.
    float reserve=rowing(k)&&code[k]<=30?clamp(ship(k).deck/3.65f,.25f,1.f):1.f;
    bool fresh=wetTime53>=0 && clock-wetTime53<max(.13f,dt*3.25f);
    float scale=max(.01f,a.scale);
    // The pose already includes the deliberate drop of the keel.
    float wave=valid?-heave(k)/scale-w.sink:0;
    w.configure(ship(k).deck,beam54(k,0),ironSkin[k]);
    w.step(dt,finish,dead,dot(wind,a.f())/24.f,wave,h.hull,reserve,
           fresh?lipDepth[k]:nullptr,fresh?wet53+6*k:nullptr);
    if(log&&int(clock*4)!=int((clock-dt)*4)){
      fprintf(stderr,"INGRESS %.4f %d",clock,k);
      for(auto &side:w.cell)for(auto &zone:side)
          fprintf(stderr," %.6f %.6f %.6f",zone.intake,zone.water,zone.wash);
      fprintf(stderr,"\n");
    }
    burnDeck53(k,dt,wind);
    blastStep54(k,dt,wind);
    burnRig54(k,dt,wind);
    if(result&&!dead)for(auto &side:w.cell)for(auto &cell:side)cell.heat*=expf(-.38f*dt);
    // Fire and flooding cost her canvas and looks, never durability: in the
    // original only shot and collision do.
    if(!result&&!dead)h.rig=max(0.f,h.rig-dt*w.flame*.28f);
    if(before!=w.broken&&log)fprintf(stderr,"BREAK %.3f %d %d\n",clock,k,w.broken);
    if(int(clock*18)!=int((clock-dt)*18)){
       // Rising water drives the air of the hold out through the hatches.
       if(dead && finish>1.1f && finish<11.f && random()>.80f){
          P pos=place51(k,P{signedRandom()*9.f,ship(k).deck,signedRandom()*1.3f});
          if(pos.y>.25f && pos.y<4.5f*a.scale){
             for(int j=0;j<6;j++)fx(Water,pos,lift(a.vel+nose(6.2832f*random())*1.3f,2.f+3.6f*random()),.32f+.3f*random(),a.scale*(.08f+.10f*random()));
          }
       }
       if(dead && finish>.68f && finish<16.f){
          for(int j=0;j<3;j++){
            float x=signedRandom()*14;
            float side=j? w.fallSide:-w.fallSide;
            P pos=place51(k,P{x,3.8f,side*3.5f});
            if(pos.y>1.35f || pos.y< -5.f)continue;
            pos.y=.18f;
            V axis=a.side()*side;
            if(random()>.82f&&w.cuts)fx(Plank,pos,lift(axis*1.52f,.2f),6+5*random(),.16f+random()*.22f);
          }
       }
    }
    if(log&&int(clock*4)!=int((clock-dt)*4))fprintf(stderr,"FLOOD %.3f %d %d %.3f %.3f %.3f %.3f %.3f %d %.3f %.3f %.3f\n",clock,k,w.used,w.load,w.flame,w.sink,w.roll,w.pitch,w.broken,w.angle(0),w.angle(1),w.angle(2));
 }
 cosmetic51=dice;dice=saved;
}
void spray51(P at,V dir,float size){
 at.y=.18f;
 for(int i=0;i<7;i++){
    V v=dir*(1.4f+2*random())+across(dir)*signedRandom()*1.7f;
    fx(Water,at,lift(v,(2.5f+5.2f*random())*size),.45f+random()*.55f,.13f+random()*.15f);
 }
 fx(Steam,at,lift(dir,2.1f*size),.94f,size*(1.6f+random()*1.6f));
}
