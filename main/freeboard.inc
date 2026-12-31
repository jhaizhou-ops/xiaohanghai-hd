// Geometry in body coordinates. x = planking height, y = half span,
// z = solid coaming height. No interpolation across raised deck steps.
#include "model/freeboard.inc"
float2 deckSpan(uint h,uint band){
 float4 cuts=deckBreaks[h];
 return float2(band==0?-17.f:cuts[max(1u,band)-1],cuts[band]);
}
float3 plankAt(uint h,uint band,float u){
 float t=saturate(u)*32.;
 int k=min(int(t),31),i=int(band)*33+k;
 return mix(weatherDeck[h][i].xyz,weatherDeck[h][i+1].xyz,t-k);
}
float3 plankAt(uint h,float x){
 float4 cuts=deckBreaks[h];
 uint band=x<cuts.x?0:x<cuts.y?1:x<cuts.z?2:3;
 float2 span=deckSpan(h,band);
 return plankAt(h,band,(x-span.x)/(span.y-span.x));
}
#ifdef FORGE_SHIP
inline float3 plankAt(constant Params& p,float x){return forged(p)?forgePlank(OwnForm{p},x):plankAt(p.hull,x);}
#else
inline float3 plankAt(constant Params& p,float x){return plankAt(p.hull,x);}
#endif
// Keep the incident sea intact for navigation, gun closures and spray.
// Deflect only the visible surface above the exposed deck. Smoothly
// spread the intercepted crest round the hull in a band outside the side.
constant uint mateRow86=256/sizeof(Pose); // one hull to a page of 256
float divertSea(thread float3& pos,device const Pose& q,float size,uint hull){
 float3 v=(pos-q.o)/size;
 if(max(abs(v.x),abs(v.z))>23.)return 0.;
 float y=dot(v,q.b);
 if(y<.48)return 0.;
 float x=dot(v,q.a),z=dot(v,q.c);
 if(abs(z)>9. || x< -20.5 || x>21.5)return 0.;
 float3 deck=plankAt(hull,x);
 // The water outside a vertical change of deck height must turn
 // continuously around the corner. Extend the lower restriction onto
 // the high side, leaving the actual ledge sharp for the film solver.
 float stepX=deckBreaks[hull].z;
 if(abs(x-stepX)<1.46){
    float3 other=plankAt(hull,x<stepX?stepX+.001:stepX-.001);
    float blend=1.-smoothstep(.02,1.46,abs(x-stepX));
    deck.x=mix(deck.x,min(deck.x,other.x),blend);
    deck.y=mix(deck.y,max(deck.y,other.y),blend);
    deck.z=mix(deck.z,min(deck.z,other.z),blend);
 }
 float clearance=y-deck.x+.13;
 if(clearance<=0.)return 0.;
 float2 edge=float2(max(-17.-x,x-18.),abs(z)-deck.y);
 float outside=length(max(0.f,edge))+min(0.f,max(edge.x,edge.y));
 float rise=min(2.f,clearance);
 float skirt=.86+.52*rise;
 float weight=1.-smoothstep(.11,skirt,outside);
 float wrap=smoothstep(-.47,.07,outside)*smoothstep(.11,.84,clearance);
 float drop=(clearance-wrap*min(.39f,.11+.53*deck.z))*weight;
 float squeeze=smoothstep(.0,.96,clearance)*4.*weight*(1.-weight);
 pos.y+=(.22*squeeze-drop)*(size/q.b.y);
 return saturate(.72*squeeze+smoothstep(.05,1.02,drop)*(1.-smoothstep(.12,1.56,-outside)));
}
#ifdef FORGE_SHIP
float divertSea(thread float3& pos,device const Pose& q,float size,Keel k){return k.own?forgeDivert(pos,q,size,k.s):divertSea(pos,q,size,k.hull);}
#endif
