 float haze=shipHaze45(dist,local.y,p.overcast,p);      // 雾看整片天，不看头顶那块云（E.veil）：晴天船进了云影，会比更远的船还白
 if(p.wing.w>0. && !textile && (m==1 || m==9)){
    float contact45=1.-smoothstep(.02*p.scale,1.07*p.scale,h);
    float side45=1.-smoothstep(.42,.84,abs(localN.y));
    col*=1.-contact45*side45*float3(.163,.110,.058);
 }
 col=mix(col,shipVeil45(V,L,p),haze);
