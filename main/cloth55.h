#pragma once
// One material-space burn field for the raster passes, the loss of sheet
// tension and the pilot's integration of missing sail plan area.
inline float axis55(float side,float draft,int mast,float level){
 if(mast==2){
    float t=clamp(.92f*level,0.f,1.f);
    return (side>0.f?1.f:0.f)*(1.f-t)+.78f*t;
 }
 return clamp(.5f+side*.5f*exp(-1.44f*level)+.21f*draft*(1.f-exp(-2.f*level)),0.f,1.f);
}
inline float signedCloth55(float u,float v,int m,int k,float side,float draft,float reach){
 float up=1.f-v;
 float axis=axis55(side,draft,m,float(k)+up);
 float seed=7.1f*m+4.28f*k+side*1.9f;
 float warp=.021f*sin(15.f*v+seed+sin(13.f*u))+.014f*sin(32.f*v+17.f*u);
 float grain=.059f*sin(51.f*u+1.6f*sin(5.f*v+seed)+seed)
           +.035f*sin(135.f*u+13.f*v+seed)+.022f*sin(247.f*u+seed+7.f*v);
 float width=k==2?3.74f:k==1?3.22f:m==2?2.97f:2.64f;
 float dx=(u-axis+warp)*width;
 float distance=sqrt(dx*dx+up*up)+.13f*fabs(dx);
 float head=.32f*hullEase52((up-.71f)/.28f);
 return distance+head-min(1.024f,reach)+grain*hullEase52(reach/.16f);
}

#ifndef __METAL_VERSION__
namespace Loom55 {
struct AtlasPanel {Q a,b,c,d;};
#define constant static const
#define float4(...) Q{__VA_ARGS__}
#include "model/atlas_spars.inc"
#undef float4
#undef constant
// Integrate a panel in its undeformed coordinates. Its local area element
// follows the loft, so the narrow tip of the lateen has little leverage.
inline float area55(const AtlasPanel& t,float u,float v){
 P a=t.a.xyz,b=t.b.xyz,c=t.c.xyz,d=t.d.xyz;
 P du=(b-a)*(1-v)+(d-c)*v;
 P dv=(c-a)*(1-u)+(d-b)*u;
 return simd_length(simd_cross(du,dv));
}
struct Loss55 {
 float fraction[3]{};
 float last[3]{},saturated[3][3]{};
 void measure(int ship,int mast,Q fire,int cell=0){
   if(fire.x<=1.f||fire.x-last[mast]<.018f)return;
   last[mast]=fire.x;
   float lost=0,total=0;
   auto &plan=atlasCuts[ship?11:12][mast];
   int n=cell?((cell&4)?(mast==2?2:3):1):(mast==2?1:3);
   for(int k=0;k<n;k++){
      float reach=fire.x-1-k;
      auto &t=plan[!k&&cell&&bool(cell&2)!=(mast!=2)?4:k];
      total+=area55(t,.5f,.5f);
      if(reach<=0.f)continue;
      // Do not rescan a fully propagated course when the topsail ignites.
      if(saturated[mast][k]>0.f){lost+=saturated[mast][k];continue;}
      constexpr int w=20,h=12;
      float removed=0;
      for(int j=0;j<h;j++)for(int i=0;i<w;i++){
         float u=(i+.5f)/w,v=(j+.5f)/h;
         float d=signedCloth55(u,v,mast,k,fire.z,fire.w,reach);
         removed+=area55(t,u,v)*clamp(.5f-12.f*d,0.f,1.f)/(w*h);
      }
      if(reach>=1.024f)saturated[mast][k]=removed;
      lost+=removed;
   }
   fraction[mast]=max(fraction[mast],sat(lost/max(.001f,total)));
 }
};
}
#else
// The cut edge is free to stream, but the head rope and both running
// lines stay pinned. Only relief changes with time; no moving burn mask.
inline float3 relax55(float3 pos,float3 face,float u,float v,float set,float drop,
                     float swell,float load,int m,int k,constant Params& p){
 float4 fire=p.fuse54[m];
 float reach=fire.x-1.f-k;
 if(reach<=0.f||set<=.025f||v<=0.f)return pos;
 float mat=1.f-set+v*set;
 float edge=signedCloth55(u,mat,m,k,fire.z,fire.w,reach);
 float strip=u-axis55(fire.z,fire.w,m,k+1.f-mat);
 float pin=1.-smoothstep(.78f,1.f,v)*(1.-smoothstep(0.f,.16f,min(u,1.f-u)));
 float loose=pin*smoothstep(0.f,.18f,reach)*smoothstep(0.f,.62f,v);
 loose*=1.-smoothstep(.05f,.72f,fabs(edge));
 float height=min(drop*set,9.f);
 float air=length(p.draft53.xy);
 float drive=saturate(air*2.2f);
 // Keep the phase continuous across the uncut strip above the tear.
 float lip=2.f*smoothstep(-.12f,.12f,strip)-1.f;
 float phase=1.73f*m+3.07f*k+1.32f*lip;
 float rate=(3.95f+.97f*k)*(1.f+drive*.51f);
 float ripple=p.draft53.z*rate-5.4f*v+phase;
 float wave=sin(ripple+3.2f*u)+.46f*sin(1.83f*ripple-8.f*u+v);
 float arch=sin(v*3.14159265f);
 float drift=clamp(load*1.72f,-1.f,1.f);
 float lift=.74f*(k==0?1.f:.68f)*set*arch;
 // Release bellied canvas, then stream the two lips in different phases.
 pos+=face*loose*(-lift*swell+height*drive*(.07f*drift+.088f*wave));
 pos.y-=height*loose*(.075f+.033f*drive*cos(ripple-1.2f));
 float curl=height*loose*(.032f*drive*sin(ripple+.72f)+.036f*lip);
 if(m==2)pos.x-=curl;else pos.z+=curl;
 return pos;
}
#endif
