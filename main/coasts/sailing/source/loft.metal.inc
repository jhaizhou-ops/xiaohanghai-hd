// 高处的标记（作者：“世界里的记号要是真物件”）：岸上立一根高旗杆，镜头升起来它才跟着升起来，落回船边就收没了。港口挂自己的旗，名胜挂金旗，补给站挂白蓝旗，
// 别家船队在主桅顶上挂一面，颜色是和我们的关系。没去过的杆子更高，顶上那颗金球亮着。和岸、山、船在同一趟里画，该挡住就挡住
// g[0]：xy 旗杆脚离我们多远（海图单位），z 底下垫多高，w 杆高；g[1]：xy 风，z 钟，w 花色；g[2]：x 哪一类（0 港 1 名胜 2 补给站 3 船队） y 没去过 z 露出几成；g[3]：船队的颜色
struct BeaconV{float4 screen [[position]];float3 ray,normal;float2 uv;uint part [[flat]];};
vertex BeaconV beaconV(uint id [[vertex_id]],uint part [[instance_id]],constant Params& p [[buffer(0)]],constant float4* g [[buffer(1)]],device const half2* heights [[buffer(2)]]){
 const uint c=id%6,k=id/6;const float2 q=float2(c==1||c==2||c==4?1.:0.,c>1&&c!=3?1.:0.);
 const float tall=g[0].w,seat=g[2].x>2.5?g[0].z:max(0.f,treeSite(heights,p.world.xy+g[0].xy,p).x);
 const float2 at=toEye(g[0].xy,p),eye=normalize(p.focus/p.chart.z+at),side=float2(eye.y,-eye.x);
 // 风的方向从画面坐标来，远近一个样
 const float2 way=normalize(g[1].xy+1e-4);float3 P=float3(at.x,seat,at.y),N;BeaconV o;o.uv=q;
 const float px=length(p.focus/p.chart.z+at)/(p.height*focal);                                  // 一个像素在那儿有多宽
 if(part==0){const float w=max(.017*tall,1.7*px);P.xz+=side*(q.x-.5)*w*(1.-.35*q.y);P.y+=tall*q.y-(1.-q.y)*4.;N=float3(-eye.x,.2,-eye.y);}
 else if(part==1){                                                                              // 旗
   const float u=(float(k)+q.x)/24.,wide=(g[2].x<.5?.44:.50)*tall,high=.255*tall,amp=.05+.09*u,a=u*7.4-g[1].z*5.2,b=u*13.1-g[1].z*8.1+q.y*1.1;
   const float swing=u*(amp*sin(a)+.02*sin(b)),bend=u*(amp*7.4*cos(a)+.02*13.1*cos(b)),drop=.07*u*u*(1.+.4*sin(a*.5));
   P.xz+=way*u*wide*.97+float2(-way.y,way.x)*swing*wide;P.y+=tall*.965-high*q.y-drop*wide;N=normalize(float3(-way.y,0.,way.x)-float3(way.x,0.,way.y)*bend);o.uv=float2(u,q.y);
 }else{                                                                                         // 杆顶的球
   const float r=max(.036*tall,2.2*px)*(1.+.35*g[2].y);P.xz+=side*(q.x-.5)*2.*r;P.y+=tall+(q.y-.5)*2.*r;N=float3(0.,1.,0.);
 }
 const float3 w=float3(p.focus.x+P.x*p.chart.z,P.y*p.chart.z-p.eye,p.focus.y+P.z*p.chart.z);o.screen=projectHull(w,p);o.ray=w;o.normal=N;o.part=part;return o;
}
fragment half4 beaconF(BeaconV in [[stage_in]],constant Params& p [[buffer(0)]],constant float4* g [[buffer(1)]],texture2d<half> light [[texture(0)]]){
 const float3 V=normalize(-in.ray),L=sunDir(p);float3 N=normalize(in.normal),dye=float3(.27,.17,.095);const float2 q=in.uv;const float aa=max(fwidth(q.y),.004);const bool fresh=g[2].y>.5;float glow=0.;
 if(in.part==1u){
   const int kind=int(g[2].x+.5);
   if(kind==0){const int k=int(g[1].w);if(k==16&&abs(q.y-.5)>.5*(1.-q.x)+.01)discard_fragment();dye=portFlag(k,q,aa);}
   else{
     if(q.x>.72+.56*abs(q.y-.5))discard_fragment();                                             // 燕尾
     const float edge=min(min(q.y,1.-q.y),min(q.x*1.9,(.72+.56*abs(q.y-.5)-q.x)*1.9));
     if(kind==1){dye=float3(.62,.42,.085);const float2 c=(q-float2(.30,.5))*float2(1.9,1.);const float r=length(c),a=atan2(c.y,c.x),ray=.19+.10*cos(8.*a);dye=mix(dye,float3(.30,.035,.03),1.-smoothstep(ray-2.*aa,ray+2.*aa,r));dye=mix(dye,float3(.30,.035,.03),1.-smoothstep(.055,.055+2.*aa,edge));}
     else if(kind==2){dye=mix(float3(.60,.59,.54),float3(.05,.13,.27),smoothstep(.5-aa,.5+aa,abs(q.y-.5)*3.));}
     else{dye=g[3].rgb;dye=mix(dye,float3(.62,.60,.54),1.-smoothstep(.05,.05+2.*aa,edge));}
   }
 }else if(in.part==2u){
   const float2 c=(q-.5)*2.;const float r=dot(c,c);if(r>1.)discard_fragment();
   N=normalize(float3(c.x,c.y+.25,-sqrt(max(0.f,1.-r))));dye=float3(.66,.45,.11);glow=fresh?.85+.25*sin(2.6*p.t):0.;
 }
 if(dot(N,V)<0.&&in.part!=2u)N=-N;
 Lighting E=incidentAt(light,in.ray,p);const float face=saturate(dot(N,L)),through=in.part==1u?.45*saturate(-dot(N,L)):0.;
 const float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.55+.55*E.ambient),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
 float3 col=dye*(sky*(.70+.28*N.y)+solar*(.35+.65*E.sun)*(.25+.75*face+through)*1.12);col=sceneLight(col,p)+glow*float3(.95,.66,.20);
 return half4(half3(shoulder(mix(col,shipVeil45(V,L,p),.6*shipHaze45(length(in.ray.xz),8.*p.scale,p.overcast,p)))),1.h);
}
