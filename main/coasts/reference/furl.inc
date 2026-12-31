// A moving material boundary, sampled by two independent strips. Positive
// v is a fraction of the *free* drop; negative v goes around the outer
// layer, starting at its tangent. The bolt rope uses the same free map.
struct TakeUp {float3 offset; float feed; float radial;};
float triangleDrop(float set){
 // A similar triangle exposes area in proportion to the square of its
 // altitude. Ease the last turn to the yard without a sqrt jump at zero.
 float x=saturate((set-.023)/.977);
 return .009+.991*(sqrt(x+.01)-.1)/.90498756;
}
float3 gatherTip(float3 low,float3 high,float3 tip,float set){
 float3 yard=high-low;
 float k=clamp(dot(tip-low,yard)/dot(yard,yard),.24f,.75f);
 return (mix(low,high,k)-tip)*(1.-triangleDrop(set));
}
TakeUp takeUp(float along,float depth,float length,float arc,float3 down,float3 face){
 // Roll cross-section grows with stored cloth length, not elapsed time.
 // A local run ends as soon as the triangular leech has passed the nip.
 float packed=max(0.f,depth*length);
 float radius=sqrt(packed*.0136+.0025)-.05;
 float bay=along*6.+.08*sin(13.*along);
 float tie=powr(max(0.f,.5+.5*cos(6.283185*bay)),4.f);
 float r=radius*(1.03-.235*tie+.053*sin(18.85*along));
 
 float turn=arc*min(6.22f,packed/max(.001f,r));
 float taken=max(0.f,packed-turn*r);
 // Integral of 1/r(L) along the sheet supplies a reversible roll phase.
 float phase=2.*packed/max(.10f,radius+.10f)-turn;
 float ridges=1.+.053*sin(phase*2.+.7*bay)+.028*sin(phase*5.+along*7.);
 float outer=r*ridges*(1.-.095*arc);
 float2 radial=float2(cos(turn),-sin(turn))*outer;
 float sag=r*(1.12+.22*sin(3.14159265*along)-.145*tie);
 return {down*(sag+radial.y)+face*(.41*r+radial.x),taken/max(.01f,length),phase};
}
struct SailPoint {float3 pos;float2 tex;half3 layer;};
SailPoint triangularFurl(float3 point,float2 uv,float3 a,float3 b,float3 c,float set){
 float3 yard=b-a;
 float k=clamp(dot(c-a,yard)/dot(yard,yard),.24f,.75f);
 float3 foot=c-mix(a,b,k);
 float altitude=length(foot);
 float3 down=foot/altitude;
 float3 face=normalize(cross(yard,down));
 if(face.z<0.)face=-face;
 bool roll=uv.y<0.;
 float t=1.-triangleDrop(set);
 float run=roll?0.:uv.y;
 float axial=mix(uv.x,k,t);
 if(uv.x<0.)axial=(uv.x+1.)*k*t;
 if(uv.x>1.)axial=1.-(2.-uv.x)*(1.-k)*t;
 float depth=min(t,min(axial/k,(1.-axial)/(1.-k)));
 TakeUp f=takeUp(axial,depth,altitude,roll?-1.-uv.y:0.,down,face);
 float v=roll?f.feed:t+(1.-t)*run;
 float u=roll?saturate((axial-k*v)/max(1.-v,.00001f)):uv.x;
 // A material point translates along the normal to the yard. Its paint
 // and weave keep their actual dimensions across the winding boundary.
 float3 flat=mix(mix(a,b,u),c,v);
 float3 pos=roll?mix(a,b,axial):flat-t*foot;
 if(!roll)pos+=point-mix(mix(a,b,uv.x),c,uv.y);
 float release=1.-smoothstep(0.,.34,run);
 pos+=f.offset*release;
 float crown=sin(3.141593*run);
 float slack=(1.-set)*crown;
 pos+=down*(.085+.085*cos(37.699*axial))*slack;
 pos+=face*(.055*sin(20.*run+.63*sin(uv.x*16.)))*slack;
 return {pos,float2(u,v),half3(float3(axial,roll?-1.-uv.y:-run-.01,f.radial))};
}
