// Included in Fight. One persistent burn front per mast (fore/main/mizzen).
// x: travel along the running line, then each lift of canvas
// y: available flame, z: original sheet side, w: cross-draught at ignition.
Q fuse54[3*Ships]{},rigSample54[3*Ships]{};
float temper54[3*Ships]{};
Loom55::Loss55 loss55[Ships];
unsigned rigCells[Ships]={0x5ff,0x5ff};
bool drowned54[3*Ships]{};
void burnRig54(int k,float dt,V wind){
 const auto &ship=b[k];
 const V air=wind-ship.vel;
 const float beam=dot(air,ship.side()),along=dot(air,ship.f());
 const float airspeed=len(air);
 for(int m=0;m<3;++m){
   int i=3*k+m;
   auto &f=fuse54[i];auto &w=wreck[k];
   const float station=m==0?(side[k]?10.8f:10.9f):m==1?(side[k]?0.f:-.5f):(side[k]?-11.3f:-11.7f);
   const auto supply=[&](int side){
      auto c=burn53[k*6+side*3+2-m];
      float reach=(1-ease51(2.f,8.f,fabsf(c.x-station)));
      return reach*c.y*(1-c.w);
   };
   float port=supply(0),starboard=supply(1);
   float heat=f.z==0?max(port,starboard):f.z<0?port:starboard;
   if(!f.z){
      if(w.fall[m]>0 || w.sink>2.7f)continue;
      // A flash alone cannot set a sheet alight.
      temper54[i]=max(0.f,temper54[i]+dt*(heat-.17f));
      if(temper54[i]<.65f+.08f*m)continue;
      f.z=starboard>port?1.f:-1.f;
      f.w=clamp((m==2?-along:beam)*.035f,-.62f,.62f);
      if(log)fprintf(stderr,"SHEET54 %.4f %d %d %.0f %.3f\n",clock,k,m,f.z,heat);
   }
   auto r=rigSample54[i];
   bool sampled=wetTime53>=0&&clock-wetTime53<max(.13f,3.25f*dt)&&r.w>-100.f;
   bool dipped=sampled&&r.w>-.015f&&f.y>.01f;
   bool immersed=w.hinge[m].wet>.21f || w.sink>8.f;
   if(!drowned54[i]&&(dipped||immersed)){
      drowned54[i]=true;
      if(dipped&&f.y>.09f){
         P pt=r.xyz;pt.y+=r.w+.18f;
         for(int n=0;n<2;n++)vapour84(pt,wind*.135f,.8f,3.f);
      }
      if(log&&f.y>.01f)fprintf(stderr,"RIGWET54 %.4f %d %d %.3f %.3f\n",clock,k,m,f.x,f.y);
   }
   // Burnt material never regrows, even when the fallen mast rebounds.
   if(drowned54[i]){f.y=0;continue;}
   float was=f.x,limit=(rigCells[k]&(4u<<(4*m)))?(m==2?3.08f:4.08f):2.08f;
   float feed=sat((heat-.08f)*1.96f);
   float set=ease51(.2f,.92f,f.x);
   float draft=1.f+min(.36f,airspeed*.017f)+.14f*f.z*f.w;
   float rise=f.x<1.f?(.22f+.28f*feed):(.108f+.056f*feed+.022f*m);
   float strength=(.14f+.12f*feed)+set*(.14f+.1f*feed);
   strength*=1.f-ease51(limit-.39f,limit,f.x);
   if(f.x<.7f&&heat<.11f)strength=0;
   f.y+=(strength-f.y)*(1-expf(-dt*6.f));
   if(strength>0)f.x=min(limit,f.x+dt*draft*rise);
   if(int(was)<int(f.x)&&int(f.x)<=(m==2?1:3)&&log)fprintf(stderr,"CANVAS54 %.4f %d %d %d %.3f\n",clock,k,m,int(f.x)-1,f.y);
   if(!sampled || f.y<.04f || r.w>-.04f || r.y<-.4f)continue;
   // Emission is tied to the same deformed GPU station as the flame.
   if(int(clock*12)==int((clock-dt)*12))continue;
   V drift=ship.vel+air*.24f;
   if(random()<f.y*.86f)
      fx(Ember,r.xyz,lift(drift+nose(random()*6.28f),2.7f+random()*4.2f),.55f+random()*.75f,.053f+.042f*random());
   if(f.x<1.03f)continue;
   if(random()<f.y*.66f)
      puff84(Soot84,r.xyz+P{0,.7f,0},lift(drift,3.f+random()*2.f),4.6f+3.f*random(),.6f*ship.scale,ship.scale*(3.f+1.5f*random()),.17f);
   if(random()<f.y*.41f){
      float size=ship.scale*(.16f+.30f*random());
      fx(SailScrap54,r.xyz,lift(drift+nose(random()*6.28f)*2.15f,1.f+random()*3.f),1.14f+random()*1.72f,size);
   }
 }
 // The existing drive model allots each standing mast one third of
 // propulsion. A fallen spar already costs its full third; never charge twice.
 float loss=0.f;
 for(int m=0;m<3;m++){
   if(wreck[k].fall[m]>0)continue;
   loss55[k].measure(k,m,fuse54[3*k+m],(rigCells[k]>>(4*m))&15);
   loss+=loss55[k].fraction[m];
 }
 auto &h=hp[k];
 h.missing55=loss/max(1,3-wreck[k].broken);
 if(log&&h.missing55>.001f&&int(clock*2)!=int((clock-dt)*2))
    fprintf(stderr,"CLOTH55 %.4f %d %.4f\n",clock,k,h.missing55);
}
