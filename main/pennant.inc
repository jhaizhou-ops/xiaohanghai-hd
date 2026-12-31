// The hoist is fastened to the outside of a rotating collar. Work in
// staff coordinates: the cloth always advances away from that vertical
// axis; wind flutter is transverse. It cannot fold back through the pole.
// span and drop describe an unobstructed cylinder measured from the hoist.
// Moving the entire cylinder with the masthead also keeps the luff attached.
// 打仗时的旗号（colours127.inc 每格写在 p.crest.x 的 21、22 位和 24 位往上）：1 敌船，主旗是朱红长旒；2 敌方旗舰，主旗是一面提督大旗，旗杆顶一枚鎏金矛头；3 我方和友军。
// 后头那八位是放大几倍（×32）：离远了旗慢慢长大，屏上总认得出。每种船的旗都从这一个函数过，所以挂在各自的桅顶上，桅断了跟着倒
uint warSide(constant Params& p){return p.crest.x>>21&3u;}
float3 flyClear(float3 top, float2 uv,float span,float height,float fall,
                float tipCut,float2 ripple,constant Params& p,bool chief){
 float u=uv.x, v=uv.y;
 if(!chief&&p.crest.x&64u)return float3(0,-40,0);                  // 俘来拖着的只在主桅挂一面
 if(const uint side=chief?warSide(p):0u;side){
   const float big=max(1.f,float(p.crest.x>>24)/32.f);
   if(side==2u){height=max(1.7f,height)*2.5f*big;span=clamp(span,4.4f,5.4f)*1.55f*big;fall*=1.5f;top.y+=.25f*height;if(u<.012&&v<.02)top.y+=.95f*big;}
   else{height=clamp(height,1.1f,1.7f)*big;span=clamp(span,4.4f,5.6f)*(side==1u?2.5f:1.7f)*big;}
 }
#ifdef PLAIN_SEA
 top-=float3(0,height*v+.4*fall*u,0);top.xz+=(.162+u*span)*normalize(p.flow.xy+float2(1.e-7,0));return top;      // 垫底版：旗只顺着风，不飘
#endif
 float2 downwind=normalize(p.flow.xy+float2(1.e-7,0));
 float taut=smoothstep(.025,.45,p.flow.z);
 float reach=u*span*(1.-tipCut*(1.-abs(2.*v-1.))*u*u*u);
 float outboard=.162+reach*mix(.24,1.,taut);
 float crosswind=.139*span*u*taut*tanh(ripple.x);
 float lift=.126*height*taut*tanh(ripple.y);
 float drop=u*(mix(fall,.084*height,taut)-lift);
 float3 ptx=loadedRig(top-float3(0,height*v+drop,0),p);
 ptx.xz+=outboard*downwind+crosswind*float2(-downwind.y,downwind.x);
 return ptx;
}
