// 遮挡图：255 没有；其余乘 4 是挡住人的那件东西的落地线，脚在它后面（更靠上）的人被挡住。
// 由 rig/paint/scenes.py 标（crowd/cover）。
float hidden(Picture cover,float2 p,float feet){
    float2 q=p-.5,i=floor(q),f=q-i;float sum=0.;
    for(int b=0;b<2;b++)for(int a=0;a<2;a++){
        float v=round(cover.read(uint2(clamp(i+float2(a,b),float2(0.),float2(1671.,940.)))).r*255.);
        if(v<254.5&&(v>253.5||feet<v*4.))sum+=(a?f.x:1.-f.x)*(b?f.y:1.-f.y);
    }
    return sum;
}
// 街景里的重绘人物。取样在 folk.metal。
float3 folkActor(Picture a,float3 c,float2 p,Ped k,float fade,float3 hue){
    float2 d=(p-k.motion.xy)/k.motion.z;
    float opacity=k.style.z*fade*(1.-k.air.x);
    if(opacity<=.001)return c;
    // 层号的小数是地面倾角（cities/parade.h）：脚按路线的坡度落地，倾斜到胯部为止，上身不动
    float2 at=d*float2(k.style.y,1.);
    float lean=fract(k.style.w);
    if(lean>0.)at.y-=(2.*lean-1.)*clamp(at.x,-26.,26.)*smoothstep(-56.,-9.,at.y);
    float2 shade=(d+float2(17.,1.))/float2(30.,6.),sole=(d-float2(0.,1.))/float2(15.,4.5);
    float3 ground=c*(1.-opacity*(.17*exp(-dot(shade,shade))+.13*exp(-dot(sole,sole))+.50*folkFeet(a,uint(k.style.x),at,k.motion.z,k.motion.w)));
    float4 v=folk(a,uint(k.style.x),at,k.motion.z,k.motion.w);
    if(v.a<=0.)return ground;
    float3 ink3=v.rgb;
    float grey=dot(ink3,float3(.3,.59,.11));
    // 与底图同一套颜料：压一档饱和度，远处的人退进空气里，但始终不透明。
    ink3=mix(float3(grey),ink3,.66)*hue;
    float haze=.20*(1.-smoothstep(.2,1.5,k.motion.z));
    ink3=mix(ink3,float3(.63,.70,.72)*v.a,haze);
    return ground*(1.-v.a*opacity)+ink3*opacity;
}

// 按时刻表走路的人（层号 90 以上，cities/parade.h）：始终不透明，不透明度一栏装的是脚下的明暗。
float3 parader(Painting art,Picture people,float3 c,float2 p,Ped k,float3 hue){
    float2 d=(p-k.motion.xy)/k.motion.z;
    if(abs(d.x)>150.||d.y>30.||d.y< -190.)return c;
    if(k.style.w>=100.){                                    // 拐弯镜头：遮挡和影子都在片子里，只上同一套颜料
        float4 v=folk(people,uint(k.style.x),d,k.motion.z,k.motion.w)*(1.-k.air.x);if(v.a<=0.)return c;
        float grey=dot(v.rgb,float3(.3,.59,.11)),body=saturate(grey*8.),haze=.20*(1.-smoothstep(.2,1.5,k.motion.z))*body;
        return c*(1.-v.a)+mix(mix(float3(grey),v.rgb,.66)*hue*k.style.z,float3(.63,.70,.72)*v.a,haze);
    }
    float cover=hidden(art.cover,p,k.motion.y);
    if(cover>.999)return c;
    Ped a=k;a.style.z=1.;
    return mix(folkActor(people,c,p,a,1.,hue*k.style.z),c,cover);
}
