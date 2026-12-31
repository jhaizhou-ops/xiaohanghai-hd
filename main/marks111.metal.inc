// 画在海面上的布阵和命令：海图上的墨线，贴着浪起伏，会被船挡住。每一笔是一条带子，直的弯的都行，绕一圈就是圆。
struct Mark111 {float4 at,how,ink;};    // at：起点、终点（圆：圆心、两个半径）；how：样子、半宽、弯多少（圆、弧：朝向）、虚线一节多长
struct MarkV111 {float4 pos [[position]];float2 uv;float run;float4 ink [[flat]];float dash [[flat]];float px;float shut;};
constant uint span111=48;
vertex MarkV111 markV111(uint v [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],device const Mark111* all [[buffer(1)]],
 texture2d_array<half> dis [[texture(0)]],texture2d<half> sea [[texture(1)]]){
 Mark111 m=all[id];float s=float(v>>1)/span111;const float k=float(v&1)*2.-1.;MarkV111 o;
 float2 c,n;float run,wide=m.how.y,tail=0;
 if(m.how.x<1.5){
   float2 a=m.at.xy,b=m.at.zw,d=b-a;const float l=max(.01,length(d)),tip=min(.45*l,m.how.y*9.);const uint i=v>>1;
   if(m.how.x>.5)s=i<36?(1.-tip/l)*float(i)/36.:i==36?1.-tip/l:1.-tip/l*(1.-float(i-37)/11.);const float2 mid=.5*(a+b)+float2(-d.y,d.x)*m.how.z;
   c=mix(mix(a,mid,s),mix(mid,b,s),s);float2 t=normalize(mix(mid-a,b-mid,s));n=float2(-t.y,t.x);run=s*l*(1.+m.how.z*m.how.z*.6);
   if(m.how.x>.5&&i>36)wide*=3.6*(1.-s)*l/tip;   // 带箭头
   tail=m.how.x>.5&&i>=36;
 }else if(m.how.x>2.5){                                    // 一段弧：at 圆心、半径、半张角；how.z 朝哪
   const float a=m.how.z+(s*2.-1.)*m.at.w;n=float2(cos(a),sin(a));c=m.at.xy+n*m.at.z;run=s*2.*m.at.w*m.at.z;
 }else{
   const float a=s*6.2831853,f=m.how.z;const float2 e=float2(cos(a)*m.at.z,sin(a)*m.at.w),t=normalize(float2(-sin(a)*m.at.z,cos(a)*m.at.w));
   const float2 x=float2(cos(f),sin(f)),y=float2(-x.y,x.x);c=m.at.xy+x*e.x+y*e.y;const float2 q=x*t.x+y*t.y;n=float2(-q.y,q.x);run=a*.5*(m.at.z+m.at.w);
 }
 // 远处的线不细过两个像素
 const float far=max(20.,c.y*p.scale+p.focus.y);const float px=far/(p.height*focal)/p.scale;const float floor=1.5*px;const float hard=max(wide,wide==m.how.y?floor:0.);
 const float2 at=c+n*k*(hard+px);
 float3 P=float3(at.x*p.scale+p.focus.x,(surfaceHeight(at,p,dis,sea)+.22)*p.scale-p.eye,at.y*p.scale+p.focus.y);
 o.pos=float4(2*focal*P.x*p.height/p.width,(1-2*skyline(p))*P.z+2*focal*P.y,P.z-10./.99,P.z);
 o.uv=float2(k*(hard+px)/max(hard,.01),tail);o.run=run;o.ink=m.ink;o.dash=m.how.w;o.px=px/max(hard,.01);o.shut=P.z>12.;return o;
}
fragment half4 markF111(MarkV111 in [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(0)]]){
 const float n=float(noise.sample(tile,float2(in.run*.021,in.uv.x*.05+in.run*.003)).x)-.5;
 const float edge=abs(in.uv.x)+.26*n;
 float a=1.-smoothstep(1.-in.px*1.4-.10,1.+.06,edge);
 if(in.dash>0.){const float q=abs(fract(in.run/in.dash)-.5)*2.;a*=max(1.-smoothstep(.56,.66,q),in.uv.y);}   // 箭头不断开
 a*=.88+.28*n;
 const float day=mix(.50,1.,saturate(p.skyTime.y*(1.-.45*p.overcast)+.1));
 return half4(half3(in.ink.rgb*day),half(saturate(a)*in.ink.a*in.shut));
}
