 // Integrate unresolved facets into the local sky and body colour. The
 // footprint grows most rapidly along the sight line. Only use it where
 // the long swell is also foreshortened, leaving close breakers intact.
 float broadWind=float(v.weather.w)-.5;
 float crossSea=float(v.weather.y)-.5;
 float reach45=length(v.pos3);
 float grazing45=smoothstep(1.75*p.eye+13.,4.4*p.eye+38.,dist);
 float unresolved45=grazing45*smoothstep(.30,1.95,px);
 float day60=blackout?0.f:clarity59*smoothstep(.10,.97,p.skyTime.y)*(1.-p.skyTime.z);
 // Near the horizon, integrate unresolved facets into the sky return
 // while keeping the oblique basin field visible across the wave rows.
 float open62=day60*(1.-p.climate.y);
 float blend45=((.24+.08*open62)*unresolved45+(.32-.06*open62)*distant)*(1.-.72*agitation);
 float3 farsea=mix(float3(.146,.311,.478),float3(.174,.283,.358),E.veil);
 // Retain the broad reflection of the sun even after individual glints
 // fall below a pixel. The cloud shadow follows the swell through turns.
 farsea+=direct*(.069*gl+.57*glow)+.064*(E.ambient-.8);
 farsea+=float3(.046,.093,.096)*(broadWind+.8*crossSea)*E.ambient;
 farsea*=1.-clarity59*float3(.21,.135,.068)-open62*float3(.09,.083,.067);
 col=mix(col,farsea,blend45);
 float shelter=(1.-E.ambient)*(1.-p.overcast);
 col*=1.-shelter*float3(.38,.27,.15)*(1.-.57*reflection);
 float ground=smoothstep(39.,136.,reach45)*(1.-p.overcast)*(1.-.42*p.skyTime.z);
 float cloudShade=.21-E.veil;
 col+=float3(.058,.119,.127)*ground*(1.-.78*day60)*(.79*broadWind+.68*cloudShade+.46*crossSea)*E.ambient;
 col+=float3(.052,.067,.061)*grazing45*(1.-.63*day60)*(gust-.48)*E.ambient;
 if(day60>0.){
   float sky68=saturate(.51*E.ambient+.49*direct-.23*E.veil);
   float air68=day60*(1.-agitation)*(1.-active);
   col+=air68*float3(.051,.091,.103)*(.64*(sky68-.6)+.43*broadWind+.34*crossSea);
   col+=air68*float3(.015,.064,.049)*(shore68-.48)*(.78+.22*grazing45);
 }
 // Keep the saturated, shaded side of a close swell distinct from the
 // brighter middle distance. Do this before wakes and hull reflections.
 float near45=(1.-smoothstep(1.12*p.eye+8.,2.72*p.eye+14.,reach45));
 col*=1.-near45*(1.-glaze)*(1.-agitation)*float3(.115,.076,.034);
 float3 horizonCol=daylight?mist(p):horizonVeil(p,gl);
 // The last strip of sea is all grazing reflection: it lightens steadily into
 // the sky. Cloud shadows and basins must not leave a dirty bar across it.
 float rim103=day60*smoothstep(330.,1500.,dist*THIN);
 col=mix(col,horizonCol*float3(.60,.755,.86),.82*rim103);
 float haze=float(v.irradiance.w)*(1.-clarity59*.21*(1.-distant));
 haze*=1.-open62*.38*(1.-haze);
 float sprayHaze=smoothstep(106.,485.,reach45*THIN)*(.19+.27*broadWind)*p.overcast;
 col=mix(col,float3(.395,.475,.556),sprayHaze);
 // Use the same air column as the ships. A low layer builds across the
 // formation, below the cloud banks; the vertex fog owns the horizon.
 float air45=smoothstep(max(37.f,1.34f*p.eye*THIN),max(116.f,3.38f*p.eye*THIN),reach45*THIN);
 float deck45=air45*(p.wing.w>0.?.114:.048)*(1.+.21*E.veil);
 haze+=(1.-haze)*deck45;
