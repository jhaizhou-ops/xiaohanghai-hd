// Five concentric 160-cell grids. Each has one guard row beyond every
// edge for central differences. The origin only moves in multiples of
// the coarsest spacing, so a fixed point on land keeps the same vertices.
constant uint pitch=163;
constant uint planeSize=pitch*pitch;
// World positions are nonnegative. Integer binning agrees with the CPU
// even one float ULP before a half-cell on the far east side of the chart.
// 镜头升高，五层整体粗一级（p.loft.y 的整数），圈子跟着大一倍。升之前最里那圈先往外一圈并（它的小数，从 0 到 1），并完正好就是下一级的样子，换的那一下几何一点不差。外头几圈本来就和下一级一样，不许跟着并
inline float pitchOf(uint ring,constant Params& p){return 1.5*float(1u<<(ring+uint(p.loft.y)));}
float2 worldOrigin(constant Params& p){const uint step=24u<<uint(p.loft.y);return float2((uint2(p.world.xy)+step/2u)/step)*float(step);}
float2 toEye(float2 v,constant Params& p){
    return float2(dot(v,p.world.zw),v.x*p.world.w-v.y*p.world.z);
}
// The hills behind a town come down into its plain as she sails in (`terrace`). That
// goes by the distance of the moment too, over all the land the plain reaches.
bool givingWay(float2 delta,constant Params& p){
    for(uint i=0;i<p.numTowns;i++){
        float r=length(p.district[i].xy);
        if(r>755. && r<1032. && distance(delta,p.district[i].xy)<p.apron[i].w+718.)return true;
    }
    return false;
}
kernel void terrainSamples(constant Params& p [[buffer(0)]],device half2* heights [[buffer(1)]],
            texture2d<half> chart [[texture(0)]],texture2d<half> local [[texture(1)]],
            texture2d<half> noise [[texture(2)]],texture2d<half> types [[texture(12)]],constant uint& from [[buffer(3)]],uint id [[thread_position_in_grid]]){
    // `from`: only the land whose height goes by the distance of the moment, the ring where
    // far hills turn from plain to detailed and the plain behind a town coming into sight.
    // Left to the next full refresh, whole ridges jump.
    id+=from;uint ring=id/planeSize;
    int2 cell=int2(id%pitch,(id/pitch)%pitch)-81;
    if(ring && max(abs(cell.x),abs(cell.y))<18 && (ring>1 || p.loft.y<=0.))return;      // 中间那块有更细的一层盖着，不用算；镜头升高时细的要往粗的并，就得有
    float spacing=pitchOf(ring,p);
    float2 at=worldOrigin(p)+float2(cell)*spacing;
    float2 delta=at-p.world.xy;
    float2 rel=toEye(delta,p);
    float2 eye=rel+p.focus/p.chart.z;
    float radial=length(delta);
    if(from && (radial<809.||radial>1018.) && !givingWay(delta,p))return;
    // A cached block may move by up to 24 units per axis and 4 units of
    // camera offset before the next update. Include the normal halo.
    if(abs(eye.x)>(wide(p)+.134)*eye.y+7.*spacing+64.||eye.y< -6.*spacing-39.||dot(eye,eye)>1810.*1810./(p.loft.x*p.loft.x)){
        heights[id]=half2(-6.,96.);
        return;
    }
    if(p.shoreRange>590. && radial<p.shoreRange-252.){
        heights[id]=half2(-6.,96.);
        return;
    }
    if(spacing>=12. && radial>817.){
        float2 field=float2(chart.sample(tile,(at/96.+.5)/float2(2500,1250),level(0)).xy);
        field.y*=hushed(at);float d=field.x*96.;
        float ht=-6.;
        if(d<10.){
            float n=float(noise.sample(tile,at/720.,level(2.)).x)-.46;
            ht=clamp(.06-d*.39,-6.,1.5)+smoothstep(0.,106.+.51*field.y,-d)*(field.y*(.68+.43*n)+4.);
            ht=mountainChain(ht,-d,field.y,at,noise);
        }
        if(const float4 cut=canalAt(at,p);cut.z>0.)ht=canalCut(cut,ht,float2(0.));
        float2 coarse=float2(ht,d);
        if(radial>=1010. || d>46.){heights[id]=half2(coarse);return;}
        float2 profile=reliefAt(at,delta,rel,p,chart,local,noise,types);
        heights[id]=half2(mix(profile,coarse,smoothstep(817.,1010.,radial)));
        return;
    }
    heights[id]=half2(reliefAt(at,delta,rel,p,chart,local,noise,types));
}
float2 grade(device const half2* h,uint i,float spacing){
    return float2(h[i-1].x-h[i+1].x,h[i-pitch].x-h[i+pitch].x)*(.5/spacing);
}
// Same diagonal as submitShore. Interpolate the parent on its two
// actual triangles so neither trees nor bedrock slide sideways at a seam.
// Reduce the narrow spikes which a distant lattice cannot resolve.
// Stay out of the tidal band. The same bounded filter is used to seat
// buildings and trees, and on both sides of a ring boundary.
inline float2 ridgeNode(device const half2* h,uint i,float step){
    float2 v=float2(h[i]);
    if(step>=6. && v.x>5. && v.y< -9.){
        float sum=float(h[i-1].x)+float(h[i+1].x)+float(h[i-pitch].x)+float(h[i+pitch].x);
        float edge=smoothstep(5.,18.,v.x)*smoothstep(9.,42.,-v.y);
        float bend=clamp(.25*sum-v.x,-.62*step,.42*step);
        v.x+=edge*bend*(step>=12.?.79:.45);
    }
    return v;
}
inline float2 facet(device const half2* h,uint i,float2 f,float step){
    // Child vertices are corners, edge midpoints or diagonal midpoints.
    // No point lies in the upper half of the parent triangle.
    if(f.x+f.y==1.)return .5*(ridgeNode(h,i+1,step)+ridgeNode(h,i+pitch,step));
    float2 v=ridgeNode(h,i,step);
    if(f.x>0.)return .5*(v+ridgeNode(h,i+1,step));
    if(f.y>0.)return .5*(v+ridgeNode(h,i+pitch,step));
    return v;
}
inline float morph(float2 delta,float spacing,uint layer,constant Params& p){
    return max(layer?0.:fract(p.loft.y),smoothstep(.64,.895,max(abs(delta.x),abs(delta.y))/(80.*spacing)));
}
inline uint groundIndex(int2 c,uint layer){
    return layer*planeSize+uint(81+c.y)*pitch+uint(81+c.x);
}
inline float2 surfaceNode(device const half2* h,int2 c,uint layer,float2 offset,float spacing,constant Params& p){
    float2 field=ridgeNode(h,groundIndex(c,layer),spacing);
    float blend=layer<4u?morph(offset+float2(c)*spacing,spacing,layer,p):0.;
    if(blend>0.){
        int2 even=c&int2(-2);
        float2 parent=facet(h,groundIndex(even/2,layer+1),float2(c-even)*.5,2.*spacing);
        field=mix(field,parent,blend);
    }
    return field;
}
inline float3 treeSite(device const half2* h,float2 at,constant Params& p){
    float2 centre=worldOrigin(p),d=at-centre;
    float width=max(abs(d.x),abs(d.y))/float(1u<<uint(p.loft.y));
    uint layer=width<120.?0u:width<240.?1u:width<480.?2u:width<960.?3u:4u;
    float step=pitchOf(layer,p);
    float2 offset=centre-p.world.xy;
    int2 c=int2(floor(d/step));
    float2 f=fract(d/step);
    bool upper=f.x+f.y>1.;
    float2 h0=surfaceNode(h,c+int2(upper?1:0),layer,offset,step,p);
    float2 h1=surfaceNode(h,c+int2(1,0),layer,offset,step,p);
    float2 h2=surfaceNode(h,c+int2(0,1),layer,offset,step,p);
    if(upper)f=1.-f.yx;
    return float3(h0+(h1-h0)*f.x+(h2-h0)*f.y,length(float2(h1.x,h2.x)-h0.xx)/step);
}
// Signed curvature is evaluated on the sampled mesh, once per vertex.
// Coarse and fine grids contribute continuously across each transition.
float concavity(device const half2* h,uint i,float step){
    float crossSum=float(h[i-1].x)+float(h[i+1].x)+float(h[i-pitch].x)+float(h[i+pitch].x);
    return clamp((crossSum-4.*float(h[i].x))*(.46/step),-.45,.89);
}
vertex GroundOut worldV(uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const half2* heights [[buffer(1)]],texture2d<half> types [[texture(12)]]){
    uint layer=id/planeSize;
    int2 cell=int2(id%pitch,(id/pitch)%pitch)-81;
    float spacing=pitchOf(layer,p);
    float2 at=worldOrigin(p)+float2(cell)*spacing;
    float2 delta=at-p.world.xy;
    float2 field=ridgeNode(heights,id,spacing);
    float2 norm=grade(heights,id,spacing);
    float hollow=concavity(heights,id,spacing);
    float blend=morph(delta,spacing,layer,p);
    if(layer<4 && blend>0.){
        int2 even=cell&int2(-2);
        uint parent=groundIndex(even/2,layer+1);
        float2 frac=float2(cell-even)*.5;
        field=mix(field,facet(heights,parent,frac,spacing*2.),blend);
        float2 coarse0=grade(heights,parent,spacing*2.);
        float2 coarse=coarse0;
        if(frac.x>0.)coarse+=.5*(grade(heights,parent+1,spacing*2.)-coarse0);
        if(frac.y>0.)coarse+=.5*(grade(heights,parent+pitch,spacing*2.)-coarse0);
        norm=mix(norm,coarse,blend);
        float h0=concavity(heights,parent,spacing*2.);
        float h1=concavity(heights,parent+1,spacing*2.);
        float h2=concavity(heights,parent+pitch,spacing*2.);
        hollow=mix(hollow,h0+dot(frac,float2(h1,h2)-h0),blend);
        // Only collapse alternate vertices on the actual stitch. The
        // interior keeps its plan coordinates throughout the transition.
        if(max(abs(cell.x),abs(cell.y))==80){
            at+=float2(even-cell)*spacing;field=ridgeNode(heights,parent,spacing*2.);hollow=h0;norm=coarse0;
        }
    }
    float2 loc=toEye(at-p.world.xy,p)*p.chart.z+p.focus;
    // Sink the distant base progressively. Avoid a bright triangular
    // bank where a solid distant hill meets the water below the sky.
    float cutoff=clamp(.84*p.climate.z+.09*p.overcast,0.,1.);
    float beyond=smoothstep(mix(535.,288.,cutoff),mix(1050.,502.,cutoff),length(loc)/p.chart.z*airThin(p));
    float height=field.x-beyond*beyond*16.*(1.-smoothstep(0.,49.,field.x));
    float3 point=float3(loc.x,height*p.chart.z-p.eye,loc.y);
    float2 axis=toEye(norm,p);
    float4 kind=float4(0.);
    if(field.y> -100. && field.y<35. && loc.y/p.chart.z<539.)
        kind=banksAt(at,p,types)*(1.-bankMask(waterfront(at-p.world.xy,p)));
    return trimLand({projectHull(point,p),point,at/247.,field.y,height,half3(axis.x,1.,axis.y),half(hollow),half4(kind)},p);
}
// 每块 10x10 格的地用得着什么：1 沙滩 2 农田 4 城区，8 有露出水面的。水下的整块不交，见 submitShore
kernel void shoreUse(constant Params& p [[buffer(0)]],device const half2* heights [[buffer(1)]],device uchar* use [[buffer(2)]],constant packed_int3* blocks [[buffer(3)]],
        constant int* towns [[buffer(4)]],texture2d<half> types [[texture(12)]],uint id [[thread_position_in_grid]]){
    const int3 b=int3(blocks[id]);const float spacing=pitchOf(uint(b.z),p),cutoff=clamp(.84*p.climate.z+.09*p.overcast,0.,1.),under=mix(-1.2,-3.4,smoothstep(.18,.6,p.rough));uint found=0u;bool dug=true;
    for(int y=-1;y<=11;y++)for(int x=-1;x<=11;x++){
        const int2 cell=b.xy+int2(x,y);const float2 f=float2(heights[groundIndex(cell,uint(b.z))]);
        // 海面盖得住的不交：平常水下 1.2 米就看不见，浪大时放到 3.4（trimLand 在 -2.6 截断）。远处的地会往下沉，照 worldV 的沉法算，按近八十米算着留余地
        const float2 at=worldOrigin(p)+float2(cell)*spacing,delta=at-p.world.xy;
        const float beyond=smoothstep(mix(535.,288.,cutoff),mix(1050.,502.,cutoff),length(toEye(delta,p)*p.chart.z+p.focus)/p.chart.z*airThin(p)-80.);
        if(f.x-beyond*beyond*16.*(1.-smoothstep(0.,49.,f.x))<under)continue;
        found|=8u;const float4 pit=canalAt(at,p);if(pit.z>0.)found|=16u;dug&=digCut(pit,f.x);if(b.z<3&&((x|y)&1))continue;
#ifdef PLAIN_SEA
        // 替身：有的手机编不动正经那份（骁龙 8 Gen 3 的几版驱动）。沙滩、农田不细算，露出水面的都当有，多画一点，不会少画；types 只为两份要的图一样
        found|=2u;if((f.x<11.&&f.y>-67.&&f.y<17.)||types.read(uint2(0)).x<-1.h)found|=1u;
#else
        if(f.x<11.&&f.y>-67.&&f.y<17.&&softShore(banksAt(at,p,types))>.012)found|=1u;
        if(croftSite(delta,f.x,f.y,p).amount>.002)found|=2u;
#endif
        if(p.numTowns&&developed(delta,p)>0.)found|=4u;
        for(uint i=0;i<p.numTowns;i++)if((towns[i]==105||towns[i]==113||towns[i]==106)&&distance(delta,p.district[i].xy)<300.)found|=4u;
    }
    if(dug&&found)found|=32u;use[id]=uchar(found);
}
