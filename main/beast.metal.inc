// The skin of the shark: the mesh of sharkform.h hung on the spine of shark.h.
// `at` is camera relative, like everything else that is drawn; `form` holds the
// length, how far the mouth stands open, and how wet it is.
// `mood` holds how soft the corner of the mouth is, which beast it is, its breath, and its size against the first shark.
// `life`: eyes rolled back, colour risen or gone, breath, the clock. `cut` holds the
// wounds: where along it, where round it, when, and how wide in metres.
struct Beast {float4 form,mood,gape,life,cut[12],at[225],up[225],limbs;};
struct BeastPoint {packed_float3 rest,normal;packed_float2 uv;uint part,spare;};
struct BeastV {float4 screen [[position]];float3 world,normal,rest;float2 uv;uint part [[flat]];uint limb [[flat]];float3 down;float shed;};
// Where the backbone, or an arm, runs at x: the place, and its three ways.
struct BeastLine {float3 at,T,U,S;float shed;};
static BeastLine beastLine(constant Beast& b,int from,float along){
 // Catmull-Rom along the spine; what reaches past an end goes on straight.
 float x=clamp(along,0.f,1.f)*24.;int j=min(23,int(x));float f=x-j;
 constant float4* at_=b.at+from;constant float4* up_=b.up+from;
 float3 p1=at_[j].xyz,p2=at_[j+1].xyz,p0=j?at_[j-1].xyz:2.*p1-p2,p3=j<23?at_[j+2].xyz:2.*p2-p1;
 float3 m1=.5*(p2-p0),m2=.5*(p3-p1);float f2=f*f,f3=f2*f;BeastLine l;
 l.at=(2.*f3-3.*f2+1.)*p1+(f3-2.*f2+f)*m1+(3.*f2-2.*f3)*p2+(f3-f2)*m2;
 l.T=normalize((6.*f2-6.*f)*p1+(3.*f2-4.*f+1.)*m1+(6.*f-6.*f2)*p2+(3.*f2-2.*f)*m2);
 l.U=mix(up_[j].xyz,up_[j+1].xyz,f);l.U=normalize(l.U-l.T*dot(l.U,l.T));l.S=cross(l.U,l.T);
 l.shed=mix(at_[j].w,at_[j+1].w,f);return l;
}
static BeastV beastPoint(constant BeastPoint& v,constant Beast& b){
 float3 q=v.rest,n=v.normal;uint part=v.part;
 // Jaws, as in sharkform.h.
 float2 hinge=b.gape.xy;float band=b.mood.x,raise=b.gape.z;const bool limb=v.spare>0u;const int from=int(v.spare&15u)*25;
 const float nape=saturate((q.y-hinge.y-.024)/.060);float t=saturate((q.x-hinge.x+1.057*band)/(3.286*band*(1.+1.1*nape))),w=limb?0.:1.-t*t*(3.-2.*t),k=saturate(((part&7u)==1u?.571*band:q.y-hinge.y+.571*band)/band);      // a tooth goes with the lip it stands on
 k=k*k*(3.-2.*k);
 // Toward the corner of the mouth both jaws give way to the bend of the cheek, so that nothing tears there.
 const float cheek=1.-(1.+raise)*k,corner=smoothstep(hinge.x-1.4*band,hinge.x,q.x);
 float a=b.form.y*b.gape.w*w*(part&8u?mix(1.,cheek,corner):part&16u?mix(-raise,cheek,corner):cheek),c=cos(a),s=sin(a);
 const uint sort=part&7u;const float under=smoothstep(0.,.030,hinge.y-q.y),lean=(q.x-hinge.x-.35*band)/(1.75*band),throat=limb||sort==1u||b.mood.y==2.?0.:b.form.y*b.gape.w*(b.mood.y==1.?.045:.040)*under*exp(-lean*lean);
 float2 arm=q.xy-hinge;q.xy=hinge+float2(c*arm.x-s*arm.y,s*arm.x+c*arm.y);q.y-=throat;
 if(b.mood.y==0.&&(part&16u)&&(sort==1u||v.uv.y>1.5))q.xy-=float2(.0050,.0105)*(b.limbs.z*w*(sort==1u?1.:v.uv.x));
 if(b.mood.y==0.&&sort==1u){const float shut=1.-smoothstep(.04,.24,b.form.y);q.y+=(part&8u?-.0065:.0055)*shut*v.uv.x;if(part&8u)q.z*=1.-.08*shut;}      // shut, the gums cover half of every tooth
 const float now=b.life.w;
 // The sac of the squid fills and empties; when it is struck it clenches. A swelling runs down its arms.
 if(b.mood.y==2.)q.yz*=limb?1.+.045*sin(q.x*34.-2.6*now+(v.spare&15u)):(1.+b.mood.z*sin(1.5*now-3.6*q.x))*(1.-.13*b.form.z*smoothstep(.25,.75,q.x));
 // Wings and flukes give way at their tips.
 else if(!limb&&(part&7u)==6u&&abs(q.z)>.07)q.y+=(abs(q.z)-.07)*.26*sin(1.9*now+(q.z>0.?0.:.5)-6.*q.x);
 n.xy=float2(c*n.x-s*n.y,s*n.x+c*n.y);
 // The whale's arms turn in their sockets; its flukes trail behind their stroke.
 if(b.mood.y==3.&&(part&7u)==6u){
   const float hand=q.z>0.?1.:-1.;
   if(q.x<.6){float2 g=float2(abs(q.z)-.062,q.y+.050),m=float2(hand*n.z,n.y);const float t=b.limbs.x*1.02,u=cos(t),w_=sin(t),far=max(0.,length(g));g=float2(u*g.x-w_*g.y,w_*g.x+u*g.y);m=float2(u*m.x-w_*m.y,w_*m.x+u*m.y);q.z=hand*(.062+g.x);q.y=g.y-.050-.9*far*far*(1.-b.limbs.x);q.x-=.30*far*b.limbs.x;n.z=hand*m.x;n.y=m.y;}
   else q.y+=b.limbs.y*q.z*q.z*3.4;
 }
 // The web hangs between two arms: what it makes of both is halved between them.
 const uint other=(v.spare>>4)&15u;const float across_=float(v.spare>>8)*(1./255.),L=limb?b.form.w:b.form.x;
 if(other){
  float3 A=beastLine(b,from,q.x).at,B=beastLine(b,int(other)*25,q.x).at;const float apart=length(A-B)/(L*max(q.x,.01));
  q.x*=min(1.,1.05/max(apart,.01));                         // where the arms part too widely it reaches less far up them
 }
 BeastLine l=beastLine(b,from,q.x);
 float3 at=l.at,T=l.T,U=l.U,S=l.S;
 if(other){
  const BeastLine g=beastLine(b,int(other)*25,q.x);const float3 way=g.at-at;const float wide=length(way);
  at=mix(at,g.at,across_);T=normalize(mix(T,g.T,across_)+1e-4);U=mix(U,g.U,across_);
  float3 N=cross(T,way);const float sure=length(N);N=sure>1e-4*L?N/sure:normalize(U);if(dot(N,U)<0.)N=-N;
  U=N;S=cross(U,T);at-=U*(.10*wide*sin(3.14159*across_)*smoothstep(0.,.10,q.x));
 }
 BeastV o;o.limb=v.spare&15u;
 o.world=at+L*(T*(q.x-clamp(q.x,0.f,1.f))+U*q.y+S*q.z);
 o.normal=T*n.x+U*n.y+S*n.z;o.rest=float3(v.rest);o.uv=v.uv;o.part=part;
 o.down=float3(-T.y,-U.y,-S.y);o.shed=l.shed;return o;
}
vertex BeastV beastV(constant Params& p [[buffer(0)]],constant Beast& b [[buffer(1)]],constant BeastPoint* v [[buffer(2)]],uint id [[vertex_id]]){
 BeastV o=beastPoint(v[id],b);o.screen=projectHull(o.world,p);return o;
}
vertex BeastV beastMirrorV(constant Params& p [[buffer(0)]],constant Beast& b [[buffer(1)]],constant BeastPoint* v [[buffer(2)]],uint id [[vertex_id]]){
 BeastV o=beastPoint(v[id],b);float3 pt=o.world;pt.y=-2.*p.eye-pt.y;o.screen=projectHull(pt,p);return o;
}
// Its hide is worked out in the round, in metres of the beast itself, so nothing
// is stretched over it and nothing slides on it. `px` is what one pixel covers:
// whatever is finer than that is left out instead of glittering.
static float knot(int3 c){uint n=uint(c.x)*374761393u+uint(c.y)*668265263u+uint(c.z)*1440662683u;n=(n^(n>>13))*1274126177u;return float((n^(n>>16))&65535u)*(1./65535.);}
static float grain(float3 x){
 float3 i=floor(x),f=x-i;f=f*f*f*(f*(f*6.-15.)+10.);int3 c=int3(i);
 float4 a=float4(knot(c),knot(c+int3(1,0,0)),knot(c+int3(0,1,0)),knot(c+int3(1,1,0))),b=float4(knot(c+int3(0,0,1)),knot(c+int3(1,0,1)),knot(c+int3(0,1,1)),knot(c+int3(1,1,1)));
 float4 m=mix(a,b,f.z);float2 k=mix(m.xz,m.yw,f.x);return mix(k.x,k.y,f.y)-.5;
}
static float cloud(float3 x,int n,float px){float s=0.,w=.62;for(int i=0;i<n;i++){float k=1.-smoothstep(.30,.75,px);if(k<=0.)break;s+=w*k*grain(x);x=x*2.07+float3(3.1,7.7,1.3);px*=2.07;w*=.52;}return s;}
// Nearest seed, the one after it, and the nearest one's own number.
static float3 cells(float3 x){
 float3 i=floor(x-.5);int3 c=int3(i);float a=9.,b=9.,id=0.;
 for(int k=0;k<8;k++){int3 o=int3(k&1,(k>>1)&1,k>>2);float h=knot(c+o);float3 at=i+float3(o)+.5+.62*(float3(h,fract(h*61.7),fract(h*237.3))-.5),d=x-at;float l=dot(d,d);if(l<a){b=a;a=l;id=fract(h*911.3);}else if(l<b)b=l;}
 return float3(sqrt(a),sqrt(b),id);
}
struct Coat {float3 dye;float matt,relief,gloss,thin;};         // relief in metres; gloss, how smooth it lies; thin, how much light comes through
static float seen(float metres,float px){return 1.-smoothstep(.35,.95,px/metres);}
// Barnacles: a cone with a dark mouth. Gives how much shell there is, and its height.
static float2 shells(float3 P,float per,float px){
 float3 c=cells(P*per);float r=c.x*(1.75-1.05*c.z)+9.*step(c.z,.22),cone=smoothstep(.44,.17,r),hole=smoothstep(.15,.08,r),far=seen(.5/per,px);
 return float2(cone*(1.-.45*hole),cone-.6*hole)*far;
}
static float3 throat(float3 P,float deep,float px,float3 near_,float3 far_){
 float folds=.5+.5*sin(P.x*3.6+5.*cloud(P*.35,2,px*.35));
 return mix(near_,far_,deep)*(.70+.34*folds+.7*cloud(P*.8,3,px*.8));
}
static float3 fang(float root,float3 P,float px){
 float along=cloud(P*float3(3.,.7,3.),2,px*3.);
 return mix(mix(float3(.36,.15,.12),float3(.62,.52,.34),smoothstep(.0,.16,root)),float3(.88,.84,.72),smoothstep(.10,.75,root))*(1.+.55*along);
}
// The shark. Slate above, chalk below, and a torn edge between them. A dull close
// grain like wet sandstone; old rakes and a few raw places; it shines only wet.
static Coat sharkCoat(float3 q,float2 uv,uint part,float px,float4 life){
 uint kind=part&7u;if(uv.y>1.5&&kind==0u&&uv.x>.5)kind=2u;float3 P=q*54.;Coat o={float3(0),1.,0.,.35,0.};
 if(kind==1u){o.matt=.5;o.gloss=.8;o.dye=mix(float3(.50,.20,.17),float3(.90,.87,.78),smoothstep(-.05,.30,uv.x));return o;}
 if(kind==2u){o.matt=.8;o.gloss=.9;o.dye=throat(P,smoothstep(.055,.125,q.x),px,float3(.62,.27,.24),float3(.11,.032,.032));return o;}
 if(kind==3u){o.matt=.1;o.gloss=1.;o.dye=mix(float3(.022,.022,.026),float3(.47,.44,.40),life.x);return o;}
 float a=cloud(P*.20,3,px*.2),b=cloud(P*.85+9.,3,px*.85),c=cloud(P*3.4,2,px*3.4),run=cloud(P*float3(.55,4.2,4.2),2,px*4.2);
 float edge=.006-.020*smoothstep(.06,.17,q.x)+.020*smoothstep(.20,.34,q.x)-.016*smoothstep(.40,.55,q.x)+.012*smoothstep(.6,.95,q.x);
 float torn=q.y-edge+.030*a+.020*b+.007*c,wing=smoothstep(.078,.115,abs(q.z)+.05*a+.03*b)*step(q.x,.55);
 float white=(1.-wing)*(1.-smoothstep(-.0055,.0045,torn));
 float3 slate=mix(float3(.150,.162,.172),float3(.395,.388,.365),saturate(.50+1.15*a+.75*b+.3*c));
 slate*=mix(float3(1.08,1.06,1.02),float3(.60,.65,.71),smoothstep(.0,.080,q.y));
 slate*=1.+.42*run+.34*c;
 slate=mix(slate,float3(.50,.49,.45),.26*smoothstep(.02,.36,cloud(P*.33+31.,5,px*.33)));
 float3 chalk=mix(float3(.66,.64,.58),float3(.92,.90,.84),saturate(.62+1.1*a+.8*b));chalk*=1.+.16*run+.18*c;
 // Slate freckles stray over the white, and the snout is pricked with pores.
 float3 f=cells(P*1.9);chalk=mix(chalk,slate*1.1,.85*smoothstep(.30,.16,f.x)*step(.55,f.z)*smoothstep(.030,.0,-torn)*seen(.3,px));
 float3 col=mix(slate,chalk,white);
 float3 pore=cells(P*3.1);float snout=smoothstep(.075,.035,q.x);col*=1.-.60*snout*smoothstep(.22,.10,pore.x)*seen(.16,px);
 o.relief=.030*b+.012*c+.010*run;
 // Skin folds where it bends: behind the head and down the tail.
 float fold=cloud(P*float3(1.0,.16,.16)+5.,3,px),bends=max(smoothstep(.13,.18,q.x)*smoothstep(.32,.24,q.x),.5*smoothstep(.62,.78,q.x));
 o.relief+=(.13-.09*white)*fold*bends;col*=1.+(.35-.33*white)*fold*bends;
 // Five slits. Each is the free edge of a flap that swells toward it and drops.
 float open_=.5+.5*sin(life.w*1.7);
 for(int i=0;i<5;i++){
   float mid=-.008+.0022*i,tall_=.040-.0028*i,y=(q.y-mid)/tall_,x=.166+.0135*i+.0105*(1.-y*y)-.004*y+.0010*b,d=(q.x-x)*54.;
   float in_=1.-smoothstep(.80,1.05,abs(y)),wide=.05+.05*open_*(1.-y*y);
   float slit=in_*(1.-smoothstep(wide,wide+.05+px,abs(d))),flap=in_*smoothstep(-.70,-.05,d)*step(d,0.),lee=in_*exp(-max(d,0.)*4.5)*step(0.,d);
   col=mix(col,float3(.085,.040,.038),.90*slit);col*=1.+.10*flap-.38*lee*(1.-slit);o.relief+=.11*flap-.05*slit;
 }
 // Healed scratches in sheaves, pale with a dark lip, all along the flank.
 for(int i=0;i<13;i++){
   float h=fract(.37+i*.618);if(((q.z>0.)!=bool(i&1)))continue;float2 at=float2(.05+.78*h,-.012+.075*fract(h*7.3)),way=normalize(float2(1.,.75*(fract(h*13.7)-.45)));
   float2 d=q.xy-at;float x=dot(d,way),y=dot(d,float2(-way.y,way.x))+.6*x*x*(h-.5)+.0012*b;
   float len=.016+.045*fract(h*3.1),rake=abs(fract(y/.0052+.5)-.5)*.0052;
   bool sheaf=i%3==0;float line=sheaf?exp(-rake*rake*2.6e6)*smoothstep(.0125,.010,abs(y)):exp(-y*y*1.3e6);
   float cut=line*smoothstep(len,.4*len,abs(x+.4*y))*saturate(.65+1.4*b);
   col=mix(col,float3(.66,.63,.58),.62*cut);o.relief-=.035*cut;
 }
 float rim=max(smoothstep(.150,.205,q.y)*step(.3,q.x)*step(q.x,.6),smoothstep(.16,.235,abs(q.z)));
 col*=1.-.40*rim*saturate(.7+b);if(kind==6u)o.thin=.35+.65*rim;
 // The lips: raw gum over the upper teeth when they show, a furrow at the corner.
 float t=saturate((q.x-.04)/.102),jaw=q.y+.0155+.0145*t*t,span=smoothstep(.038,.05,q.x)*smoothstep(.150,.132,q.x);
 col=mix(col,float3(.56,.24,.21)*(1.+.8*b),.80*span*smoothstep(.0075,.0030,abs(jaw-.002))*life.z);
 col*=1.-.55*smoothstep(.0042,.0012,abs(jaw))*span;
 // Socket and nostril.
 float2 e=q.xy-float2(.083,.012);col*=1.-.60*exp(-6500.*dot(e,e))*smoothstep(.02,.03,abs(q.z));
 e=(q.xy-float2(.027+.004*sin(q.y*300.),.000))*float2(1.,.42);col*=1.-.80*exp(-1.6e5*dot(e,e))*smoothstep(.010,.016,abs(q.z));
 o.dye=max(col,.02);return o;
}
// The mouth: a grey old back like a whale's gone to stone, cracked into plates
// above, crusted along the lips, pleated and sallow under the jaw.
static Coat mawCoat(float3 q,float2 uv,uint part,float px,float4 life){
 uint kind=part&7u;float3 P=q*84.;Coat o={float3(0),1.2,0.,.55,0.};
 if(kind==1u){o.matt=.6;o.gloss=.75;o.dye=fang(uv.x,P,px)*float3(.93,.88,.78);return o;}
 const bool lips=uv.y>1.5;                                 // the sheets of the jaws carry in uv.x how far out of the mouth a point lies
 if(kind==2u){o.matt=.9;o.gloss=1.;o.dye=throat(P,smoothstep(.05,.26,q.x),px,float3(.56,.25,.205),float3(.150,.046,.040));if(lips)o.dye=mix(o.dye,float3(.50,.235,.185)*(1.+.8*cloud(P*1.3,2,px*1.3)),.8*smoothstep(.76,.93,uv.x));o.relief=.10*sin(P.x*3.6);return o;}
 if(kind==3u){
   float d=(q.z>0.?uv.x:1.-uv.x)*3.14159,a=uv.y*6.2831853;float2 e=d*float2(cos(a),sin(a));o.matt=.05;o.gloss=1.;
   float slot=smoothstep(.30,.22,length(e*float2(2.4,.62))),iris=smoothstep(1.02,.90,d),fire=.7+.9*(.5+grain(float3(a*5.,d*2.,3.)));
   o.dye=mix(mix(float3(.060,.040,.030),mix(float3(.80,.58,.14),float3(.42,.17,.03),smoothstep(.45,.95,d))*fire,iris),float3(.008),slot);float lid=smoothstep(-.05,.05,abs(e.y)-1.5*(1.-life.z));o.dye=mix(o.dye,float3(.10,.092,.085),lid);o.gloss=mix(1.,.3,lid);return o;}
 float a=cloud(P*.11,3,px*.11),b=cloud(P*.46+4.,3,px*.46),c=cloud(P*2.1,2,px*2.1);
 float high=smoothstep(-.02,.075,q.y+.03*a),under=smoothstep(.0,-.070,q.y+.06*a+.02*b);
 float3 hide=mix(float3(.150,.140,.128),float3(.560,.505,.425),saturate(.46+1.25*a+.85*b+.25*c));
 hide=mix(hide,hide*float3(.76,.79,.82),.85*high);
 // Plates: large and cracked on the back, dying out down the flank.
 float3 bent=P+2.6*float3(grain(P*.33),grain(P*.33+9.),grain(P*.33+19.)),s1=cells(bent*float3(.24,.36,.36)),s2=cells(bent*.95);
 float bony=saturate(.25+.9*high+1.1*b)*(1.-under),crack=(1.-smoothstep(.0,.20,s1.y-s1.x))*saturate(.55+2.*c+1.2*b),fine=(1.-smoothstep(.0,.20,s2.y-s2.x))*saturate(.5+2.*c),far=seen(.9,px);
 hide*=1.-.40*crack*bony-.24*fine*far*(1.-.5*under);hide*=.88+.30*s1.z*bony+.20*s2.z*far;
 o.relief=.34*bony*(1.-smoothstep(.0,.75,s1.x))+.10*far*(1.-smoothstep(.0,.7,s2.x))+.22*b+.05*c;
 // Long creases from the brow to the tail.
 float crease=cloud(P*float3(.10,.75,.75)+2.,3,px*.75);hide*=1.+.75*crease*(1.-.5*under);o.relief+=.40*crease;
 // Under the jaw it hangs in pleats.
 float turn=atan2(q.z,-q.y-.02),pleat=.5+.5*sin(turn*23.+3.*a+1.5*b),sag=under*smoothstep(.62,.30,q.x);
 hide=mix(hide,float3(.52,.475,.395)*(1.+.7*b+.4*c),.70*under);hide*=1.-.42*sag*pow(pleat,3.);o.relief-=.30*sag*pow(pleat,3.);
 // Lips: a crust of old shell and callus.
 float t=saturate((q.x-.010)/.295),lip=q.y-(.010-.070*t*t),near_=smoothstep(.024,.004,abs(lip)+.012*b)*step(q.x,.32);
 float3 k=cells(P*1.5);hide=mix(hide,mix(float3(.33,.285,.225),float3(.62,.575,.47),k.z)*(1.-.5*smoothstep(.06,.0,k.y-k.x)),.85*near_*(.35+.65*far));o.relief+=.20*near_*(1.-smoothstep(.0,.6,k.x));
 // Barnacles in colonies.
 float2 shell=shells(P,.95,px);float colony=smoothstep(.06,.24,cloud(P*.24+17.,4,px*.24));hide=mix(hide,float3(.52,.49,.42)*(1.+.8*c),.75*shell.x*colony);o.relief+=.26*shell.y*colony;
 hide=mix(hide,float3(.120,.135,.068),.42*smoothstep(.10,.26,cloud(P*.2+7.,3,px*.2))*(1.-under));
 // What fought it before: pale welts across the brow.
 for(int i=0;i<9;i++){float h=fract(.21+i*.618);if((q.z>0.)!=bool(i&1))continue;float2 d=q.xy-float2(.07+.7*h,.01+.08*fract(h*5.1)),way=normalize(float2(.6+h,.8-1.4*fract(h*9.)));
   float x=dot(d,way),y=dot(d,float2(-way.y,way.x))+.0025*b,cut=exp(-y*y*2.2e5)*smoothstep(.05,.015,abs(x));hide=mix(hide,float3(.60,.52,.46),.55*cut);o.relief-=.12*cut;}
 // The socket is sunk in shadow; so are the nostril and the slot behind the gill.
 float side_=atan2(q.y,abs(q.z));float2 e=float2(q.x-.150,(side_-.80)*.12);hide*=1.-.62*exp(-2100.*dot(e,e));
 e=float2(q.x-.026,(side_-1.02)*.055);hide*=1.-.85*exp(-3.e4*dot(e,e));
 float gill=q.x-(.372+.018*cos(2.*side_));hide*=1.-.62*exp(-abs(gill)*(gill>0.?170.:900.))*smoothstep(1.05,.8,abs(side_));
 if(kind==7u){
   // Skin stretched between the jaws: raw at its edge, strung with sinews.
   float strand=grain(float3(uv.x*24.,uv.y*.9,q.z*30.)),f=smoothstep(.62,.10,uv.x);hide=mix(hide,mix(float3(.40,.17,.135),float3(.60,.33,.25),saturate(.5+1.6*strand)),.35+.60*f)*(1.+.7*strand);
   o.relief=.22*strand;o.gloss=.8;o.thin=.5;
 }
 if(kind==6u){o.thin=.9;float ray=.5+.5*sin(uv.x*94.+3.*b);hide=mix(hide*float3(.95,.84,.74),float3(.36,.215,.165)*(1.+1.2*a+.8*b),.55)*(.80+.26*ray);}
 if(lips){float raw=smoothstep(1.10,.97,uv.x);hide=mix(hide,float3(.30,.150,.120)*(1.+.8*b+.5*c),.85*raw);o.gloss=mix(o.gloss,.9,raw);}
 o.dye=max(hide,.015);return o;
}
// The white whale: ivory, never paper. The brow is scored with rings and rakes;
// behind the head it is wrinkled like a dried plum.
static Coat whaleCoat(float3 q,float2 uv,uint part,float px,float4 life){
 uint kind=part&7u;float3 P=q*66.;Coat o={float3(0),.8,0.,.50,0.};
 if(kind==1u){o.matt=.6;o.gloss=.7;o.dye=fang(.25+uv.x,P,px);return o;}
 if(kind==2u){o.matt=.7;o.gloss=.9;o.dye=throat(P,smoothstep(.10,.24,q.x),px,float3(.78,.58,.54),float3(.22,.10,.10));return o;}
 if(kind==3u){o.matt=.1;o.gloss=1.;o.dye=float3(.030,.024,.022);return o;}
 float a=cloud(P*.14,3,px*.14),b=cloud(P*.62+4.,3,px*.62),c=cloud(P*2.8,2,px*2.8);
 float back=smoothstep(.255,.34,q.x+.03*a)*smoothstep(1.,.82,q.x);
 float3 hide=mix(float3(.640,.615,.560),float3(.985,.965,.910),saturate(.66+.95*a+.6*b+.2*c));
 // Grey ghosts of the colour it never had, tea stains of the sea below, and rust under the old irons.
 hide=mix(hide,float3(.40,.395,.385),.34*smoothstep(.04,.36,cloud(P*.17+13.,5,px*.17)));
 hide=mix(hide,float3(.66,.58,.40),.42*smoothstep(.02,.24,cloud(P*.10+29.,3,px*.1)+.16-1.6*max(q.y,-.03)));
 hide*=1.+.20*c;
 float3 f=cells(P*1.25);hide=mix(hide,float3(.40,.38,.35),.40*smoothstep(.24*f.z,.10*f.z,f.x)*step(.45,f.z)*seen(.4,px));
 // Ripples run lengthwise and break up; no two of them meet.
 float turn=atan2(q.y,abs(q.z)),sharp=seen(.35,px),bow=2.2*cloud(P*float3(.13,.24,.24)+3.,2,px*.24);
 float r1=abs(fract(turn*3.4+1.5*bow)-.5)*2.,r2=abs(fract(turn*7.3-2.1*bow+1.2*a+.3)-.5)*2.;back*=smoothstep(.72,.42,q.x);
 float on1=smoothstep(-.10,.22,grain(P*float3(.21,.5,.5)+11.)+.10),on2=smoothstep(-.05,.25,grain(P*float3(.34,1.,1.)+23.)),valley=max(smoothstep(.55,1.,r1)*on1,.7*smoothstep(.5,1.,r2)*on2*sharp),swell=(1.-r1)*on1;valley*=.45+.9*saturate(.5+1.6*b);
 hide*=1.-(.30*valley-.05*swell)*back;o.relief=(.12*swell-.06*valley)*back+.05*b+.012*c;o.gloss-=.15*back;
 // Round scars of a squid's suckers, in bent rows as it held on.
 for(int i=0;i<34;i++){float h=fract(.13+i*.618);if((q.z>0.)!=bool(i&1))continue;int row=i/6;float r0=fract(row*.381+.2),u=(i%6)*.0085;
   float2 at=float2(.020+.19*r0+u,-.026+.085*fract(r0*5.7)+u*(r0-.4)*1.9+.9*u*u*9.*(r0-.5));float R=.0021+.0026*fract(h*23.),d=length(q.xy-at)+.0010*b;
   float ring=exp(-(d-R)*(d-R)*2.6e6)*saturate(.35+2.2*b+1.2*c);hide*=1.-.42*ring;o.relief-=.05*ring;}
 for(int i=0;i<22;i++){float h=fract(.44+i*.618);if((q.z>0.)!=bool(i&1))continue;float2 d=q.xy-float2(.02+.8*h*h,-.03+.10*fract(h*7.7)),way=normalize(float2(1.,1.5*(fract(h*13.)-.5)));
   float x=dot(d,way),y=dot(d,float2(-way.y,way.x))+.9*x*x*(h-.5)+.0012*b,twin=i%4?abs(y):abs(abs(y)-.0022),cut=exp(-twin*twin*1.6e6)*smoothstep(.055*h+.02,.004,abs(x))*saturate(.35+2.*b+1.5*c);hide*=1.-.40*cut;o.relief-=.045*cut;}
 float2 lice=shells(P,1.6,px);float nest=smoothstep(.13,.24,cloud(P*.26+41.,3,px*.26));hide=mix(hide,float3(.70,.62,.48),.50*lice.x*nest);o.relief+=.035*lice.y*nest;
 // Round the eye, the lip, and the blowhole at the left of the brow.
 float2 e=q.xy-float2(.246,-.027);float l=length(e*float2(1.,1.4));hide*=1.-.50*exp(-9000.*l*l);float lids=.5+.5*sin(l*900.+2.*b);hide*=1.-.22*lids*smoothstep(.022,.008,l);
 float jaw=q.y+.0425-.0035*saturate((q.x-.046)/.186);hide*=1.-.60*smoothstep(.0035,.0008,abs(jaw))*smoothstep(.050,.060,q.x)*smoothstep(.236,.222,q.x);
 float2 blow=q.xz-float2(.022,-.012);hide*=1.-.85*exp(-dot(blow*float2(1.,3.),blow*float2(1.,3.))*4.e4)*step(.03,q.y);
 if(kind==6u)o.thin=.10;
 o.dye=max(hide,.03);return o;
}
// The great squid: brick and liver, clouded and warty, its under side and suckers
// pale. Its colour is alive: it darkens in a rage, blanches when it is struck, and
// goes out altogether when it dies.
static Coat squidCoat(float3 q,float2 uv,uint part,bool limb,float px,float4 life){
 uint kind=part&7u;Coat o={float3(0),1.,0.,.70,0.};
 if(kind==3u){
   float d=uv.x*3.14159,a=uv.y*6.2831853;float2 e=d*float2(cos(a),sin(a));o.matt=.05;o.gloss=1.;
   float hole=smoothstep(.36,.30,length(e*float2(.55,1.35-.55*max(0.,life.y)))),iris=smoothstep(.86,.70,d),fleck=.5+grain(float3(cos(a)*9.,sin(a)*9.,d*2.5));
   o.dye=mix(mix(float3(.30,.19,.13),mix(float3(.86,.62,.20),float3(.34,.12,.03),smoothstep(.40,.85,d))*(.55+.9*fleck),iris),float3(.006),hole);
   float lid=smoothstep(-.05,.05,abs(e.y)-1.5*(1.-life.z));o.dye=mix(o.dye,float3(.33,.125,.085),lid);o.gloss=mix(1.,.4,lid);return o;
 }
 float3 P=q*(limb?78.:40.);float g=limb?.0400*pow(max(0.,1.-q.x),.85)+.0030:.3;
 float a=cloud(P*.15,3,px*.15),b=cloud(P*.62+4.,3,px*.62),c=cloud(P*2.6,2,px*2.6);
 if(kind==5u){o.matt=1.;o.gloss=.9;o.thin=.3;float edge=smoothstep(.12,.42,uv.x)*smoothstep(.95,.60,uv.x);o.dye=mix(float3(.46,.21,.16),float3(.90,.74,.60),edge)*(1.+.5*b)*mix(1.,.38,smoothstep(.70,.98,uv.x));return o;}
 // Waves of colour travel over it.
 float wave=.5+.5*sin((limb?-q.x*26.:q.x*15.)+4.*a+life.w*2.6),flush=life.y*(.60+.40*wave);
 float mott=saturate(.50+1.25*a+.85*b+.3*c+.50*flush);
 float3 hide=mix(float3(.70,.350,.225),mix(float3(.500,.175,.105),float3(.150,.045,.036),smoothstep(.45,1.,mott)),smoothstep(.02,.55,mott));
 // Freckles of pigment, each a dot with a pale ring round it.
 float3 f=cells(P*1.15+.4*c);float far=seen(.5,px),dot_=smoothstep(.30,.14,f.x)*step(.35,f.z),halo=smoothstep(.46,.34,f.x)*(1.-smoothstep(.34,.22,f.x))*step(.35,f.z);
 hide=mix(hide,float3(.115,.034,.030),.50*dot_*far*saturate(.5+2.*b));hide=mix(hide,float3(.80,.52,.37),.13*halo*far);hide=mix(hide,float3(.84,.56,.40),.45*smoothstep(.12,.30,cloud(P*1.5+50.,3,px*1.5)));
 // Warts, and folds that gather round the eyes and the neck.
 float3 w=cells(P*.52+.25*b);float wart=1.-smoothstep(.0,.52,w.x);
 float fold=cloud(P*(limb?float3(1.5,.35,.35):float3(.75,.17,.17))+2.,3,px),neck=limb?.35:smoothstep(.62,.18,q.x);
 float net=(1.-smoothstep(.0,.30,w.y-w.x))*saturate(.25+1.8*b);
 hide*=1.+.55*fold*(.4+neck)-.15*net+.12*wart;
 o.relief=(limb?.45:1.)*(.24*wart*(.5+w.z)+.50*fold*(.25+neck)+.12*b+.035*c);
 float belly=kind==6u?step(q.y,0.):limb?smoothstep(.12*g,-.50*g,q.y+.30*g*b):smoothstep(.02,-.16,q.y+.10*a);
 hide=mix(hide,float3(.83,.61,.48)*(1.+.45*b+.3*c),(limb?.82:.40)*belly);
 if(life.y<0.)hide=mix(hide,float3(dot(hide,float3(.3,.5,.2)))*.55+float3(.36,.31,.285),min(1.,-.88*life.y)*(.75+.5*b));
 o.thin=kind==6u?.55:limb?.35*smoothstep(.55,1.,q.x):.12;
 o.dye=max(hide,.012);return o;
}
static Coat beastCoat(BeastV in,constant Beast& b,float px){
 int who=int(b.mood.y+.5);
 return who==1?mawCoat(in.rest,in.uv,in.part,px,b.life):who==2?squidCoat(in.rest,in.uv,in.part,in.limb>0u,px,b.life):who==3?whaleCoat(in.rest,in.uv,in.part,px,b.life):sharkCoat(in.rest,in.uv,in.part,px,b.life);
}
// What the guns have done to it: torn holes with the flesh laid open, and blood
// that runs down from them for as long as it stands out of the sea.
static float gashes(BeastV in,constant Beast& b,float metres,float px,thread Coat& o){
 if(in.limb>0u||(in.part&7u)!=0u)return 0.;
 float3 q=in.rest;float round_=length(q.yz)*metres,turn=atan2(q.y,q.z),raw=0.;
 for(int i=0;i<12;i++){
   float4 w=b.cut[i];if(w.w<=0.)continue;float x=(q.x-w.x)*metres;if(abs(x)>4.5*w.w)continue;
   float d=turn-w.y;d-=6.2831853*round(d*(1./6.2831853));float y=d*round_;if(abs(y)>9.*w.w)continue;
   float lean=fract(i*.618)*3.1416;float2 way=float2(cos(lean),sin(lean)),at=float2(dot(float2(x,y),way),dot(float2(x,y),float2(-way.y,way.x)))/w.w;float3 seed=float3(x,y,i*7.3)/w.w;float rag=cloud(seed*2.3,4,px/w.w*2.3),r=length(at*float2(.62,1.35))+1.25*rag;
   float hole=.85*smoothstep(.52,.05,r),flesh=smoothstep(1.02,.72,r),rim=smoothstep(1.7,1.0,r)*(1.-flesh);
   // Down is toward the belly, on either side.
   float down=(sin(turn)-sin(w.y))*-round_/w.w,age=max(0.,b.life.w-w.z),reach=6.5*(1.-exp(-age*.45));
   float wander=x/w.w+.55*grain(float3(down*.7,i*3.1,1.))+.2*rag,rill=smoothstep(.02,.30,grain(float3(wander*4.6,i*3.1,down*.22))+.10-.045*down)*smoothstep(1.05,.35,abs(wander))*smoothstep(0.,.5,down)*smoothstep(reach,.3*reach,down);
   o.dye=mix(o.dye,float3(.190,.026,.020),.66*rill*(1.-flesh));
   o.dye=mix(o.dye,o.dye*.50+float3(.065,.014,.011),.60*rim);
   o.dye=mix(o.dye,mix(float3(.43,.105,.080)*(1.+1.4*rag),float3(.085,.012,.011),hole),flesh);
   o.relief+=.30*w.w*(.45*rim-flesh-.8*hole);o.gloss=mix(o.gloss,1.,max(flesh,rill));raw=max(raw,max(flesh,.6*rill));
 }
 return raw;
}
// Tilt a normal by a height that is only known pixel by pixel.
static float3 beastGrain(float3 N,float3 at,float high){
 float3 x=dfdx(at),y=dfdy(at),r=cross(y,N),s=cross(N,x);float d=dot(x,r);
 float3 g=sign(d)*(dfdx(high)*r+dfdy(high)*s);float l=length(g),most=.75*abs(d);if(l>most&&l>0.)g*=most/l;
 return normalize(abs(d)*N-g+1e-12);
}
fragment half4 beastF(BeastV in [[stage_in]],constant Params& p [[buffer(0)]],constant Beast& b [[buffer(1)]],device const Pose& hull [[buffer(2)]],
 texture2d<half> noise [[texture(0)]],texture2d<half> light [[texture(1)]],texture2d_array<half> waves [[texture(2)]],texture2d<half> trail [[texture(3)]],
 texture2d_array<half> craft [[texture(4)]],depth2d<float> cast [[texture(5)]]){
 if(b.mood.y==1.&&in.uv.y>1.5)in.part=(in.part&~7u)|(in.uv.x<.97?2u:0u);       // where hide ends and mouth begins is settled pixel by pixel
 const float s=p.scale,metres=in.limb>0u?78.:b.mood.y==2.?40.:b.mood.y==1.?84.:b.mood.y==3.?66.:54.;
 float px=length(fwidth(in.world))/s;Coat coat=beastCoat(in,b,px);float raw=gashes(in,b,metres,px,coat);
 float3 dye=coat.dye;float matt=coat.matt;
 float3 G=normalize(in.normal),V=normalize(-in.world),L=sunDir(p);if((in.part&7u)==2u&&dot(G,V)<0.)G=-G;
 // Its hide seen from within the mouth is flesh.
 if((in.part&7u)==0u&&b.mood.y!=2.&&in.rest.x<.42)dye=mix(dye,float3(.210,.075,.062),smoothstep(-.04,-.18,dot(G,V)));
 float3 N=beastGrain(G,in.world,coat.relief*s);
 Lighting E=incidentAt(light,in.world,p);
 float sheet=level52(in.world.xz,p,waves,trail),gap=(in.world.y+p.eye-sheet)/s;
 // Water runs off it in tongues: a sheet at the sea, then threads, then nothing.
 float2 down=float2(in.rest.x*15.+in.rest.z*4.,gap*.055+.21*p.t);
 float3 run=float3(noise.sample(tile,down).rgb)-.5,slow=float3(noise.sample(tile,float2(in.rest.x*5.,gap*.03+.07*p.t+.4)).rgb)-.5;
 float thread_=smoothstep(.02,.20,run.x+.6*slow.y),wet=saturate(1.10*exp(-max(gap,0.)*.30)+.20+.9*slow.x);
 // On the flat of the back it lies evenly: it only parts where it can run.
 const float side=smoothstep(.97,.45,G.y);
 float film=mix(.55*saturate(1.10*exp(-max(gap,0.)*.30)+.20),wet*mix(.22,1.,thread_),side);
 // The shadows of masts, sails and hull lie on it, and its own fins'.
 float shade=1.;
 if(p.overcast<.98)shade=mix(visibility(cast,(in.world+.05*s*G-hull.o)/s,L,2.4),1.,smoothstep(.76,.98,p.overcast));
 float up=saturate(.5+.5*N.y),face=saturate(dot(N,L)),beam=E.sun*shade;
 float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient);
 float3 blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil)*(.41+.58*E.ambient+.26*E.sun);
 float3 solar=sunlightColor(p)*float3(1.188,1.105,1.047);
 // Under the belly and near the sea there is less sky to see.
 float ao=mix(.50,1.,smoothstep(-.75,.35,G.y))*mix(.72,1.,smoothstep(0.,2.6,gap));
 if((in.part&7u)==2u)ao*=mix(.85,.16,smoothstep(.42*b.gape.x,.95*b.gape.x,in.rest.x));
 // Then the very sum the timber beside it goes through.
 float3 col=illuminate(dye,sky,blue,up,ao,1.,1.,solar*(beam*mix(face,saturate((dot(N,L)+.2)/1.2),.25)));
 // Thin skin lets the sun through from behind, the redder the thicker.
 col+=dye*solar*beam*coat.thin*saturate(-dot(N,L)*.8+.25)*float3(.62,.34,.22);
 col+=float3(.030,.041,.054)*(1.-beam*.71)*ao*(.51+.49*E.ambient);
 col*=1.-film*float3(.24,.20,.17);
 // Throwback of the sun from the water, low on the flanks.
 col+=dye*float3(.10,.19,.20)*E.sun*exp(-.45*max(gap,0.))*saturate(.6-G.y);
 float3 wetN=normalize(mix(N,G,.45*film)+.16*film*float3(run.y,0.,run.z)),H=normalize(L+V);
 // Two coats: a dull hide, and over it the water, which breaks up with the grain.
 float NV=saturate(dot(wetN,V)),NH=saturate(dot(wetN,H)),slick=saturate(coat.gloss*(.30+.70*film)+.35*raw),r2=mix(.30,.020,slick*slick),den=NH*NH*(r2-1.)+1.;
 float lobe=r2/(den*den)*saturate(dot(wetN,L)),graze=pow(1.-NV,5.),dull=pow(saturate(dot(N,H)),13.);
 col+=solar*beam*(.045*matt*dull+(.014+.044*slick)*min(lobe,9.)*(.35+.65*slick));
 float3 ray=reflect(-V,wetN);
 col+=mix(blue*.6,sky*1.06,smoothstep(-.18,.35,ray.y))*ao*(.035+.42*graze+.05*(1.-NV))*(.25+1.05*slick);
 if((in.part&7u)==3u)col+=solar*beam*pow(saturate(dot(G,H)),160.)*1.1+sky*.10*smoothstep(.2,.8,G.y);
 // Where the skin meets the sea: a darker, green wet band, then broken water.
 col*=mix(float3(1.),float3(.66,.78,.80),1.-smoothstep(.1,2.2,gap));
 float2 q=(in.world.xz+p.cam)/s;float4 wake=localTrail(trail,(in.world.xz-p.focus)/s,p);
 float lace=float(noise.sample(tile,q*.11+.04*p.t).g),web=float(noise.sample(tile,q*.47-.05*p.t).r);
 float broken=saturate(.25+.75*wake.z+.35*wake.w),reach=.10+broken*(1.7*lace*lace+.9*web-.25);
 // Broken water clings in shreds, with skin between them, and never as a sheet.
 float shred=.42*lace+.58*web,skirt=(1.-smoothstep(.2*reach,max(.08,reach),gap))*smoothstep(.44,.66,shred+.10*broken-.05*max(gap,0.));
 skirt*=smoothstep(-1.1,-.25,gap)*.6+.4*smoothstep(.55,.72,shred);
 col=mix(col,whiteWater(E,.55,.7),.62*skirt);
 // White threads pour off while the skin is just out.
 float pour=film*smoothstep(.13,.27,run.x+.35*run.z)*exp(-max(gap-1.,0.)*.34)*smoothstep(.2,.9,gap);
 col=mix(col,whiteWater(E,.6,.7),.42*pour);
 // What it lifted out of the sea with it comes down in sheets, which tear
 // into ropes and then threads as they run dry. They fall straight down,
 // whichever way the body lies.
 // Off an arm it drips, there is not hide enough for it to run in ropes.
 if(in.shed>.02){
   float3 R=in.rest*metres,g_=normalize(in.down);float a_=dot(R,g_);
   float3 cross_=R-g_*a_;
   // Where there is water at all, then the ropes it runs in, then the threads of those.
   float sheet_=cloud(cross_*.34+g_*(.075*a_-.62*p.t),2,px*.34);
   float ropes=cloud(cross_*1.55+g_*(.085*a_-.86*p.t)+float3(9.1,2.3,5.7),2,px*1.55);
   float threads=cloud(cross_*4.6+g_*(.17*a_-1.9*p.t)+float3(3.7,8.9,1.9),2,px*4.6);
   float lies=smoothstep(.42-.95*in.shed,.72-.95*in.shed,sheet_+.45*ropes);
   float runs=smoothstep(-.10,.42,ropes+.75*threads+.16*(in.shed-.5)),fine=in.limb>0u?0.:seen(.30,px);
   runs=mix(.30,runs,fine);
   // On the flat of the back it lies as one thin film, with no edges to it.
   lies=mix(.45*smoothstep(.05,.8,in.shed),lies,side);
   // The film only darkens the hide and gives it a shine; the ropes are white with
   // air. On the flat of the back it spreads before it finds an edge to run off.
   col=mix(col,col*float3(.66,.74,.78)+sky*.045,lies*.8);
   col=mix(col,whiteWater(E,.40+.45*runs,.8),lies*runs*(.30+.42*in.shed)*mix(.22,1.,side)*smoothstep(-.2,.3,gap));
 }
 col=sceneLight(col,p);
 return half4(half3(shoulder(mix(col,shipVeil45(V,L,p),shipHaze45(length(in.world),in.world.y+p.eye,p.overcast,p)))),1.h);
}
// Its shadow, in the map the flagship's own lies in.
vertex float4 beastCastV(constant Params& p [[buffer(0)]],constant Beast& b [[buffer(1)]],constant BeastPoint* v [[buffer(2)]],device const Pose& hull [[buffer(3)]],uint id [[vertex_id]]){
 return float4(lightSpace((beastPoint(v[id],b).world-hull.o)/p.scale,sunDir(p)),1.);
}
fragment half4 beastMirrorF(BeastV in [[stage_in]],constant Params& p [[buffer(0)]],constant Beast& b [[buffer(1)]],texture2d<half> noise [[texture(0)]],texture2d<half> light [[texture(1)]],texture2d_array<half> craft [[texture(4)]]){
 if(in.world.y<-p.eye-.05)discard_fragment();
 float3 dye=beastCoat(in,b,.8).dye;Lighting E=incidentAt(light,in.world,p);
 float3 N=normalize(in.normal),sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient);
 return half4(half3(shoulder(sceneLight(illuminate(dye,sky,float3(.05,.15,.19),saturate(.5+.5*N.y),.8,1.,1.,sunlightColor(p)*(E.sun*saturate(dot(N,sunDir(p)))))*.86,p))),1.h);
}
// Into the same map as a foundering hull, see submergedF83.
fragment half4 beastWetF(BeastV in [[stage_in]],constant Params& p [[buffer(0)]],constant Beast& b [[buffer(1)]],texture2d<half> noise [[texture(0)]],
 texture2d_array<half> waves [[texture(3)]],texture2d<half> trail [[texture(6)]],texture2d_array<half> craft [[texture(4)]]){
 float y=in.world.y+p.eye;float cover=1.-smoothstep(.0,.24,y-level52(in.world.xz,p,waves,trail));
 if(cover<=0.||y<-14.)discard_fragment();
 float3 dye=beastCoat(in,b,length(fwidth(in.world))/p.scale).dye;
 float3 N=normalize(in.normal);
 // Light comes down on its back; the flanks fall away into the blue.
 float lit=.55+.42*saturate(N.y)+.20*saturate(dot(N,sunDir(p)));
 // Just under the surface it is as dark as the wet band just above, or the
 // waterline glows.
 float deep=-(y-level52(in.world.xz,p,waves,trail))/p.scale;lit*=mix(mix(.34,.60,saturate(N.y)),1.,smoothstep(.2,4.,deep));
 return half4(half2(saturate(dye.rg*mix(float2(.68,.94),float2(1.),smoothstep(.2,4.,deep))*lit*1.12)),half((y+14.)/20.),1.h)*half(cover);
}

#ifdef DUEL_DAMAGE
// A beast as the water meets it: every part of it that is near the surface, as a
// chain of upright slabs. The host gives where each stands now and stood when the
// water was last solved. All that moves the sea comes from how they move.
// swim89: count, steps a second | reach of it all | then five to a limb:
// its two ends now, its two ends before (x z, height of the middle, half the
// height), and how thick each end is, how wet, how blunt.
struct Wade89 {float share,gap;float2 out,along,vel;float rise,wet,blunt,lid,girth;};
static bool near89(float2 at,constant Params& p,constant float4* swim89){return p.beast[0].w>0.&&all(at>swim89[1].xy)&&all(at<swim89[1].zw);}
// How much of a slab the surface feels: all of it while it stands through, less the deeper it goes.
static float felt89(float y,float h){return saturate((h-y)/(2.*h))*exp(min(0.,y+h)/1.5);}
// Water has to make room for what is in it. Close under the surface it stands up
// over the body as thick as the body is; the deeper that lies, the wider and lower
// the swelling. What comes into the sea lifts it, what leaves or sinks lets it fall.
static float room89(float2 at,float level,float4 c,float r,float2 arm){
 float h=max(.2,c.w),sink=max(0.,level-c.z-h),R=1.12*r+.85*sink+.4,q=dot(arm,arm)/(R*R);
 if(q>=1.)return 0.;
 float thick=clamp(level-c.z+h,0.,2.*h);
 return thick/(1.+thick*.16)*(r/R)*exp(-.10*sink)*(1.-q)*(1.-.35*q);
}
static float swell89(float2 at,float level,float ago,float step,constant float4* swim89){
 float rate=swim89[0].y,f=min(1.,ago*rate),g=min(1.,(ago+step)*rate);float2 most=0.;
 for(int k=0;k<int(swim89[0].x);k++){
   constant float4* l=swim89+2+5*k;
   for(int turn=0;turn<2;turn++){
     float m=turn?g:f;float4 a=mix(l[0],l[2],m),b=mix(l[1],l[3],m),d=b-a;
     float t=saturate(dot(at-a.xy,d.xy)/max(1e-4,dot(d.xy,d.xy)));float4 c=a+t*d;
     most[turn]=max(most[turn],room89(at,level,c,mix(l[4].x,l[4].y,t),at-c.xy));
   }
 }
 return most.x-most.y;
}
// The ring a fallen flank sends out, x, and how far out one stands, y, both as
// the sea knows them `age` seconds later. The last two rows after the limbs.
static float2 ring89(float2 at,constant float4* swim89,float rough){
 float4 s=swim89[242],d=swim89[243];if(s.w<=0.||s.z>5.)return float2(0.,99.);
 float2 arm=at-s.xy;float x=dot(arm,d.xy),z=dot(arm,float2(-d.y,d.x));
 float r=length(float2(x-clamp(x,-d.z,d.z),z)),front=d.w*(1.+4.6*(1.-exp(-.5*s.z))),w=d.w*(.24+.13*s.z);
 float k=(r+rough*d.w*(.4+.35*s.z)-front)/w;
 return float2(s.w*exp(-k*k)*exp(-.62*s.z)*smoothstep(0.,.25,s.z),r);
}
static Wade89 wade89(float2 at,float level,float ago,float cell,constant float4* swim89){
 Wade89 o={0.,20.,float2(1,0),float2(1,0),float2(0.),0.,0.,0.,99.,1.};
 float rate=swim89[0].y,f=min(1.,ago*rate);
 for(int k=0;k<int(swim89[0].x);k++){
   constant float4* l=swim89+2+5*k;
   float4 a=mix(l[0],l[2],f),b=mix(l[1],l[3],f),d=b-a;
   float t=saturate(dot(at-a.xy,d.xy)/max(1e-4,dot(d.xy,d.xy)));
   float4 c=a+t*d;float2 arm=at-c.xy;float r=mix(l[4].x,l[4].y,t),far=length(arm),gap=far-r;
   if(gap>8.)continue;
   float h=max(.2,c.w),wet=felt89(c.z-level,h);
   o.share=max(o.share,wet*smoothstep(cell,-cell,gap));
   // Beneath the body water keeps the sea's own level, and heaps up against it from
   // its waterline outwards, though close to it not much over half as high as the
   // back. Only when that has gone under does the sea close over it.
   float stand=c.z+h-level;
   o.lid=min(o.lid,min(1.35*max(gap,0.),.55*max(stand,0.)+1.35*max(gap-2.5,0.))+.2+3.2*max(0.,-stand));
   if(gap+2.2*(1.-wet)<o.gap+2.2*(1.-o.wet)){
     float4 v=(mix(l[0],l[1],t)-mix(l[2],l[3],t))*rate;
     o.gap=gap;o.wet=wet;o.out=arm/max(far,1e-3);o.along=d.xy/max(1e-3,length(d.xy));o.vel=v.xy;o.rise=v.z;o.blunt=l[4].w;o.girth=r;
   }
 }
 return o;
}
#endif
