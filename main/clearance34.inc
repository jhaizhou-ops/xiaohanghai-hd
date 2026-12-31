#if defined(DUEL_DAMAGE)
// Conservative distance lower bound. Project each actual gun triangle into
// a moving oar frame. The axes enclose the entire triangle, not just its tips.
kernel void clearance34(constant Params& p [[buffer(0)]],device const HullPoint* mesh [[buffer(1)]],
 device const Pose& q [[buffer(2)]],device const float4* marks [[buffer(3)]],
 device const Bone *bones [[buffer(4)]],device const uint* triples [[buffer(5)]],
 device atomic_int* result [[buffer(6)]],uint tid [[thread_position_in_grid]]){
 uint n=rowCount(p.hull),h=p.hull;
 float3 v[3];
 for(int j=0;j<3;j++){
   float3 a=caravelObject(mesh[triples[tid*3+j]],p,q,marks,texture2d_array<half>()).rel;
   v[j]=float3(dot(q.a,a),dot(q.b,a),dot(q.c,a));
 }
 float3 centre=(v[0]+v[1]+v[2])/3.;
 float radius=max(length(v[0]-centre),max(length(v[1]-centre),length(v[2]-centre)));
 float margin=1.;
 for(uint i=0;i<2*n;i++){
   if(!rowingStation(i,p))continue;
   Bone o=bones[16*i];
   float slide=h==13?sweepSlide(bones[16*i+14].o.z):0.;
   float3 a=o.o;
   float3 z=normalize(o.z);
   if(p.fracture52.y>.42){
     int band=hullBand52(a.x,p.fracture52);
     float3 b=section52(a+z,band,p);
     a=section52(a,band,p);z=normalize(b-a);
   }
   a+=slide*z;
   float3 d=centre-a;
   float t=dot(d,z);
   if(t< -3.-radius||t>8.+radius||length(d-t*z)>radius+margin+.30)continue;
   float3 x=normalize(cross(z,float3(0,1,0))),y=cross(z,x);
   float3 lo=1e5,hi=-1e5;
   for(int j=0;j<3;j++){
     float3 r=v[j]-a;
     float3 u=float3(dot(x,r),dot(y,r),dot(z,r));
     lo=min(lo,u);hi=max(hi,u);
   }
   float2 xy=max(0.f,max(lo.xy,-hi.xy));
   float back=h>=14?-.10:h==11?-1.95:h==10?-1.53:h==12?-1.19:-1.73;
   float tip=h==11?4.86:h==10?5.38:h==12?5.52:h==13?6.75:h==14?5.96:h==15?6.31:h==16?6.43:6.52;
   for(int j=0;j<2;j++){
     float L=j?tip*.69:back,H=j?tip+.004:tip*.70;
     float thick=j?(h>=14?.257:.204):(h>=14?.130:.101);
     float gap=length(float3(xy,max(0.f,max(lo.z-H,L-hi.z))))-thick;
     margin=min(margin,gap);
   }
 }
 if(margin<1.)atomic_fetch_min_explicit(result,int(floor(margin*1e5)),memory_order_relaxed);
}
#endif
