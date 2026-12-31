// 垫底的天空：有的手机驱动编不动正经那份（atmosphere），用这份顶上，好歹有天、有云、有日月。只给安卓编（port/android/shade.py）
// 要的是哪家驱动都编得过：没有循环，不用 8 位、16 位整数。云只在云底高度取一回，不分厚薄
float4 plainSky(float3 sky,float3 fog,float3 r,float3 sun,float gl,texture3d<half> v,constant Params& p){
 const float day=p.skyTime.y,warm=p.skyTime.z*(1.-p.overcast),up=max(r.y,.02f);
 const float3 at=airPosition(float3(p.pivot.x,p.dome.z,p.pivot.y)+r*((cloudFloor(p)+22.f-p.dome.z)/up),p);
 const float2 f=float2(v.sample(tile,at*float3(.00085,.00151,.00085),level(0)).rg);
 const float cover=.744-.33*p.climate.x+.069*p.climate.y;
 const float thick=smoothstep(-.03,.16,f.x+.55*(f.y-.5)-cover)*smoothstep(.02,.16,r.y);
 const float3 dark=mix(mix(float3(.016,.038,.079),mix(float3(.314,.417,.551),float3(.085,.143,.208),p.overcast),day),float3(.26,.153,.255),.76*warm);
 const float3 bright=mix(mix(float3(.182,.252,.368),mix(float3(1.12,1.10,1.067),float3(.635,.696,.746),p.overcast),day),float3(1.31,.758,.402),.88*warm);
 const float3 cloud=mix(bright,dark,saturate(.15+.75*thick+.6*(f.y-.5)));
 const float tr=1.-.93*thick;
 float3 c=mix(fog,mix(sky,mix(fog,cloud,.86),1.-tr),smoothstep(.008,.05,r.y));
 c+=celestial(r,sun,tr,p);
 c+=float3(.34,.417,.57)*p.climate.w*.2;
 c=mix(horizonVeil(p,gl),c,smoothstep(0.,.012,r.y));
 return float4(shoulder(c),tr);
}
