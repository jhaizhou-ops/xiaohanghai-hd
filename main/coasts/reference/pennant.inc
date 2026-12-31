// The hoist is fastened to the outside of a rotating collar. Work in
// staff coordinates: the cloth always advances away from that vertical
// axis; wind flutter is transverse. It cannot fold back through the pole.
// span and drop describe an unobstructed cylinder measured from the hoist.
// Moving the entire cylinder with the masthead also keeps the luff attached.
float3 flyClear(float3 top, float2 uv,float span,float height,float fall,
                float tipCut,float2 ripple,constant Params& p){
 float u=uv.x, v=uv.y;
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
