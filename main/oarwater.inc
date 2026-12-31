// Water left by a blade belongs to the water frame. Event positions below
// are measured in hull units above mean sea level, even during a camera cut.
// b10 = emergence, b13 = catch. b12.x remains available for propulsion.
// b12.y tracks the tip, .z tracks immersion and .o freezes the last bead.
void oarRelease(device Bone *b,constant Params& p,float2 world,float water,float wet,
                thread float& energy,float effort,float3 hv,float side){
 float t=p.t/.82f,dt=p.dt/.82f;
 float3 tip=float3(world.x,(water+p.eye)/p.scale-wet,world.y);
 bool first=!p.frame || p.drydock || effort<.001f;
 if(first){
    b[13]={float3(0),float3(-8,0,side),float3(0),float3(0)};
    b[10]=b[13];b[12].o=tip;b[12].y=tip;b[12].z=0;energy=0;return;
 }
 if(dt<=0.f)return;
 float previous=b[15].x.z;
 float3 before=b[12].y;
 float3 velocity=clamp((tip-before)/dt,float3(-10),float3(10));
 float rise=(previous-wet)/dt;
 float charge=b[12].z.x;
 bool planted=b[12].z.y>.5;
 float stamp=b[12].z.z;
 float contact=saturate(effort*1.28);
 energy*=smoothstep(-.06,.12,wet);
 // Require a full dip before rearming. Disallow chattering from a wave
 // lapping the edge of the feathered blade between strokes.
 if(wet>.055 && !planted && t-b[10].y.x>.34){
    planted=true;
    float gain=contact*(.16+.67*saturate(-rise*.115)+.17*energy);
    b[13]={float3(world.x,tip.y+wet,world.y),float3(t,gain,side),hv,velocity};
 }
 if(planted){
    charge=max(charge,contact*smoothstep(.032,.33,wet));
    if(wet<=0. && previous>0.){
       float f=previous/max(.0001f,previous-wet);
       float3 origin=mix(before,tip,f);
       float gain=charge*(.38+.62*saturate(rise*.122));
       stamp=t-(1.-f)*dt;
       b[10]={origin,float3(stamp,gain,side),hv,velocity};
       planted=false;charge=0.;
    }
 }
 // The last drops follow the wooden tip for 0.105 s, then detach.
 float age=t-stamp;
 if(age<=.105 && b[10].y.y>0)b[12].o=tip;
 else if(age-dt<=.105 && b[10].y.y>0)b[12].o=mix(before,tip,saturate(1.-(age-.105)/dt));
 b[12].z=float3(charge,float(planted),stamp);
 b[12].y=tip;
}
