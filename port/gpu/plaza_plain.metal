// 广场的替身，只有 Windows 带着（own.py 接在 plaza.metal 后头编）。英伟达 50 系的 591.74、591.86 驱动编 praca 时自己崩，六十来份一份不剩（2026-12-28 内测 某位玩家）：
// 走得进广场、看得见画和店招、点得了店，只是没有人、不动。越简单越好，别往里加东西
kernel void pracaPlain(texture2d<float,access::write> clean[[texture(1)]],Map wall[[texture(2)]],Map signs[[texture(3)]],texture2d<float,access::write> boards[[texture(5)]],constant float *s[[buffer(0)]],uint2 g[[thread_position_in_grid]]){
    const float2 p=float2(g)+.5,uv=p*(float2(1672.,941.)/float2(1920.,1080.));
    float3 c=wall.sample(lin,uv).rgb;if(s[2]>.5)c*=.82;
    clean.write(float4(saturate(c*.97),1.),g);
    const bool rows=s[20]>.5||s[74]==1.;const float line=s[32]>0.?s[32]:s[20]==2.?608.:s[20]>.5?573.:616.,fade=sm(.02,.87,s[3]),fit=rows&&s[73]>0.?s[73]:1.;const int n=clamp(rows?int(s[34]):4,0,5);
    const float base[4]={216.,538.,810.,1090.};float4 b=0.;
    for(int j=0;j<n;j++){const float x=j==4?s[68]:rows?s[24+j]:base[j];b=plaque(signs,b,p-float2(x-(j==n-1?s[75]:0.),line+(1.-fade)*12.),j<4?j:5,j<4?s[8+j]:s[72],fade,fit);}
    if(s[2]<.5)b=plaque(signs,b,p-float2(137,1017),4,s[13],fade);
    boards.write(b,g);
}
