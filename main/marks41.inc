// Original merchant and squadron devices for the trial. Do not infer a
// ship's country from its hull or assign it a modern national flag.
constant float3 dye41[]={
 float3(.018,.282,.325),float3(.057,.228,.191),float3(.61,.105,.047),
 float3(.56,.098,.048),float3(.033,.233,.192),float3(.072,.134,.265),
 float3(.039,.219,.234),float3(.126,.268,.153),float3(.61,.127,.061),float3(.057,.154,.242),
 float3(.38,.089,.055),float3(.023,.246,.256),float3(.084,.13,.208),
 float3(.067,.278,.204),float3(.59,.123,.069),float3(.055,.223,.298),float3(.071,.135,.18)};
float rose41(float2 q){
 float2 a=abs(q);a=float2(max(a.x,a.y),min(a.x,a.y));
 return min(a.x+3.4*a.y,(a.x+a.y+2.3*(a.x-a.y))*.78);
}
float brand41(float2 q,uint h){
 float2 a=abs(q);float r=length(q);
 float outline=abs(r-.91)-.041;
 float d;
 if(h<21){
    // Octagonal lozenge and piercing. Rotate half a point on the sambuk.
    float o=h==19?.3926991f:0.f;
    float2 b=abs(float2(q.x*cos(o)-q.y*sin(o),q.y*cos(o)+q.x*sin(o)));
    float box=min(max(b.x,b.y),dot(b,float2(.707107)));
    d=h==20?min(max(r-.86,.69-length(q-float2(.30,-.17))),rose41((q-float2(.53,-.26))*3.28)-.89)
           :min(max(box-.645,.38-box),min(abs(r-.30)-.058,r-.14));
 }else if(h==21){
    float bend=abs(a.x-abs(q.y+.15))-.102;
    d=min(max(bend,a.x-.57),max(a.x-.083,a.y-.78));
    d=min(d,max(abs(q.y-.56)-.073,a.x-.46));
 }else if(h==22||h==23||h>=31){
    float ray=rose41(q);
    d=min(max(ray-.83,.26-r),abs(r-.21)-.062);
    if(h>=31)d=min(d,max(abs(r-.67)-.028,.10-min(a.x,a.y)));
 }else{
    // Fouled anchor, with a ring, stock and two flukes.
    float shank=max(a.x-.074,abs(q.y-.035)-.594);
    float stock=max(abs(q.y+.25)-.068,a.x-.434);
    float eye=abs(length(q+float2(0,.587))-.136)-.059;
    float sweep=max(abs(length(q-float2(0,-.007))-.638)-.078,.214-q.y);
    float fluke=max(max(.35-a.x,a.x-.685),max(max(.089-q.y,.76-a.x-q.y),q.y-.421+.40*(a.x-.47)));
    d=min(min(shank,eye),min(stock,min(sweep,fluke)));
 }
 d=min(d,outline);
 return inkAt(d,clamp(.54*fwidth(d),.002f,.24f));
}
// Project livery for the lead ship of the line. Same cloth, alpha and
// existing wind-driven geometry in the color, shadow and mirror passes.
bool command46(constant Params& p){
 return p.hull==30 && p.link45.x==0. && p.identity==9;
}
constant float3 madder46=float3(.62,.068,.038);
constant float3 flax46=float3(.94,.666,.24);
float3 atlasCanvas(float3 base,float2 uv,uint h,uint mast,bool alternate,bool command){

 float3 paint=dye41[h-18];
 float edge=min(uv.x,1.-uv.x);
 float hem=min(edge-.013,abs(uv.y-.942)-.009);
 float border=inkAt(hem,max(.001f,.62*fwidth(hem)));
 float3 result=mix(base,paint,border*(h==21?.82:.47));
 // Dimension from the centreline and the midpoint of each leech. Use
 // cloth space, preserving the emblem during gather and heavy weather.
 bool main=mast==((h==19||h==20||h==22||h==23||h>=29)?1u:0u);
 if(command){
    float foot=abs(uv.y-.941);
    float rim=min(edge-.018,foot-.018);
    float fine=min(abs(edge-.033),abs(foot-.030))-.005;
    result=mix(base,madder46,inkAt(rim,max(.001f,.54*fwidth(rim)))*.92);
    result=mix(result,flax46,inkAt(fine,max(.001f,.58*fwidth(fine)))*.83);
 }
 if(h==29){
    float band=min(edge,abs(uv.y-.94));
    float aa=max(.001f,.58*fwidth(band));
    result=mix(base,paint,.82*inkAt(band-.016,aa));
    result=mix(result,flax46,.92*inkAt(abs(band-.029)-.005,aa));
 }
 if(!main)return result;
 AtlasPanel cut=atlasCuts[h-18][mast][((h==26 && mast==0)||(h==29||h==30)) && alternate?4:0];
 float width=.5*length(cut.a.xyz+cut.c.xyz-cut.b.xyz-cut.d.xyz);
 float height=max(.01f,.5*length(cut.a.xyz+cut.b.xyz-cut.c.xyz-cut.d.xyz));
 float2 q=(uv-float2(cut.d.w==1.? .55:.5,.486))*float2(width,height);
 q/=min(width,height)*(h==21?.305:cut.d.w==1.?.22:h>=31?.191:.252);
 if(cut.d.w==1.)q.y-=.46*q.x;
 if((h==29||h==30)&&alternate){
   float2 a=mix(cut.a.xy,cut.b.xy,uv.x),b=mix(cut.c.xy,cut.d.xy,uv.x);
   float2 pt=mix(a,b,uv.y);
   float2 centre=.32*cut.a.xy+.32*cut.b.xy+.36*cut.d.xy;
   q=(centre-pt)/1.11;
 }
 if(h==29){
    float r=length(q);
    float aa=max(.005f,.59*fwidth(r));
    float x=abs(q.x),y=q.y;
    // A steeply swept pair of wings over a split tail.
    float t=x/1.36;
    float wing=max(abs(y+.06+.83*t*t-.12*t)-.254*(1.-t)*(1.+.57*sin(5.*t)),t-1.);
    float body=length(float2(q.x*2.55,y+.038))-.441;
    float tail=max(abs(x-.34*(y-.14))-.119*(.99-y),max(.17-y,y-.99));
    float bird=min(wing,min(body,tail));
    float ring=inkAt(abs(r-.957)-.045,aa);
    result=mix(result,flax46,ring*.97);
    result=mix(result,base,inkAt(bird-.046,aa));
    return mix(result,paint,.96*inkAt(bird,aa));
 }
 if(command){
    // Gilt rope enclosing the anchor, with four cardinal points.
    float radius=length(q);
    float aa=max(.003f,.55*fwidth(radius));
    float rope=inkAt(abs(radius-1.065)-.072,aa);
    float2 a=abs(q);
    float angle=atan2(q.y,q.x);
    float petal=powr(abs(cos(4.*angle)),10.);
    float card=powr(abs(cos(2.*angle)),12.);
    float ray=inkAt(radius-1.13-.209*petal-.074*card,aa)*smoothstep(1.08,1.145,radius);
    float ticks=inkAt(abs(radius-1.173)-.044,aa)*smoothstep(.64,.94,cos(32.*angle))*(1.-smoothstep(.036,.115,aa));
    result=mix(result,paint,.80*ray);
    result=mix(result,flax46,.92*ticks);
    float points=abs(max(a.x,a.y)-1.148)+1.68*min(a.x,a.y)-.206;
    result=mix(result,flax46,rope*.935);
    result=mix(result,madder46,max(inkAt(points,aa),inkAt(abs(radius-.91)-.048,aa))*.948);
    paint=mix(float3(.045,.119,.204),madder46,smoothstep(.83,.88,radius));
 }
 return mix(result,paint,.90*brand41(q,h));
}
float3 atlasColours(float2 uv,uint h,uint kind,bool command){
 float3 ivory=float3(.956,.889,.735),ochre=float3(.95,.612,.139);
 float3 field=dye41[h-18],fly=h==18||h==19?ochre:float3(.635,.11,.058);
 if(h==29)fly=ivory;
 if(command){field=madder46;fly=ochre;}
 float hem=min(uv.y,1.-uv.y);
 float line=inkAt(hem-.065,max(.002f,.65*fwidth(uv.y)));
 float2 q=(uv-float2(.207,.5))*float2(2.62,1.);
 float d=h>=24&&h<=30?min(abs(q.x),abs(q.y))-.068:abs(q.x)+abs(q.y)-.33;
 float stamp=inkAt(d,max(.002f,.62*fwidth(d)));
 float stripe=inkAt(abs(uv.x-.655)-.027,max(.001f,.55*fwidth(uv.x)));
 float3 color=mix(field,kind==7?fly:ochre,smoothstep(.78,.79,uv.x));
 return mix(mix(color,ochre,line),ivory,max(stamp,stripe));
}
