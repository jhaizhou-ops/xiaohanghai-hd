// Signed distance to the nearest ragged breach on this side of the ship.
// Faces share ship coordinates so details stay registered through a roll.
float breachField51(float3 P,constant Params& p){
 if(P.y>6.8 || P.y< -1.5 || abs(P.z)<1.55)return 8.;
 float d=8.,stamp=1.,seed=0.,reach=0.;
 for(int j=0;j<int(p.rig51.w);++j){
    float4 hole=p.breach51[j];
    if(P.z*hole.z<=0.)continue;
    float2 v=abs(P.xy-hole.xy)*float2(.85,1.28)/hole.w;
    float kind=abs(hole.z);
    // A shattered port follows the rectangular sill. An outward burst
    // carries further along the plank grain than an entry perforation.
    float r=dot(v,v);
    if(kind>1.5)r=kind<2.5?mix(r,max(v.x*v.x,v.y*v.y),.78):r-.38*v.x*v.x;
    if(r<d){
       stamp=kind;d=r;
       seed=fract(hole.x*1.73+hole.y*.829);
       reach=(P.x-hole.x)/hole.w;
    }
 }
 if(d>5.)return 8.;
 // Broken staves have long, uneven ends. Keep the mask fixed in
 // hull space so the depth, transmission and mirror passes agree.
 float strake=(P.y-deckSheer(P.x,p)-.14)/.305;
 float row=floor(strake),endSeed=fract((row+31.71)*(.219*row+3.47)+seed*3.9);
 float splinter=fract(strake+sin(11.*P.x)*.017);
 float tip=1.-abs(2.*splinter-1.);
 float shard=abs(fract(strake*5.0+.137*P.x+endSeed)*2.-1.);
 float coarse=(endSeed-.52)*.29+tip*.087;
 float fibre=(shard-.54)*(.078+.066*tip)+.014*sin(strake*81.+P.x);
 float crack=.137*exp(-tip*14.)+.042*sin(4.5*P.x+1.3*strake);
 float split=smoothstep(.22,.92,abs(reach));
 float shortEnd=fract(seed*12.03+row*.637+.19*sign(reach));
 float lath=split*(.41*shortEnd-.235-.14*(stamp>2.5));
 float splint=.061*sin(27.*strake+reach*3.+seed*6.)+.046*sin(17.*P.x+9.*strake);
 return sqrt(d)+coarse+fibre+lath+splint-crack;

}
float tearField51(float2 uv,uint mat,constant Params& p){
 if(p.battery50.y<.09||mat<4||mat>6||any(uv<0.)||any(uv>1.))return 2.;
 float2 st=uv*float2(5.25,3.16);
 float2 cell=floor(st),q=fract(st)-.5;
 float2 seed=fract(sin(float2(dot(cell+1.3,float2(97.1,7.3)),dot(cell+1.1,float2(18.7,71.3))))*373.7);
 q+=.29*(seed-.5);
 q.x+=q.y*(seed.x-.5)*.85+.023*sin(211.*uv.y+12.*uv.x);
 float size=saturate((p.battery50.y-.95*seed.y)*2.3);
 return length(q*float2(1.75,.68))-.259*size+.014*sin(uv.x*333.);
}
constant float lip51=.82;                     // 离弹孔中心这么近，外板就没了
// 只有帆布会漏：破口和烧洞。船身上的弹孔、断栏杆都是涂黑的（pitF），一处不挖
bool void51(float2 uv,uint kind,constant Params& p){
 const uint m=kind&63u;
 return p.battery50.w!=0. && m>=4u && m<=6u && !(kind&endCap55) && (tearField51(uv,m,p)<0. || scorch54(uv,kind,p)<0. || canvasFault(uv,kind,p)<0.);
}
