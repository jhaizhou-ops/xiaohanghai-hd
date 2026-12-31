struct Ground85 {float4 pos [[position]];float height;};
// Sixty-eight frames of the hull, each a closed ring of eight strakes.
vertex Ground85 groundV85(constant Params& lead [[buffer(0)]],constant Params& p [[buffer(1)]],device const Pose& q [[buffer(2)]],
 constant Pool85& g [[buffer(3)]],texture2d_array<half> dis [[texture(0)]],uint v [[vertex_id]],uint id [[instance_id]]){
 int frame=int(id/8),strake=int(id%8);
 uint2 c=uint2(v==1||v==3||v==4,v==2||v==4||v==5);
 float mid=-17.+.515*(float(frame)+.5);
 float x=-17.+.515*float(frame+int(c.x));
 int r=(strake+int(c.y))%8;
 float3 deck=plankAt(p,mid<x?min(x,18.):x);
 // keel, bilge, rail, planks at the side, midline, and back again
 constexpr float wide[8]={0.,.80,1.02,.93,0.,-.93,-1.02,-.80};
 float rail=deck.x+max(.28,deck.z);
 float y=r==0?-1.4:(r==1||r==7)?.1:(r==2||r==6)?rail:deck.x+(r==4?.10:0.);
 float3 at=section52(float3(x,y,wide[r]*deck.y),hullBand52(mid,p.fracture52),p);
 at=q.o+p.scale*(q.a*at.x+q.b*at.y+q.c*at.z);
 float2 unit=(at.xz-lead.focus)/lead.scale;
 // Everything here is measured from the passing swell, which carries it all.
 float2 world=unit*lead.scale+lead.cam+lead.focus;
 float swell=seaSample(lead,world,dis)/lead.scale;
 float2 st=(inPool116(unit,g)-g.corner.xy)/(g.corner.z*float2(poolCells85));
 Ground85 o;
 o.pos=float4(st.x*2.-1.,1.-st.y*2.,.5,1.);
 o.height=(at.y+lead.eye)/lead.scale-swell;
 return o;
}
fragment float4 groundF85(Ground85 in [[stage_in]]){return in.height;}
constant float gravity85=9.8;
// 两点之间拉直取值，自己读四点算：32 位浮点的图，A12 到 A16 的显卡不会平滑取。换成 16 位又不够准，水深是一步步累加的
inline float4 between85(texture2d<float> t,float2 at){
 at=clamp(at-.5,float2(0.),float2(poolCells85-1));const uint2 i=uint2(at),j=min(i+1u,uint2(poolCells85-1));const float2 f=at-float2(i);
 return mix(mix(t.read(i),t.read(uint2(j.x,i.y)),f.x),mix(t.read(uint2(i.x,j.y)),t.read(j),f.x),f.y);
}
// State: depth of water, speed across the left face, speed across the near face, ground.
kernel void run85(constant Pool85& g [[buffer(0)]],texture2d<float> old [[texture(0)]],texture2d<float> ground [[texture(1)]],
 texture2d<float,access::write> out [[texture(2)]],texture2d<half> wake [[texture(3)]],texture2d<half> stir [[texture(4)]],constant Params& lead [[buffer(1)]],uint2 c [[thread_position_in_grid]]){
 float dx=g.corner.z,dt=g.shift.z,scale=g.fate.y;
 float deep=9.*scale;
 float bed=max(ground.read(c).x,-deep);
 int2 k=int2(c)+int2(g.shift.xy),top=poolCells85-1;
 float2 at=g.corner.xy+(float2(c)+.5)*dx;
 if(g.corner.w>.5||any(k<1)||any(k>=top)){
   float level=g.corner.w>.5?float(sampleTrail(wake,onSheet(outPool116(at,g),lead)).x):0.;
   out.write(float4(max(0.,level-bed),0,0,bed),c);return;
 }
 float4 s=old.read(uint2(k));
 float4 l=old.read(uint2(k-int2(1,0))),r=old.read(uint2(k+int2(1,0)));
 float4 d=old.read(uint2(k-int2(0,1))),u=old.read(uint2(k+int2(0,1)));
 // Volume first, always taken from the cell the water leaves.
 float in85=s.y*(s.y>0.?l.x:s.x)-r.y*(r.y>0.?s.x:r.x)+s.z*(s.z>0.?d.x:s.x)-u.z*(u.z>0.?s.x:u.x);
 float h=max(0.,s.x+dt/dx*in85);
 float surface=s.w+h;
 // The ground moves. A deck that settles takes the water on it down with
 // it. Where the hull has merely slid aside there was water below already.
 // Rising and falling are treated alike, or a trembling edge would pump.
 // A film clings to the timber it lies on and never hangs in the air.
 float drop=s.w-bed;
 if(drop>.45*scale){
   // The hull has slid off this cell. It holds what the open sea holds.
   float sea=0.,n=0.;
   for(int i=0;i<4;i++){float4 e=i==0?l:i==1?r:i==2?d:u;if(e.x>2.*scale){sea+=e.x+e.w;n+=1.;}}
   h=max(0.,min(h>1.5*scale?surface:1e3,n>0.?sea/n:0.)-bed);
 }else if(h>.004){
   float loose=smoothstep(.12*scale,.80*scale,h);
   // Deep water closes in from the sides, so she can only draw it down so fast.
   float most=mix(.45,1.25*dt,loose)*scale;
   float moved=clamp(drop,-most,most)*exp(-h/(1.8*scale)*loose);
   h=max(0.,h+drop-moved);
 }
 for(int i=0;i<6;i++){
   float4 e=g.gulp[i];
   if(e.z<0.||e.z>.62||e.w<=0.)continue;
   float2 arm=(at-e.xy)/(1.25*scale);
   float d2=dot(arm,arm);
   if(d2<7.&&h>.5*scale)h+=dt*scale*e.w*4.6*exp(-d2)*cos(e.z*5.);
 }
 // What cuts the surface shoves the water ahead of it aside: up here, away
 // there. The ring that leaves is the basin's own.
 float4 cut=float4(stir.sample(pool85,(float2(c)+.5)/float2(poolCells85),level(0)));
 float afloat=smoothstep(.9*scale,2.2*scale,h);
 h+=dt*scale*3.4*cut.y*afloat;
 // Speeds ride along with the flow.
 float2 fx=float2(s.y,.25*(l.z+s.z+u.z+old.read(uint2(k+int2(-1,1))).z));
 float2 fz=float2(.25*(d.y+s.y+r.y+old.read(uint2(k+int2(1,-1))).y),s.z);
 float a=between85(old,float2(k)+.5-fx*dt/dx).y;
 float b=between85(old,float2(k)+.5-fz*dt/dx).z;
 // Nothing comes back from the edge of the box.
 float2 rim=min(float2(c)+.5,float2(poolCells85)-float2(c)-.5);
 float calm=saturate(1.-min(rim.x,rim.y)/26.);
 h+=(max(0.,-bed)-h)*(1.-exp(-dt*7.*calm*calm));
 // Deep water cannot hold a wall. Steep fronts spread and wear away there,
 // while a sheet on the planks keeps its edge.
 float open85=smoothstep(1.2*scale,5.*scale,h);
 float2 around=.25*(l.yz+r.yz+d.yz+u.yz);
 float2 v=mix(float2(a,b),around,min(.62,open85*dt*48.*scale))*exp(-dt*(.10+.75*open85+5.*calm*calm));
 v+=dt*scale*13.*cut.y*afloat*cut.zw;
 out.write(float4(h,v,bed),c);
}
// Weight turns a slope into speed. Water never climbs a dry wall.
kernel void press85(constant Pool85& g [[buffer(0)]],texture2d<float> from [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],
 texture2d<half,access::write> skin [[texture(2)]],texture2d<half> stir [[texture(4)]],uint2 c [[thread_position_in_grid]]){
 float dx=g.corner.z,dt=g.shift.z,scale=g.fate.y;
 int2 k=int2(c),top=poolCells85-1;
 float4 s=from.read(c);
 float here=s.x+s.w,thin=.02*scale;
 float2 v=0.;
 for(int i=0;i<2;i++){
   int2 q=k-(i?int2(0,1):int2(1,0));
   if(any(q<0))continue;
   float4 n=from.read(uint2(q));
   float there=n.x+n.w;
   if((n.x<=thin&&here<=n.w)||(s.x<=thin&&there<=s.w))continue;
   float vel=(i?s.z:s.y)-gravity85*dt/dx*(here-there);
   float film=max(.5*(s.x+n.x),.03*scale);
   vel/=1.+dt*.016*abs(vel)/film;
   v[i]=clamp(vel,-.36*dx/dt,.36*dx/dt);
 }
 out.write(float4(s.x,v,s.w),c);
 // What the eye gets: the level, and where the water is torn white.
 float4 r=from.read(uint2(min(k+int2(1,0),top))),u=from.read(uint2(min(k+int2(0,1),top)));
 float4 l=from.read(uint2(max(k-int2(1,0),int2(0)))),d=from.read(uint2(max(k-int2(0,1),int2(0))));
 float2 flow=float2(.5*(s.y+r.y),.5*(s.z+u.z));
 float speed=length(flow);
 float squeeze=max(0.,-(r.y-s.y+u.z-s.z)/dx);
 float froude=speed/sqrt(gravity85*max(s.x,.06*scale));
 float shallow=smoothstep(3.2*scale,.5*scale,s.x);
 float wet=smoothstep(.02*scale,.10*scale,s.x);
 float tear=wet*max(shallow*smoothstep(.55,1.5,froude)*smoothstep(1.,3.6,speed),
                    smoothstep(2.2,7.,squeeze)*smoothstep(.8,3.,speed)*smoothstep(7.5*scale,3.5*scale,s.x));
 // Struck water is torn at once. Round what merely stands in it there is
 // a collar, as ragged as the swell that washes it up and down.
 float4 cut=float4(stir.sample(pool85,(float2(c)+.5)/float2(poolCells85),level(0)));
 tear=max(tear,smoothstep(.4*scale,1.4*scale,s.x)*max(1.15*cut.y,.62*smoothstep(.06,.5,cut.x)));
 // A dry cell keeps the sheet of water below the planks, out of sight, and
 // never above the sea: where the bow or stern hangs clear it must not follow.
 float skim=(.03+.10*smoothstep(.2*scale,1.2*scale,s.w))*scale;
 float level=here;
 // Colliding sheets throw single cells up into spikes. Real water breaks
 // there, so a cell may stand only a little above the water around it.
 float mean=0.,wets=0.;
 for(int i=0;i<4;i++){float4 e=i==0?l:i==1?r:i==2?d:u;if(e.x>skim){mean+=e.x+e.w;wets+=1.;}}
 if(wets>0.)level=min(mix(level,mean/wets,.5),mean/wets+.10*scale);
 level=min(level,max(1.05*scale,s.w+.35*scale));
 if(s.x<=skim){
   // Next to standing water let the sheet meet the timber from below.
   float by=-1e3;
   if(l.x>.03*scale)by=max(by,l.x+l.w);if(r.x>.03*scale)by=max(by,r.x+r.w);
   if(d.x>.03*scale)by=max(by,d.x+d.w);if(u.x>.03*scale)by=max(by,u.x+u.w);
   level=min(by>-1e2?min(by,0.):0.,s.w-(by>-1e2?.10:.62)*scale);
 }
 skin.write(half4(half(level),half(tear),half2(flow)),c);
}
