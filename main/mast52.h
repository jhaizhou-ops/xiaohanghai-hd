// Included in Duel::Fight. The probe's z stores surface height in the
// flagship basis, w stores signed immersion (positive below the water).
struct Pole52 {
   Q prior[10]{};
   float nextEntry[10]{};
   V ripple{};
   float rippleTime=-10,rippleStrength=0;
   unsigned entryMask=0;
};
Pole52 poles52[3*Ships]{};
Q probe52[30*Ships]{};
float probeClock52=-1,appliedClock52=-1;
int mastImpacts52=0;
void interact52(float step){
   float dt=probeClock52-appliedClock52;
   if(probeClock52<0 || clock-probeClock52>max(.13f,3.25f*step)){
      for(auto &w:wreck)for(auto &hinge:w.hinge)hinge.buoy=hinge.wet=0;
      appliedClock52=-1;return;
   }
   if(dt<.0001f)return;
   const bool continuous=appliedClock52>=0 && dt<.135f;
   for(int index=0;index<3*n;++index){
      int k=index/3,m=index%3;
      auto &c=poles52[index];auto &joint=wreck[k].hinge[m];
      auto &boat=b[k];
      float buoy=0,wet=0;
      for(int j=0;j<10;j++){
         Q prev=c.prior[j],now=probe52[10*index+j];
         c.prior[j]=now;
         if(now.w< -100 || !std::isfinite(now.w))continue;
         float scale=boat.scale;
         float depth=now.w/scale;
         float arm=j<4?(1.f-.205f*j):(.47f+.2f*((j-4)/2));
         // Sparse pole stations carry the bulk of the buoyancy. The
         // ends of the yards brake the first sweep across the surface.
         float area=j<4?.47f:.067f;
         buoy+=area*arm*clamp(depth+.14f,0.f,5.5f);
         wet+=area*ease51(-.12f,1.2f,depth);
         if(depth<-.30f)c.entryMask&=~(1u<<j);
         if(!continuous || prev.w< -100 || now.w<0 || prev.w>0 || (c.entryMask&(1u<<j)))continue;
         c.entryMask|=1u<<j;
         float closing=(now.w-prev.w)/dt;
         const bool sinking=this->sinking(k);
         if(closing<.75f || probeClock52<c.nextEntry[j] || (!sinking&&wreck[k].sink>14.f))continue;
         c.nextEntry[j]=probeClock52+.34f;
         float frac=sat(-prev.w/(now.w-prev.w));
         Q impact=prev+(now-prev)*frac;
         float speed=len((now.xy-prev.xy)/dt);
         float intensity=sat(.11f+.049f*closing+.009f*speed)*(j<4?1.f:.81f);
         // A descending yard drags a low seam of air underwater.
         if(sinking&&!wreck[k].fall[m])intensity*=j<4?.32f:.57f;
         // What is heard. What is seen comes from the cut in touch88.
         if(clock-c.rippleTime>.1f || intensity>c.rippleStrength){
            c.rippleTime=probeClock52-dt*(1-frac);c.ripple=impact.xy;c.rippleStrength=intensity;
         }
         ++mastImpacts52;
         if(log)fprintf(stderr,"MAST52 %.4f %d %d %d %.3f %.3f %.3f %.3f %.3f\n",
             clock,k,m,j,closing,intensity,impact.x,impact.y,impact.z);
      }
      joint.buoy=min(8.f,2.25f*buoy);
      joint.wet=sat(1.4f*wet);
      if(log&&joint.theta>1.2f&&int(probeClock52*8)!=int(appliedClock52*8))
         fprintf(stderr,"HINGE52 %.4f %d %d %.5f %.4f %.4f %.4f %.4f\n",
           clock,k,m,joint.theta,joint.omega,joint.buoy,joint.wet,c.prior[0].w);
   }
   appliedClock52=probeClock52;
}
