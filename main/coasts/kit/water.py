"""Material variants fold known uniform values. Keep the full general path for
weather blends, fleet mode, open sea and night. No changes to wave simulation."""
def apply(mm,metal,once):
    i=metal.index('fragment half4 waterF(')
    j=metal.index('// Lagrangian spindrift',i)
    body=metal[i:j]
    # Pass constants through the helpers which previously reloaded them from
    # the uniform block for every pixel. Keep the original expression order.
    from base import REF
    vessel=(REF/'vessel.inc').read_text()
    v=vessel.index('float3 hullWater(')
    w=vessel.index('\n}',v)+2
    solo=vessel[v:w].replace('float3 hullWater(','float3 soloWater(').replace('p.wing.w','0.f')
    out=[]
    for name,storm in [('waterClear',False),('waterSquall',True)]:
        text=body.replace('waterF(',name+'(').replace('hullWater(','soloWater(')
        text=text.replace('p.chart.w','2.f').replace('p.skyTime.y','1.f').replace('p.skyTime.z','0.f').replace('p.skyTime.w','0.f')
        text=text.replace('p.overcast','1.f' if storm else '0.f').replace('p.orbit.w','1.f' if storm else '0.f')
        text=text.replace('lanternShimmer(v.pos3,pose,slope,p)','float3(0.f)')
        text=text.replace('sceneLight(col,p)','col*(1.f+float3(.47,.61,.83)*p.climate.w)' if storm else 'col')
        if not storm:text=text.replace('p.climate.w','0.f').replace('p.climate.y','0.f')
        else:
            text=once(text,'float direct=E.sun;', 'float direct=0.f;')
            text=once(text,'if(extent<49. && E.sun>.003)', 'if(false)')
        out.append(text)
    metal=metal[:j]+solo+'\n'+'\n'.join(out)+metal[j:]
    mm=once(mm,' bool newSky=true;', ' PS waterClear,waterSquall;\n bool newSky=true;')
    mm=once(mm,'water=render(@"waterV",@"waterF");','''water=render(@"waterV",@"waterF");
   if(lisbon){
       waterClear=render(@"waterV",@"waterClear");
       waterSquall=render(@"waterV",@"waterSquall");
   }''')
    mm=once(mm,'[r setRenderPipelineState:water];','''PS surface=water;
   if(lisbon && p.chart.w==2.f && !count && p.skyTime.y==1.f && p.skyTime.z==0.f && p.skyTime.w==0.f){
       if(p.overcast==1.f && p.orbit.w==1.f)surface=waterSquall;
       else if(p.overcast==0.f && p.orbit.w==0.f && p.climate.y==0.f && p.climate.w==0.f)surface=waterClear;
   }
   [r setRenderPipelineState:surface];''')
    return mm,metal
