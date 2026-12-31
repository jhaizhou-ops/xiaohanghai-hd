// 农庄：一座院子一个实例，几件构件的角连成一张表（farms.inc），每件随地面的坡抬高或放低，自己不歪
struct FarmSeen {float4 base,way;uint list;};
inline Home farmPoint(uint v,uint lot,constant Params& p,device const Parcel* rows,device const Farmyard& yard,device const KitPoint* kit){
    const FarmLot f=yard.lot[lot];Parcel b=rows[v>>18];b.body.x+=dot(f.way.zw,b.size.xy)+.05;b.palette.z^=(lot*2654435761u>>19)&0x3fffu;
    const float2 o=toEye(f.base.xy-p.world.xy,p)*p.chart.z+p.focus,x=toEye(f.way.xy,p)*p.chart.z,y=toEye(float2(f.way.y,-f.way.x),p)*p.chart.z;
    b.body.x+=f.base.z;
    const Place q={float4(o,p.chart.z,(1.-f.base.w)*7.),float4(x,y),float4(length(o)/p.chart.z,1.,0.,0.)};
    return homeShape(b,v,p,kit,q);
}
#define FARM_IN uint v [[vertex_id]],uint i [[instance_id]],constant Params& p [[buffer(0)]],device const Parcel* rows [[buffer(1)]],device const uint* list [[buffer(2)]],device const Farmyard& yard [[buffer(3)]],device const KitPoint* kit [[buffer(4)]]
vertex Home farmV(FARM_IN){return farmPoint(v,list[i],p,rows,yard,kit);}
// 影子：把院子顺着阳光拍在地上，盖在 imprint 的 G 里，和树影同一张
vertex Stamp farmStamp(FARM_IN){
    const FarmLot f=yard.lot[list[i]];const float3 eye=farmPoint(v,list[i],p,rows,yard,kit).eye,L=sunDir(p);
    const float up=max(0.f,(eye.y+p.eye)/p.chart.z-f.base.z);
    const float2 at=p.world.xy+toEye((eye.xz-p.focus)/p.chart.z-L.xz*(up/max(.36f,L.y)),p);
    return {stampClip(at,p),float2(0.),half2(0.,.92*(1.-p.overcast)*smoothstep(.06,.47,L.y))};
}
#undef FARM_IN
