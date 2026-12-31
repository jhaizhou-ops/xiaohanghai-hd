// Tar seams and salt are evaluated in the flared hull's local coordinates.
if(arabHull(p.hull)){
 float2 st=float2(P.x+.34*P.z,P.y-deckSheer(P.x,p));
 float stainA=grit15(st*float2(.29,.91),noise);
 float seamA=grit15(st*float2(1.86,.098),noise);
 float washA=1.-smoothstep(.21,1.27,P.y+.41*(stainA-.47));
 float lineA=exp2(-9.*abs(P.y-.381+.236*(seamA-.5)));
 if(m==1 || m==11){
    float bent=smoothstep(.26,.74,side);
    base*=mix(float3(1.),float3(.877,.811,.791),bent);
    base*=1.+.228*(stainA-.45)+.19*(seamA-.53);
    float drip=exp2(-8.*abs(fract((P.x+.32)/1.53)-.49))*smoothstep(.31,.83,seamA);
    base*=1.-bent*(.53*washA+.238*drip);
    base+=float3(.137,.126,.092)*lineA*(.61+.34*stainA);
    if(m==11)base*=.906;
 }else if(m==0 || m==13){
    float weather=saturate(.091*washA+.156*stainA+.051*seamA);
    base=mix(base,base*float3(.63,.58,.43)+.121,weather);
    base*=1.+.157*(grit.x-.54);
 }
}
