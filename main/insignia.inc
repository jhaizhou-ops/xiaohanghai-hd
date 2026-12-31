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
// 30: a simplified, hand-drawn "上" device. Distances in local cloth
// coordinates, with +Y pointing down. Preserve an open gap to the ring.
// Treat the readable badge as two-sided. Flip the pigment alone,
 // with a single orientation per sail or vertical banner, never the cloth.
float2 frontPigment(float2 uv,uint m,constant Params& p,device const Pose& q){
 if((p.hull!=14 && p.hull!=16) || (m!=4 && m!=8))return uv;
 float3 axis=m==8?-q.a:q.c*cos(p.brace.x)+q.a*sin(p.brace.x);
 float3 center=q.o+p.scale*q.a*(m==8?(p.hull==16?-14.42:-14.2):(p.hull==16?2.:1.95));
 if(axis.x*center.z<axis.z*center.x)uv.x=1.-uv.x;
 return uv;
}
// Seven luminaries. Fold into the nearest of six radial sectors.
float sevenStars(float2 q){
 float2 a=abs(q);
 float along=max(a.y,dot(a,float2(.8660254,.5)));
 float r2=dot(a,a);
 float d=sqrt(max(0.f,min(r2,r2+.68*.68-1.36*along)))-.29;
 return inkAt(d,clamp(.54*fwidth(d),.002f,.24f));
}
float sekiMon(float2 q){
 float aa=clamp(.58*max(length(dfdx(q)),length(dfdy(q))),.003f,.096f);
 float radius=length(q);
 float rim=abs(radius-.905)-.085;
 float stem=max(abs(q.x+.042)-.091,abs(q.y+.055)-.525);
 float arm=max(abs(q.x-.213)-.284,abs(q.y+.154)-.081);
 float sole=max(abs(q.x)-.587,abs(q.y-.393)-.086);
 return inkAt(min(min(rim,sole),min(stem,arm)),aa);
}
// Hidari mitsudomoe. A broad, round head and a tapering outer
// sweep repeated three times. The bolt coordinates point down.
float tomoe(float2 p){
 float r=length(p);
 // Repeat one sector with its neighbour's head across the seam.
 float a=fract(atan2(-p.x,-p.y)*.47746483+.000001)*2.09439510;
 float near=min(a,2.09439510-a);
 float head=sqrt(max(0.f,r*r+.3025-1.10*r*cos(near)))-.38;
 float outer=.93+.064*sin(a*.93);
 float inner=.17+.854*smoothstep(.0,2.06,a);
 float d=min(head,max(r-outer,inner-r));
 return inkAt(d,clamp(.54*fwidth(d),.002f,.15f));
}
// An invented house mark, 末, cut into a red roundel. All distances
// are continuous on the fore course, even where the foot gathers.
float sueMark(float2 p){
 p.x=abs(p.x);
 float top=max(p.x-.65,abs(p.y+.385)-.075);
 float bar=max(p.x-.49,abs(p.y+.083)-.071);
 float vertical=max(p.x-.074,abs(p.y)-.712);
 float flank=max(abs(p.x*.696-p.y*.718-.077)-.079,max(p.x-.62,-p.y-.072));
 float glyph=min(min(top,bar),min(vertical,flank));
 float r=length(p),d=min(abs(r-.944)-.046,max(-glyph,r-.834));
 return inkAt(d,clamp(.58*fwidth(d),.002f,.118f));
}
#include "marks41.inc"
float3 sailInsignia(float3 base,float2 uv,uint identity,uint material,uint hull,uint panel,bool alternate,bool command,texture2d<half> lion){
 if(isGalleon(hull)&&identity!=0u){
   float3 ink=hull?float3(.038,.217,.288):float3(.54,.066,.039);
   float rim=min(min(uv.x,1.-uv.x),abs(uv.y-.93));
   float aa=max(.001f,.55*fwidth(rim));
   float3 cloth=mix(base,ink,.84*inkAt(rim-.018,aa));
   cloth=mix(cloth,float3(.90,.59,.229),.85*inkAt(abs(rim-.032)-.005,aa));
   if(panel!=1)return cloth;
   float2 q=uv-.5;
   if(alternate){q.x-=.16;q.y+=.10;q*=1.53;}
   q.x*=1.20;
   if(hull==5){
      float2 g=abs(q);float2 a=float2(max(g.x,g.y),min(g.x,g.y));
      float dist=max(a.x-.264,a.y-.044-.112*a.x*a.x*6.);
      float inside=max(a.x-.219,a.y-.015);
      cloth=mix(cloth,float3(.60,.056,.028),.98*inkAt(dist,.006));
      return mix(cloth,base,.96*inkAt(inside,.005));
   }
   float2 a=abs(q);
   float d=max(abs(a.x-a.y)*.707-.029,max(a.x,a.y)-.226);
   float branch=abs(a.x+a.y-.297)-.014;
   d=min(d,max(branch,abs(a.x-a.y)-.115));
   float r=length(q);
   cloth=mix(cloth,ink,.96*inkAt(min(d,r-.116),.005));
   float castle=max(abs(a.x-.055*round(a.x/.055))-.022,max(a.x-.073,abs(q.y)-.048));
   castle=min(castle,max(a.x-.074,abs(q.y-.032)-.028));
   return mix(cloth,float3(.985,.695,.241),.95*inkAt(min(castle,abs(r-.101)-.008),.005));
 }
 if(hull>=18)return identity==9?atlasCanvas(base,uv,hull,panel,alternate,command):base;
 if(hull==17){
    if(identity!=8u)return base;
    float2 q=(uv-float2(.5,.475))*float2(1.198,1.)/.286;
    float edge=min(uv.x,1.-uv.x);
    float hem=min(edge-.024,min(abs(uv.y-.91)-.015,abs(uv.y-.948)-.005));
    float3 tone=mix(base,float3(.041,.204,.216),.92*inkAt(hem,max(.001f,.64*fwidth(hem))));
    return mix(tone,float3(.637,.102,.050),.96*sueMark(q));
 }
 if(hull==16){
    if(identity!=7u)return base;
    float2 q=(uv-float2(.5,.466))*float2(1.375,1.)/.306;
    float edge=min(uv.x,1.-uv.x);
    float2 lower=float2(abs(uv.y-.901)-.018,abs(uv.y-.94)-.006);
    float hem=min(min(edge-.021,abs(edge-.039)-.004),min(lower.x,lower.y));
    float band=inkAt(hem,max(.001f,.64*fwidth(hem)));
    float3 tone=mix(base,float3(.48,.073,.044),.89*band);
    return mix(tone,float3(.069,.083,.096),.971*tomoe(q));
 }
 if(hull==15){
    if(identity!=6u)return base;
    float2 q=(uv-float2(.5,.456))*float2(1.25,1.)/.288;
    float edge=min(uv.x,1.-uv.x);
    float hem=inkAt(min(edge-.020,abs(edge-.037)-.004),max(.002f,fwidth(edge)));
    return mix(base,float3(.064,.108,.167),.955*max(sevenStars(q),hem));
 }
 if(hull==14){
    if(identity!=5u)return base;
    float2 pos=(uv-float2(.50,.449))*float2(1.082,1.)/.278;
    float3 tone=mix(base,float3(.103,.149,.210),.94*sekiMon(pos));
    float edge=min(uv.x,1.-uv.x);
    float hem=inkAt(edge-.022,max(.002f,fwidth(edge)));
    return mix(tone,float3(.178,.211,.247),hem*.95);
 }
 if(identity==0u || identity>4u || (identity==4u && (panel!=0||hull!=13)))return base;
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
 if(identity==4u){
    constexpr sampler crest(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
    float2 herald=q*float2(.394,-.394)+float2(.50,.48);
    float mask=float(lion.sample(crest,herald).r);
    return mix(base,float3(.57,.091,.047),.94*mask);
 }
 if(identity==3u)return mix(base,privateRose(base,q,aa),.955f);
 float mask=identity==1u?orderOfChrist(q,aa):orderOfSantiago(q,aa);
 float3 red=identity==1u?float3(.593,.087,.046):float3(.527,.048,.058);
 return mix(base,red,mask*.942f);
}
// 旗照哪条船的挂：俘来拖着的（crest.x 第 6 位，accounts.inc）挂我们旗舰那面，crest.y 记着旗舰的船型和徽号；别的照自己的
uint2 ensign104(constant Params& p){return p.crest.x&64u?uint2(p.crest.y&255u,p.crest.y>>8):uint2(p.hull,p.identity);}
float3 flagInsignia(float2 uv,uint identity,uint kind,uint hull,bool command,texture2d<half> lion){
 // Long pennants read by their field and hoist even when the fly turns
 // edge-on. Their badges are design abstractions, not modern state flags.
 float3 ivory=float3(.921,.858,.706);
 if(isGalleon(hull)&&identity!=0u){
   float3 body=hull?float3(.035,.245,.30):float3(.64,.069,.049);
   float2 a=abs(uv-float2(.28,.5));
   float d=hull?min(a.x*2.35,a.y)-.071:abs(uv.y-.5)-.126;
   return mix(body,hull?float3(.987,.92,.71):float3(1.,.72,.18),inkAt(d,.014));
 }
 if(hull>=18)return identity==9?atlasColours(uv,hull,kind,command):ivory;
 if(hull==17){
    if(identity!=8u)return ivory;
    float3 jade=float3(.022,.264,.264),red=float3(.76,.079,.027);
    if(kind==7u){
       float stripe=inkAt(min(abs(uv.x-.804)-.026,abs(uv.x-.884)-.011),max(.001f,fwidth(uv.x)));
       float3 cloth=mix(jade,float3(.98,.71,.25),stripe);
       float w=inkAt(abs(uv.x-.156)-.115,max(.001f,fwidth(uv.x)));
       float2 q=(uv-float2(.156,.5))*float2(5.545,1.)/.357;
       return mix(mix(cloth,ivory,w),red,inkAt(length(q)-1.,max(.004f,fwidth(length(q)))));
    }
    float2 q=(uv-float2(.50,.27))*float2(1.,2.905)/.429;
    float bars=min(abs(uv.y-.81)-.025,abs(uv.y-.89)-.013);
    return mix(mix(jade,float3(.96,.67,.22),inkAt(bars,max(.001f,fwidth(uv.y)))),ivory,sueMark(q));
 }
 if(hull==16){
    if(identity!=7u)return ivory;
    float3 red=float3(.67,.076,.045),black=float3(.063,.073,.094);
    if(kind==7u){
       float2 q=(uv-float2(.17,.5))*float2(5.545,1.)/.436;
       float w=inkAt(abs(uv.x-.17)-.106,max(.001f,fwidth(uv.x)));
       return mix(mix(red,ivory,w),black,tomoe(q));
    }
    float2 q=(uv-float2(.50,.264))*float2(1.,2.905)/.441;
    float bars=min(abs(uv.y-.792)-.044,abs(uv.y-.89)-.014);
    float frame=inkAt(min(uv.x,1.-uv.x)-.036,max(.001f,fwidth(uv.x)));
    return mix(mix(red,black,frame),ivory,max(tomoe(q),inkAt(bars,max(.001f,fwidth(uv.y)))));
 }
 if(hull==15){
    if(identity!=6u)return ivory;
    float3 indigo=float3(.046,.092,.148),gold=float3(.98,.67,.23);
    if(kind==7u){
       float bar=inkAt(abs(uv.x-.195)-.106,max(.002f,fwidth(uv.x)));
       float2 q=(uv-float2(.195,.5))*float2(5.545,1.)/.41;
       return mix(mix(indigo,ivory,bar),indigo,sevenStars(q));
    }
    float2 q=(uv-float2(.50,.278))*float2(1.,2.905)/.427;
    float bands=inkAt(min(abs(uv.y-.839)-.029,abs(uv.y-.905)-.012),max(.002f,fwidth(uv.y)));
    return mix(mix(indigo,gold,bands),ivory,sevenStars(q));
 }
 if(hull==14){
    if(identity!=5u)return ivory;
    float3 cinnabar=float3(.734,.121,.073),navy=float3(.081,.113,.178);
    if(kind==7u){
       float w=max(.002f,.61*fwidth(uv.x));
       float bars=inkAt(abs(uv.x-.135)-.035,w)+inkAt(abs(uv.x-.25)-.035,w);
       return mix(cinnabar,ivory,saturate(bars));
    }
    float2 q=(uv-float2(.50,.31))*float2(1.,2.905)/.398;
    float border=inkAt(min(uv.x,1.-uv.x)-.036,max(.001f,fwidth(uv.x)));
    float stripe=inkAt(abs(uv.y-.868)-.022,max(.001f,fwidth(uv.y)));
    return mix(mix(cinnabar,navy,border),ivory,max(sekiMon(q),stripe));
 }
 if(identity==0u || identity>4u)return ivory;
 float3 red=float3(.68,.094,.061),gold=float3(.969,.682,.195);
 float3 dark=float3(.053,.162,.258);
 bool mainFlag=kind==7u;
 float2 q=(uv-float2(.443,.50))*float2(mainFlag?2.52f:2.32f,-1.);
 float aa=clamp(.49*max(length(dfdx(q)),length(dfdy(q))),.002f,.115f);
 float rim=inkAt(min(uv.y,1.f-uv.y)-.094f,max(.002f,.55f*fwidth(uv.y)));
 if(identity==4u){
    constexpr sampler crest(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
    float2 field=mainFlag?float2((uv.x-.214)*2.43+.5,uv.y):float2((uv.x-.316)*1.89+.50,uv.y);
    float emblem=float(lion.sample(crest,field).r);
    float edging=inkAt(min(min(uv.y,1.-uv.y),uv.x*2.)-.048,max(.003f,.52*fwidth(uv.y)));
    float stripe=mainFlag?0.:smoothstep(.68,.84,uv.x)*smoothstep(.13,.29,abs(fract(uv.y*6.)-.5));
    return mix(float3(.698,.052,.038),float3(1.,.762,.283),max(emblem,max(.86*edging,.71*stripe)));
 }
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
 if(hull>=10 && identity==2u){
    // Santiago trial motif, not an attribution to a historical fleet. Put the badge near the
    // hoist so the flying end can taper without stretching the sword.
    float ratio=mainFlag?(hull==12?2.285:2.8333):hull==12?2.007:2.629;
    float2 cloth=float2((uv.x-(mainFlag?.191:.49))*ratio,(.5-uv.y)*(mainFlag?1.-.46*uv.x:1.));
    float2 sig=cloth*(mainFlag?3.49:2.89);
    float bw=clamp(.47*max(length(dfdx(sig)),length(dfdy(sig))),.01f,.23f);
    float ink=orderOfSantiago(sig,bw);
    float border=inkAt(min(min(uv.y,1.-uv.y),uv.x*ratio)-.058,max(.002f,.53*fwidth(uv.y)));
    float3 field=mainFlag?ivory:red;
    field=mix(field,mainFlag?red:gold,border);
    if(mainFlag)field=mix(field,red,smoothstep(.35,.375,uv.x));
    return mix(field,mainFlag?red:ivory,ink);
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
// 打仗时的旗。敌船上下全是朱红；旗舰那面大旗红底，两道金边，当中一顶冠，和棱锥上那顶一样，靠旗杆一条金线盘着的旗套。我方一律靛青底一道白
float warCrown(float2 q){                                     // x 往右、y 往下，冠高约 .25，里头是负的；同 prism.h 的 crown
 const float x=abs(q.x),y=q.y;const float band=max(abs(y-.40)-.028,x-.135),body=max(max(y-.355,x-.135-.12*(.355-y)),min(max(.20-y+1.9*x,x-.075),max(.225-y+1.9*abs(x-.135),.055-x)));
 return min(min(band,body),min(length(float2(x,y-.185)),length(float2(x-.155,y-.215)))-.023);
}
float3 warCloth(float3 base,float2 uv,uint m,constant Params& p){
 const uint side=warSide(p);const float3 red=float3(.60,.034,.024),gold=float3(.86,.52,.13);
 if(side==3u){const float a=max(.004f,fwidth(uv.y));return mix(float3(.022,.155,.195),float3(.86,.83,.74),inkAt(abs(uv.y-.5)-.11,a));}
 if(side==1u)return red*(1.-.42*smoothstep(.36,.5,abs(uv.y-.5)));
 const float2 at=float2(uv.x*1.9,uv.y);const float aa=max(.0035f,.8f*length(float2(fwidth(at.x),fwidth(at.y))));      // 旗面长约是高的 1.9 倍
 const float rim=min(min(at.x-.09,1.9-at.x),min(at.y,1.-at.y));
 float ink=max(inkAt(abs(rim-.075)-.030,aa),inkAt(abs(rim-.135)-.008,aa));
 ink=max(ink,inkAt(warCrown((at-float2(1.0,.5))*.46+float2(0,.305)),aa*.46));
 float3 c=mix(red,gold,ink);
 if(at.x<.09)c=mix(gold,red,inkAt(abs(fract(at.x*3.+uv.y*7.)-.5)-.17,max(.01f,fwidth(uv.y*7.))));
 return c;
}
