// Froth on the living water. `at` is fixed to the water itself, so the pattern
// is pulled apart and folded by the same flow that carries the bubbles.
// Fresh froth is a closed white mass; as it thins it opens into a net of
// filaments and then into loose threads, with green water showing between.
float3 foamWater86(float3 col,float2 at,float4 state,float2 grad,texture2d<half> noise,float px,Lighting E,constant Params& p){
 float foam=state.z,gas=state.w;
 // Light comes through a wall of water that stands above the sea.
 float wall=saturate(1.15*state.x)*(.35+.65*saturate(1.6*length(grad)));
 col+=wall*float3(.006,.105,.098)*(.45+.55*E.ambient+.35*E.sun);
 if(foam+gas<.02)return col;
 float lod=log2(max(px,.001)*512.);
 float3 wide=float3(noise.sample(tile,at*.026,level(lod-5.2)).xyz);
 float2 bent=at+1.9*(wide.xy-.5);
 float3 mid=float3(noise.sample(tile,bent*.071+.31,level(lod-3.8)).xyz);
 bent+=1.1*(mid.xy-.5);
 float3 fine=float3(noise.sample(tile,bent*.213+.67,level(lod-2.2)).xyz);
 // Past half a unit to the pixel the finest layer is down to its own mean.
 float3 pore=px<.5?float3(noise.sample(tile,bent*.59+.11,level(lod-.76)).xyz):float3(.46);
 float grain=.62*(wide.x-.5)+.80*(mid.y-.5)+.60*(fine.x-.5);
 // Bubbles held under the surface scatter blue-green, in soft clouds.
 float cloud=saturate(gas*(.80+1.1*(wide.y-.5)+.7*(mid.x-.5)));
 // Far off, a road that is only a film lies in torn patches, not under a pane.
 float afar=smoothstep(.10,.55,px),patch=.55*wide.x+.45*mid.y;
 cloud*=mix(1.,smoothstep(.10,.62,gas+1.5*(patch-.48)),afar);
 float3 milk=mix(float3(.085,.420,.475),float3(.115,.290,.335),E.veil)*(.62+.34*E.ambient+.16*E.sun);
 col=mix(col,milk,.66*cloud);
 // Eddies gather thin froth into rafts and leave clear lanes between them.
 float raft=smoothstep(.30,.66,patch);
 foam*=mix(mix(.18,1.30,raft),1.,smoothstep(.45,.85,foam));
 float mass=smoothstep(.56,1.02,foam+1.05*grain+.30*(pore.x-.5));
 // Two sizes of cells, their walls drain thinner as the froth ages.
 float skin=.055+.24*foam;
 float net=1.-smoothstep(.35*skin,skin,mid.z+.07*(fine.x-.5));
 float mesh=1.-smoothstep(.40*skin,1.15*skin,fine.z+.10*(pore.x-.5));
 float lace=saturate(net*(.45+.55*fine.y)+.62*mesh*smoothstep(-.20,.24,grain))*smoothstep(.05,.38,foam+.34*grain);
 float cover=saturate(mass*(.80+.34*fine.y)+(1.-mass)*.78*lace);
 // Too far to tell the threads apart: what is left is their mean.
 cover=mix(cover,.62*foam*smoothstep(.18,.92,foam+1.7*(patch-.48)+.5*grain),afar);
 float lit=saturate(.52-.85*dot(grad,sunDir(p).xz)+.55*(fine.x-.5)*mass);
 float3 white=whiteWater(E,lit,.35+.6*foam)*(.34+.40*fine.y+.34*mid.x+.52*pore.y);
 return mix(col,white,cover);
}
