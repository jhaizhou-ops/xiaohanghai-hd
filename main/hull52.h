#pragma once
// Shared analytic rigid transforms for the two separated hull sections.
// Coordinates are local to the moving wreck. Each severed end first
// rotates around the broken keel, then loses support independently.
#ifdef __METAL_VERSION__
#define H_POINT52 float3
#define H_STATE52 float4
#else
#define H_POINT52 P
#define H_STATE52 Q
#endif
// x and w are the longitudinal stations in release order. Missing cuts
// lie outside the hull at +/-32. The signed piece is spatial, not temporal.
inline float station52(H_STATE52 f,float dir){
 return ((dir<0.f)==(f.x<f.w))?f.x:f.w;
}
inline float first52(H_STATE52 f){return f.x<f.w?-1.f:1.f;}
inline bool failed52(H_STATE52 f,float dir){
 float x=station52(f,dir);
 return dir!=0.f && x> -16.f && x<16.f && f.x!=f.w;
}
inline int hullBand52(float x,H_STATE52 f){
 if(failed52(f,-1.f)&&x<station52(f,-1.f))return -1;
 if(failed52(f,1.f)&&x>station52(f,1.f))return 1;
 return 0;
}
inline float closest52(float x,H_STATE52 f){
 float rear=station52(f,-1.f),fore=station52(f,1.f);
 return (x-rear)*(x-rear)<(x-fore)*(x-fore)?-1.f:1.f;
}
inline float hullEase52(float t){
  float r=t<0.f?0.f:t>1.f?1.f:t;
  return r*r*(3.f-2.f*r);
}
inline float separation52(H_STATE52 fracture,float dir){
 return failed52(fracture,dir)?fracture.y-(dir*first52(fracture)>0.f?.42f:1.64f):-1.f;
}
inline H_POINT52 section52(H_POINT52 point,int piece,H_STATE52 fracture,H_STATE52 damage){
  if(fracture.y<=.42f||fracture.x==fracture.w)return point;
  if(piece!=0&&!failed52(fracture,float(piece)))piece=0;
  const float waist=1.18f*hullEase52((fracture.y-1.02f)/2.2f)*(1.f-hullEase52((fracture.y-3.88f)/1.97f));
  if(piece==0){point.y+=waist;return point;}
  const float side=fracture.z,dir=float(piece);
  bool low=dir*first52(fracture)>0.f;
  float t=separation52(fracture,dir);
  // On a double break the second joint is still carrying the waist
  // until its own release. Blend that support out instead of snapping.
  point.y+=waist*(1.f-hullEase52(t/.72f));
  if(t<=0.f)return point;
  float hinge=hullEase52(t/(low?1.82f:2.31f));
  float drift=hullEase52((t-.54f)/3.74f);
  float roll=hullEase52((t-.31f)/3.05f);
  float fall=hullEase52((t-2.1f)/3.4f);
  float p=hinge*(low?.253f:.38f)+.21f*drift;
  float r=side*(low?.60f:-.58f)*roll;
  float a=side*dir*(low?.32f:-.29f)*drift;
  float cp=cos(p),sp=sin(p),cr=cos(r),sr=sin(r),ca=cos(a),sa=sin(a);
  float cut=station52(fracture,dir);
  float x=point.x-cut,z=point.z;
  float y=point.y-1.3f;
  float u=x*cp+dir*y*sp;
  float v=y*cp-dir*x*sp;
  float w=z*cr+v*sr;
  float pressure=dir*damage.z;
  // Lost buoyancy acts at the low end first. The other section floats
  // clear of the trunk before its flooded aftercastle pulls it under.
  float settle=low?(1.02f*hinge+.71f*drift-2.85f*fall):(.34f*hinge+.88f*drift-2.32f*fall);
  point.x=cut+dir*(1.67f*hinge+3.72f*drift)+u*ca-w*sa;
  point.y=1.3f+v*cr-z*sr+settle-pressure*(low?10.f*hinge:5.f*drift);
  point.z=u*sa+w*ca+side*(low?2.9f:-3.8f)*drift;
  if(low){
    // The break frees a pocket of air in the lower end. Carry its datum
    // on the wave independently, without inheriting the trunk's full
    // keel drop and pitch. Transform back to local space for the pose pass.
    float release=hullEase52((t-.25f)/1.91f);
    float dive=hullEase52((t-3.47f)/2.64f);
    float xx=cut+dir*(1.67f*hinge+3.72f*drift)+u*ca-w*sa;
    float yy=1.3f+v*cr-z*sr-.59f-.57f*drift-9.8f*dive+damage.x;
    float zz=u*sa+w*ca+side*4.6f*drift;
    float cp2=cos(damage.z),sp2=sin(damage.z),cr2=cos(damage.y),sr2=sin(damage.y);
    float up=-sp2*xx+cp2*yy;
    H_POINT52 target;
    target.x=cp2*xx+sp2*yy;
    target.y=cr2*up+sr2*zz;
    target.z=cr2*zz-sr2*up;
    point+=(target-point)*(release*(1.f-hullEase52((t-5.5f)/1.15f)));
  }
  return point;
}
#undef H_POINT52
#undef H_STATE52
