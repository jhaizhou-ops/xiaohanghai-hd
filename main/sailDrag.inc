// Visual only. Input is already folded at the mast heel, carried by its
// separated hull section and rotated by the wave-following ship pose.
// All passes (including the submerged atlas) evaluate this same displacement.
inline float3 sailDrag(float3 rel,HullPoint h,int mast,constant Params& p,device const Pose& q,texture2d_array<half> tide){
#ifdef PLAIN_SEA
 return rel;
#endif
 float gap=rel.y+(q.o.y+p.eye)/p.scale;
 if(gap>=11.)return rel;
 // Height over the water that is really there, crest or trough.
 gap-=seaSample(p,(q.o.xz+p.scale*rel.xz)+p.cam,tide)/p.scale;
 if(gap>=7.5)return rel;
 float u=h.uv.x,v=h.uv.y;
 bool bamboo=(p.hull>=7&&p.hull<=9)||(p.hull==17&&mast==1);
 bool atlas=p.hull>=18||isGalleon(p.hull);
 float freed,clearance;
 if(bamboo){
    // Only cloth between the stays. Every bamboo, its bindings and its
    // sheets already pivot together in battenAt. Pin the two sewn edges.
    float t=fract(v);
    freed=4.*t*(1.-t)*saturate(6.*u*(1.-u));
    clearance=abs(h.pos.x-mastStation(p.hull,mast));
    freed*=.47;
 }else{
    bool square=(p.hull>=14&&p.hull<=17)||(p.hull>=3&&p.hull<=6&&(h.shade>>28)!=2u);
    float reef=p.reef.x,drop=9.;
    if(!atlas && square && p.hull<=6)
       reef=squareSet((h.shade>>28)>=9?int(h.shade>>28)-6:int(h.shade>>28)-1,p);
    if(atlas){
       int k=liftOf(v);
       v-=8.*k;
       // Inactive brigantine panels were collapsed to one point by atlasRig.
       if(p.hull==26 && mast==0 && ((p.liftStock>.5)!=(k>=4)))return rel;
       AtlasPanel cut=atlasCuts[sailSlot(p.hull)][mast][k];
       square=cut.d.w==0.;
       drop=length(mix(cut.a.xyz-cut.c.xyz,cut.b.xyz-cut.d.xyz,u));
       reef=k==0||k==4?p.reef.x:p.reef.y;
    }
    if(v<=0.||v>1.)return rel;
    // A triangular fan converges to one clew. A square course also has
    // a free scallop between its two lower sheet corners.
    float span=4.*u*(1.-u);
    freed=4.*v*(1.-v)*(.64+.36*span)+(square?.64*v*v*span:0.);
    freed*=saturate((reef-.026)*drop*.134);
    clearance=square?abs(h.pos.z):abs(h.pos.x-stepX34[p.hull][mast]);
 }
 // A clear strip at the mast prevents the loaded panel passing through it.
 float active=freed*smoothstep(.41,2.12,clearance)*smoothstep(.1,1.65,p.damage51.w);
 float pull=active*(1.-smoothstep(-1.2,7.5,gap));
 float catchWater=1.-smoothstep(-1.85,1.8,gap);
 // Water resists the vertical plunge and rolls the slack into a pocket.
 // Adjacent free edges slip astern at different rates, twisting the sheet
 // while its upper, dry portion is still being drawn down by the wet hem.
 float phase=1.92*mast+3.6*u+2.4*v+.61*gap-1.1*p.t;
 float pocket=sin(phase)+.28*sin(9.4*u-3.2*v+phase);
 float fluting=sin(22.6*u+4.1*v+1.6*pocket);
 float sweep=1.54+.59*pocket+.37*fluting;
 float2 drag=-q.a.xz*sweep-q.b.xz*(.55+.29*pocket);
 // The narrow bays of a junk cup across the mat, while the long
 // free squares draw into deeper pockets fore and aft.
 if(bamboo)drag=-q.c.xz*(.95+.32*pocket)-q.b.xz*.25;
 rel.xz+=pull*drag;
 rel.y+=pull*(1.68*catchWater-.94+.31*pocket+.16*fluting);
 // Wet canvas is barely heavier than water. When its yard goes under, the
 // slack stays up, spreads on the surface and rides it, trailing back to the
 // spar that holds it. The yard goes on down, the slack runs out, and the
 // sheet is drawn under after it.
 float slack=active*(bamboo?2.4:8.5),deep=max(0.,-gap);
 float up=slack*(1.-exp(-deep/max(slack,.01)));
 rel.y+=up;
 // What does not hang any longer lies down instead.
 rel.xz-=q.a.xz*(.85*up)+q.c.xz*(.45*up*pocket);
 rel.y+=.10*min(up,1.)*fluting;
 return rel;
}
