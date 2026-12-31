// R luminance, G roughness/wear, BA signed relief. Explicit derivatives
// keep the per-board random UV origin out of mip selection.
float boardSeed(float i,float j){
 float3 h=fract(float3(i,j,i)*float3(.1031,.11369,.13787));
 h+=dot(h,h.yzx+19.19);
 return fract((h.x+h.y)*h.z);
}
template<class Craft> float4 woodGrain(Craft atlas,float2 metres,float key,float variant){
 float2 scale=float2(.146+.036*key,.315+.046*variant);
 float2 uv=metres*scale;
 float2 uv0=uv+float2(variant,key);
 return float4(atlas.sample(aniso,uv0,0,gradient2d(dfdx(metres)*scale,dfdy(metres)*scale)));
}
float footAO(device const Bone* crew,float3 point,uint duty){
 float shade=0.;
 for(uint i=0;i<duty;i++){
    device const Bone* b=crew+dutyOrder[i]*joints;
    float3 d=b[0].o-point;
    if(length_squared(d.xz)>1.65||abs(d.y-.88)>.63)continue;
    shade+=.16*exp(-3.9*length_squared(d.xz));
    for(int j=12;j<=13;j++){
       float3 v=point-(b[j].o+.051*b[j].x);
       float2 local=float2(dot(v,b[j].x)*4.6,dot(v,b[j].z)*7.8);
       shade+=.62*exp(-dot(local,local)-12.*abs(v.y+.103));
    }
 }
 return min(.81f,shade);
}
