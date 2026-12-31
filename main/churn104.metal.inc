#if defined(DUEL_DAMAGE)
// What a sea fight does to the surface: the level round a ship that is going
// down, and everything that beats air into the water.
#define FIGHT104 constant Fate97* fates97 [[buffer(8)]],constant float4* guns97 [[buffer(12)]],constant Pool85* cuts88 [[buffer(13)]],\
 array<texture2d<half>,seats97> level97 [[texture(10)]],array<texture2d<half>,seats97> stir97 [[texture(20)]]
#define FIGHTS104 fates97,guns97,cuts88,level97,stir97
struct Basin104 {float4 skin;float own,torn;int near;};
// own: how far the basin has the word here. torn: the same before she has
// lost her way, for its white water shows from the first moment.
Basin104 basin104(float2 at,constant Params& p,constant Surf86* g,constant Fate97* fates97,array<texture2d<half>,seats97> level97){
 Basin104 o={float4(0.),0.,0.,0};float share=0.;
 for(int i=0;i<int(fates97[0].size.w);i++){
   constant Pool85& b=fates97[i].pool;
   if(b.fate.z<=0.)continue;
   float2 st=(inPool116(at,b)-b.corner.xy)/(b.corner.z*float2(poolCells85)),rim=min(st,1.-st);
   if(min(rim.x,rim.y)<=0.)continue;
   float mine=b.fate.z*smoothstep(0.,.09,min(rim.x,rim.y));
   float4 skin=float4(level97[i].sample(pool85,st,level(0)));skin.zw=outPool116(skin.zw,b);
   // Where two basins overlap, the water goes by the nearer wreck.
   float2 arm=(at-fates97[i].ship.xy)/fates97[i].size.x;
   float part=mine*exp(-.008*dot(arm,arm))+1e-6;
   if(share<=0.){o.skin=skin;share=part;o.near=i;}
   else{if(part>share)o.near=i;o.skin=mix(o.skin,skin,part/(share+part));share+=part;}
   o.torn=max(o.torn,mine);
   // While she still runs, her own waves are the truth.
   o.own=max(o.own,mine*(1.-g[int(fates97[i].size.y+.5)].ship.w));
 }
 return o;
}
struct Churn104 {float froth,air;float2 drift;};
Churn104 churned104(float2 point,constant Surf86* g,constant Params& p,texture2d<half> grain,constant Fate97* fates97,constant float4* guns97,constant Pool85* cuts88,array<texture2d<half>,seats97> level97,array<texture2d<half>,seats97> stir97){
 float froth=0.,air=0.;float2 drift=0.;
 // The host knows how far the fight reaches.
 if(any(point<guns97[1].xy)||any(point>guns97[1].zw))return {0.,0.,float2(0.)};
 float2 world=base116(point,p);const float time=p.t/.82;
 float2 noise=float2(grain.sample(tile,world/21.+float2(.013,.007)*time,level(1)).xy)-.5;
 float2 f=float2(cos(p.yaw),sin(p.yaw));
 for(int k=0;k<=int(p.wing.w);k++){
   float2 along=k?p.escorts[k-1].zw:f,across=float2(-along.y,along.x),ship=k?p.escorts[k-1].xy:float2(0.);
   // A short, outward pressure pulse travels away from the open ports.
   float4 vent=p.ventWake54[k];
   float2 d=point-vent.xy;
   if(vent.w>=.025&&vent.w<=1.58&&vent.z>0.&&dot(d,d)<400.){
     float out=dot(d,across)*sign(dot(vent.xy-ship,across)),r=length(float2(dot(d,along)*.78,out)),age=vent.w-.025;
     float wave=(r-1.1-9.35*age+.65*noise.x)/(.94+.53*age);
     float ridge=vent.z*smoothstep(-.6,1.5,out)*(1.-smoothstep(.18,1.55,age))*exp(-wave*wave);
     froth=max(froth,ridge*(1.23+.43*noise.y));air=max(air,ridge);drift+=d*(5.8*ridge/max(.7,r));
   }
   // A low hit throws a short pressure ridge out from the struck rail.
   float4 hit=p.impactWake53[k];d=point-hit.xy;
   if(hit.w<=1.32&&hit.z>0.&&dot(d,d)<196.){
     float out=dot(d,across)*sign(dot(hit.xy-ship,across)),r=length(float2(.69*dot(d,along),out));
     float x=(r-.48-5.86*hit.w+.34*noise.x)/(.57+.65*hit.w);
     float crest=hit.z*(1.-smoothstep(.08,1.32,hit.w))*smoothstep(-.4,.71,out)*exp(-x*x);
     froth=max(froth,crest*(.95+.41*noise.y));air=max(air,.88*crest);drift+=d*(3.4*crest/max(.44,r));
   }
 }
 // The blast of a gun whitens a widening oval of water below the port. Froth
 // only: hulls ride this water and their guns are laid from the hull.
 for(int j=2;j<int(guns97[0].x)+2;j++){
   float4 gun=guns97[j];float2 arm=point-gun.xy;
   if(gun.z<0.||gun.z>1.1||gun.w<=0.||dot(arm,arm)>130.)continue;
   float front=(length(arm)+.9*noise.x-1.1-8.2*gun.z)/(1.05+1.4*gun.z);
   float ring=gun.w*exp(-3.3*gun.z-front*front);
   froth=max(froth,ring*(.74+.70*noise.y));air=max(air,.40*ring);
 }
 // What a fighting ship drags alongside: a mast, its yards and canvas.
 float4 cut=0.;
 for(int k=0;k<int(cuts88[0].fate.w);k++){
   constant Pool85& c=cuts88[k];
   if(c.fate.z<=0.||c.fate.x>0.)continue;
   float2 st=(inPool116(point,c)-c.corner.xy)/(c.corner.z*float2(poolCells85));
   if(all(st>0.)&&all(st<1.)){float4 add=float4(stir97[k].sample(pool85,st,level(0)));add.zw=outPool116(add.zw,c);cut+=add;}
 }
 froth=max(froth,max(cut.y*(1.05+.4*noise.y),.5*smoothstep(.06,.5,cut.x)*(.7+.6*noise.x)));
 air=max(air,.8*cut.y);drift+=6.*cut.y*cut.zw;
 // A beast: the fin draws its line. The rest it does as a body, see wade89.
 if(p.beast[0].w>0.){
   float2 way=p.beast[1].xy,side=float2(-way.y,way.x),d=(point-p.beast[2].xy)*min(1.,19.2/p.beast[0].z);
   float x=dot(d,way),y=dot(d,side)+.35*noise.x;
   float cut=p.beast[1].z*smoothstep(2.6,1.2,x)*smoothstep(-9.,-1.,x)*exp(-pow((abs(y)-.20*max(0.,1.8-x))/.46,2.));
   froth=max(froth,.80*cut*(.9+.5*noise.y));air=max(air,.3*cut);
   drift+=side*(sign(y)*1.6*cut);
   // Where it went under, the sea turns and draws its froth in.
   if(p.beast[1].w>0.){
     float2 arm=point-p.beast[2].zw;float r=length(arm),q=r/15.;
     if(q<2.4){
       float s=p.beast[1].w,turn=atan2(arm.y,arm.x),reel=exp(-q*q);
       float2 n=arm/max(r,.5),t=float2(-n.y,n.x);
       drift+=s*(t*13.*q*exp(-1.1*q*q)-n*5.*q*reel);
       float vane=.5+.5*cos(3.*turn+5.2*log(q+.12)-2.6*time+2.2*noise.x);
       froth=max(froth,s*smoothstep(.55,.97,vane+.35*noise.y)*smoothstep(.10,.45,q)*exp(-1.3*q*q)*.95);air=max(air,.62*s*reel);
     }
   }
 }
 const int lost=int(fates97[0].size.w);
 if(!lost)return {1.-pow(1.-saturate(froth*(.86+.66*noise.y)),1.75),1.-pow(1.-saturate(air),1.4),drift};
 // The level itself comes from the shallow-water pool in sink85. Here its
 // torn water turns to froth and the flow carries that froth along.
 Basin104 b=basin104(point,p,g,fates97,level97);
 float2 slow=0.,frag=0.;
 if(b.torn>0.){
   float size=fates97[b.near].size.x;
   slow=float2(grain.sample(tile,world*.049/size+float2(.018,-.027)*time,level(1.)).xy)-.5;
   frag=float2(grain.sample(tile,world*.131/size-float2(.021,.016)*time,level(.5)).xy)-.5;
   float torn=b.torn*b.skin.y;
   // White water is a mass of separate heads with dark water between them.
   froth=max(froth,torn*smoothstep(-.10,.34,frag.x+.8*slow.y+.45*noise.y+.50*(torn-.62))*(.95+.5*noise.x));
   air=max(air,.75*torn);drift+=b.torn*b.skin.zw;
 }
 for(int k=0;k<lost;k++){
   constant Fate97& w=fates97[k];const float size=w.size.x;
   float2 along=w.ship.zw,side=float2(-along.y,along.x);
   // Parts still at the surface work the water round them.
   for(int j=0;j<3;j++){
     float4 h=w.ends[j];float2 d=point-h.xy;
     if(h.z<.001||dot(d,d)>144.)continue;
     float seam=length(float2(dot(d,along)*(j==1?.55:.89),dot(d,side))/h.w)-(j==2?3.35:4.23)+noise.x*1.62;
     float spit=.45*h.z*exp(-.92*seam*seam);
     froth=max(froth,spit*(.69+.57*noise.y));air=max(air,.57*spit);
   }
   // Water rushes in where she tore apart, and nowhere on a whole hull.
   if(w.wake.x>=.25&&w.wake.x<=17.){
     float seam=0.;
     for(int j=0;j<2;j++){
       float4 c=w.joint[j];if(c.z<=0.)continue;
       float2 d=(point-c.xy)/c.w;float x=dot(d,along),y=dot(d,side);
       seam=max(seam,c.z*exp(-.28*x*x-.062*y*y));
     }
     seam*=smoothstep(.25,3.2,w.wake.x)*(1.-smoothstep(8.,15.,w.wake.x));
     froth=max(froth,seam*.77*(.83+.54*noise.y));air=max(air,seam*.81);
   }
   // A floating timber breaks the skin of the water as it rides over a crest.
   float2 far=point-w.box.xy;
   if(w.box.z>0.&&dot(far,far)<w.box.w*w.box.w)for(int j=0;j<int(w.timbers.x);j++){
     float4 rib=w.timber[j];float2 d=point-rib.xy;
     if(dot(d,d)>13.*rib.z*rib.z)continue;
     float lip=length(d)/rib.z-1.12,edge=.5*rib.w*exp(-2.69*lip*lip);
     froth=max(froth,edge*(.86+.62*noise.x));air=max(air,.72*edge);
   }
   if(b.torn<=0.||w.pool.fate.z<=0.)continue;
   // Trapped air wells up through clear water long after she is gone.
   for(int i=0;i<7;i++){
     float4 v=w.vent[i];float a=v.z-.35;
     if(a<0.||a>22.)continue;
     float2 arm=(point-v.xy)/size+1.9*slow+.8*frag;
     float d2=dot(arm,arm),width=1.7+1.35*sqrt(a);
     if(d2>9.*width*width)continue;
     float heart=v.w*exp(-d2/(width*width))*(1.-exp(-1.6*a))*exp(-.16*a);
     air=max(air,1.05*v.w*exp(-d2/(2.3*width*width+4.))*(1.-exp(-1.4*a))*(1.-smoothstep(10.,21.,a))*(.8+.9*slow.x));
     froth=max(froth,heart*smoothstep(-.10,.30,frag.y+.9*slow.x+.5*noise.x+.42*(heart-.5))*(.95+.5*noise.x));
     drift+=arm*(1.1*heart*exp(-.3*a)/(.5+sqrt(d2)));
   }
   for(int j=0;j<6;j++){
     float4 gulp=w.pool.gulp[j];
     if(gulp.z<0.||gulp.z>4.2||gulp.w<=0.)continue;
     float r=length((point-gulp.xy)/size+1.1*slow+.6*noise),reach=.7+1.5*sqrt(gulp.z);
     if(r>reach+3.)continue;
     float ring=gulp.w*exp(-3.1*(r-reach)*(r-reach)-1.15*gulp.z),core=gulp.w*exp(-r*r/(reach*reach)-1.9*gulp.z);
     froth=max(froth,(.72*core+.55*ring)*smoothstep(-.22,.20,frag.x+.6*noise.y)*(.95+.5*noise.x));
     air=max(air,.8*core);
   }
 }
 // Froth from shot and sinking is born thinner than froth from a bow wave.
 // Bring both to one measure before they are drawn with one brush.
 return {1.-pow(1.-saturate(froth*(.86+.66*noise.y)),1.75),1.-pow(1.-saturate(air),1.4),drift};
}
#endif
