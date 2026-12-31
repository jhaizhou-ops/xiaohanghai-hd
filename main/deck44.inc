    // Add the cloth's diffuse return in linear light. Only the uncovered
    // beam may produce the wet glints and polished highlights in oak43.
    float3 oakKey44=solar*(beam*diffuse);
    if(m==1 && p.overcast<.98 && shade44.through>0.){
        // Follow the stepped deck and the plank normal as the ship rolls.
        // The sail is an extended source, still visible at grazing incidence.
        float deck44=smoothstep(.33,.88,localN.y)*(1.-smoothstep(.18,1.15,deckGap));
        float cosine44=saturate(.42+.58*dot(finishN,L));
        float flux44=direct*shade44.through*deck44*cosine44*ao*(1.-covered);
        // through already includes the product of the layer transmissions.
        // More linen changes the spectrum without applying that loss twice.
        float stacked44=saturate(shade44.layers-1.);
        float3 linen44=mix(float3(1.56,1.03,.54),float3(1.65,.93,.37),stacked44);
        float3 tint44=mix(float3(1.),linen44,p.skyTime.y);
        oakKey44+=solar*tint44*(flux44*(1.-.24*p.skyTime.z));
    }
    col=illuminate(base,sky,bounce,up,ao,1.,1.,oakKey44);
    // Diffuse interreflection from adjacent boards. Deep recesses stay dark.
    col+=float3(.069,.045,.021)*ao*direct*exp2(-.84*deckGap)*saturate(localN.y);
    col+=float3(.030,.041,.054)*(1.-beam*.71)*ao*(.51+.49*E.ambient);
    col*=.83+.17*light;
