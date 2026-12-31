#include "model/trucks83.inc"
// Ten contact probes per mast. All inputs are real render-frame transforms;
// the feedback ring carries these results to the next available pilot tick.
kernel void mastContact52(constant Params& lead [[buffer(0)]],
                         constant Params& p [[buffer(1)]],
                         device const Pose& q [[buffer(3)]],
                         device float4* result [[buffer(4)]],
                         texture2d_array<half> dis [[texture(0)]],
                         texture2d<half> wake [[texture(1)]],
                         uint i [[thread_position_in_grid]]){
   uint m=i/10,j=i%10;
   float angle=p.rig51[m];
   bool sinking=p.damage51.w>0.;
   // Two families of ships number their spars differently: panels of the atlas
   // with a mast and three yards, or a tagged pole with battens at most.
   bool atlas=p.hull>=18||p.hull==5||p.hull==0;
   if((!sinking&&fabs(angle)<.12)||p.damage51.x>(sinking?48.:21.)
      ||(atlas?trucks83[p.hull][m]:tops81[p.hull][m])<=0.||(!atlas&&j>=6&&(p.hull<7||p.hull>9))){
      result[i]=float4(0,0,0,-500);return;
   }
   float3 P;
   if(!atlas){
      float foot=heelHeight(p,m),x=stepX34[p.hull][m];
      P=float3(x,mix(tops81[p.hull][m],foot,.205*min(j,4u)),0.);
      if(j>=6){
         int rib=j<8?0:panelCount(p.hull,m);
         P=turnJunk(battenAt(m,rib,float(j&1),junkSpread(m,p),p),m,p);
      }else if(j>=4){result[i]=float4(0,0,0,-500);return;}
   }else{
   AtlasPanel lower=atlasCuts[sailSlot(p.hull)][m][0];
   float deck=lower.b.w;
   float top=sinking?trucks83[p.hull][m]:p.hull==30?float3(30.70,34.60,24.15)[m]:float3(29.62,32.80,22.70)[m];
   if(j<4){
      float rise=(top-deck)*(1.-.205*j);
      P=float3(lower.a.w+rise*lower.c.w,deck+rise,0.);
   }else{
      uint n=(j-4)/2;
      AtlasPanel yard=atlasCuts[sailSlot(p.hull)][m][n];
      if(yard.a.w==0. && yard.b.w==0.){result[i]=float4(0,0,0,-500);return;}
      float2 uv=float2(j%2,8*n);
      uint kind=0;half3 pleat=0;
      P=atlasRig(j%2?yard.b.xyz:yard.a.xyz,uv,m+1,kind,pleat,p);
   }
   }
   if(P.y>9.)P=loadedRig(P,p);
   P=fold52(P,m,p);
#ifdef HULL_52
   P=section52(P,sparPiece(p,int(m)),p);
#endif
   float3 world=q.o+p.scale*(q.a*P.x+q.b*P.y+q.c*P.z);
   float2 local=(world.xz-lead.focus)/lead.scale;
   float level=surfaceHeight(local,lead,dis,wake);
   result[i]=float4(local,level,level-(world.y+lead.eye)/lead.scale);
}
