// Sections run from the cutwater towards the shoulder on each side.
// x is the hull coordinate, not the location of a camera-space billboard.
constant int ribs=97;
float stationX(int i){return 18.28-float(i)*.11;}
float stationIndex(float x){return clamp((18.28-x)/.11,0.f,95.999f);}
float4 ribAt(device const float4* bank,float x,float side){
 float j=stationIndex(x);
 int a=(side<0?0:ribs)+int(j);
 return mix(bank[a],bank[a+1],fract(j));
}
// The previous step's free surface supplies the vertical encounter velocity.
// Transport impulse and aeration aft at different time scales.
float reachOf(float4 a){return .34+.94*min(1.85f,a.x)+.28*a.z;}
// A second, longer span advects the pressure of the previous impacts
// from the flared bow to the after quarters; x and y are pressure and air.
float4 rushAt(device const float4* bank,float x,float side){
 float j=clamp((18.-x)*3.,0.f,95.999f);
 int a=(side<0?0:ribs)+int(j);
 return mix(bank[a],bank[a+1],fract(j));
}
