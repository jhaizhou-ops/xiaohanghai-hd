// One small rig per sailor. The shadow, reflection and colour passes read
// the same frame palette; no extra submission for a limb or prop.
struct Bone {float3 x,y,z,o;};
constant uint joints=20;
// Match the index prefixes generated in company.py.
constant uint dutyOrder[]={0,6,2,4,3,5,7,1};
constant float4 lateenStations[]={
 {-14.72,5.55,0.,0.},{-9.1,5.55,.50,.0},
 {3.41,3.15,-2.36,.30},{-1.03,3.15,-1.86,1.14},
 {3.41,3.15,2.36,-.30},{-1.03,3.15,1.86,-1.14},
 {8.65,3.15,-.82,0.},{9.80,3.15,.86,0.}
};
constant float4 junkPosts[]={
 {-14.72,5.74,0,0},{-14.5,5.74,1.5,0},{4.02,3.55,-2.41,.5},{-3.09,3.55,-2.41,2.81},
 {4.02,3.55,2.41,-.5},{-3.09,3.55,2.41,-2.81},{11.53,3.55,-1.06,0},{13.04,3.55,.74,-.39}};
constant float4 coastPosts[]={
 {-14.72,2.84,0,0},{-14.,2.84,1.3,0},{1.15,2.84,-2.35,.5},{-4.72,2.84,-2.44,2.81},
 {1.15,2.84,2.35,-.5},{-4.72,2.84,2.44,-2.81},{9.55,2.84,-.56,0},{11.9,2.84,.65,.2}};
constant float4 lightPosts[]={
 {-14.72,5.65,0,0},{-9.12,5.65,.68,0},{2.02,3.64,-2.14,.56},{-2.72,3.64,-2.34,2.81},
 {2.02,3.64,2.14,-.56},{-2.72,3.64,2.34,-2.81},{11.53,4.52,-1.06,0},{13.04,4.52,.74,-.39}};
constant float4 carrackPosts[]={
 {-14.72,8.93,0,0},{-9.1,6.93,.5,0},{4.32,4.70,-2.65,.56},{-1.94,4.70,-2.65,2.81},
 {4.32,4.70,2.65,-.56},{-1.94,4.70,2.65,-2.81},{11.53,7.45,-1.06,0},{13.04,7.45,.74,-.39}};
constant float4 twinStations[]={
 {-14.72,4.66,0.,0.},{-10.05,4.66,.65,.0},
 {2.58,2.86,-2.11,.56},{-2.06,2.86,-2.18,2.81},
 {2.58,2.86,2.11,-.56},{-2.06,2.86,2.18,-2.81},
 {9.45,2.86,-.59,0.},{9.80,2.86,.86,0.}
};
constant float4 stationsOnDeck[]={
 {-9.34,6.12,0.,0.},{-14.28,7.71,-1.12,-.55},
 {3.68,4.52,-3.21,-.18},{-2.20,4.52,-3.15,-3.00},
 {5.06,4.52,3.10,.34},{-4.65,4.52,3.03,2.73},
 {11.53,5.78,-1.06,0.},{13.04,5.78,.74,-.39}
};
float deckSheer(float x,uint cv){
 if(cv==7){float u=(x+2.8)/18.;return 1.93*u*u+.365*max(0.f,-12.-x);}
 if(cv==8){float u=(x-.15)/18.;return .895*u*u+.155*max(0.f,-13.-x);}
 if(cv==5){float u=(x-1.5)/18.;return .62*u*u+.15*max(0.f,-13.-x);}
 if(cv==6){float u=(x-.55)/18.;return 1.08*u*u+.188*max(0.f,-13.-x);}
 if(cv==4){float u=(x-1.)/18.;return .91*u*u+.16*max(0.f,-13.-x);}
 if(cv==3){float u=(x-1.5)/18.;return .68*u*u+.142*max(0.f,-13.-x);}
 if(cv>=2)return caravelDeck(x,cv)-(x< -9.?4.66:2.86);
 if(cv)return caravelDeck(x,cv)-(x< -8.?5.55:3.15);
 // Linear interpolation at the actual loft stations.
 float l=x< -14.?-16.:x< -11.?-14.:x< -7.?-11.:x< -3.?-7.:x<0.?-3.:x<2.?0.:x<6.?2.:x<9.?6.:x<12.?9.:x<14.?12.:14.;
 float r=l< -14.?-14.:l< -11.?-11.:l< -7.?-7.:l< -3.?-3.:l<0.?0.:l<2.?2.:l<6.?6.:l<9.?9.:l<12.?12.:l<14.?14.:16.;
 float2 xs=float2(l,r);
 float2 h=.94*(xs-1.)*(xs-1.)/324.+.27*max(0.f,-xs-13.);
 return mix(h.x,h.y,(x-l)/(r-l));
}
#include "model/routes.inc"
float3 walk(float steps,uint actor,uint cv){
 if(cv==8){
   float u=fract(steps/20.)*20.;
   return float3(9.55+2.55*(smoothstep(0.,7.,u)-smoothstep(10.,17.,u)),3.141593*(smoothstep(7.,10.,u)-smoothstep(17.,20.,u)),-.56);
 }
 if(cv && cv<5){
   // Pause at either end of the clear path between the grating and foremast.
   float u=fract(steps/26.)*26.;
   float x=(cv>=2?9.07:7.34)+3.01*(smoothstep(0.,9.,u)-smoothstep(14.,23.,u));
   float turn=smoothstep(10.,14.,u)-smoothstep(22.,26.,u);
   return float3(x,3.141593*turn,cv>=2?-.59:-.84);
 }
 // The two halves of the cycle exchange roles. Sample the same path at
 // foot planting times; a shoe remains attached to that deck point.
 float u=fract(steps/56.+(actor==7?.5:0.))*56.;
 bool leaving=u>=28.;
 if(leaving)u-=28.;
 int k=min(int(u),27);
 float4 a=watchRoute[max(0,k-1)],b=watchRoute[k];
 float4 c=watchRoute[k+1],d=watchRoute[min(28,k+2)];
 float f=fract(u);
 float4 q=b+.5*f*((c-a)+f*((2.*a-5.*b+4.*c-d)+f*(3.*(b-c)+d-a)));
 float turn=smoothstep(.8,3.95,u)-smoothstep(18.8,22.7,u);
 float yield=smoothstep(10.8,13.35,u)-smoothstep(13.9,16.,u);
 float align=smoothstep(17.,19.7,u)-smoothstep(20.1,23.,u);
 float yaw=leaving?-3.141593*turn-.33*(1.-turn)-.52*yield:-.49*yield+.25*align-.33*smoothstep(20.,23.,u);
 // The relieved watch turns to face forward while off duty.
 if(leaving)yaw+=.33*smoothstep(21.,24.,u);
 return float3(leaving?q.z:q.x,yaw,leaving?q.w:q.y);
}
float3 marchFoot(float t,float side,uint id,uint cv){
 float3 q=walk(t,id,cv);
 return float3(q.x-.153*sin(q.y)*side,0,q.z+.153*cos(q.y)*side);
}
Bone segment(float3 a,float3 b,float3 along){
 float3 d=b-a;
 float3 z=normalize(cross(along,d)+float3(.00001,0,0));
 float3 x=normalize(cross(d,z));
 return {x,d,z,a};
}
float3 elbowAt(float3 a,float3 b,float3 pole,float length0,float length1){
 float dist=max(.001f,length(b-a));
 float3 axis=(b-a)/dist;
 float along=clamp((dist*dist+length0*length0-length1*length1)/(2.*dist),.01f,dist-.005f);
 float bend=sqrt(max(.0002f,length0*length0-along*along));
 float3 off=normalize(pole-axis*dot(axis,pole)+float3(.00001,0,0));
 return a+axis*along+bend*off;
}
Bone orient(float3 pos,float yaw,float3 up){
 float3 f=float3(cos(yaw),0,sin(yaw));
 float3 y=normalize(up),z=normalize(cross(f,y));
 return {cross(y,z),y,z,pos};
}
float3 worldAt(Bone b,float x,float y,float z){return b.o+x*b.x+y*b.y+z*b.z;}
Bone gripPose(float3 hand,float3 wrist,float3 shaft,float3 forward){
 float3 y=normalize(shaft);
 float3 along=hand-wrist+.12*forward;
 float3 x=along-dot(along,y)*y;
 if(length_squared(x)<.0005)x=cross(y,float3(.351,.51,.82));
 x=normalize(x);
 return {x,y,cross(x,y),hand};
}
// Face, wind and fabric deformations stay on the actor's local frame.
float3 tailor(float3 v,uint person,uint bone,uint part,constant Params& p){
 float t=p.t/.82;
 if(bone==1){
    float eye=fract(t*(.259+.014*person)+.187*person);
    float close=1.-smoothstep(.001,.026,abs(eye-.42));
    if(part==6||part==7){
       v.y=mix(v.y,.122,.97*close);
       v.x-=close*.019;
       if(part==6)v.z+=.0027*sin(2.1*t+person);
    }
    if(part==8)v.y+=.003*sin(t*1.79+person)-.008*close;
    if(part==9)v.y+=.0036*sin(2.82*t+person);
    if(part==10){
       float end=smoothstep(.12,.225,-v.x);
       v.y+=end*.024*sin(8.*t+person+v.x*24.);
       v.z+=end*(.057*p.flow.y+.026*cos(7.6*t+v.x*20.));
    }
 }
 if(part==0 && (bone==0 || bone==2 || bone==3 || bone==8 || bone==9)){
    float h=bone==0?(v.y+.12)*1.58:v.y;
    float ripple=sin(33.*h+14.*v.x+13.*v.z+.76*sin(3.4*t+person));
    float gather=sin(16.*h-14.*v.x+2.*v.z);
    v.xz*=1.+(.018*ripple+.024*gather)*sin(saturate(h)*3.14159);
 }
 return v;
}
kernel void watchStep(constant Params& p [[buffer(0)]],device const Pose& q [[buffer(1)]],
 device Bone* bones [[buffer(8)]],uint id [[thread_position_in_grid]]){
 device Bone* b=bones+id*joints;
 uint cv=p.hull;
 float4 home=cv>=2?twinStations[id]:cv?lateenStations[id]:stationsOnDeck[id];
 if(cv>=7)home=cv==7?junkPosts[id]:coastPosts[id];
 else if(cv>=5)home=cv==5?lightPosts[id]:carrackPosts[id];
 else if(cv>=3)home.y=home.x< -9.?(cv==4?6.35:4.66):(cv==4?3.85:2.92);
 threadgroup Bone heads[8];
 float t=p.t/.82+p.watchTime;
 float routeTime=p.patrol+p.watchTime,cycle=routeTime*2.;
 float secure=p.reef.z;
 float warning=saturate(max(q.rate.w*.87,q.encounter.x)+.14*abs(q.rate.y));
 bool relief=id>=6;
 bool paired=(!cv||cv>=5) && p.duty>=7;
 float phase=fract(routeTime/14.)*14.;
 uint giver=fract(routeTime/28.)<.5?7:6,receiver=13-giver;
 float handing=smoothstep(3.13,4.13,phase)*(1.-smoothstep(5.05,5.88,phase));
 float grip=id==giver?1.-smoothstep(4.91,5.43,phase):smoothstep(3.69,4.34,phase);


 if(!paired){handing=0.;grip=0.;}
 float3 travel=walk(cycle,id,cv);
 float3 lead=walk(cycle+.35,id,cv),lag=walk(cycle-.35,id,cv);
 float stride=relief?saturate(length(lead.xz-lag.xz)*3.9+.78*abs(lead.y-lag.y)):0.;

 // Stop the watch clock in heavy weather. The nearer of the two
 // lookouts takes the aft berth, avoiding a forced crossover.
 float lineZ=cv==8?-1.57:cv&&cv<5?-1.57:-1.59;
 float berth=cv==8?9.55:cv&&cv<5?(cv>=2?9.34:7.53):11.63;
 if(relief && secure>0.){
    if(cv==8)berth=clamp(travel.x,9.55f,12.1f);
    else if(!cv||cv>=5){
       float3 other=walk(cycle,13-id,cv);
       if(travel.x>other.x || (travel.x==other.x && id==7))berth=14.17;
    }else berth=clamp(travel.x,berth,cv>=2?11.98:10.26);
    travel.xz=mix(travel.xz,float2(berth,lineZ+.414),secure);
    travel.y+=atan2(sin(-1.570796-travel.y),cos(-1.570796-travel.y))*secure;
    stride*=1.-secure;
    handing*=1.-secure;
 }
 float yaw=relief?travel.y:home.w;
 float3 pos=float3(relief?travel.x:home.x,home.y,relief?travel.z:home.z);
 float3 up=float3(0,1,0);
 float3 f=float3(cos(yaw),0,sin(yaw)),right=cross(f,up);
 // The two men on each side work the same beat with a small delay.
 // A trimmed sail needs a steady grip. Take up slack when the yards move.
 float work=2.49*t+.94*float(id>>1)+.23*sin(.78*t)-.29*float(id&1);
 float effort=saturate(.7*p.fill.y+.3*p.fill.x+.28*abs(p.rudder));

 // Brace a loaded sheet, make a short correction, then hold. Opposite
 // watches take up slack at different times, including on a steady course.
 float sideLoad=.5+.5*tanh(3.*home.z*p.flow.y);
 float correct=smoothstep(.09,.84,sin(.93*t+float(id)*2.14));
 float trim=max(p.spill.w,.78*abs(p.rudder));
 // Hands follow cable travel, not a free-running work loop. Forward
 // and after watches take the two falls in opposite phases.
 bool courseLine=cv==7?home.x<0:cv>=2 ? home.x>0 : cv==1 ? home.x<0 : id==2||id==5;
 float effortLine=courseLine?p.haul.x:p.haul.y;
 float turns=courseLine?p.haul.z:p.haul.w;
 float busy=smoothstep(.018,.57,abs(effortLine));
 float reel=-6.283185*turns+(id>=4?.63:0.)+.21*p.watchTime;
 float strokeLoad=-cos(reel);
 float action=saturate((.07+.43*correct)*smoothstep(.3,6.,p.speed)*(1.-.78*secure)+busy
                  +trim*(.74+.38*sideLoad)+.52*max(p.spill.x,p.spill.y));
 float pull=mix(sin(work+.28*sin(1.35*t+id))*action*(1.-.72*secure),strokeLoad,busy),walkBeat=cos((cycle-.08)*3.141593);
 bool haul=id>=2&&id<=5;
 float shipBrace=smoothstep(.07,.85,max(q.encounter.x,q.rate.w*.81)+.52*abs(q.rate.y)+.37*abs(q.rate.z));
 float brace=shipBrace*(.92+.08*sin(1.46*t+id));
 float bend=haul?(.005+.021*action+.016*pull):.0034;
 bend+=.00145*sin(1.4*t+.87*id)+.052*brace;
 bend+=secure*(relief?.136+.086*warning:haul?.048+.035*warning:.014);
 float3 feet[2];
 for(int j=0;j<2;j++){
   float side=j==0?-1.:1.;
   float3 foot=pos+right*(side*(haul?.181:.144))+f*side*(haul?.143:(id==1?.018:.046));
   float elevation=0.;
   if(relief){
      float u=fract((cycle+j)/2.);
      float plant=cycle-2.*u;
      float swing=smoothstep(.52,1.,u);
      foot=mix(marchFoot(plant+.51,side,id,cv),marchFoot(plant+2.51,side,id,cv),swing);
      float separation=distance(marchFoot(plant+.51,side,id,cv),marchFoot(plant+2.51,side,id,cv));
      elevation=.15*sin(3.141593*swing)*smoothstep(.015,.57,separation);
   }
   if(relief && secure>0.){
      float plant=smoothstep(.20*j,.80+.20*j,secure);
      foot=mix(foot,float3(berth+.235*side,0,lineZ+.414+.14*side),plant);
      elevation=elevation*(1.-secure)+.105*sin(plant*3.141593);
   }
   foot.y=home.y+deckSheer(foot.x,cv)+.108+elevation;
   feet[j]=foot;
   float incline=(deckSheer(foot.x+.15,cv)-deckSheer(foot.x-.15,cv))/.30;
   float footYaw=yaw;
   if(relief){
      float u=fract((cycle+j)/2.),plant=cycle-2.*u;
      footYaw=mix(walk(plant+.51,id,cv).y,walk(plant+2.51,id,cv).y,smoothstep(.52,1.,u));
   }
   if(relief)footYaw+=atan2(sin(-1.570796-footYaw),cos(-1.570796-footYaw))*secure;
   b[12+j]=orient(foot,footYaw+.125*side,normalize(float3(-incline,1,0)));
 }
 pos.y+=deckSheer(pos.x,cv);
 float size=.96/p.stow.z;
 float3 transferPoint=float3(12.91,(cv>=5?home.y:5.78)+deckSheer(12.91,cv),-.4);
 float3 balance=float3(q.response.y+.39*q.rate.y,0,q.response.z+.32*q.rate.z);
 // The lower planted-foot reach limits pelvis height. Incline the
 // pelvis across the steep aft deck, independently of the upper body.
 float shift=.013*sin(t*.91+id*2.3);
 float3 hip=pos+.14*balance+right*shift;
 if(haul)hip-=f*(.011+.098*pull);
 if(id==0)hip+=right*(.29*p.brace.w);
 if(relief)hip+=right*.032*walkBeat*stride;
 float lean=haul?.092-(.235+.081*effort)*pull:id==1?.12:relief?.052+.066*stride+.084*handing:.055;
 if(relief)lean+=secure*(.278+.16*warning);
 float3 spine=normalize(up+balance*.76+f*(lean+.141*brace)+right*.025*sin(work*.54));
 Bone torso=orient(hip,yaw+(haul?.105*pull:.033*sin(t+id)),spine);
 float3 pelvis=.098*right;
 pelvis.y=clamp(.5*(feet[1].y-feet[0].y),-.035,.035)*(relief?1.-stride:1.);
 float ceiling=100.;
 for(int j=0;j<2;++j){
   float3 ankle=feet[j]-pelvis*(j==0?-1.:1.);
   float horizontal=length_squared(ankle.xz-hip.xz);
   ceiling=min(ceiling,ankle.y+sqrt(max(.32f,.881*.881-horizontal)));
 }
 hip.y=ceiling-bend-.008*stride*abs(walkBeat);
 torso.o=hip;
 b[0]=torso;
 float rest=smoothstep(.25,1.38,phase)*(1.-smoothstep(10.53,11.84,phase));
 float scan=relief?mix(.49*sin(t*.81),.10*sin(1.61*t),rest):id==1?.17*cos(t):haul?.062*pull:.21*sin(.89*t+.65*id);
 float glance=smoothstep(.56,.92,cos(.97*t+1.));
 float dip=id==1?.58-.54*glance:relief?-.053+.23*rest+.18*handing:haul?.238:.043;
 if(relief){dip=mix(dip,.43+.38*warning,secure);scan*=1.-secure;}
 float3 look=float3(cos(yaw+scan),0,sin(yaw+scan));
 Bone head=orient(hip+spine*.556,yaw+scan,up+.46*balance+dip*look);
 b[1]=head;
 // One instrument, one continuous transform. Both crew read the same
 // handoff in the overlap window before the first person releases it.
 heads[id]=head;
 threadgroup_barrier(mem_flags::mem_threadgroup);
 Bone glass=head;
 if(relief){
   uint owner=phase<4.65?giver:receiver;
   Bone holder=heads[owner];
   float endYaw=giver==7?-1.5707963:1.5707963;
   float az=atan2(holder.x.z,holder.x.x)+(owner==7?1.26:-1.26)*rest;
   float angle=az+atan2(sin(endYaw-az),cos(endYaw-az))*handing;
   float3 axis=float3(cos(angle),0,sin(angle));
   float3 handle=worldAt(holder,.34,.119,-.037);
   float3 carry=holder.o+.377*holder.x-.232*up;
   float3 mid=mix(mix(handle,carry,rest),float3(12.91,(cv>=5?home.y:5.78)+deckSheer(12.91,cv)+1.322-.068*shipBrace,-.4),handing);
   glass=orient(mid,angle,normalize(mix(holder.y,up+.103*axis,rest*(1.-handing))*(1.-handing)+up*handing));
   glass.o=mid-.34*glass.x-.119*glass.y+.037*glass.z;
   // Strap the optical tube to the lookout's belt while bracing.
   if(secure>0.){
     Bone stowed=orient(worldAt(torso,-.086,.12,.23),yaw,up);
     stowed.o-=stowed.x*.34;
     glass.o=mix(glass.o,stowed.o,secure);
     float da=atan2(stowed.x.z,stowed.x.x)-angle;
     glass=orient(glass.o,angle+secure*atan2(sin(da),cos(da)),mix(glass.y,up,secure));
   }
   b[19]=glass;
 }
 // A whipstaff pivots at deck level. Both hands follow its axis.
 float deflection=.55*p.brace.w+.031*sin(.87*t)+.078*q.response.z;
 float helmX=cv?-14.26:-8.83;
 float3 hub=float3(helmX,home.y+deckSheer(helmX,cv),0);
 b[17]=orient(hub,0,float3(0,cos(deflection),sin(deflection)));
 // Apply the inverse actor transform to fixed deck anchors before IK.
 b[17].o=pos+(hub-pos)/size;
 if(relief)b[19].o+=(transferPoint-pos)*(1.-size)*handing/size;
 Bone chart=orient(worldAt(torso,.371,.265,0),yaw,up);
 b[18]=chart;
 float height=mix((.012+.125*action)*cos(work),.214*cos(reel)-.046*sin(reel),busy);
 float3 ropeA=pos+f*(.408-(.146+.060*effort)*pull)+up*(1.147-.078*brace+height);
 float stroke=mix(sin(work-.49)*action,sin(reel-.68),busy);
 float3 ropeB=ropeA+f*.081+up*(.231+.064*stroke);
 ropeA.y-=.052*stroke;
 if(haul){
   b[14]=segment(pos+f*.29+up*.022,ropeA,right);
   b[15]=segment(ropeA,ropeB,right);
   float mast=cv==8?2.8:cv==7?(home.x>0?10.3:-2.2):cv>=5?(home.x>0?10.:-1.):cv>=2?(home.x>0?4.42:-11.42):cv?(home.x>0?11.7:-.45):(home.x>0?9.25:-.58);
   b[16]=segment(ropeB,loadedRig(float3(mast,cv?14.6:16.,sign(home.z)*.23),p),right);
 }
 for(int j=0;j<2;j++){
   float side=j==0?-1.:1.;
   float3 thigh=hip+pelvis*side;
   float3 knee=elbowAt(thigh,feet[j],f+right*(side*.24),.442,.439);
   b[8+j]=segment(thigh,knee,f);
   b[10+j]=segment(knee,feet[j],f);
   float3 shoulder=worldAt(torso,0,.438,.193*side);
   float3 hand;
   if(id==0){
      hand=worldAt(b[17],0,1.294+.113*side,0);
   }else if(id==1)hand=worldAt(chart,0,.043,.223*side);
   else if(haul)hand=j==0?ropeA:ropeB;
   else{
      float handle=id==7?(j==0?.214:.429):(j==0?.555:.319);
      float3 resting=shoulder+up*(-.574+.077*stride*abs(walkBeat))+right*.061*side+f*(.045+.213*stride*side*walkBeat);
      hand=mix(resting,worldAt(b[19],handle,.101,-.037),grip);
      if(!paired){
        // Shade the eyes and signal clear water, then lower the arm.
        float u=fract(routeTime/13.)*13.;
        float shade=smoothstep(2.92,3.66,u)-smoothstep(4.73,5.38,u);
        float point=smoothstep(4.19,4.84,u)-smoothstep(5.37,5.96,u);
        float3 target=j==0?worldAt(head,.208,.183,-.063):shoulder+.603*f+.132*right+.136*up;
        hand=mix(resting,target,j==0?shade:point);
      }
   }
   if(relief && secure>0.){
      float gx=berth+.196*side;
      float3 gripPoint=float3(gx,home.y+deckSheer(gx,cv)+1.075,lineZ);
      hand=mix(hand,pos+(gripPoint-pos)/size,smoothstep(.18,.95,secure));
   }
   float3 elbow=elbowAt(shoulder,hand,-up+side*right*.72-f*.37,.332,.341);
   b[2+j]=segment(shoulder,elbow,right);
   b[4+j]=segment(elbow,hand,right);
   float3 shaft=up;
   if(id==0)shaft=b[17].y;
   else if(id==1)shaft=chart.x;
   else if(haul)shaft=ropeB-ropeA;
   else shaft=normalize(mix(up,glass.x,grip));
   if(relief)shaft=mix(shaft,float3(1,0,0),secure);
   b[6+j]=gripPose(hand,elbow,shaft,f);
 }
 // Metric sailors, scaled about the deck contact rather than the ship origin.
 // Keep the mast end of the fall fixed. Shared grip frames scale with the hands.
 float3 pivot=pos;
 float3 pin=haul?b[16].o+b[16].y:float3(0.);
 for(int k=0;k<20;k++){
    if(k>=14 && k<=16 && !haul)continue;
    if(k==19 && !relief)continue;
    Bone limb=b[k];
    limb.o=pivot+(limb.o-pivot)*size;
    limb.x*=size;limb.y*=size;limb.z*=size;
    if(k==16)limb=segment(limb.o,pin,right);
    b[k]=limb;
 }
}
float3 boneNormal(float packed){
 uint n=uint(packed);
 float2 p=float2(n&1023,n>>10)/511.5-1.;
 float3 v=float3(p,1.-abs(p.x)-abs(p.y));
 if(v.z<0.)v.xy=(1.-abs(v.yx))*select(float2(-1),float2(1),v.xy>=0.);
 return normalize(v);
}
