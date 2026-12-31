// Flank wear is evaluated on a timber's rest coordinates. The same
// mask is used on a lifted shutter, so the grain follows the hinge.
if(yard34(p.hull)){
 float2 woodUV=m==11u?v:float2(P.x+.43*P.z,P.y-deckSheer(P.x,p));
 float fiber=grit15(woodUV*float2(.22,4.21),noise);
 float wash=grit15(woodUV*float2(.41,.91),noise);
 float streak=grit15(woodUV*float2(3.31,.137),noise);
 float bilge=1.-smoothstep(.15,1.25,P.y+.32*(wash-.4));
 float kelp=exp2(-4.3*abs(P.y-.184-.23*(streak-.5)));
 float foam=exp2(-12.*abs(P.y-.495+.227*(wash-.39)));
 float broad=smoothstep(.17,.81,side);
 if(m==1u||m==11u){
   float freckle=.139*(fiber-.48)+.159*(wash-.55)+.139*(streak-.48);
   float nail=exp2(-29.*abs(fract((woodUV.x+.118)/1.543)-.5))*smoothstep(.28,.79,streak);
   float occlude=broad*(.33*bilge+.185*nail+.25*kelp);
   base*=max(.27,1.-occlude+freckle)*mix(float3(1.),float3(.87,.839,.791),broad);
   base=mix(base,float3(.20,.223,.104),.186*kelp*broad);
   base+=foam*broad*float3(.168,.149,.119)*(.53+.41*wash);
   if(m==11u)base*=.94;
 }else if(m==13u||m==0u){
   float flake=smoothstep(.53,.87,grit.b*.31+.69*fiber);
   base*=.87+.19*wash+.117*(streak-.5);
   base=mix(base,float3(.372,.215,.121),broad*(.071+.241*flake+.13*bilge));
 }
}
