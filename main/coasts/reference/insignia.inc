// Paint on undeformed cloth. All the distances below are in the plane of
// the bolt, so billowing, lighting, seams and wear affect the pigment too.
float inkAt(float d,float aa){
 return 1.f-smoothstep(-aa,aa,d);
}
float orderOfChrist(float2 pt,float aa){
 // Four equal, splayed arms and one continuous unpainted Greek cross.
 float2 a=abs(pt);
 float along=max(a.x,a.y),across=min(a.x,a.y);
 float reach=max(along-1.f,across-.206f);
 float flare=max(along-1.f,.756f*across-.654f*(along-.497f));
 float window=max(along-.837f,across-.081f);
 return inkAt(max(min(reach,flare),-window),aa);
}
float guardLily(float2 pt){
 // One half of the crossguard pointing along +x. The middle leaf is a
 // lance; the hooks are split arcs so the ground shows through the curls.
 float x=pt.x,h=abs(pt.y);
 float bar=max(x-.536f,h-.096f);
 float band=max(abs(x-.453f)-.044f,h-.163f);
 float leaf=max(.376f-x,h+.415f*abs(x-.687f)-.131f);
 float2 v=float2(x-.592f,h-.231f);
 float hook=max(abs(length(v)-.144f)-.053f,
                min(x-.59f,-v.y-.001f));
 return min(min(bar,band),min(leaf,hook));
}
float orderOfSantiago(float2 pt,float aa){
 float x=abs(pt.x),y=pt.y-.292f;
 float guard=guardLily(float2(x,y));
 float grip=max(x-.101f,abs(y-.318f)-.318f);
 float collar=max(x-.148f,abs(y-.372f)-.046f);
 // Cleft finial and pointed blade, broad enough to read at fleet scale.
 float bulb=length(float2(x-.093f,y-.595f))-.13f;
 float peak=max(.56f-y,x+.84f*(y-.864f));
 float cap=min(bulb,peak);
 float blade=max(max(x-.137f-.033f*y,-.41f*(y+1.452f)+x),y);
 float shoulder=max(x-.167f,abs(y+.112f)-.074f);
 return inkAt(min(min(blade,shoulder),min(guard,min(cap,min(grip,collar)))),aa);
}
float3 privateRose(float3 canvas,float2 pt,float aa){
 // Fictional private device: a raised north point and a two-tone rose.
 float r=length(pt);
 float2 a=abs(pt);
 float2 b=float2(a.x+a.y,abs(a.y-a.x))*.707107f;
 float2 ord=float2(max(a.x,a.y),min(a.x,a.y));
 float card=(ord.x+3.26f*ord.y-1.f-.18f*max(0.f,pt.y))*.30f;
 float diag=(b.x+2.91f*b.y-.739f)*.325f;
 float3 ground=float3(.063f,.174f,.235f);
 float3 lightGold=float3(.977f,.735f,.273f);
 float3 ochre=float3(.718f,.376f,.087f);
 float3 ink=mix(canvas,ground,inkAt(min(r-.817f,card-.026f),aa));
 float thin=1.f-smoothstep(.031f,.11f,aa);
 ink=mix(ink,lightGold,inkAt(abs(r-.747f)-.025f,aa)*thin);
 ink=mix(ink,ochre,inkAt(diag,aa));
 float facet=smoothstep(-aa,aa,a.y>a.x?pt.x*sign(pt.y):-pt.y*sign(pt.x));
 ink=mix(ink,mix(ochre,lightGold,facet),inkAt(card,aa));
 ink=mix(ink,ground,inkAt(r-.145f,aa));
 return mix(ink,lightGold,inkAt(r-.078f,aa));
}
float3 sailInsignia(float3 base,float2 uv,uint identity,uint material,uint hull,uint panel){
 if(identity==0u || identity>3u)return base;
 float2 q;
 if(material==5){
    float2 a,b,c;
    if(hull){
      a=cvCorner(panel,hull,0).xy;b=cvCorner(panel,hull,1).xy;c=cvCorner(panel,hull,2).xy;
    }else{
      a=triAnchors[0].xy;b=triAnchors[1].xy;c=triAnchors[2].xy;
    }
    // Incentre and inradius keep the crest clear of all three edges
    // regardless of the spar rake. The small devices have more margin.
    float3 w=float3(distance(b,c),distance(a,c),distance(a,b));
    float perimeter=w.x+w.y+w.z;
    float2 center=(a*w.x+b*w.y+c*w.z)/perimeter;
    float2 ab=b-a,ac=c-a;
    float r=abs(ab.x*ac.y-ab.y*ac.x)/perimeter;
    bool main=hull && panel==(hull>=2?0u:1u);
    q=(mix(mix(a,b,uv.x),c,uv.y)-center)/(r*(main?.68:.565));
 }else q=(uv-float2(.5,.485))*float2(1.17,-1.)/(material==6?.303f:.235f);
 float aa=max(.0015f,.58f*max(length(dfdx(q)),length(dfdy(q))));
 // Retain the underlying canvas at the panel joints. The common cloth
 // pass adds weave and illumination after these albedo operations.
 if(identity==3u)return mix(base,privateRose(base,q,aa),.955f);
 float mask=identity==1u?orderOfChrist(q,aa):orderOfSantiago(q,aa);
 float3 red=identity==1u?float3(.593,.087,.046):float3(.527,.048,.058);
 return mix(base,red,mask*.942f);
}
float3 flagInsignia(float2 uv,uint identity,uint kind){
 // Long pennants read by their field and hoist even when the fly turns
 // edge-on. Their badges are design abstractions, not modern state flags.
 float3 ivory=float3(.921,.858,.706);
 if(identity==0u || identity>3u)return ivory;
 float3 red=float3(.68,.094,.061),gold=float3(.969,.682,.195);
 float3 dark=float3(.053,.162,.258);
 bool mainFlag=kind==7u;
 float2 q=(uv-float2(.443,.50))*float2(mainFlag?2.52f:2.32f,-1.);
 float aa=clamp(.49*max(length(dfdx(q)),length(dfdy(q))),.002f,.115f);
 float rim=inkAt(min(uv.y,1.f-uv.y)-.094f,max(.002f,.55f*fwidth(uv.y)));
 if(identity==1u){
    // One strong silhouette across the fly, separate from the mast collar.
    float3 field=mainFlag?mix(ivory,red,rim):mix(red,ivory,rim);
    float2 e=abs(q);
    float arm=max(e.x,e.y),width=min(e.x,e.y);
    float d=max(arm-.387,min(width-.108,.83*width-.69*(arm-.162)));
    float3 mark=mainFlag?red:ivory;
    field=mix(field,mark,inkAt(d,aa));
    float slot=max(arm-.28,width-.036);
    return mix(field,mainFlag?ivory:red,inkAt(slot,aa)*(.72*saturate(1.-aa*10.)));
 }
 if(identity==2u){
    float3 field=mainFlag?ivory:red;
    float cross=abs(abs(q.x)*.8-abs(q.y))-.098;
    float mask=inkAt(max(cross,max(abs(q.y)-.41,abs(q.x)-.54)),aa);
    return mix(mix(field,gold,rim),mainFlag?red:ivory,mask);
 }
 float3 ink=mix(dark,gold,rim);
 float d=max(abs(q.x),abs(q.y))+2.8f*min(abs(q.x),abs(q.y));
 return mix(ink,gold,inkAt((d-.432f)*.4f,aa));
}
