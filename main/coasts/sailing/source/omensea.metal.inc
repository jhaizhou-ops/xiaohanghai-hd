// 海上的异象，见 omen.inc。这一段插在水面之前：漩涡、怪气泡、礁边的浪、龙卷风脚下，都是真的水面在起伏、起沫。
// at：离旗舰多远（xz，船的单位）、半径、种类 1 漩涡 2 怪气泡 3 礁石 4 身子破开的水 5 龙卷风脚。how：强弱、钟、海图的方向（或身子的朝向）
struct Omen {float4 head,at[24],how[24];};
constant int omenMost=24;
static float2 omenDice(float2 k){return fract(sin(float2(dot(k,float2(127.1,311.7)),dot(k,float2(269.5,183.3))))*43758.547);}
static float omenHigh(float2 q,constant Omen& o){
 float h=0.;
 for(int i=0;i<int(o.head.x);i++){
   float2 d=q-o.at[i].xy;float R=o.at[i].z,s=o.how[i].x,t=o.how[i].y,r2=dot(d,d);if(s<=0.||r2>3.2*R*R)continue;
   const float r=sqrt(r2),x=r/R;const int kind=int(o.at[i].w+.5);const float2 c=o.how[i].zw;d=float2(dot(d,c),dot(d,float2(-c.y,c.x)));
   if(kind==1){
     const float fade=1.-smoothstep(.62,1.62,x),turn=atan2(d.y,d.x),wind_=5.2*log(x+.12);
     h+=s*R*fade*(-.34/(1.+pow(x/.30,2.))+.030*smoothstep(.55,.95,x));
     h+=s*R*fade*smoothstep(.08,.34,x)*(.020*sin(3.*turn+wind_-2.3*t)+.009*sin(5.*turn+1.7*wind_-3.6*t));
   }else if(kind==2){
     const float heave=.80+.20*sin(1.3*t)*sin(.7*t+1.);h+=s*R*.085*heave*exp(-2.6*x*x)+s*R*.010*sin(15.*x-4.6*t)*exp(-1.6*(x-1.)*(x-1.));
     float up=0.;
     for(int k=0;k<9;k++){                       // 一个个大泡鼓起来，涨到头就破
       const float ph=t*(.36+.05*(k%4))+k*.377,beat=floor(ph),f=ph-beat;const float2 a=omenDice(float2(beat,k*7.+i*31.)),b=omenDice(float2(beat+17.,k*3.));
       const float2 at=R*.66*sqrt(a.x)*float2(cos(6.283*a.y),sin(6.283*a.y));const float big=R*(.09+.13*b.x*b.x)*smoothstep(0.,.62,f)*(1.-smoothstep(.90,.97,f)),l=length(d-at)/max(big,.01);
       if(l<1.)up=max(up,big*.74*sqrt(1.-l*l));
     }
     h+=s*up;
   }else if(kind==3){const float turn=atan2(d.y,d.x);h+=s*1.7*exp(-pow((x-.52)/.17,2.))*(.30+.70*pow(.5+.5*sin(1.25*t-1.4*turn),2.));}
   else if(kind==5){h+=s*(3.6*exp(-pow(x/.16,2.))-1.3*exp(-pow((x-.36)/.15,2.)));h+=s*.55*sin(3.*atan2(d.y,d.x)+9.*x-7.*t)*exp(-3.*x*x);}
 }
 return h;
}
struct OmenSea {float foam,gas,deep,whole;float2 grad,at;};
static OmenSea omenWater(float2 q,constant Omen& o,texture2d<half> noise,float px){
 OmenSea w={0.,0.,0.,0.,float2(0.),q};bool near=false;const float lod=log2(max(px,.001)*512.);
 for(int i=0;i<int(o.head.x);i++){
   float2 d=q-o.at[i].xy;const float R=o.at[i].z,s=o.how[i].x,t=o.how[i].y,r2=dot(d,d);if(s<=0.||r2>3.2*R*R)continue;
   const float r=sqrt(r2),x=r/R;const int kind=int(o.at[i].w+.5);const float2 c=o.how[i].zw;d=float2(dot(d,c),dot(d,float2(-c.y,c.x)));
   const float2 rag=float2(noise.sample(tile,d*.021+i*.37,level(lod-5.)).xy)-.5,bit=float2(noise.sample(tile,d*.083+i*.13+.02*t,level(lod-3.6)).yx)-.5;
   if(kind==1){
     near=true;const float turn=atan2(d.y,d.x),lead=turn+1.733*log(x+.12)-.767*t;w.whole=max(w.whole,s*(1.-smoothstep(1.,1.5,x)));
     if(x<1.5)w.at=r*float2(cos(lead),sin(lead))+float2(i*37.);
     const float arm=.5+.5*cos(3.*lead+1.6*rag.x),strand_=.5+.5*cos(8.*lead+2.4*bit.x);
     w.foam=max(w.foam,s*(.96*smoothstep(.50,.98,arm+.40*bit.y)*exp(-1.1*x*x)+.46*smoothstep(.66,1.,strand_+.5*rag.y)*exp(-2.2*x*x)+.55*exp(-pow(x/.13,2.)))*(1.-smoothstep(1.,1.6,x)));
     w.gas=max(w.gas,s*(.72*smoothstep(.2,.9,arm)*exp(-1.4*x*x)));w.deep=max(w.deep,s*exp(-pow(x/.30,2.)));
   }else if(kind==2){
     near=true;w.whole=max(w.whole,s*(1.-smoothstep(1.,1.4,x)));const float edge=x+.62*rag.x+.22*bit.x;
     w.foam=max(w.foam,s*(.80*(1.-smoothstep(.36,.98,edge))*(.62+.9*bit.y+.5*rag.y)+.50*exp(-pow((edge-.96)/.09,2.))*(.5+1.1*bit.x)));w.gas=max(w.gas,s*1.15*(1.-smoothstep(.55,1.25,edge)));
   }else if(kind==3){
     const float turn=atan2(d.y,d.x),beat=.5+.5*sin(1.25*t-1.4*turn),edge=x+.50*rag.x+.20*bit.x;
     w.foam=max(w.foam,s*((1.-smoothstep(.40,.60+.42*beat,edge))*(.66+.34*beat+.8*bit.y)+.34*exp(-pow((edge-1.02+.2*beat)/.12,2.))));w.gas=max(w.gas,s*(1.-smoothstep(.55,1.30,edge)));
   }else if(kind==4){const float2 e=float2(d.x/1.9,d.y);const float y=length(e)/R+.75*rag.x+.45*bit.x;w.foam=max(w.foam,s*(1.-smoothstep(.10,.92,y))*(.95+.8*bit.y));w.gas=max(w.gas,.8*s*(1.-smoothstep(.2,1.3,y)));}
   else{near=true;const float turn=atan2(d.y,d.x),arm=.5+.5*cos(4.*turn+11.*x-7.*t+2.*rag.x),edge=x+.35*rag.y;
     w.foam=max(w.foam,s*((1.-smoothstep(.20,.55,edge))*(.85+.6*bit.y)+.62*smoothstep(.55,1.,arm+.4*bit.x)*(1.-smoothstep(.45,1.05,edge))));w.gas=max(w.gas,s*(1.-smoothstep(.3,.9,edge)));}
   if(kind==3)near=true;
 }
 if(near){const float e=max(.45,.8*px),h=omenHigh(q,o);w.grad=clamp(float2(omenHigh(q+float2(e,0.),o)-h,omenHigh(q+float2(0.,e),o)-h)/e,-1.5,1.5);}
 return w;
}
