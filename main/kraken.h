 // ---- The great squid. Part of Swim: q[] is its head and mantle, crown first,
 // and eight arms hang on the crown. Each arm is laid along a line drawn in the
 // ship's own frame, follows it the slower the nearer its tip, and keeps its length.
 enum {arms=8};
 static constexpr float armLong=78.f,armLink=armLong/(joints-1);
 P limb[arms][joints]{},aim_[arms]{},crown{};float rise=0,clasp=0,axisUp=.25f;V drift{};int grips=0;
 // Half the thickness of an arm, in metres.
 static float stout(float u){return armLong*(.0400f*std::pow(1-u,.85f)+.0030f);}
 struct Path {P c[8]{};int n=0;P inner{};float curl=.2f;void add(P p){c[n++]=p;}};
 static void walk(const Path &w,P *out){
   int j=1;float gone=0;out[0]=w.c[0];P last=w.c[0],way{0,1,0};
   for(int i=0;i<w.n-1;i++)for(int k=1;k<=16;k++){
     float t=k/16.f,t2=t*t,t3=t2*t;P b=w.c[i],c=w.c[i+1],a=i?w.c[i-1]:b*2-c,d=i+2<w.n?w.c[i+2]:c*2-b;
     P p=.5f*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t2+(3*b-a-3*c+d)*t3);float l=simd_length(p-last);if(l>1e-5f)way=(p-last)/l;
     while(gone+l>=armLink&&j<joints){float f=(armLink-gone)/l;last+=(p-last)*f;out[j++]=last;l=simd_length(p-last);gone=0;}
     gone+=l;last=p;
   }
   // What is left over winds itself up.
   P in=w.inner-last;in-=way*simd_dot(in,way);in=unit(in);float bend=w.curl;
   for(;j<joints;j++){P t=way*std::cos(bend)+in*std::sin(bend);in=in*std::cos(bend)-way*std::sin(bend);way=t;out[j]=out[j-1]+way*armLink;bend=std::min(bend*1.10f+.012f,.95f);}
 }
 void arrange(float h,const Prey &w){
   const float b=w.half,d=w.deck;const P C=q[0];const V fore=flat(dir),lat=across(fore);
   const P axis=unit(q[0]-q[4]),su=unit(P{0,1,0}-axis*axis.y),ss=simd_cross(su,axis);
   auto S=[&](float x,float z,float y){return w.place(x,z*hand,y);};
   auto sway_=[&](int i,float a,float b_){return a*std::sin(b_*clock+1.7f*i);};
   static const float at[3]={-9.f,7.f,-1.f};
   for(int i=0;i<arms;i++){
     const float turn=6.2832f*(i+.5f)/arms;const P root=C-axis*5.5f+(su*std::sin(turn)+ss*std::cos(turn))*(2.8f);   // well inside the head, so no arm shows where it ends
     // Idle: a fan before it, looping in and out of the sea.
     Path t;{const float a=(i-3.5f)*.46f+.10f*std::sin(.4f*clock+i);const V g=fore*std::cos(a)+lat*std::sin(a);auto G=[&](float r,float y){return lift(flat(C)+g*r,y);};
       const float lift_=(i&1)?1:0,o=1.8f*std::sin(.75f*clock+1.3f*i);
       t.add(root);t.add(G(11,-6));t.add(G(20,lift_*9.5f-3.6f+o));t.add(G(29,lift_*4.f-4.5f+.6f*o));t.add(G(39,-5));t.add(G(49,(1-lift_)*8.f-4.f-o));t.add(G(58,-5));t.inner=G(34,-14);t.curl=.10f;}
     if(flee>.01f){
       const float side=(i-3.5f)*1.9f+.8f*std::sin(1.1f*clock+i),low=std::min(-9.5f,C.y-1.5f)-1.3f*(i&1);
       for(int k=1;k<t.n;k++){const float r_=11*k-3.f,bulge=std::sin(3.1416f*std::min(1.f,k/float(t.n)))*(1.15f-.55f*jet)+.18f;const P s=lift(flat(C)+fore*r_+lat*(side*bulge),C.y+(low-C.y)*std::min(1.f,k/2.5f)+.5f*std::sin(1.6f*clock-.8f*k+i));t.c[k]+=(s-t.c[k])*flee;}
       t.curl=.10f*(1-flee)+.01f;}
     Path r=t,g=t;
     if(i<3){
       const float x=at[i]+.4f*std::sin(.3f*clock+i),k=i==2?-1.f:1.f,sw=sway_(i,2.2f,1.1f);
       r.n=g.n=0;r.add(root);g.add(root);
       if(i==2){for(auto *p:{&r,&g}){p->add(S(x+4,b+6,-11));p->add(S(x,0,-10.5f));p->add(S(x,-b-7,-7));}}
       else for(auto *p:{&r,&g})p->add(S(x*1.1f,b+15,-3.4f));
       r.add(S(x+sw*.3f,k*(b+8.5f),6));r.add(S(x+sw*.7f,k*(b+8),17));r.add(S(x+sw,k*(b+4.5f),26+sw*.4f));r.inner=S(x,-k*4,12);r.curl=.26f;
       const float q1=.35f*std::sin(6.2832f*1.3f*clock+i)*tight();
       g.add(S(x,k*(b+4.2f),0));g.add(S(x+q1,k*(b+2.1f),d*.7f));g.add(S(x+.5f+q1,k*(b-.6f),d+3.1f));g.add(S(x+1.3f,-k*b*.35f,d+1.9f));if(i<2)g.add(S(x+1.9f,-k*(b+1.4f),d+1.2f));
       g.inner=S(x,0,d-4);g.curl=.30f;
     }else{
       r.n=0;const float s1=sway_(i,2.4f,.85f),s2=sway_(i,1.8f,1.25f);r.add(root);
       if(i==3){r.add(S(13,b+18,-3.0f));r.add(S(17+.3f*s1,b+14,6));r.add(S(19+.7f*s1,b+12,20));r.add(S(17+s1,b+6,32+s2));r.inner=S(8,b,18);r.curl=.24f;}
       if(i==4){r.add(S(-14,b+17,-3.2f));r.add(S(-22+.3f*s1,b+12,4));r.add(S(-25+.6f*s1,b+8,14+.5f*s2));r.add(S(-22+s1,b+2,20+s2));r.inner=S(-14,b,8);r.curl=.28f;}
       if(i==5){r.add(S(11,b+4,-12));r.add(S(11,-b-7,-11));r.add(S(9,-b-15,-3));r.add(S(13,-b-17,8.5f+s2));r.add(S(21,-b-16,7.5f+s2));r.add(S(26,-b-15,-4));r.inner=S(18,-b-16,-12);r.curl=.12f;}
       if(i==6){r.add(S(-9,b+4,-12));r.add(S(-9,-b-7,-11));r.add(S(-11,-b-13,-3));r.add(S(-15,-b-15,7.f+s2));r.add(S(-22,-b-14,6.f+s2));r.add(S(-27,-b-13,-4));r.inner=S(-19,-b-14,-12);r.curl=.12f;}
       if(i==7){r.add(S(22,b+26,-6));r.add(S(27,b+21,1.5f));r.add(S(31,b+17,8+s2));r.add(S(37,b+12,5+s2));r.add(S(40,b+9,-4));r.inner=S(33,b+15,-12);r.curl=.12f;}
       g=r;
     }
     P A[joints],B[joints],E[joints];walk(t,A);walk(r,B);walk(g,E);
     // Whatever an arm does begins at its root and runs out along it to the tip.
     auto eased=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
     const float up_=rise*1.75f-.05f*i,on_=clasp*1.55f-.15f*(i%3),u1=eased(up_-.20f),o1=eased(on_-.12f);
     P in=(t.inner*(1-u1)+r.inner*u1)*(1-o1)+g.inner*o1;aim_[i]+=(in-aim_[i])*(fresh_?1.f:1-std::exp(-h*4));
     for(int j=0;j<joints;j++){
       const float u=float(j)/(joints-1),u2=eased(up_-.40f*u),o2=eased(on_-.25f*u);P goal=(A[j]*(1-u2)+B[j]*u2)*(1-o2)+E[j]*o2;
       if(dead()){float s=1-limp;goal+=(ss*std::sin(7.f*clock+2.1f*i-4*u)+su*std::cos(5.3f*clock+1.3f*i-3*u))*(9.f*u*s);
         // The strength goes out of them: they lie open on the water like a flower, waver, and go down after it.
         const float a_=(i-3.5f)*.53f+.05f*std::sin(.5f*clock+i),out_=armLong*u*(.80f+.05f*(i%3)),side_=6.5f*u*std::sin(4.2f*u+1.9f*i+.35f*clock);
         const V g_=fore*std::cos(a_)+lat*std::sin(a_);const P loose=lift(flat(C)+g_*out_+across(g_)*side_,std::min(-.9f-.5f*std::sin(2.6f*u+i),C.y*(1-.30f*u)+.8f));
         goal=goal*s+loose*(1-s);}
       if(pain>0&&i>=3)goal+=ss*(5.f*u*pain*std::sin(15.f*clock+i));
       const float rate=(mood==Lunge&&clasp>.02f?15.f:9.f)*(1-.62f*u);
       if(fresh_||!j)limb[i][j]=goal;else{P held=limb[i][j]+lift(w.vel*(u1*(1-flee))+drift*flee,0)*h;limb[i][j]=held+(goal-held)*(1-std::exp(-h*rate));}
     }
     for(int j=1;j<joints;j++){P d=unit(limb[i][j]-limb[i][j-1]);if(j>1)d=swing(unit(limb[i][j-1]-limb[i][j-2]),d,(dead()?.13f:.24f)+(dead()?.20f:.26f)*float(j)/joints);limb[i][j]=limb[i][j-1]+d*armLink;}
   }
   fresh_=false;
 }
 bool fresh_=true;float flee=0,puffs=0;                           // how fully it is in flight; where in a stroke of its bellows
 // How hard it squeezes: all at once, then slowly less.
 float tight()const{float s=clock-lastBite;return mood==Hold?ease(-.05f,.08f,s)*(1-ease(.3f,1.3f,s)):0;}
 void grasp(float h,const Prey &w,bool idle){
   clock+=h;age+=h;pain=std::max(0.f,pain-h);phase+=h*1.4f;tow+=((mood==Charge||mood==Lunge||mood==Hold?1.f:0.f)-tow)*(1-std::exp(-h*1.1f));
   const V nose=flat(q[0]),rel=nose-w.at;const float far=std::max(.1f,simd_length(rel));const V n=rel/far;
   V go_=w.vel;float deep=-12.5f,lean=.24f;V face=-n;float up=0,on=0;
   const V spot=flat(w.place(-1.f,hand*(w.half+27.f),0));
   auto to=[&](V p,float most){V d=p-nose;float l=simd_length(d);return w.vel+d*std::min(1.1f,most/std::max(l,.01f));};
   switch(mood){
   case Charge:
     go_=to(spot,13.f);deep=-14.f;
     if(simd_length(spot-nose)<8){go(Lunge);breach=true;grips=0;}else if(simd_length(spot-nose)>58)go(Prowl);else if(age>14)go(Dive);
     break;
   case Lunge:
     go_=to(spot,9.f);deep=-5.2f;lean=.40f;up=ease(0,1.9f,age);on=ease(2.35f,3.0f,age);face=-w.out*float(1);
     if(age>=3.0f){go(Hold);hold=0;bites=2+int(random()*2);lastBite=std::min(lastBite,clock-9);snap();plunge=true;}
     break;
   case Hold:{
     go_=to(spot,9.f);deep=-5.2f+.5f*std::sin(.8f*clock);lean=.40f;up=on=1;face=-w.out;hold+=h;
     const float since=clock-lastBite;
     if(since>=2.2f&&!idle){if(--bites>0||clings)snap();else go(Dive);}else if(idle&&since>1.6f)go(Dive);
     break;}
   case Dive:
     on=1-ease(0,1.1f,age);up=1-ease(.6f,2.6f,age);deep=age<1.2f?-7.f:-14.f;go_=w.vel*(.9f*tow)+n*(3+1.5f*ease(1,3,age)+8.f*jet);
     if(age>4&&far>w0.ring-12){go(Prowl);wait=1.f+random();sense=random()<.5f?-1:1;}
     break;
   case Shy:
     deep=-15;go_=w.vel*(.8f*tow)+n*(2.5f+9.f*jet)+across(n)*(5.f*sway);if(age>2.8f){go(Prowl);wait=1.f+random();}
     break;
   case Dying:
     limp=ease(2.6f,7.f,age);up=std::min(rise,1-ease(3.6f,8.f,age));on=0;lean=.40f-.9f*limp;face=unit2(V{dir.x>0?.85f:-.85f,-.62f});   // toward whoever is looking on
     go_=w.vel*.3f+n*2.f;
     {const float s=std::max(0.f,age-4.8f);deep=-3.2f+1.6f*std::sin(3.1f*age)*(1-limp)-.7f*s-.24f*s*s;}
     break;
   default:{
     go_=-n*gait;deep=-11.f-1.5f*std::sin(.6f*clock);
     if(idle)age=0;
     if(!idle&&age>wait&&far<w.touch+12){hand=beside(rel,w);go(Charge);}
     break;}
   }
   // In flight it goes by jets: the sac fills slowly, then shuts at one stroke and throws it back.
   const bool flies=(mood==Dive&&age>1.4f)||mood==Shy;flee+=((flies?1.f:0.f)-flee)*(1-std::exp(-h*(flies?1.9f:.9f)));
   if(flies)puffs+=h/1.35f;else puffs=std::ceil(puffs)-.001f;
   {const float x=puffs-std::floor(puffs),shot=flies?ease(0,.16f,x)*(1-ease(.30f,.80f,x)):0.f;jet+=(shot-jet)*(1-std::exp(-h*18));}
   go_+=w.shoal*8.f;
   drift+=(go_-drift)*(1-std::exp(-h*(flies?(jet>.3f?4.5f:1.1f):mood==Lunge||mood==Hold?7.f:1.6f)));q[0].x+=drift.x*h;q[0].z+=drift.y*h;q[0].y+=(deep-q[0].y)*(1-std::exp(-h*(mood==Lunge?1.5f:.9f)));
   speed=simd_length(drift-w.vel);vel=lift(drift,0);axisUp+=(lean-axisUp)*(1-std::exp(-h*1.3f));
   dir=swing(dir,unit(lift(face,0)),.8f*h);const P back=unit(lift(-flat(dir),axisUp));
   for(int j=1;j<joints;j++){P t=q[0]+back*(link*j);q[j]=fresh_?t:q[j]+lift(drift,0)*h+(t-q[j]-lift(drift,0)*h)*(1-std::exp(-h*(7.f-4.f*j/joints)));}
   auto near_=[&](float &v,float g,float r){v+=std::clamp(g-v,-r*h,r*h);};near_(rise,up,.75f);near_(clasp,on,2.2f);
   // In the end it heels over, one eye to the sky.
   roll=pain*.10f*std::sin(17*clock)+(dead()?.40f*ease(1.2f,5.f,age)*(dir.x>0?1.f:-1.f):0.f);
   arrange(h,w);
 }
 // Its arms as they are drawn: suckers toward what it reaches for.
 P armAt(int i,int j)const{return limb[i][j]+P{0,level,0};}
 P armUp(int i,int j)const{return nape[i][j];}
 // Which way the back of each arm lies, handed on from joint to joint: worked out
 // apart they disagree where an arm goes past its mark, and the skin is wrung.
 P nape[arms][joints]{};bool bare=true;
 void lay(float h){
   for(int i=0;i<arms;i++)for(int j=0;j<joints;j++){
     const P t=unit(limb[i][std::max(0,j-1)]-limb[i][std::min(joints-1,j+1)]);
     P v=dead()?P{0,1,0}:limb[i][j]-aim_[i];
     // Where they leave the head the suckers of all of them face inward, to the mouth.
     if(const float near_=1-ease(.10f,.42f,float(j)/(joints-1));near_>0){const P ax=unit(q[0]-q[4]),su=unit(P{0,1,0}-ax*ax.y),ss=simd_cross(su,ax);const float turn=6.2832f*(i+.5f)/arms;P out=su*std::sin(turn)+ss*std::cos(turn);if(dead())out=P{0,1,0};
       v=unit(v)*(1-near_)+out*near_;v*=6.f;}
v-=t*simd_dot(v,t);const float sure=std::min(1.f,simd_length(v)/(dead()?.7f:5.f));
     const P to=simd_length(v)>.02f?unit(v):unit(simd_cross(t,P{.3f,.2f,.9f}));
     if(bare){nape[i][j]=j?turned_(nape[i][j-1],t,to,sure,.3f):to;continue;}
     nape[i][j]=turned_(nape[i][j],t,to,(1-std::exp(-h*7))*sure*sure,7*h);
     if(j){nape[i][j]=turned_(nape[i][j],t,nape[i][j-1],1-std::exp(-h*22),24*h);
       const P s=nape[i][j],y=simd_cross(s,t);P b=nape[i][j-1];b=unit(b-t*simd_dot(b,t));const float a=std::atan2(simd_dot(b,y),simd_dot(b,s));
       if(std::fabs(a)>.34f)nape[i][j]=turned_(s,t,b,1,std::fabs(a)-.34f);}
   }
   bare=false;
 }
 // Joint at which an arm leaves the sea for good, or -1.
 int leaves(int i)const{for(int j=2;j<joints-3;j++)if(limb[i][j].y<0&&limb[i][j+1].y>=0)return j;return -1;}
