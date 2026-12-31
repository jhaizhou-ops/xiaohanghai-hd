// Packed only during a duel. Preserve the low ten bits, including the
// original heraldry, in all colour, mirror and transmittance passes.
inline uint mast54(uint tag){return ((tag>>10&63u)-1u)%3u;}
inline uint lift54(uint tag){return ((tag>>10&63u)-1u)/3u;}

// The burning sheet is the same running line used by model/atlasrig.py.
// Start at its belaying point and climb the curve to the moving clew.
// Continue along the unfurled part of the cloth, never through a yard.
inline float courseAxis54(float4 fire,uint m,float level){
   return axis55(fire.z,fire.w,m,level);
}
inline float4 rigRoot54(constant Params& p,uint m){
   float4 fire=p.fuse54[m];
   if((p.hull<18 && p.hull!=5 && p.hull!=0)||fire.y<.001)return float4(0.);
   uint config=(p.rigFit>>(m*4))&15u;
   bool square=(config&2u)!=0;
   int primary=(square==(m!=2u))?0:4;
   int lastLift=(config&4u)==0?0:m==2u?1:2;
   AtlasPanel course=atlasCuts[sailSlot(p.hull)][m][primary];
   float3 root;
   float flame=fire.y;
   if(fire.x<1.){
      float x=course.a.w;
      float3 deck=plankAt(p,x);
      int pin=!square&&fire.z<0.?0:fire.z<0.?2:3;
      float3 belay=float3(x,course.b.w+.91,fire.z*(deck.y-.161));
      if(!square){
          belay.x+=fire.z<0.?.04:-.12;
          if(fire.z>0.)belay.yz+=float2(-.02,.003);
      }
      float3 corner=pin==0?course.a.xyz:pin==2?course.c.xyz:course.d.xyz;
      float2 uv=float2(1.-fire.x,pin+8*primary);
      uint material=3;half3 dummy=0;
      root=atlasRig(mix(corner,belay,uv.x),uv,m+4u,material,dummy,p);
      if(root.y>9.)root=loadedRig(root,p);
   }else{
      float level=fire.x-1.;
      int k=min(lastLift,int(level));
      int panelIndex=k?k:primary;
      float h=saturate(level-k);
      AtlasPanel panel=atlasCuts[sailSlot(p.hull)][m][panelIndex];
      float set=saturate(k==0?(p.reef.x-.026)/.974:(p.reef.y-.023)/.977);
      // A material position in reefed cloth maps back to the exposed drop.
      float climb=saturate(.87*h/max(.035,set));
      float u=courseAxis54(fire,m,float(k)+climb*set);
      root=clothStation(float2(u,1.-climb),m+1u,panelIndex,panel,p);
      // Do not let a full-height gas column rise from the thin remainder
      // of the last lift, or from a furled sail.
      bool last=k==lastLift;
      float scale=last?(m==2u?.64:.50):k==1?.78:.95;
      flame*=scale*(.34+.66*set)*(1.-(last?.89:.46)*smoothstep(.56,1.,h));
   }
   root=section52(fold52(root,m,p),sparPiece(p,int(m)),p);
   return float4(root,flame);
}
// Signed distance is stationary in the weave. No animated noise enters
// the burn mask: a hole never closes as the ship turns or the fire dies.
inline float scorch54(float2 uv,uint tag,constant Params& p){
   if(!(tag>>10&63u))return 4.;
   uint m=mast54(tag),k=lift54(tag);
   float4 fire=p.fuse54[m];
   float reach=fire.x-1.-float(k);
   if(reach<0.)return 4.;
   return signedCloth55(uv.x,uv.y,m,k,fire.z,fire.w,reach);
}
inline float3 emberEdge54(float3 color,float2 uv,uint tag,float d,constant Params& p){
   if(d>.38)return color;
   uint m=mast54(tag),k=lift54(tag);
   float4 fire=p.fuse54[m];
   float charred=1.-smoothstep(.022,.255,d);
   float hot=(1.-smoothstep(.99,1.45,fire.x-1.-k))*saturate(fire.y*3.3);
   float flicker=.76+.16*sin(93.*uv.x+p.draft53.z*12.+m)+.12*sin(38.*uv.y-p.draft53.z*19.+k);
   float rim=1.-smoothstep(.015,.103,d);
   float glow=exp(-d*19.)*hot*flicker;
   float fibres=.61+.23*sin(166.*uv.x+8.*uv.y)+.14*sin(61.*uv.y);
   color=mix(color,float3(.155,.079,.034)*fibres,.925*charred);
   color+=glow*(float3(1.25,.42,.07)+float3(2.2,1.35,.30)*rim);
   return color;
}
