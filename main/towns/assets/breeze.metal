#include <metal_stdlib>
using namespace metal;

struct Weather {
    float4 wind;
    float4 sky;
    float4 angles[2];
    float4 unused[4];
};
constexpr sampler px(coord::pixel, filter::linear, address::clamp_to_edge);
constexpr sampler tiled(coord::normalized, filter::linear, address::repeat);
constexpr sampler birdSampler(coord::pixel, filter::linear, address::clamp_to_zero);
constant float c = 6.28318530718f/720.f;
// Scene-space occluders from the upper silhouettes in Town 012.
// The forest and the distant castle sit behind every flight path.
inline float column(float2 p,float cx,float halfWidth,float top,float base) {
    return saturate(.5f-max(abs(p.x-cx)-halfWidth,max(top-p.y,p.y-base)));
}
inline float cover(float2 p,float depth){
    if(depth>1.5f || p.y<159.f)return 0;
    float mask=0;
    if(p.x>100&&p.x<580){
        // Left belfry, with the narrow finial, tapered roof and the nave.
        mask=column(p,230.5,1.4,164.,229.);
        mask=max(mask,column(p,231.f,3.f,196.f,200.f));
        mask=max(mask,column(p,230.5,clamp((p.y-220.)*.705,0.,29.),221.,263.));
        mask=max(mask,column(p,230.,24.,260.,361.));
        mask=max(mask,column(p,167.,44.,317.,358.));
        mask=max(mask,column(p,419.,99.,305.+abs(p.x-432.)*.10,429.));
    }
    if(depth<.5 && p.x>560&&p.x<925){
        // Only the most distant birds can pass behind the white hill church.
        mask=max(mask,column(p,818.5,1.1,178.,195.));
        mask=max(mask,column(p,818.5,clamp((p.y-186.)*.53,0.,19.),189.,227.));
        mask=max(mask,column(p,817.,17.,225.,251.));
        mask=max(mask,column(p,817.,26.,250.,279.));
        mask=max(mask,column(p,818.,48.,272.+abs(p.x-818.)*.32,337.));
    }
    return mask;
}
inline float4 flight(texture2d<float> gull,float2 pixel,float4 pos,float4 pose) {
    if(abs(pos.z)<1.f || abs(pixel.x-pos.x)>60.f || abs(pixel.y-pos.y)>74.f)return 0;
    float2 d=pixel-pos.xy;
    d.x*=sign(pos.z);
    float2 r=float2(d.x*cos(pose.x)+d.y*sin(pose.x),-d.x*sin(pose.x)+d.y*cos(pose.x));
    r=r*(161.f/abs(pos.z))+float2(128,192);
    if(any(r<1.f)||r.x>=255.f||r.y>=383.f)return 0;
    uint index=uint(floor(pos.w+.5f))%64;
    float2 address=r+float2(256*(index%8),384*(index/8));
    float h=.23f*161.f/abs(pos.z);
    float4 rgba=.25f*(gull.sample(birdSampler,address+float2(h,h))+
                       gull.sample(birdSampler,address+float2(h,-h))+
                       gull.sample(birdSampler,address+float2(-h,h))+
                       gull.sample(birdSampler,address+float2(-h,-h)));
    if(rgba.a<.001f)return 0;
    float l=dot(rgba.xyz,float3(.28f,.58f,.14f));
    rgba.xyz=mix(float3(l),rgba.xyz,.76f);
    rgba.xyz=mix(rgba.xyz,float3(.716,.797,.839)*rgba.a,pose.y*.7f);
    return rgba*pose.w*(1.f-cover(pixel,pose.z));
}
kernel void lisbon(texture2d<float,access::sample> game [[texture(0)]],
                   texture2d<float,access::write> out [[texture(1)]],
                   texture2d<float> layers [[texture(2)]],texture2d<float> air [[texture(3)]],
                   texture2d<float> dimmer [[texture(4)]],texture2d<float> gull [[texture(5)]],
                   constant Weather& q [[buffer(0)]],constant float4* flock [[buffer(1)]],uint2 gid [[thread_position_in_grid]]) {
    if(gid.x>=1920 || gid.y>=1080)return;
    float2 p=float2(gid)+.5f;
    float4 m=layers.read(gid);
    float3 col=game.read(gid).rgb;
    float t=q.wind.x*c;
    if(m.g>.004 || m.b>.004){
        // The same travelling impulse reaches distant leaves first. Rails and stone stay fixed.
        float farAir=mix(q.wind.y,q.wind.z,saturate((p.x-380.f)/650.f));
        float gust=max(m.g*farAir,m.b*q.wind.w);
        float strength=m.g*(.56+2.84*farAir)+m.b*(1.02+6.1*q.wind.w);
        float phase=p.x*.017-p.y*.024;
        float sway=.45*sin(194*t-phase)+.29*sin(312*t-p.x*.031+p.y*.012)+.14*sin(559*t-p.x*.061-p.y*.073);
        float2 delta=float2(strength*(sway+.42*gust),strength*(.17*sin(337*t-phase*2)+.09*sin(561*t+p.x*.083)));
        col=game.sample(px,p-delta).rgb;
        // Small broken highlights on leaf groups, never independent pixel noise.
        col+=gust*float3(.021,.023,.012)*sin(352*t+p.x*.103-p.y*.17);
    }
    if(m.r>.0001){
        float2 tc=float2((p.x-q.sky.x)/2560.f,p.y/448.f);
        float3 cloud=air.sample(tiled,tc).rgb;
        col=mix(col,cloud,m.r);
    }
    if(m.r<.999){
        // Slow penumbra passes over roofs, people and cobbles in one continuous field.
        float2 uv=float2(p.x/2460.f-p.y/9800.f,p.y/1670.f+p.x/6720.f);
        float a=dimmer.sample(tiled,uv-float2(q.sky.y,-.031*sin(t*7))).r;
        float b=dimmer.sample(tiled,uv*float2(.72,.69)-float2(q.sky.z,.27)).r;
        float v=.72*a+.28*b;
        float occult=smoothstep(.18f,.88f,v);
        float3 cast=(float3(.022,.018,.011)-occult*float3(.111,.092,.059))*m.a;
        col*=1+cast*(1-m.r);
    }
    // After distant scenery, before the game draws brackets, controls and labels.
    if(p.y<428.f)for(uint i=0;i<6;i+=2){
        float4 bird=flight(gull,p,flock[i],flock[i+1]);
        col=col*(1.f-bird.a)+bird.rgb;
    }
    out.write(float4(saturate(col),1),gid);
}
inline float4 onTop(float4 a,float4 b){return a+b*(1-a.w);}
inline float4 dial(float3 color,float opacity){return float4(color*opacity,opacity);}
inline float4 stamp(texture2d<float> sheet,float2 uv,int idx){
    if(any(uv<0.f)||any(uv>=180.f))return float4(0);
    return sheet.sample(px,clamp(uv,.5f,179.5f)+float2(0,180*idx));      // 收半个点，不带进图集里上下两块牌子的边
}
// 招牌的描边、光晕、影子只跟牌子自己的形状有关：进城时按两倍大小算好一次，四周多留 8 个像素（牌子晃出图外时边上还有光），每帧只取一下（passage/transition.metal 的 hung）
// 第一张：影子、平时的描边；第二张（选中时）：光晕、金边、亮边、最里一圈
kernel void signGlow(texture2d<float> paint [[texture(0)]],texture2d_array<float,access::write> out [[texture(1)]],uint2 g [[thread_position_in_grid]]){
    const int n=g.y/392;const float2 uv=(float2(g.x,g.y%392)+.5f)*.5f-8;
    float thin=0,crown=0,seam=0,bounce=0,halo=0,inner=0;
    for(int j=0;j<12;j++){
        const float2 v=float2(cos(j*.52359878f),sin(j*.52359878f));
        thin=max(thin,stamp(paint,uv+v*.65f,n).a);inner=max(inner,stamp(paint,uv+v*1.65f,n).a);
    }
    for(int j=0;j<20;j++){
        const float2 ray=float2(cos(j*.314159265f),sin(j*.314159265f));
        crown=max(crown,stamp(paint,uv+ray*3.05f,n).a);seam=max(seam,stamp(paint,uv+ray*4.65f,n).a);
        bounce+=stamp(paint,uv+ray*6.25f,n).a+stamp(paint,uv+ray*9.0f,n).a;halo+=stamp(paint,uv+ray*12.75f,n).a;
    }
    out.write(float4(stamp(paint,uv+float2(2,-3),n).w,thin,0,0),g,0);
    out.write(float4(saturate(bounce*.047f+halo*.03f),seam,crown,inner),g,1);
}
// 街上底下那行字：选中底条时才有，改成深底浅字
kernel void port_ui(texture2d<float> src [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],uint2 g [[thread_position_in_grid]]){
    if(g.x>=src.get_width()||g.y>=src.get_height())return;
    float4 raw=src.read(g),v=raw;
    if(raw.a>.06f&&src.read(uint2(4,3)).a>.05f)
        v=dial(mix(float3(.155,.085,.050),float3(1,.951,.78),smoothstep(.15f,.9f,1.f-raw.r/max(.01f,raw.w))),1.);
    out.write(v,g);
}
// Lisbon #011, pixel centres in the original 1920 x 1080 composition.
// The clock is a fraction of 720 seconds. All wave phase counts are integral.
inline float tideBell(float x){return exp2(-x*x);}
inline float tideHash(float2 u){
    float3 p=fract(float3(u.xyx)*float3(0.1031,0.11369,0.13787));
    p+=dot(p,p.yzx+19.19f);return fract((p.x+p.y)*p.z);
}
inline float tideS(float cycles){return sin(6.2831853f*fract(cycles));}
inline float4 tideWeighted(texture2d<float> sheet,uint2 p){
    float4 z=sheet.read(p);return float4(z.rgb*z.a,z.a);
}
inline float4 tideSample(texture2d<float> sheet,float2 texel,float pitch){
    if((texel.y<520.f && texel.y>509.f)||texel.y<2.f||texel.y>1009.f)return float4(0);
    // Strip bleed under transparent PNG pixels BEFORE interpolation.
    // Subpixel quadrature keeps the rigging stable during slow translation.
    float4 acc=0;
    for(int i=0;i<6;i++) for(int j=0;j<6;j++){
        float2 q=texel+(float2(i,j)-2.5f)*(pitch/6.f)-.5f;
        uint2 a=uint2(clamp(floor(q),float2(0),float2(1534,1022)));
        float2 f=fract(q);
        acc+=mix(mix(tideWeighted(sheet,a),tideWeighted(sheet,a+uint2(1,0)),f.x),
                 mix(tideWeighted(sheet,a+uint2(0,1)),tideWeighted(sheet,a+1u),f.x),f.y);
    }
    return acc*(1.f/36.f);
}
inline float tideGlints(float2 p,float t,float seed){
    float2 cell=floor(p),uv=fract(p);
    float h=tideHash(cell+seed),k=tideHash(cell.yx+seed+81.f);
    float clock=t*(154.f+floor(181.f*k))+h;
    float wave=tideS(clock);
    float2 st=uv-(float2(.32,.33)+float2(.36,.34)*float2(h,k));
    st.x+=.060f*tideS(clock+.25f);st.y+=.035f*wave;
    float fade=smoothstep(.53f,.995f,wave);
    float ridge=tideBell(st.y*10.f+st.x*(k-.5f)*1.85f)*tideBell(st.x*(6.4f+5.f*h));
    return ridge*fade*(.36f+.64f*k);
}
// Geometry of the moored stern, the low breakwater, the pier and the near inlet.
inline float tideStern(float y){
    float x=mix(1214.5f,1219.8f,saturate((y-630.f)/54.f));
    x+=34.f*saturate((y-684.f)/21.f)+19.f*saturate((y-705.f)/22.f);
    return x-7.f*saturate((y-727.f)/16.f);
}
inline float tideOffshore(float2 p,float3 paper){
    // Back shore. Small trees in front of the far channel are kept in silhouette.
    float on= smoothstep(1053.f,1054.5f,p.x);
    if(p.x<1161.f){
        float crown=44.f*tideBell((p.x-1080.f)/20.5f)+10.f*tideBell((p.x-1107.f)/10.f)
                   +11.f*tideBell((p.x-1134.f)/9.f)+13.f*tideBell((p.x-1051.f)/11.f);
        float building=1.f-smoothstep(630.f-crown-1.8f,630.f-crown,p.y);
        if(p.y>583.f)building*=smoothstep(.54f,.67f,paper.b);
        on*=mix(building,1.f,smoothstep(1159.2f,1160.8f,p.x));
    }
    // Retain all the dark rigging, mast and foresail of the ship in front.
    if(p.x>1210.f){
        if(p.y>=630.f&&p.x<tideStern(p.y))return on;
        on*=smoothstep(.49f,.68f,paper.b);
        if(p.x<1440.f&&p.y>630.f)on*=1.f-smoothstep(tideStern(p.y)-1.f,tideStern(p.y),p.x);
        if(p.x>=1440.f&&p.x<1509.f)on*=1.f-smoothstep(660.f,664.f,p.y);
        if(p.x>=1625.f)on*=1.f-smoothstep(649.f+.04f*(p.x-1625.f),652.f+.04f*(p.x-1625.f),p.y);
    }
    return on;
}
inline float tideHarbour(float2 p,float3 paper){
    float x=p.x,y=p.y;
    if(y<600.f || x<802.f)return 0.f;
    if(y>=874.f) {
        float left=1199.f+.697f*(y-875.f);
        float right=1731.f+.333f*(y-901.f)-.79f*max(0.f,y-998.f);
        float sill=876.7f-.0065f*(x-1200.f)+34.f*smoothstep(1493.f,1501.f,x);
        return smoothstep(left+1.f,left+4.f,x)*(1.f-smoothstep(right-7.f,right-2.f,x))*
               smoothstep(sill,sill+3.f,y)*smoothstep(.060f,.13f,paper.b-paper.r);
    }
    if(y>762.f)return 0.f;
    float start=mix(648.f,602.f,smoothstep(1159.4f,1163.f,x));
    if(y<630.f && x>=1080.f && x<1163.f) return smoothstep(601.f,604.f,y)*tideOffshore(p,paper)*smoothstep(.02f,.075f,paper.b-paper.r);
    float quay=1043.f+.706f*(y-668.f);
    float end=mix(667.f,761.f,smoothstep(quay,quay+3.f,x));
    float wall=smoothstep(start,start+2.f,y)*(1.f-smoothstep(end-1.f,end,y));
    if(y>732.f && x<1130.f)wall*=smoothstep(1127.f,1130.f,x);
    if(x>1210.f)wall*=tideOffshore(p,paper);
    return wall*smoothstep(.02f,.081f,paper.b-paper.r);
}
inline float3 quaySea(float2 p,float3 col,float secs,texture2d<float> craft){
    if(p.x<800.f||p.y<542.f||(p.y>764.f&&p.y<873.f)||(p.y>=873.f&&p.x<1194.f))return col;
    float t=fract(secs*(1.f/720.f));
    float3 original=col;
    float water=tideHarbour(p,col);
    bool nearPool=p.y>870.f;
    float depth=nearPool?1.7f:mix(.77f,1.24f,saturate((p.y-600.f)/162.f));
    float2 v=float2(p.x-1110.f,p.y-633.f)/depth;
    v.y+=.57f*tideS(v.x*.023f+v.y*.019f+44.f*t)+.36f*tideS(v.x*.011f-v.y*.073f-61.f*t);
    float longWave=tideS(v.x*.015f+v.y*.062f-127.f*t);
    float shortWave=tideS(v.x*.034f-v.y*.121f+183.f*t+.12f*longWave);
    float facets=tideS(v.y*.229f+v.x*.012f-295.f*t+.135f*shortWave);
    if(water>.001f){
        float pen=longWave*.22f+shortWave*.35f+facets*.43f;
        float wind=tideS(.006f*p.x+.013f*p.y-30.f*t);
        float bask=nearPool?.50f:(.41f+.59f*tideBell((p.x-1139.f-14.f*longWave)/86.f));
        float ribbon=tideGlints(float2(v.x/17.f,v.y/5.5f),t,17.f);
        float dust=tideGlints(float2(v.x/8.4f,v.y/3.8f),t,73.f);
        float light=(ribbon*.55f+dust*.39f+smoothstep(.6f,.95f,pen)*.115f)*bask;
        float3 wash=float3(.96f,.98f,.98f);
        float3 blue=float3(.12f,.34f,.48f);
        float3 sea=mix(col,blue,(.033f+.062f*max(0.f,-pen))*(.88f+.12f*wind));
        sea+=float3(.055f,.06f,.057f)*pen+float3(.012f,.016f,.018f)*wind;
        sea+=light*wash;
        // Dark reflections break up in narrow lateral wavelets along the quay.
        float height=nearPool?p.y-877.f:p.y-647.f;
        float shadow=tideBell((height+2.6f*shortWave)/(nearPool?25.f:14.f))*(nearPool?1.f:1.f-smoothstep(1148.f,1166.f,p.x));
        sea=mix(sea,blue,.23f*shadow*(.8f+.38f*facets));
        col=mix(col,saturate(sea),water);
    }
    if(nearPool || p.x<1047.f || p.y>714.f)return col;
    float visible=tideOffshore(p,original);
    if (visible<.001f && water<.001f)return col;
    // Each pass crosses the full canvas before wrapping. The far pair rides a
    // separate line behind the white sails, and shares the same low swell.
    for(int lane=0;lane<4;lane++){
        bool farBoat=lane>=2, west=(lane%2)==0;
        float offset=lane==0?2.f:lane==1?32.f:lane==2?63.f:95.f;
        float dir=west?-1.f:1.f;
        float drift=tideS(t*2.f+float(lane)*.233f);
        float start=west? (.80f):(.20f);
        float phase=fract(t*6.f-offset/120.f+start+.012f*drift);
        float x=1184.f+(phase-start)*dir*1050.f;
        // Two planes of depth, their waterlines sloping very gently with distance.
        float y=(farBoat?617.5f:639.4f)+(west?1.4f:-1.8f)+drift*1.2f;
        y+=.008f*(x-1184.f)*dir;
        float scale=(farBoat?.062f:.092f)*(1.f+.022f*drift);
        float u=p.x-x;
        if(abs(u)>95.f||p.y>y+58.f||p.y<y-54.f)continue;
        float sway=tideS(237.f*t+float(lane)*.15f+x*.0061f);
        y+=.54f*sway+.22f*tideS(341.f*t+x*.013f);
        float roll=.026f*tideS(194.f*t+.33f*float(lane))+.009f*sway;
        float2 q=p-float2(x,y);
        float along=q.x*dir;
        float2 anchor=west?float2(764,496):float2(768,993);
        float aft=scale*(west?278.f:300.f);
        float beyond=smoothstep(1158.5f,1162.5f,p.x);
        if(p.y<630.f)beyond=1.f;
        if(water>.001f && beyond>.001f && q.y>-3.f){
            float d=max(0.f,q.y),behind=-along-aft;
            float wave=.46f*facets+.54f*shortWave;
            float foam=tideBell((d-.115f*behind-.62f*wave)/.87f)*saturate(1.f-behind/62.f)*smoothstep(-4.f,6.f,behind);
            foam+=tideBell((abs(along)-aft)/6.f)*tideBell(q.y/1.24f);
            float chine=aft-along;
            foam+=.68f*tideBell((q.y-.052f*chine-.4f*wave)/.85f)*smoothstep(-2.f,2.f,chine)*(1.f-smoothstep(10.f,68.f,chine));
            float slip=tideBell(q.y/1.7f)*tideBell(q.x/(aft*.94f));
            col=mix(col,float3(.18f,.34f,.42f),water*beyond*.58f*slip);
            if(q.y>0.f&&d<48.f&&abs(u)<aft+9.f){
                float2 mirror=float2(q.x+wave*(2.f+.13f*d),-d*1.19f+1.75f*wave);
                mirror+=roll*float2(mirror.y,-mirror.x);
                float2 tuv=anchor+mirror/scale;
                float4 ref=tuv.y<(west?4.f:528.f)?float4(0):tideSample(craft,tuv,1.f/scale);
                float glow=beyond*water*.55f*(1.f+.41f*facets)*(1.f-smoothstep(4.f,39.f,d));
                col+=glow*(ref.rgb-col*ref.a);
            }
            col+=beyond*water*float3(.245f,.233f,.205f)*foam*(.72f+.28f*wave);
        }
        if(visible>.001f&&abs(u)<scale*375.f&&q.y<2.f&&q.y>-scale*523.f){
            float2 local=q+roll*float2(q.y,-q.x);
            float2 uv=anchor+local/scale;
            if(uv.y<(west?3.f:528.f))continue;
            float4 art=tideSample(craft,uv,1.f/scale);
            float3 dye=mix(art.rgb,float3(.62f,.74f,.79f)*art.a,farBoat?.345f:.19f);
            float coverage=visible*(1.f-smoothstep(-.5f,1.1f,q.y+.27f*shortWave));
            col+=coverage*(dye-col*art.a);
        }
    }
    return saturate(col);
}
// Registered texture in material space. Moving warp and weft share the same
// coordinates as the dyes, mending stitches, the crown and the five quinas.
inline float3 pierBanner(float3 base,float2 at,float2 origin,float sc,float post,float time,float air,float tone,texture2d<float> flag){
    float2 d=(at-origin)/sc;
    if(d.x< -6.f||d.x>118.f||d.y< -13.f||d.y>post+3.f)return base;
    float x=d.x,y=d.y;
    float a=time*(6.2831853f/720.f)+tone;
    float pole=saturate(2.25f-abs(x))*smoothstep(-8.f,-6.f,y)*(1.f-smoothstep(post-2.f,post+1.f,y));
    float3 timber=mix(float3(.215,.173,.139),float3(.789,.669,.451),saturate(.5f+.48f*x));
    float cap=saturate(4.4f-length(d+float2(0,8)));
    float3 col=mix(base,timber,pole*.96f);
    col=mix(col,mix(float3(.28,.225,.142),float3(.928,.806,.55),saturate(.51+.15*x-.09*(y+8))),cap);
    if(x<0||y>109.f)return col;
    float pull=.56f+.35f*air+.07f*sin(a*206);
    float hem=y/58.f;
    float u=x/(85.f*pull);
    // Two layers of travelling folds, pulled taut at the head and slack at the foot.
    float wave=6.2f*u-377.f*a;
    float phase=wave+.36f*sin(137.f*a+u*2.1)+.76f*hem;
    float flutter=sin(phase)+.36f*sin(1.89f*6.2f*u-713.f*a+.43f*sin(a*811))+.12f*cos(3.f*phase+100.f*a);
    float lift=(1-pull)*37.f*u+u*(6.3f*flutter+3.8f*sin(221*a+u*.5));
    lift+=3.4f*sin(min(1.f,u)*3.141593f)+.72f*sin(12.5f*u-377.f*a)*u;
    float v=(y-lift)/(57.f*(1.f-.115f*u+.023f*sin(phase)*u));
    float extent=1.f-.048f*v+.026f*sin(5.4f*v+phase)+.009f*sin(10.5f*v+691.f*a);
    float du=(extent-u)*64.f, dv=(1.f-v)*57.f;
    float edge=min(min(v*57.f,dv),min(u*64.f,du));
    float mask=saturate(edge*sc+.52f);
    if(mask<.001f)return col;
    float texU=clamp(u/extent,0.f,1.f);
    float2 uv=float2(texU+.012f*sin(phase+.38f)*sin(3.14159f*texU),v);
    float2 center=uv*float2(360,270);
    float2 rad=float2(.91f/pull,.93f)/sc;
    float3 dye=0;
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
        dye+=flag.sample(px,center+float2(i,j)*rad*1.5f).rgb/9.f;
    float w=2.35f*phase+1.18f*v-1.1f*sin(2.5f*v+u*4.f);
    float crease=sin(2.6f*v+phase*1.27f+u*2.6f);
    float fold=.089f*cos(phase+.3f)+.044f*sin(w)+.022f*cos(3.f*w+.9f);
    float occlusion=.065f*pow(max(0.f,crease),6.f)+.13f*exp(-14.f*u);
    float mottled=sin(64.f*uv.x+5.f*sin(uv.y*7.f)+36.f*uv.y);
    float irradiance=.951f+fold-occlusion-.028f*v+.017f*mottled;
    float3 fabric=dye*irradiance+float3(.008,.017,.037)*saturate(1.f-irradiance)*4.f;
    float turned=1.f-smoothstep(.15f,1.5f,edge);
    fabric=mix(fabric,float3(.363,.254,.159),turned*.53f);
    fabric=mix(fabric,float3(.73,.79,.824),.047f+.21f*tone);
    return mix(col,fabric,mask);
}
constant float balance=0.87f;
// Matte off-white canvas. Folds attenuate direct light, not the blue ambient fill.
// All markings and the weave are evaluated on the actual moving cloth surface.
inline float3 flDye(float4 geom,texture2d<float> weave,float cloud){
    float2 uv=geom.xy;
    float2 xy=uv*float2(360.f,270.f);
    float3 pigment=weave.sample(px,xy).rgb;
    float nl=geom.z;
    float visible=geom.w;
    float edge=min(min(uv.x,1-uv.x)*85.f,min(uv.y,1-uv.y)*57.f);
    float edgeWeight=1.f-smoothstep(.25f,1.36f,edge);
    float selvedge=1.f-smoothstep(1.1f,1.9f,edge);
    float band=1.f-smoothstep(.034,.051,uv.x);
    float layer=max(band,selvedge*.72f);
    float cloth=smoothstep(.55,.79,min(pigment.r,pigment.g));
    float diffuse=smoothstep(-.10f,.91f,nl);
    float through=smoothstep(.015f,.96f,-nl);
    
    float direct=diffuse+through;
    float beam=visible*(1-.27*cloud)*(1-.55f*layer);
    float occ=(1.f-visible)*.13f+.145f*exp(-uv.x*15.f);
    // In an open port the cool side sees the sky and water. Thick dye and
    // double-turned hems pass less of the warm light from the other side.
    float3 fill=float3(.605,.701,.79)-float3(.085,.065,.03)*cloud;
    float3 sun=float3(.52,.466,.36)*diffuse;
    float3 warm=float3(.536,.435,.273)*through*(.60f+.40f*cloth);
    // The canvas is a receiver in the same light as the quay wall. Keep the
    // grazing folds, compress the direct term where the chalky field is bright.
    float body=smoothstep(.50f,.73f,min(pigment.r,min(pigment.g,pigment.b)));
    float3 tint=fill+(sun+warm)*beam*(1.f-.17f*body*balance)-occ;
    float3 outc=pigment*tint;
    float fleck=tideHash(floor(uv*float2(124,89)))-.5f;
    float grain=.038f*fleck+.014f*sin(146*uv.y+.73f*sin(21*uv.x))+.013f*sin(173*uv.x+.9f*cos(45*uv.y));
    // Sun-faded fly, salt picked up by the foot, seams a yarn or two darker.
    float patch=tideHash(floor(uv*float2(28,17)))-.5f;
    float wash=smoothstep(.76,1.,uv.x)*(.4f+.27f*sin(33*uv.y)+.25f*patch);
    outc=mix(outc,float3(.814,.762,.664),wash*.27f);
    float stitch=1.f-smoothstep(.19f,.53f,abs(edge-1.8f));
    float yarn=sin(122*uv.x+84*uv.y);
    grain-=stitch*(.042f+.048f*yarn);
    grain+=.023f*patch;
    outc+=float3(.041,.016,-.02)*smoothstep(.78f,1.f,uv.y)*cloth;
    // Broken-in diagonals on the bias, shorter at the corner lacings.
    float puck=exp(-7.f*uv.x)*sin(22.f*uv.y-12.f*uv.x);
    float wear=.010f*sin(38*uv.y+sin(17*uv.x))+.018f*sin(57*uv.x-29*uv.y);
    outc+=grain+wear*cloth+.045f*puck+.019f;
    outc=mix(outc,float3(.38,.283,.18),edgeWeight*(.41f+.14f*(1.f-direct)));
    outc=mix(outc,float3(.686,.739,.767),.043f);
    // Soft highlight roll-off before clipping; keep paper grain and fold shadow
    // instead of applying a flat grey screen over both the arms and the fabric.
    float3 weights=float3(.2126f,.7152f,.0722f);
    float y=dot(outc,weights);
    float3 chroma=outc-y;
    float hot=max(0.f,y-.806f);
    float rolled=y-.45f*hot*hot/(hot+.070f);
    float ink=1.f-body;
    float redPaint=smoothstep(.09f,.38f,pigment.r-pigment.g);
    float bluePaint=smoothstep(.025f,.18f,pigment.b-pigment.r);
    float cropSun=balance*(.22f*body+(.30f+.12f*redPaint+.055f*bluePaint)*ink);
    float3 reflected=float3(.675,.736,.75)-cloud*float3(.047,.038,.022);
    float3 graded=rolled+chroma*(1.f-cropSun);
    graded+=body*float3(-.004f,.000f,.010f)*balance;
    // The deeply dyed areas have the most to gain from blue-grey skylight.
    outc=mix(graded,reflected,balance*(.064f+.086f*ink+.032f*(1.f-visible)));
    return clamp(outc,float3(.03f),float3(.994,.973,.913));
}
inline float3 flMast(float3 back,float2 p){
    float x=p.x,y=p.y;
    float taper=1.56+.58*saturate(y/164.);
    float mask=saturate(taper+.55f-abs(x)) * smoothstep(-8.f,-6.f,y)*(1.f-smoothstep(162.f,164.f,y));
    float grain=.044f*sin(y*.65+x*4)+.032f*sin(x*1.9-y*.08);
    float3 wood=mix(float3(.204,.156,.122),float3(.648,.508,.349),saturate(.53+x*.39))+grain;
    float3 rgb=mix(back,wood,mask);
    float rope=x+3.55+1.28f*sin(.0193*y);
    rgb=mix(rgb,float3(.292,.246,.18),.74f*saturate(1.07f-abs(rope))*smoothstep(-8.f,1.f,y)*(1.f-smoothstep(155.f,163.f,y)));
    float r=length(p+float2(0,8.2f));
    float3 brass=mix(float3(.24,.145,.077),float3(.838,.691,.407),saturate(.42+x*.13-(y+8)*.102));
    rgb=mix(rgb,brass,saturate(4.33-r));
    for(int k=0;k<4;k++){
        float o=k==3?-3.8f:(k==2?54.9f:(k==1?27.7f:1.1f));
        float2 b=abs(float2(x-.53f,y-o+x*.137f));
        float a=saturate(4.45f-b.x)*saturate(1.82f-b.y);
        rgb=mix(rgb,mix(float3(.32,.218,.13),float3(.8,.691,.49),saturate(.4-(y-o)*.5)),a);
    }
    float l=dot(rgb,float3(.2126f,.7152f,.0722f));
    float3 changed=rgb-back;
    float inkMask=smoothstep(.03f,.21f,length(changed));
    return mix(rgb,mix(mix(rgb,float3(l),.22f),float3(.659,.706,.728),.109f),inkMask*balance);
}
// 旗面：布料是处理器隔四格解一次的（flag/loom.h），两格之间在这里插；影子、布面都由显卡铺三角。a、b：前后两格的布点，55×37；k：走到两格之间的几成
constant float3 flagSun=float3(0.76316724,-0.49236596,-0.41851107);
struct FlagSpot{float4 at [[position]];float4 s;};
inline float3 flagAt(int x,int y,constant float3* a,constant float3* b,float k){const int i=clamp(y,0,36)*55+clamp(x,0,54);return mix(a[i],b[i],k);}
inline float3 flagLit(float3 p){const float3 r=p-float3(36,35,10),bx=normalize(cross(float3(0,1,0),flagSun)),by=cross(flagSun,bx);return float3(114+1.5*dot(r,bx),114+1.5*dot(r,by),dot(r,flagSun));}      // 从太阳那边看过去的位置，228 见方；z 越大离太阳越近
vertex float4 flagSunV(uint i [[vertex_id]],constant float3* a [[buffer(0)]],constant float3* b [[buffer(1)]],constant float& k [[buffer(2)]]){
    const float3 s=flagLit(flagAt(i%55,i/55,a,b,k));return float4(s.x/114-1,1-s.y/114,(s.z+200)/400,1);
}
vertex FlagSpot flagV(uint i [[vertex_id]],constant float3* a [[buffer(0)]],constant float3* b [[buffer(1)]],constant float& k [[buffer(2)]],depth2d<float> shade [[texture(0)]]){
    const int x=i%55,y=i/55;const float3 p=flagAt(x,y,a,b,k),s=flagLit(p),n=normalize(cross(flagAt(x+1,y,a,b,k)-flagAt(x-1,y,a,b,k),flagAt(x,y+1,a,b,k)-flagAt(x,y-1,a,b,k)));
    float light=dot(n,flagSun),seen=0;if(n.z<0)light=-light;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){const int2 q=int2(s.xy)+int2(dx,dy);if(any(q<0)||any(q>=228)){seen+=1;continue;}seen+=1-smoothstep(0.f,1.f,(shade.read(uint2(q))*400-200-s.z-1.25f)/3.f);}
    const float2 at=(p.xy+float2(6,14))*3;return {float4(at.x/162-1,1-at.y/180,(p.z+200)/400,1),float4(x/54.f,y/36.f,light,.10f+.90f*seen/9)};      // 第四个数留给剪影：0 是旗子外头
}
fragment float4 flagF(FlagSpot s [[stage_in]]){return s.s;}
inline float3 flBanner(float3 base,float2 at,texture2d<float> weave,texture2d<float> mesh,float cloud){
    float2 p=at-float2(648,381);
    if(p.x< -7||p.x>101||p.y< -14||p.y>165)return base;
    float3 under=flMast(base,p);
    int2 atIndex=int2(floor(p)+float2(6,14))*3;
    if(atIndex.y>=360||atIndex.x<0)return under;
    float3 result=0;
    for(int j=0;j<3;j++)for(int i=0;i<3;i++){
        float4 geom=mesh.read(uint2(atIndex+int2(i,j)));
        float3 c=under;
        if(geom.w>.001f){
            c=flDye(geom,weave,cloud);
            float2 mat=geom.xy;
            if(mat.x>.978f){
                float tip=tideHash(float2(floor(mat.y*94.f),1.));
                float wear=(.001f+.013f*tip*tip)*smoothstep(.978f,1.f,mat.x);
                c=mix(under,c,smoothstep(-.001f,.006f,(1.f-mat.x)-wear));
            }
            float r=length(float2((mat.x-.033f)*85,(min(mat.y,1.f-mat.y)-.044f)*57));
            c=mix(c,float3(.357,.291,.198),saturate(1.45f-r));
        }
        result+=c/9.f;
    }
    return result;
}
kernel void quay(texture2d<float> game [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],
        texture2d<float> layers [[texture(2)]],texture2d<float> oldSky [[texture(3)]],
        texture2d<float> dimmer [[texture(4)]],texture2d<float> gull [[texture(5)]],
        texture2d<float> sky [[texture(6)]],texture2d<float> craft [[texture(7)]],texture2d<float> ground [[texture(8)]],texture2d<float> flag [[texture(9)]],texture2d<float> flagMesh [[texture(10)]],
        constant Weather& q [[buffer(0)]],constant float4* flock [[buffer(1)]],uint2 gid [[thread_position_in_grid]]){
    float2 p=float2(gid)+.5;
    float3 col=game.read(gid).rgb;
    float s=q.wind.x,t=s*c;
    float skyMask=0.f;
    if(p.y<606 && p.x<1256){
        skyMask=sky.read(gid).a;
        if(skyMask>.001f){
            float flow=3072.f*(s/720.f)+8.f*sin(t*13.f)+3.6f*sin(t*19.f);
            float2 uv=float2((p.x-flow)/3072.f,p.y/620.f);
            float2 curl=float2(3.7*sin(11*t+p.y*.017)+2.1*cos(29*t+p.x*.013),
                               3.5*sin(17*t+p.x*.009)+1.2*cos(7*t+p.y*.023));
            float2 tc=uv+curl/float2(3072,620)*smoothstep(0.f,65.f,p.y);
            float3 clouds=sky.sample(tiled,tc).rgb;
            float3 mist=sky.sample(tiled,float2((p.x-2*flow+220)/3072.f,(p.y*.79+57.f)/620.f)).rgb;
            clouds=mix(clouds,mist,.095f+smoothstep(410.f,614.f,p.y)*.14f);
            col=mix(col,clouds,skyMask);
        }
    }
    if(p.x>780 && p.y>438){
        float3 plate=ground.read(gid).rgb;
        // Draw on bare water and keep the previously composited dockworkers opaque.
        float3 sea=quaySea(p,col,s,craft);
        float occupied=p.y>624.f?smoothstep(.008f,.055f,length(game.read(gid).rgb-plate)):0.f;
        col=mix(sea,col,occupied);
    }
    if(p.x<1216 && p.y>313){
        if(p.x>=641.f&&p.x<750.f&&p.y>=367.f&&p.y<547.f){
            float2 plane=float2((p.x-320.f)/1980.f,p.y/1110.f);
            float u=dimmer.sample(tiled,plane+float2(-s/90.f,s/360.f)).r;
            float v=dimmer.sample(tiled,plane*1.8f+float2(-s/48.f,-s/240.f)).r;
            col=flBanner(col,p,flag,flagMesh,smoothstep(.21,.81,.74*u+.26*v));
        }
        col=pierBanner(col,p,float2(1031,491),.465,75,s,q.wind.z,.77,flag);
    }
    // A slowly moving cloud shadow sweeps down the landing, crossing both clothing and limestone.
    if(skyMask<.999f){
        float2 uv=float2((p.x-320.f)/1980.f,p.y/1110.f);
        float soft=dimmer.sample(tiled,uv+float2(-s/90.f,s/360.f)).r;
        float edge=dimmer.sample(tiled,uv*1.8f+float2(-s/48.f,-s/240.f)).r;
        float shade=smoothstep(.208f,.809f,soft*.74f+edge*.26f);
        float shade2=sin(t*31.f+p.y*.005f-p.x*.0036f);
        float w=(1.f-skyMask)*(.59f+.41f*smoothstep(395.f,759.f,p.y));
        col*=1.f+w*(float3(.035,.031,.015)-shade*float3(.125,.098,.054)+shade2*.014f);
    }
    // Every gull with a discernible body is on the harbour side of the warehouses.
    // Distinct elevations and perspective keep the crossing pair separate during a bank.
    if(p.y<545.f)for(uint i=0;i<6;i+=2){
        float4 pos=flock[i],pose=flock[i+1];
        if(abs(pos.z)<1.f)continue;
        float z=pose.z;
        float progress=clamp(pos.x/1220.f,0.f,1.f);
        float across=sin(3.141593f*progress);
        float heading=sign(pos.z);
        float crosswind=cos((pos.x-560.f)*.0051f+.72f*z);
        float offset=z>1.5f ? 90.f+19.f*across+14.f*crosswind :
                     z>.5f ? 53.f+14.f*across-14.f*crosswind :
                              39.f+12.f*across;
        pos.y+=offset;
        float ds=(z>1.5f?19.f:z>.5f?14.f:12.f)*.002575f*cos(progress*3.141593f);
        ds-=(z>1.5f?14.f:z>.5f?-14.f:0.f)*.0051f*sin((pos.x-560.f)*.0051f+.72f*z);
        pose.x+=heading*ds*.48f;
        pos.z*=mix(.82f,1.05f,z*.5f)*(.972f+.069f*across);
        // Both birds climb into the crosswind at the warehouse corner. Give the
        // lower one clearance above the exchange sign; keep the two lanes distinct.
        float q=saturate((pos.x-74.f)/476.f);
        float easing=q*q*(3.f-2.f*q);
        float exitAltitude=z>1.5f?173.f:(z>.5f?104.f:63.f);
        float baseAltitude=pos.y;
        pos.y=mix(exitAltitude+.19f*(baseAltitude-230.f),baseAltitude,easing);
        pose.x=pose.x*(.19f+.81f*easing)+heading*.49f*(baseAltitude-exitAltitude-.19f*(baseAltitude-230.f))*(6.f*q*(1.f-q)/476.f);
        pose.z=2.f; // Do not import the street's church and town masks into the quay.
        float4 bird=flight(gull,p,pos,pose);
        // A narrow wash of cool ink on the underside reads against white plaster.
        if(bird.a>0.f){
            float contrast=smoothstep(.56f,.85f,dot(col,float3(.24f,.63f,.13f)));
            float belly=smoothstep(-1.7f,3.2f,p.y-pos.y);
            bird.rgb*=1.f-contrast*(.024f+.17f*belly+.16f*(1.f-bird.a));
            col=col*(1.f-bird.a)+bird.rgb;
        }
    }
    out.write(float4(saturate(col),1),gid);
}
// #013, Tagus basin. All time coordinates close after 720 seconds.
// Chart RGB contains the horizontally softened undisturbed reflection field;
// alpha is a clearance measurement in screen pixels, not opacity.
inline float vhSin(float z){return sin(6.2831853f*fract(z));}
inline float vhFall(float x){return exp2(-x*x);}
inline float4 vhCorners(float2 a){
    int2 c=int2(floor(a));
    uint4 x=uint4(c.x)+uint4(0,1,0,1),y=uint4(c.y)+uint4(0,0,1,1);
    uint4 h=(x&63u)*1030693u+(y&63u)*197917u;
    h=(h^(h>>15))*2246822519u;
    h=(h^(h>>13))*3266489917u;
    return float4(h>>8)*(1.f/16777216.f);
}
inline float vhNoise(float2 a){
    float2 f=fract(a);f=f*f*(3.f-2.f*f);
    float4 c=vhCorners(a);
    float2 m=mix(c.xz,c.yw,f.x);
    return mix(m.x,m.y,f.y);
}
// Anisotropic capillary glints. Fade and travel within a facet instead of
// toggling pixels. Hashing a wrapped lattice prevents a jump at the seam.
inline float vhSilver(float2 q,float t){
    float4 h=vhCorners(q);
    float2 a=fract(q);
    float phase=(108.f+floor(169.f*h.z))*t+h.y;
    float sun=vhSin(phase);
    float2 uv=a-mix(float2(.32f),float2(.68f),h.xz);
    uv.x+=.075f*vhSin(phase+.25f);
    uv.y+=.052f*sun+uv.x*(h.w-.5f)*.34f;
    float band=vhFall(uv.x*(5.7f+6.f*h.y))*vhFall(uv.y*(11.5f+6.5f*h.w));
    return smoothstep(.52f,.999f,sun)*band*(.28f+.72f*h.x);
}
// The light bars in the shallows are deflected by two refracted wave sets.
// Their broad overlap changes gently, while their edges move with the swell.
inline float3 vhShoal(float2 q,float t,float swell,float side,float fine){
    float2 uv=float2(.016f*q.x,.089f*q.y);
    uv+=float2(.21f*side+.28f*swell,.18f*side+.16f*fine);
    float u=vhSin(.78f*uv.x+.53f*uv.y+49.f*t+.25f*side);
    float v=vhSin(.54f*uv.x-.77f*uv.y+72.f*t+.46f*swell);
    float w=vhSin(uv.y-.37f*uv.x-54.f*t+.16f*u+.21f*side);
    float smoothLight=vhFall((w+.29f*v+.16f*u)*2.37f);
    float splitLight=vhFall((v-.16f*u)*2.7f);
    float pool=(smoothLight*.80f+splitLight*.51f)*saturate(.66f+.42f*u+.42f*fine);
    return float3(.100f,.100f,.069f)*(pool-.275f)+float3(.017f,.023f,.011f)*(.62f*v+.35f*u);
}
// Curved trains leaving the headlands, locally concentrated around
// the vessel's stem and the distant corner of the sea wall.
inline float vhWashout(float2 p,float2 origin,float t,float spread,float perturb){
    float2 uv=(p-origin)*float2(.34f,1.f);
    float radius=length(uv);
    float theta=radius/(9.2f+.025f*radius)-t*132.f+.18f*perturb+.17f*vhSin(.006f*p.x+37.f*t);
    float edge=vhSin(theta);
    float envelope=vhFall(radius/spread)*smoothstep(-.33f,.39f,perturb+.27f*vhSin(theta*.50f+t*13.f));
    return (smoothstep(.54f,.98f,edge)-.48f*smoothstep(.06f,.91f,-edge))*envelope;
}
inline float3 harborWater(float2 p,float3 col,float seconds,texture2d<float> plate,texture2d<float> chart){
    if(p.y<406.f || p.y>991.f || p.x>1765.f)return col;
    constexpr sampler lin(coord::pixel,filter::linear,address::clamp_to_edge);
    float4 surface=chart.read(uint2(p));
    if(surface.a<.048f)return col;
    float clearance=surface.a*21.25f;
    float wet=smoothstep(1.1f,3.8f,clearance);
    float t=fract(seconds*(1.f/720.f));
    float d=max(0.f,p.y-406.f);
    // Equal changes in these coordinates occupy broader, taller strokes in
    // the foreground. A small diagonal shear follows the illuminated shallows.
    float depth=saturate(d/540.f);
    float2 q=float2((p.x-794.f)/(1.f+.00039f*d),205.f*log(1.f+d/205.f));
    q.y+=q.x*(.009f+.006f*depth);
    float2 flow=t*64.f*float2(1.f,-1.f);
    // Wind streaks are long in the wind direction. Bowed fronts travel
    // obliquely to them, standing out as they pass through a gust.
    float2 patch=float2(q.x+.6f*q.y,q.y+.14f*q.x);
    float gust=vhNoise(patch/float2(190,34)+flow*float2(1,1)+float2(6,9));
    float swell=vhNoise(q/float2(138,42)+flow*float2(2,1)+float2(9,17))-.5f;
    float side=vhNoise((q+float2(24.f*swell,.124f*q.x))/float2(52,17)+flow*float2(3,3)+float2(17,5))-.5f;
    float band=smoothstep(.23f,.76f,gust+.13f*side);
    float2 r=q+float2(13.f*side+8.f*swell,6.2f*swell+2.9f*side);
    float a=vhNoise(r/float2(29,5.8f)+flow*float2(6,5)+float2(4,1))-.5f;
    float b=vhNoise(float2(r.x-.76f*r.y,r.y+.099f*r.x)/float2(16.2f,4.5f)+flow*float2(-5,8)+float2(21,1))-.5f;
    float flick=vhNoise((r+float2(5.f*b,.83f*a))/float2(8.4f,2.85f)+flow*float2(10,9)+float2(6,17))-.5f;
    float slope=.81f*a+.58f*b+.37f*flick;
    float wind=.67f+.56f*band;
    float light=.67f+.33f*smoothstep(415.f,640.f,p.y);
    // Narrower leading face than trailing face. A second train crosses
    // at a different velocity so individual crests merge and disband.
    float seaPhase=q.y*.0495f-q.x*.0061f-t*113.f+.66f*swell+.22f*side+.055f*a;
    float crossPhase=q.y*.072f+q.x*.0058f-t*146.f-.41f*swell+.34f*side+.081f*b;
    float crossing=vhSin(crossPhase);
    float breaker=vhSin(seaPhase+.072f*crossing+.048f*vhSin(seaPhase));
    float bend=vhSin(seaPhase+.205f+.046f*crossing);
    float shoulders=.67f*breaker+.33f*crossing;
    float edge=smoothstep(.53f,1.03f,shoulders+.162f*a);
    float group=smoothstep(-.54f,.47f,swell+.36f*side+.22f*vhSin(.017f*q.y-.0042f*q.x-41.f*t));
    float strength=(.46f+.55f*group+.27f*band);
    float2 shift=float2(5.6f*side+3.f*b+2.f*swell+1.7f*breaker,1.8f*a+1.42f*bend+.8f*side+.61f*crossing);
    shift*=wind*(.90f+.77f*depth)*smoothstep(1.1f,10.f,clearance);
    float3 stirred=plate.sample(lin,p+shift).rgb;
    float3 wash=col+.81f*(stirred-plate.sample(lin,p).rgb);
    float2 strokeUv=float2(.055f*q.x,.256f*q.y);
    strokeUv.y+=.26f*side+.46f*swell+.24f*a+.07f*flick+.16f*breaker;
    float ink=vhNoise(strokeUv+flow*float2(4,6)+float2(4,0));
    float phase=vhSin(.226f*q.y+.003f*q.x+.32f*a+.56f*side+.67f*swell-145.f*t+.126f*b+.19f*breaker);
    float wrinkling=vhSin(.173f*q.y-.014f*q.x+.75f*swell+.51f*side+103.f*t+.14f*a+.07f*flick);
    float ridge=smoothstep(.71f,.99f,phase)*smoothstep(.36f,.85f,ink);
    float dip=smoothstep(.61f,.99f,-phase)*smoothstep(.36f,.86f,ink);
    float stroke=.070f*ridge-.05f*dip+.020f*wrinkling*(ink+.1f);
    float3 surfLight=(float3(.069f,.077f,.082f)*(slope+.33f*side+.23f*swell)+float3(.92f,1.f,.94f)*stroke)*wind;
    float3 roll=float3(.053f,.058f,.066f)*shoulders + float3(.040f,.040f,.027f)*(edge-.17f);
    roll+=float3(.020f,.014f,.005f)*bend;
    wash+=surfLight*(.70f+.37f*depth)+strength*roll*(.71f+.28f*depth);
    // Breezy water is deeper coloured and breaks the sky into shorter
    // reflections. Quiet patches keep continuous vertical silhouettes.
    wash+=float3(-.027f,-.021f,-.010f)*(band-.5f);
    float waterline=mix(530.f,435.f,smoothstep(430.f,509.f,p.x));
    float down=max(0.f,p.y-waterline);
    float amplitude=wind*min(1.33f,.13f+down*.027f);
    float2 deflect=float2(14.f*side+6.f*a+6.f*swell+4.6f*breaker,14.f*slope+6.f*side+7.6f*bend+2.2f*phase+1.45f*wrinkling);
    float4 image=chart.sample(lin,p+amplitude*deflect);
    float reflection=smoothstep(1.f,6.f,image.a*21.25f)*(1.f-smoothstep(115.f,251.f,down))*(1.f-smoothstep(1260.f,1310.f,p.x));
    float contrast=clamp(.48f+.37f*a-.18f*b+.16f*side+.07f*phase-.09f*bend-.195f*band,.055f,.81f);
    float3 refTone=clamp(image.rgb-col,float3(-.27f),float3(.31f));
    wash+=refTone*(reflection*contrast);
    float shoal=smoothstep(592.f,874.f,p.y)*(.40f+.6f*group)*(1.f-smoothstep(724.f,1031.f,p.x));
    wash+=.87f*shoal*vhShoal(q,t,swell,side,a);
    float curls=vhWashout(p,float2(437,518),t,40.f,slope+.45f*side)+.67f*vhWashout(p,float2(1303,437),t,22.f,slope);
    wash+=float3(.094f,.107f,.098f)*curls;
    // Long broken glimmer paths between masts. A second sheet of streaks
    // follows the returning swell instead of sharing its phase or scale.
    float sparklePath=vhFall((p.x-640.f-72.f*swell-60.f*side+.22f*d)/(80.f+.25f*d))+
                    .58f*vhFall((p.x-1415.f+80.f*side)/99.f)+
                    .33f*vhFall((p.x-155.f-.16f*d+49.f*swell)/99.f);
    float streak=vhSilver((r+float2(3.f*a,.82f*b))/float2(29,4.65f)+float2(1,8)+flow*float2(1,1),t);
    float glint=vhSilver((q+float2(5.f*side,1.4f*swell+.4f*a))/float2(13.5f,3.12f)+float2(17,2)+flow*float2(2,1),t);
    float facet=smoothstep(-.35f,.30f,slope+.19f*wrinkling+.28f*side);
    float bright=(streak*.54f+glint*.37f)*(.23f+sparklePath)*(.68f+.74f*gust)*(.25f+.91f*facet);
    bright+=.097f*ridge*facet*sparklePath+.083f*edge*facet*sparklePath;
    float caps=smoothstep(.34f,.73f,slope+.12f*side)*(.16f+.45f*gust);
    wash+=float3(1.f,.98f,.90f)*light*(bright+caps*(.103f+.20f*sparklePath));
    // Interrupted shorelets at the waterline, kept out of the rigging mask.
    float head=0.f,along=0.f;
    if(p.x<492.f && p.y<570.f) {
        head=530.f-.034f*max(0.f,p.x-180.f)-.0057f*pow(max(0.f,p.x-407.f),2.f);
        head-=.7f*max(0.f,57.f-p.x);along=p.y-head;
        if(p.x>440.f)along=(p.x-436.f+.56f*(p.y-517.f))*.88f;
    }else if(p.x>504.f && p.y<476.f&&p.x<1295.f) {
        head=438.f-.0108f*(p.x-511.f)+.030f*max(0.f,p.x-1030.f);along=p.y-head;
    }else if(p.y>897.f && p.x<356.f){
        head=946.f+.012f*p.x;along=head-p.y;
    }else if(p.y>929.f&&p.x>720.f&&p.x<1020.f){
        head=979.f;along=head-p.y;
    }
    if(head>0.f && along>-5.f && along<38.f){
        float beat=vhSin(.009f*p.x+118.f*t+.48f*swell+.14f*crossing);
        float edge=max(2.f,6.6f+3.7f*beat+2.4f*side);
        float trace=vhFall((along-edge-1.4f*flick)/(1.3f+.85f*depth));
        float lace=vhFall((along-edge-3.1f-2.f*a-1.5f*swell)/2.4f);
        float fleck=smoothstep(-.22f,.45f,a+.65f*flick+.4f*swell);
        wash=mix(wash,float3(.953f,.972f,.933f),(.56f*trace+.27f*lace)*fleck*(.78f+.18f*beat));
    }
    return mix(col,saturate(wash),wet);
}
// One coverage rule for every rendering path. Depth is fixed for a bird's
// whole route; never infer its plane from the projected wingspan or height.
enum HarborLane { BehindFleet, InnerChannel, OverWater, CameraSide };
struct HarborCoverage { float fleet,nearRig,boat,actors; };
inline HarborCoverage harborCoverage(float2 pos,float4 material,float person){
    // A single anti-aliased coverage sample from the exact same moving material
    // coordinates as hull, spars, cloth and ropes. Distinguish the far trader
    // and the low skiff from the rig of the large ship alongside the parapet.
    float opaque=material.a;
    bool farHull=pos.x<540 && pos.y<535;
    bool tender=pos.x<750 && pos.y>639.f && pos.y>487.f+.32f*pos.x;
    return {opaque, (farHull||tender)?0.f:opaque, farHull?0.f:opaque,person};
}
inline float laneVisibility(HarborLane lane,HarborCoverage h){
    if(lane==CameraSide)return 1.f;
    float hold=lane==BehindFleet?h.fleet:(lane==InnerChannel?h.boat:h.nearRig);
    return (1.f-hold)*(1.f-h.actors);
}
// Waterborne gliding and cliff-edge landings use the same articulated bird atlas.
// Poses are in final camera pixels. Material space stays attached to the body.
inline float4 colonySample(texture2d<float> cells,float2 d,float4 pos,float4 pose){
    float size=abs(pos.z);
    float ca=cos(pose.x),sa=sin(pose.x);
    d.x*=sign(pos.z);
    float2 r=float2(ca*d.x+sa*d.y,ca*d.y-sa*d.x)*(2.f/size)+112.f;
    if(any(r<3.f)||any(r>=221.f))return 0;
    int frame=int(pos.w+.5f);
    if(frame==192&&pos.w<192.f)frame=128;
    float2 origin=float2(frame%16,frame/16)*224.f;
    float2 loc=r+origin;
    float rad=.43f/size;
    float4 art=.25f*(cells.sample(birdSampler,loc+float2(-rad,-rad))+
               cells.sample(birdSampler,loc+float2(rad,-rad))+
               cells.sample(birdSampler,loc+float2(-rad,rad))+
               cells.sample(birdSampler,loc+float2(rad,rad)));
    if(art.a<.001f)return 0;
    float l=dot(art.rgb,float3(.27f,.58f,.15f));
    art.rgb=mix(art.rgb,float3(l),.10f);
    art.rgb=mix(art.rgb,float3(.635,.735,.785)*art.a,pose.y*.72);
    return art;
}
inline float3 seabirdGroup(float2 pixel,float3 col,float2 rock,float ocean,float shade,
                  texture2d<float> cells,constant float4* info,HarborCoverage h,uint start,uint stop){
    for(uint n=start;n<stop;++n){
        float4 pos=info[n*3],pose=info[n*3+1],env=info[n*3+2];
        float size=abs(pos.z); if(size<.01f)continue;
        if(n==7){
            // Follow the moving bowsprit, keep the feet locked while weight is on the spar.
            pos.xy+=rock*env.w;
            env.xy+=rock*env.w;
        }
        float2 d=pixel-pos.xy;
        if(abs(d.x)>57*size+1 && !(n==2&&env.y>.01))continue;
        if(pose.z>0){
            float2 rel=(pixel-env.xy)/env.z;
            if(n==7)rel.y-=.46*rel.x;
            float soft=vhFall((rel.x+2.)/11.f)*vhFall((rel.y-.52f)/(n==7?1.25f:2.16f));
            float pads=vhFall((abs(rel.x+.4f)-2.25f)/2.81f)*vhFall(rel.y/1.09f);
            col=mix(col,float3(.127,.177,.207),pose.z*(.33f*soft+.40f*pads));
        }
        if(n==2&&env.y>.001f&&ocean>.04f){
            float rip=sin(pixel.x*.117f+env.z*5.2f+pixel.y*.53f)+.49f*cos(pixel.y*2.7f+env.z*7.f);
            float2 reflection=float2(d.x+2.7f*rip,(2.f*env.x-pixel.y-pos.y)*1.28f+rip);
            if(abs(reflection.x)<38.f&&abs(reflection.y)<50.f){
                float4 light=colonySample(cells,reflection,pos,pose);
                float contact=vhFall((d.x+1.2)/18.)*vhFall((pixel.y-env.x)/4.f);
                col=mix(col,float3(.155,.312,.38),env.y*contact*.24f*ocean);
                col+=env.y*ocean*(light.rgb-light.a*col)*(.28f+.14f*rip);
            }
            // Three expanding ellipses, each born at a different point on the flight path.
            for(int j=0;j<3;j++){
                float spawn=(float(j)-1.)*.077f;
                float age=env.z-spawn;
                if(age>0&&age<1.3f){
                    float2 at=float2(432+sign(pos.z)*(pos.z>0?213:223)*spawn,env.x+.72f*rip);
                    float r=length((pixel-at)*float2(.56f,1.98f));
                    float band=vhFall((r-1.5f-18*age)/1.54f);
                    float dusk=vhFall((r-3.3f-18*age)/1.48f);
                    col+=ocean*(.18f*band-.084f*dusk)*(1-smoothstep(.23,1.22,age))*(.99f+.21f*rip);
                }
            }
        }
        if(any(abs(d)>56.f*size))continue;
        HarborLane lane=(n>=4)?CameraSide:((n==2)?OverWater:BehindFleet);
        float visibility=laneVisibility(lane,h);
        if(visibility<=0.f)continue;
        float4 b=colonySample(cells,d,pos,pose)*visibility;
        if(b.a<.001f)continue;
        float brightness=dot(col,float3(.26,.64,.10));
        float v=.983f-.099f*shade-.13f*smoothstep(.67f,.95f,brightness)*smoothstep(-4.f,6.f,d.y);
        b.rgb*=float3(v,v,v+.017f);
        float chalk=vhNoise((d/size+float2(30.6f,28.4f))*.77f)-.5f;
        float breast=smoothstep(1.f,5.f,d.y/size);
        b.rgb*=1.f+.063f*chalk-.062f*breast;
        float opacity=n<2||n==3?.84f:.978f;
        col+=opacity*(b.rgb-b.a*col);
    }
    return col;
}
// Reframe the port artwork for the game's fixed 708 px ledger. Keep the scene
// isotropic across the guard and deck. Only the area behind the ledger tapers.
inline float2 portView(float2 xy){
    float x=xy.x;
    float u=x<1220.f?283.f+x*1.088f:1610.36f+(x-1220.f)*.44234f;
    float v=xy.y-.088f*(1080.f-xy.y)*smoothstep(0.f,365.f,xy.y);
    return float2(u,v);
}
inline float ftSoft(float x,float a,float b,float w){
    return smoothstep(a-w,a,x)*(1.f-smoothstep(b,b+w,x));
}
inline float2 ftRock(float2 p,float2 centre,float heave,float roll,float yaw){
    float2 r=p-centre;
    return float2(yaw-roll*r.y,heave+roll*r.x);
}
kernel void fortress(texture2d<float> game [[texture(0)]],texture2d<float,access::write> out [[texture(1)]],
    texture2d<float> layers [[texture(2)]],texture2d<float> sky [[texture(3)]],
    texture2d<float> shade [[texture(4)]],texture2d<float> gull [[texture(5)]],
    texture2d<float> plate [[texture(6)]],texture2d<float> chart [[texture(7)]],
    texture2d<float> field [[texture(8)]],texture2d<float> weave [[texture(9)]],
    texture2d<float> mesh [[texture(10)]],texture2d<float> cells [[texture(11)]],constant float4* shore [[buffer(2)]],constant Weather& q [[buffer(0)]],
    constant float4* flock [[buffer(1)]],uint2 gid [[thread_position_in_grid]]){
    float2 pixel=float2(gid)+.5f;
    float2 p=portView(pixel);
    float sec=q.wind.x,t=sec*c;
    float x=p.x,y=p.y;
    float4 alpha=field.sample(px,p);
    float breeze=mix(q.wind.y,q.wind.z,smoothstep(415.f,1328.f,x));
    
    // Body rotations around each waterline, with slight following motion at the feet.
    float2 moored=ftRock(p,float2(1085,894),2.48*sin(t*154)+.95*sin(t*241+1.3),
          .0039*sin(119*t-.7)+.00162*sin(224*t+.75),.83*sin(74*t));
    float2 boat=ftRock(p,float2(548,984),3.04*sin(t*218+1.7)+1.21*sin(t*306+.3),
          .0088*sin(189*t+.17)+.0043*sin(268*t),1.54*sin(102*t+.3));
    float2 trader=ftRock(p,float2(292,515),1.76*sin(t*128+.5)+.83*sin(t*194),
          .0042*sin(t*103+1.62),1.26*sin(t*65+2.24));
    float2 move=0;
    // A connected mask around the bowsprit and its stays. The battlements
    // and the perspective line of the far bank are always stationary.
    float mainWind=smoothstep(493.f,523.f,x)*ftSoft(y,-40,923,44);
    float deck=ftSoft(x,824.f,1100.f,31.f)*ftSoft(y,644.f,791.f,34.f);
    float stay=ftSoft(y,291+.48*x-11,291+.48*x+11,12.f)*ftSoft(x,517,959,14);
    float support=ftSoft(x,1077,1187,45)*ftSoft(y,0,690,22);
    float shroud=ftSoft(x,900,1164,40)*ftSoft(y,188,695,32);
    float beam=ftSoft(x,547,1080,44)*ftSoft(y,494,691,44);
    float close=max(deck,max(stay,max(beam,max(shroud,max(support,alpha.b)))));
    close*=1.f-smoothstep(1088,1118,x)*smoothstep(559,603,y);
    close*=1.f-smoothstep(1270,1320,x)*smoothstep(347,420,y);
    close*=1.f-smoothstep(840,925,y)*(1.f-smoothstep(748,815,x));
    close*=1.f-smoothstep(927,958,y);
    move=moored*mainWind*close;
    float fore=ftSoft(x,287,727,25)*ftSoft(y,657,964,24);
    fore*=smoothstep(614,668,y)*(1.f-smoothstep(954,964,y)*smoothstep(659,670,x));
    float nearWeight=max(alpha.b,ftSoft(x,411,653,24)*ftSoft(y,877,948,13));
    nearWeight=max(nearWeight,ftSoft(x,535,626,8)*ftSoft(y,659,914,14));
    nearWeight=max(nearWeight,ftSoft(y,705.f+.086f*(x-540.f),722.f+.30f*(x-540.f),9.f)*ftSoft(x,540,624,10));
    nearWeight=max(nearWeight,ftSoft(y,873.f+.201f*(x-200.f),881.f+.206f*(x-200.f),12.f)*ftSoft(x,275,447,10));
    move=mix(move,boat,fore*nearWeight);
    float away=(1.f-smoothstep(508,548,x))*(1.f-smoothstep(526,556,y))*alpha.b;
    move+=trader*away;
    float2 flat=p-move;
    // Pressure at the foot of the canvas. Keep the bolt ropes taut, but allow
    // the bulging centre to billow and turn away from the sun in a gust.
    float fabric=field.sample(px,flat).g;
    float leaf=sin(.036*x+.034*y-355*t)+.40*sin(.085*y-.027*x-472*t)+.21*sin(.108*x+.034*y-612*t);
    float tension=breeze*.67+.22;
    float2 cloth=float2(1.22*leaf,.73*cos(.062*x+.057*y-t*306))*fabric*tension;
    float2 uv=clamp(flat-cloth,float2(.5f),float2(1919.5f,1079.5f));
    float3 col=game.sample(px,uv).rgb;
    float3 still=plate.sample(px,uv).rgb;
    float4 map=field.sample(px,uv);
    float occupied=smoothstep(.006f,.084f,length(col-still));
    float skyAmt=map.r*(1.f-occupied);
    if(skyAmt>.001f&&y<439.f){
        float flow=q.sky.x;
        float2 tc=float2((uv.x-flow)/2560.f,(uv.y*.81f+28.f+2.5f*sin(.009*x-19*t))/448.f);
        float3 cloud=sky.sample(tiled,tc).rgb;
        float3 overcast=sky.sample(tiled,float2(tc.x-flow/2560.f+.39,.42+tc.y*.38)).rgb;
        float3 wash=mix(cloud,overcast,.14f);
        float keep=smoothstep(.53f,.78f,col.b);
        float margin=(1.f-smoothstep(5.f,104.f,y))*.24f+.73f;
        col=mix(col,wash,margin*skyAmt*keep);
    }
    if(occupied>0.f && p.x>1275.f && y>402.f&&y<692.f){
        // Steel picks up sky in the highlights, stone in the dark reflected band.
        float l=dot(col,float3(.24,.63,.13));
        float3 arm=col*.93f+.07f*float3(.59,.63,.60);
        arm=mix(arm,float3(l*.99f,l,l*.97f),.14f);
        col=mix(col,arm,occupied);
    }
    float wet=chart.sample(px,uv).a*(1.f-occupied);
    if(wet>0){
        float3 water=harborWater(uv,still,sec,plate,chart);
        col+=water-still;
    }
    if(fabric>.001){
        float fold=.053f*sin(.068*x+.015*y-242*t)+.025f*cos(.121*x+.033*y-398*t);
        col*=1.f+fabric*(.018f*leaf+fold)*(.72+.51*breeze);
    }
    float2 tc=float2((x-308)/1620.f,y/1024.f);
    float v=shade.sample(tiled,tc+float2(-sec/90.f,sec/360.f)).r;
    float w=shade.sample(tiled,tc*1.75f+float2(-sec/48.f,-sec/240.f)).r;
    float cloudShadow=smoothstep(.23,.805,.67*v+.33*w);
    HarborCoverage h=harborCoverage(uv,map,occupied);
    // The pennant itself is dynamic geometry, not painted into shipfield.
    // Occlude the far flight lanes at its actual projected contour.
    float flagCut=0;
    // The royal ensign is fastened to the distant ship's mizzen.
    if(x>=414&&x<521&&y>=73&&y<212){
        float2 post=p-trader-float2(433,99);
        float3 raised=flBanner(col,float2(648,381)+post/.61f,weave,mesh,cloudShadow);
        float2 fp=post/.61f;
        int2 first=int2(floor(fp)+float2(6,14))*3;
        if(all(first>=0)&&first.x<324&&first.y<360){
            for(int yy=0;yy<3;yy++)for(int xx=0;xx<3;xx++)
                flagCut+=mesh.read(uint2(first+int2(xx,yy))).a>.001f?1.f/9.f:0.f;
        }
        flagCut=max(flagCut,(1.f-smoothstep(1.5,2.6,abs(fp.x)))*step(-8.f,fp.y)*step(fp.y,164.f));
        h.fleet=max(h.fleet,saturate(flagCut));
        col=mix(col,raised,.83f);
    }
    float weight=(1-.86f*skyAmt)*(.65f+.25*smoothstep(280,842,y));
    col*=1.f+weight*(float3(.037,.032,.022)-float3(.129,.104,.067)*cloudShadow+.009*sin(33*t-x*.0035));
    float2 sparOffset=moored/1.088f;
    float ocean=smoothstep(.06f,.26f,wet);
    if(pixel.x<1330 && pixel.y<923)col=seabirdGroup(pixel,col,sparOffset,ocean,cloudShadow,cells,shore,h,0,4);
    // Gulls enter above the channel or skim the dark water. Near birds cross
    // in front of architecture, distant ones stay behind the opaque canvas.
    if(pixel.y<805.f)for(uint i=0;i<6;i+=2){
        float4 pos=flock[i],pose=flock[i+1];
        if(abs(pos.z)<1.f)continue;
        float z=pose.z;
        float qx=saturate(pos.x/1220.f);
        float high=sin(3.1415926f*qx);
        float low=(z>1.5f?265.f:(z>.5f?168.f:83.f));
        pos.y+=low+high*(z>1.5f?92.f:54.f)+31*sin(pos.x*.0038f+z);
        pose.x+=sign(pos.z)*.097f*cos(3.1415926f*qx);
        pos.z*=mix(.90f,1.06f,z*.5f);
        pose.z=2.f;
        float4 bird=flight(gull,pixel,pos,pose);
        HarborLane lane=z<.5f?BehindFleet:(z<1.5f?InnerChannel:CameraSide);
        bird*=laneVisibility(lane,h);
        if(bird.a>0.f){
            float underside=smoothstep(-1.3f,3.5f,pixel.y-pos.y);
            bird.rgb*=1-smoothstep(.59,.88,dot(col,float3(.25,.59,.16)))*(.04f+.12f*underside+.17f*(1-bird.a));
            col=col*(1-bird.a)+bird.rgb;
        }
    }
    if(pixel.x<1330 && pixel.y<795)col=seabirdGroup(pixel,col,sparOffset,ocean,cloudShadow,cells,shore,h,4,8);
    out.write(float4(saturate(col),1.f),gid);
}
