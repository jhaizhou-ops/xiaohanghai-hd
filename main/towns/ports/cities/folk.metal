// 重绘人物。图集宽 8192，颜色已预乘透明度。左上角是参数表：第 role 行第 i 项固定在像素 (i*8, role*8)，和压缩档位无关（交接/素材格式.md）。
float2 folkEntry(Picture a,uint role,uint i){
    float4 v=round(a.read(uint2(i,role)*8)*255.);
    return float2(v.x*256.+v.y,v.z*256.+v.w);
}
float4 folkFrame(Picture a,float2 at,float2 size,float2 base,float2 cell,int cols,int n,float span){
    float2 corner=base+cell*float2(n%cols,n/cols);
    if(span<1.35)return a.sample(ink,corner+clamp(at,.5,size-.5));
    // 缩小显示时按覆盖面积取平均，远处小人不闪。
    int k=clamp(int(ceil(span)),2,5);
    float4 sum=0.;
    for(int j=0;j<k;j++)for(int i=0;i<k;i++){
        float2 o=(float2(i,j)+.5)/float(k)-.5;
        float2 q=at+o*span;
        if(all(q>0.)&&all(q<size))sum+=a.sample(ink,corner+clamp(q,.5,size-.5));
    }
    return sum/float(k*k);
}
// d：以脚下为原点的骨架单位。
float4 folk(Picture a,uint role,float2 d,float scale,float phase){
    float4 mark=round(a.read(uint2(0,role)*8)*255.);
    if(any(mark.xyz!=float3(82,73,71)))return 0.;
    float2 size=folkEntry(a,role,6),lens=folkEntry(a,role,4),origin=folkEntry(a,role,5)/16.;
    float ppu=lens.x*.01;
    float2 at=d*ppu+origin;
    if(any(at<0.)||any(at>size))return 0.;
    float2 base=folkEntry(a,role,1),cell=folkEntry(a,role,2),grid=folkEntry(a,role,3);
    int cols=int(grid.x),count=int(grid.y);
    float f=fract(phase)*float(count),span=ppu/(scale*1.1483);
    int n=int(f);
    float4 v=folkFrame(a,at,size,base,cell,cols,n,span);
    // 站立的人动作慢，一格要停好几帧，相邻两格交叠；走路的人每帧换一格，不叠以免糊脚。
    if(lens.y<50.)v=mix(v,folkFrame(a,at,size,base,cell,cols,(n+1)%count,span),fract(f));
    return v;
}
// 贴着鞋底的接触影：拿人自己的脚形往下压一层软影，脚在哪影子就在哪。
float folkFeet(Picture a,uint role,float2 d,float scale,float phase){
    if(d.y<-9.||d.y>9.||abs(d.x)>34.)return 0.;
    const float2 tap[6]={float2(-2.6,-2.),float2(0.,-2.),float2(2.6,-2.),float2(-1.4,-3.8),float2(1.4,-3.8),float2(4.,-3.2)};
    float sum=0.;
    for(int i=0;i<6;i++){float2 q=d+tap[i];if(q.y>-7.)sum+=folk(a,role,q,scale,phase).a;}
    return sum/6.*smoothstep(-9.,-4.,d.y);
}
