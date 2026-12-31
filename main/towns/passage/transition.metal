#include <metal_stdlib>
using namespace metal;
typedef texture2d<float> Picture;
constexpr sampler lens(coord::normalized,filter::linear,address::clamp_to_edge);
constexpr sampler brush(coord::normalized,filter::linear,address::repeat);
constant float2 pixel=1./float2(1920.,1080.);
struct Passage {float t,dir;};
float lum(float3 c){return dot(c,float3(.248,.633,.119));}
float ease(float x){return x*x*x*(x*(x*6.-15.)+10.);}
// A symmetric shutter. Jitter is fixed to the canvas to avoid repeating
// architecture in the pan and noise flicker on the tiled roofs.
float3 trace(Picture tex,float2 p,float2 step,float shift){
    float3 c=0.;
    float sum=0.;
    for(int i=-8;i<=8;i++){
        float u=(float(i)+shift)*.125;
        float w=1.-.8*u*u;
        c+=tex.sample(lens,p+u*step).rgb*w;
        sum+=w;
    }
    return c/sum;
}
float3 drawing(Picture scene,float2 p,float3 colour,float4 ink){
    float2 da=float2(1.55,0)*pixel,db=float2(0,1.55)*pixel;
    float2 slope=float2(lum(scene.sample(lens,p+da).rgb)-lum(scene.sample(lens,p-da).rgb),
                        lum(scene.sample(lens,p+db).rgb)-lum(scene.sample(lens,p-db).rgb));
    float edge=smoothstep(.052,.35,length(slope)+.046*ink.w);
    float value=lum(colour);
    float3 paper=float3(.917,.864,.737)+.103*ink.w+.068*ink.x+.057*ink.y;
    float3 tone=paper*(.73+.27*value)+.21*(colour-value);
    return mix(tone,float3(.215,.206,.169),.79*edge*(.95+.33*ink.z));
}
// Both endpoints remain exact. All movement is contained inside the painting.
kernel void passage(Picture src[[texture(0)]],Picture dst[[texture(1)]],
        Picture field[[texture(2)]],texture2d<float,access::write> out[[texture(3)]],constant Passage& f[[buffer(0)]],
        uint2 g[[thread_position_in_grid]]){
    float2 uv=(float2(g)+.5)*pixel;
    float t=f.t;
    if(t<=.115 || t>=.788){
        out.write(float4(t<=.115?src.read(g).rgb:dst.read(g).rgb,1.),g);
        return;
    }
    float u=saturate((t-.115)/.673);
    float k=ease(u);
    float pulse=4.*k*(1.-k);
    float2 a=uv-.5;
    float dir=f.dir;
    float4 paint=field.sample(brush,uv*float2(.92,.69)+.17)-.5;
    float4 fine=field.sample(brush,uv*float2(1.88,1.06)+.25)-.5;
    // Stagger the wash along the sky, facades and paving. No geometry,
    // depth map or coordinates specific to a city are required.
    float stroke=mix(k,u,.52);
    float rhythm=4.*stroke*(1.-stroke);
    float axis=.5-dir*a.x;
    float arc=.39*axis+.16*uv.y+.19*length(float2(axis,.64*uv.y));
    float bleed=.18*paint.x+.070*paint.y+.046*fine.x+.027*fine.w;
    float path=clamp(.5+.61*(arc-.36)+.82*bleed,.025,.975);
    float d=1.34*(stroke-.5)+.5-path;
    float wet=1.-smoothstep(.012,.185,abs(d));
    float power=wet*rhythm;
    float2 grain=float2(paint.z+.31*fine.x,paint.x+.36*fine.z);
    float2 travel=float2(.049*dir*(.66+.55*uv.y),-.011);
    float zoom=.123;
    float2 leave=uv+k*(travel-zoom*a);
    float2 enter=uv-(1.-k)*(travel+zoom*a);
    float2 bias=power*grain*.0046;
    float2 lp=leave+bias,rp=enter-bias;
    float3 front=src.sample(lens,lp).rgb,back=dst.sample(lens,rp).rgb;
    float contrast=lum(back)-lum(front);
    d+=power*.078*contrast;
    float2 smear=travel*(.19*pulse*pulse);
    float3 outStroke=trace(src,lp,smear,fine.w);
    float3 inStroke=trace(dst,rp,smear,fine.w);
    float mixPoint=smoothstep(-.084,.084,d);
    float3 c=mix(outStroke,inStroke,mixPoint);
    const float level=lum(c);                            // 这一带本来多亮。纸色、赭色和提亮只改颜色和笔触，不许把画面整体洗白
    float3 sharp=mix(front,back,mixPoint);
    float retain=.64*(1.-power)*pulse;
    c=mix(c,sharp,retain);
    float glow=power*(.57+.18*paint.y+.29*paint.z+.2*fine.w);
    float3 ochre=float3(.959,.889,.748);
    float3 graphic=d<0.?drawing(src,lp,front,fine):drawing(dst,rp,back,fine);
    graphic*=(level+.03)/(.87*(.73+.27*level)+.03);
    c=mix(c,graphic,power*.44);
    float3 result=mix(c,ochre*(level/lum(ochre)),.245*glow);
    result+=(float3(.059,.044,.024)-.046)*pulse*pulse*(1.-.4*uv.y);
    result+=power*(.097*paint.y+.099*fine.x+.071*fine.w);
    float contour=1.-smoothstep(.0,.026,abs(d+.067+fine.y*.039));
    result-=float3(.077,.062,.038)*rhythm*contour;
    out.write(float4(saturate(result),1.),g);
}

// 上屏合成（host/compose.inc）：一件一块四边形，都是预乘好的颜色
struct Piece{float4 dst,src,more;};                      // 画布上的左上宽高；贴图里的左上宽高；浓淡、画法、第几帧
struct PieceAt{float4 at[[position]];float2 uv,p;};
vertex PieceAt pieceAt(uint i[[vertex_id]],constant Piece& q[[buffer(0)]],constant float2& canvas[[buffer(1)]]){
    float2 c=float2(i&1,i>>1),p=(q.dst.xy+c*q.dst.zw)/canvas;
    return {float4(p.x*2.-1.,1.-p.y*2.,0.,1.),q.src.xy+c*q.src.zw,c};
}
constexpr sampler board(coord::normalized,filter::linear,mip_filter::linear,address::clamp_to_edge);
// 挂着的招牌，绕挂点轻轻晃。par：挂点横竖、角度、哪一块（个位数是第几块，8 起是亮光那一层，16 是官邸，32 是日式，64 是遗迹那一类）。以 180×180 的牌子坐标算
constexpr sampler px(coord::pixel,filter::linear,address::clamp_to_edge);
float4 onTop(float4 a,float4 b){return a+b*(1-a.w);}
float4 dial(float3 color,float opacity){return float4(color*opacity,opacity);}
float4 stamp(Picture sheet,float2 uv,int row){return any(uv<0)||any(uv>=180)?float4(0):sheet.sample(px,clamp(uv,.5,179.5)+float2(0,180*row));}      // 收半个点：不然最下面一行会带进图集里下一块牌子的头一行
float4 hung(float2 p,float4 par,bool lit,Picture paint,Picture fixtures,texture2d_array<float> glow){
    const bool office=(int(par.w)&16)!=0,ruin=par.w>=64;const int n=ruin?9+(int(par.w)&7):office?8:int(par.w)%8;
    const float2 pivot=par.xy+float2(0,n==1?6:0),d=p-pivot;
    const float joint=smoothstep(0.,n==6?4.:15.,d.y);float a=par.z*joint;     // 吊带最上面几个像素跟挂点连着，不动
    if(n==1&&(p.x<30||p.x>128))a*=1.28;
    const float2 local=float2(cos(a)*d.x+sin(a)*d.y,cos(a)*d.y-sin(a)*d.x),uv=local/(lit?1+.036*joint:1)+pivot;
    const float2 at=(clamp(uv,-7.75,187.75)+8+float2(0,196*n))*2;
    float4 base=stamp(paint,uv,n),iron=par.w>=32||office?float4(0):stamp(fixtures,p,n);
    const float2 rim=glow.sample(px,at,0).xy;float4 under=dial(float3(.085,.10,.11),.33*rim.x);
    if(lit){
        const float4 g=glow.sample(px,at,1);const float room=min(min(p.x,p.y),min(180-p.x,180-p.y));       // 光晕到牌子图的边上收住，不留方角
        under=onTop(dial(float3(1,.695,.145),g.x*smoothstep(0.,8.,room)*.84),under);
        under=onTop(dial(float3(.805,.39,.044),.94*g.y),under);under=onTop(dial(float3(1,.876,.32),g.z),under);under=onTop(dial(float3(1,1,.858),g.w),under);
        const float3 pigment=base.rgb/max(base.a,.001);const float brass=smoothstep(.04,.26,pigment.r-pigment.b)*smoothstep(.20,.60,pigment.g);
        base.rgb=base.a*saturate(1-pow(max(float3(0),1-pigment),float3(1.77,1.51,1.23))+brass*float3(.12,.11,.036)+float3(.032,.020,.003));      // 凸起的金属提亮，刻线照旧深
    }else{base.rgb*=.95;under=onTop(dial(float3(.15,.13,.087),.86*rim.y),under);}
    return onTop(base,onTop(iron,under))*(int(par.w)%16>=8?.53:1);
}
fragment float4 pieceHung(PieceAt in[[stage_in]],Picture art[[texture(0)]],texture2d_array<float> glow[[texture(1)]],Picture fixtures[[texture(2)]],constant Piece& q[[buffer(0)]]){
    float4 c=hung(in.p*180,q.src,q.more.z>0,art,fixtures,glow);c.rgb*=1-q.more.w;return c*q.more.x;
}
fragment float4 pieceInk(PieceAt in[[stage_in]],Picture art[[texture(0)]],constant Piece& q[[buffer(0)]]){
    int how=int(q.more.y);
    if(how==2){                                          // 名牌：字从图集自己那一行取，底下垫一圈暗影
        float2 one=1./float2(art.get_width(),art.get_height()),lo=q.src.xy,hi=q.src.xy+q.src.zw;
        float4 ink=art.sample(board,clamp(in.uv,lo+.5*one,hi-.5*one));
        float shade=0.;
        for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){
            float2 u=in.uv+float2(i-1,j-2)*one;
            shade+=art.sample(board,u).a;
        }
        shade*=.42/25.;
        float4 under=float4(float3(.08,.04,.017)*shade,shade);
        return (ink+under*(1.-ink.a))*q.more.x;
    }
    float4 c=art.sample(board,in.uv);
    if(how==1){                                          // 底栏选中的一格，一道光扫过去
        float2 g=floor(in.p*float2(182.,74.));
        float gleam=saturate(1.-abs((g.x+.28*g.y-q.more.z*16.+32.)/38.));
        c.rgb+=float3(.139,.117,.065)*gleam*gleam*smoothstep(.09,.47,c.r);
        c=float4(saturate(c.rgb)*c.a,c.a);
    }
    if(how==3)c.rgb*=c.a;
    c.rgb*=1.-(how==0?q.more.w:0.);
    return c*q.more.x;
}
