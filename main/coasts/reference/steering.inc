// Stock and gudgeons share the inclined line sternX(y) - 0.62.
// The zero-rake case reduces to the original swing(xz, angle).
float3 turnRudder(float3 P,float angle,uint hull){
 float3 axis=normalize(float3(sternX(1.f,hull)-sternX(0.f,hull),1.f,0.f));
 float3 pin=float3(sternX(0.f,hull)-.62f,0,0);
 float3 d=P-pin;
 float c=cos(angle),s=sin(angle);
 return pin+d*c+cross(axis,d)*s+axis*(dot(d,axis)*(1.f-c));
}
