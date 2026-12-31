// Both passes consume the same current pose and the same weather deck.
// Preserve the unbent coordinates for pilot-side debris and steam.
inline float3 hearthPoint53(constant Params& p,uint j){
   float x=p.hearth53[j].x;
   float3 deck=plankAt(p,x);
   return float3(x,deck.x+.08,(j<3?-1.:1.)*deck.y*.71);
}
inline float3 bentPoint53(constant Params& p,device const Pose& q,float3 pos){
   float3 pt=section52(pos,hullBand52(pos.x,p.fracture52),p);
   return q.o+p.scale*(q.a*pt.x+q.b*pt.y+q.c*pt.z);
}
kernel void deckContact53(constant Params& lead [[buffer(0)]],constant Params& p [[buffer(1)]],
 device const Pose& q [[buffer(3)]],device float4* out [[buffer(4)]],constant float4* lips [[buffer(5)]],
 texture2d_array<half> dis [[texture(0)]],texture2d<half> wake [[texture(1)]],uint i [[thread_position_in_grid]]){
   // One ship at a time: six deck bays, three mast roots, sixteen lips. Each
   // kind lies together for all ships of the battle.
   uint k=uint(p.battery50.w+.5)-1;
   out+=i<6?6*k:i<9?6*uint(seats97)+3*k-6:9*uint(seats97)+16*k-9;
   if(i>=9){
      float4 lip=lips[i-9];
      if(lip.w==0.){out[i]=float4(0.,0.,0.,-500.);return;}
      float3 at=bentPoint53(p,q,lip.xyz);
      float water=surfaceHeight((at.xz-lead.focus)/lead.scale,lead,dis,wake);
      out[i]=float4(lip.xyz,(water*lead.scale-at.y-lead.eye)/p.scale);
      return;
   }
   if(i>=6){
      if(p.fuse54[i%3].y<=.001){out[i]=float4(0,0,0,-500);return;}
      float3 r=rigRoot54(p,i%3).xyz;
      float3 w=q.o+p.scale*(q.a*r.x+q.b*r.y+q.c*r.z);
      float2 uv=(w.xz-lead.focus)/lead.scale;
      float y=(w.y+lead.eye)/lead.scale;
      out[i]=float4(uv.x,y,uv.y,surfaceHeight(uv,lead,dis,wake)-y);
      return;
   }
   float3 pt=hearthPoint53(p,i);
   float3 world=bentPoint53(p,q,pt);
   float level=surfaceHeight((world.xz-lead.focus)/lead.scale,lead,dis,wake);
   out[i]=float4(pt,level-(world.y+lead.eye)/lead.scale);
}
