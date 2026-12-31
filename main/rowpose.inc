 // The hands follow the measured handle until the watch releases it.
 // Phase offsets for breathing and glances are independent of the stroke.
 float seed=fract((float(i)+1.f+6.f*person)*.618034f);
 float stature=sin(2.364*float(i)+.45+2.37*person);
 float breath=sin(t*(1.63+.57*seed+.55*fatigue)+seed*19.);
 float glance=sin(t*(.73+.33*seed)+seed*33.);
 float cadence=sin(6.283185*cycle+.23*stature);
 float sag=effort*fatigue;
 float steep=smoothstep(.47,.606,fall);
 // The second man has a longer arc at his inboard handhold. Stand into
 // the high catch together, then sit back down on the return.
 float extension=person?.82f:0.f;
 float3 handhold=pivot-handleAxis*(1.202+extension-.138*steep);
 float3 feet=float3(x+.025,deck+.116,(1.55-extension)*s);
 if(person)feet=float3(x+.16,deck+.17,.94*s);
 float carry=release*(1.-release)*4.;
 float rest=smoothstep(.02,.92,release);
 float3 seat=float3(x+.45-sweep*.48-.14*steep,deck+.452+.259*smoothstep(.225,.54,fall),(1.589+.285*smoothstep(.38,.59,fall))*s);
 if(person){
    seat.x-=.89*handleAxis.x*extension;
    seat.z-=extension*handleAxis.z;
    seat.y+=min(.225f,extension*max(0.f,fall)*.75);
 }
 seat=mix(seat,float3(x+.46+.024*stature,deck+.424,(1.54-extension+.036*stature)*s),rest);
 float lean=-.205-2.14*sweep-.053*sag+.037*stature+.023*effort*cadence;
 lean=mix(lean,-.161+.11*stature-.115*fatigue+.053*breath,rest)-.062*carry;
 float3 spine=normalize(float3(lean,1,s*(.042+.026*breath-.063*stowed*glance)));
 // Maintain clearance from the loom even when a wave lifts the blade.
 float3 tangent=normalize(float3(handleAxis.z*s,0,-s*handleAxis.x));
 float gap=dot(tangent,seat-pivot),bend=dot(tangent,spine);
 float keep=.240-gap-.712*bend;
 float low=(1.-smoothstep(-.05,.115,fall))*(.224-gap-.205*bend);
 seat.x+=max(0.f,max(keep,low))/max(.85f,tangent.x);
 if(person){
    float3 leg=seat-feet;
    seat=feet+leg*min(1.f,.864f/max(.1f,length(leg)));
 }
 float3 along=normalize(float3(-spine.y,spine.x,0));
 float3 side=s*cross(along,spine);
 float scaleBody=1.+.036*stature+.013*breath-.021*sag;
 spine*=scaleBody;
 man[1]={along,spine,side,seat};
 // Counter-pitch at the neck keeps the eyes above the handle. At rest
 // the men look along the gangway or down at their hands.
 float scan=(.083+.31*rest)*glance+.085*stature;
 float dip=.122+.046*breath+.088*sag+effort*.079*cadence+.141*carry;
 float3 headUp=normalize(mix(float3(0,1,0),normalize(spine),.45)+dip*along);
 man[11]=orient(seat+.458*spine,3.14159265+scan,headUp);

 for(int j=0;j<2;j++){
    float k=j==0?1.:-1.;
    float3 hand=handhold+.128*k*handleAxis;
    float easeHand=smoothstep(j==0?.22:.025,j==0?.96:.785,release);
    float3 thigh=seat-.096*side*k;
    float3 ankle=feet+float3(0,0,.137*s*k);
    float3 knee=elbowAt(thigh,ankle,float3(-.18,1,0),.447,.451);
    float3 lap=mix(thigh,knee,.68)+float3(.018,.126,.046*s*k);
    if(j==0 && !person){
       // One hand works the hauling line while the other braces on the knee.
       float hauling=smoothstep(.18,.27,rack)*(1.-smoothstep(.87,.965,rack));
       float pull=sin(3.14159265*stowed);
       float stroke=sin(4.*3.14159265*stowed-.7);
       float3 hold=float3(x+.289+.07*pull+.13*stroke*pull,
            deck+.436+.237*pull+.068*stroke*pull,s*(2.086-.17*pull));
       lap=mix(lap,hold,hauling);
    }
    hand=mix(hand,lap,easeHand)+4.*easeHand*(1.-easeHand)*float3(.032,.058,.085*s*k);
    float3 shoulder=seat+spine*.459-side*(.176*k);
    reach=max(reach,distance(shoulder,hand));
    float3 elbow=elbowAt(shoulder,hand,float3(.53,-.57,s*k*(.64+.087*stature)),.332,.357);
    man[2+j]=segment(shoulder,elbow,side);
    man[4+j]=segment(elbow,hand,side);
    man[6+j]=segment(thigh,knee,side);man[8+j]=segment(knee,ankle,side);
 }
