#include <metal_stdlib>
using namespace metal;
typedef texture2d<float> Map;
typedef Map Picture;
constexpr sampler lin(coord::pixel,filter::linear,address::clamp_to_edge);
constexpr sampler ink(coord::pixel,filter::linear,address::clamp_to_edge);
#include "ports/cities/folk.metal"
// 一座广场编一份：别的城的画法整段去掉，不在每个点上问（host/market.inc 给这几个数）。没给就是通用的一份，头一回进广场现编时先用它顶着
constant float CITY [[function_constant(0)]],PLATE [[function_constant(1)]],TONE [[function_constant(2)]],STALLS [[function_constant(3)]],LAID [[function_constant(4)]];
// 每个数各问各的：没问过的就算必填，空着编通用那份时开了显卡检查会编不出。要写成这样的常量，直接在函数里问 Windows、安卓的翻译器（port/gpu/air.py）不认
constant bool CITY_=is_function_constant_defined(CITY),PLATE_=is_function_constant_defined(PLATE),TONE_=is_function_constant_defined(TONE),STALLS_=is_function_constant_defined(STALLS),LAID_=is_function_constant_defined(LAID);
float cityOf(constant float *s){return CITY_?CITY:s[20];}
float plateOf(constant float *s){return PLATE_?PLATE:s[45];}
float toneOf(constant float *s){return TONE_?TONE:s[74];}
float stallsOf(constant float *s){return STALLS_?STALLS:s[34];}
float laidOf(constant float *s){return LAID_?LAID:s[32];}
float sm(float a,float b,float x){return smoothstep(a,b,x);}
float disc(float2 p,float2 size){p/=size;return exp(-dot(p,p));}
float lumin(float3 rgb){return dot(rgb,float3(.27,.59,.14));}
float3 over(float3 c,float4 ink,float m){return c*(1-ink.a*m)+ink.rgb*m;}
// 店主。坐标是底图 1672 宽，1 单位 = 1.5 像素，与柜台前的人同一身高。
// slot 是第几家店，五家店五张脸。28 当了店主就不再当顾客，见 localRole。
float3 person(Map bank,float3 c,float2 xy,float2 foot,float size,int slot,float phase,float weight){
    if(weight<=0.)return c;
    const int keeper[5]={40,41,28,0,1},lisboa[5]={26,0,30,28,27};
    int who=folkEntry(bank,40,6).x>0.?keeper[slot%5]:lisboa[slot%5];
    float4 v=folk(bank,uint(who),(xy-foot)/size/1.5,1.5*size,phase);
    float3 rgb=v.rgb*float3(.84,.81,.78)+.010*v.a;
    return c*(1.-v.a*weight)+rgb*weight;
}
float bowl(float2 p,float x,float y,float rx,float ry){
    float2 q=(p-float2(x,y))/float2(rx,ry);
    return 1-sm(.92,1.045,length(q));
}
// Counters and occluders are measured on the 1672 x 941 original.
float counter(float2 p,int n){
    float x=p.x, y=p.y;
    float solid=sm(674.,676.,y);
    if(n==0){
        solid=max(sm(676.,678.,y),bowl(p,159.,639.,28.,25.));
        solid=max(solid,bowl(p,159.,662.,6.,16.));
        solid=max(solid,bowl(p,222.,661.,14.,21.));
        solid=max(solid,bowl(p,197.,667.,11.,13.));
        solid=max(solid,bowl(p,242.,666.,9.5,13.));
    }else if(n==1){
        solid=max(solid,bowl(p,440.,655.,37.,20.));
        solid=max(solid,bowl(p,502.,657.,23.,17.));
        solid=max(solid,sm(654.,658.,y)*(1.-sm(475.,478.,x)));
    }else if(n==2){
        solid=max(solid,bowl(p,677.,654.,28.,21.));
        solid=max(solid,sm(653.,656.,y)*(1.-sm(701.,705.,x)));
        solid=max(solid,bowl(p,735.,652.,16.,26.));
        solid=max(solid,bowl(p,735.,625.,17.,22.));
    }else{
        float left=929.+.35*(y-623.),right=976.-.32*(y-619.);
        solid=max(sm(656.,658.,y), sm(617.,621.,y)*(1.-sm(left-2.,left+1.,x)));
        solid=max(solid,sm(614.,619.,y)*sm(right-1.,right+2.,x));
    }
    return 1.-saturate(solid);
}
// 店招和标记画在透明底子上（预乘），由上屏合成盖到广场上。c、a 是到此为止的颜色和不透明度
float4 plaque(Map m,float4 c,float2 p,int row,float on,float alpha,float fit=1.){
    float scale=.963*fit;
    float2 d=p/scale;
    if(any(abs(d)>float2(129,41)))return c;
    float2 uv=d+float2(130,42+84*row);
    float4 item=m.sample(lin,uv);
    float shadow=.38*alpha*m.sample(lin,uv-float2(-1,3)).a;
    c=float4(c.rgb*(1.-shadow),shadow+c.a*(1.-shadow));
    float3 rgb=item.rgb;
    float gold=sm(.02,.115,rgb.r-rgb.b);
    rgb*=.86+.20*on;
    rgb+=item.a*on*(gold*float3(.165,.129,.052)+float3(.013,.034,.048));
    return float4(saturate(rgb)*alpha,item.a*alpha)+c*(1.-item.a*alpha);
}
float4 marker(float4 color,float2 p,float on){
    float h=abs(p.x)/12.+abs(p.y)/14.;
    float3 gem=mix(float3(.072,.247,.324),float3(.17,.49,.553),sm(-7.,3.,-p.y-p.x));
    float3 metal=mix(float3(1.,.868,.467),float3(.78,.518,.17),sm(-12.,9.,p.y));
    color.rgb+=float3(.104,.069,.017)*on*disc(p,float2(29,22));   // 只加亮，不遮底

    color=mix(color,float4(.185,.103,.05,1.),on*(1-sm(1.,1.18,h)));
    color=mix(color,float4(metal,1.),on*(1-sm(.87,.96,h)));
    return mix(color,float4(gem,1.),on*(1-sm(.34,.49,h)));
}
// Horizontal scan of the silhouette above the hill and the two eaves.
// Keep the air layer clear of cypress tips, chimneys and the chapel.
float heightAt(float x) {
    float hills=134.-22.*sm(58.,195.,x)+65.*sm(490.,636.,x)+17.*sm(834.,1018.,x);
    return hills-81.*sm(1364.,1672.,x);
}
float pinned(float x,float begin,float end) {
    return sm(begin,begin+8.,x)*(1.-sm(end-8.,end,x));
}
float wallEdge(float y) {
    return 1036.8+1.36*max(0.,y-837.);
}
float3 squareLight(Map wall,float2 p,float t){
    float x=p.x, y=p.y;
    float2 samplePoint=p;
    float ridge=heightAt(x);
    float sky=1.-sm(ridge-54.,ridge,y);
    float gust=sin(.826*t)+.33*sin(1.937*t+.003*x)+.19*sin(3.3*t);
    if(sky>0.){
        float room=min(x,1672.-x);
        samplePoint.x+=sky*sm(0.,105.,room)*(34.*sin(t*.034+.2)+8.*sin(t*.089+.014*y));
        samplePoint.y+=sky*sm(0.,30.,y)*(2.4*sin(.006*x+.085*t)+1.7*cos(.042*t));
    }
    // The canvas is secured at its top corners. The free valance
    // responds to a passing gust with a slight lag across the width.
    float cloth=pinned(x,112.,270.)*pinned(y,547.,592.)+pinned(x,860.,1036.)*pinned(y,548.,604.);
    if(cloth>0.)samplePoint.y+=cloth*sm(547.,595.,y)*(gust+1.32*sin(.067*x-2.046*t));
    float leaves=0.;
    if(y>437.){
        leaves=disc(p-float2(1307.,684.),float2(60.,74.))
             +disc(p-float2(1286.,765.),float2(25.,41.))
             +disc(p-float2(1624.,701.),float2(56.,72.));
        for(int k=0;k<4;k++){
            float cx=k<2?122.+k*145.:669.+(k-2)*111.;
            leaves+=.59*disc(p-float2(cx,498.),float2(53.,22.));
        }
        samplePoint+=sm(437.,467.,y)*leaves*float2(1.44*gust+.63*sin(3.51*t+.08*y),.98*sin(.034*x-1.9*t));
    }
    float3 c=wall.sample(lin,samplePoint).rgb;
    // Match the port paintings in their shared display-referred palette.
    // Blend by pigment, not just screen height. Warm tiles, blue sky and
    // foliage overlap at the skyline. The animated cast and HUD bypass this.
    float light=lumin(c);
    float far=1.-sm(279.,368.,y);
    float openSky=1.-sm(heightAt(x)-6.,heightAt(x)+32.,y);
    float skyBlue=sm(.017,.19,c.b-c.r)*(1.-sm(143.,297.,y));
    float foliage=sm(-.006,.080,c.g-c.r)*sm(-.072,.083,c.g-c.b);
    float green=foliage*far;
    float amber=sm(.046,.21,c.r-c.b)*sm(-.032,.054,c.r-c.g);
    float roof=amber*(1.-sm(358.,471.,y));
    float paper=sm(.68,.95,light);
    float3 natural=mix(float3(light),c,.73);
    natural=natural*float3(.971,.988,.977)+float3(.008,.023,.013);
    // Broad daylight and a cooler veil over the far ridge.
    float3 skyTone=mix(float3(light),c,.58);
    skyTone=mix(skyTone,float3(.674,.816,.837),.18);
    skyTone+=float3(.045,.052,.008)*(1.-paper*.72);
    skyTone+=paper*float3(-.009,.003,.039);
    natural=mix(natural,skyTone,max(skyBlue,openSky*.88));
    natural=mix(natural,float3(.891,.923,.905),.08*far*paper);
    natural+=green*float3(-.068,-.026,-.103);
    natural+=far*float3(-.012,.001,-.006)*(1.-skyBlue)*(1.-paper);
    natural+=float3(-.006,-.002,.023)*sm(365.,448.,y);
    // Raw umber in the half-round tiles, including the sunlit lips.
    natural=mix(natural,float3(light)*float3(1.026,.992,.864),roof*.51);
    natural-=roof*float3(.058,.045,.033);
    // The eaves on the right turn away from the sun. Soften the
    // sun-facing highlights into the green-grey shade of the near wall.
    float hip=278.+max(0.,1246.-x)*.474-max(0.,x-1246.)*.353;
    float east=sm(1006.,1130.,x)*sm(hip-5.,hip+7.,y);
    float tileFace=east*(1.-sm(373.-(x-1030.)*.112,416.-(x-1030.)*.112,y));
    natural=mix(natural,natural*float3(.655,.702,.723)+float3(.158,.137,.132),tileFace);
    natural-=tileFace*float3(.030,.022,.012);
    natural+=tileFace*float3(-.011,.001,.014)*amber;
    c=natural;
    float sunlight=sin(t*.38+x*.0044-y*.0024)+.62*cos(t*.3-x*.0021);
    float edge=wallEdge(y);
    float foreground=sm(edge-2.,edge+2.,x)*sm(385.-(x-1030.)*.111,403.-(x-1030.)*.111,y);
    // Reflected sky light softens across the pavement at the foot of the wall.
    float nearWall=sm(751.,841.,y)*exp(-max(0.,edge-x)/88.);
    foreground=max(foreground,.27*nearWall);
    float streetShadow=(1.-sm(288.,342.,x-(y-415.)*.29))*sm(310.,420.,y);
    float stone=sm(714.,750.,y);
    float shade=streetShadow*(1.-.86*stone);
    shade=max(shade*.79,foreground*(.72+.28*sm(405.,800.,y)));
    float3 occluded=c*float3(.634,.699,.713)+float3(.071,.083,.085);
    c=mix(c,occluded,shade);
    c+=streetShadow*(1.-stone)*float3(.05,.046,.03);
    c=mix(c,float3(.312,.37,.374),foreground*.205);
    c=mix(c,float3(.748,.796,.796),stone*(1.-foreground)*.074);
    // The bright square has a cool limestone floor. Keep its grain
    // and shadow detail while picking up a little reflected sky light.
    float paving=stone*(1.-foreground);
    c+=paving*float3(-.057,-.019,.006);
    c+=.014*paper*(1.-shade)*float3(.89,.86,.67);
    float shadow=(.46+.277*sunlight)*sm(210.,622.,y);
    c*=1.-shadow*float3(.079,.063,.041);
    float dapple=.5+.25*sin(.031*x+.014*y+.71*t)+.25*sin(.04*y-.017*x+.55*t);
    c*=1.-.061*stone*dapple*(1.-sm(60.,530.,x));
    c+=cloth*.015*gust;
    return saturate(c);
}
float3 dutchLight(Map wall,float2 uv,float t){
    float2 q=uv;
    float wave=sin(1.26*t+.019*uv.y)+.4*sin(2.7*t+.032*uv.x);
    float leaf=disc(uv-float2(31,59),float2(83,138))+disc(uv-float2(1261,437),float2(67,107));
    float water=sm(639.,650.,uv.y)*(1-sm(666.,675.,uv.y))*pinned(uv.x,1062.,1326.);
    q.x+=leaf*wave*1.42+water*sin(uv.y+2*t);
    q.x+=pinned(uv.x,1068.,1320.)*(1.-sm(110.,177.,uv.y))*6.*sin(t*.19);
    float3 c=wall.sample(lin,q).rgb;
    c=mix(float3(lumin(c)),c,.91)*float3(.981,1.,1.018);
    c=mix(c,float3(.67,.77,.84),.052);
    return c*(.978+.021*sin(.004*uv.x+.004*uv.y-.48*t));
}
float3 londonLight(Map wall,float2 uv,float t,float port){
    float3 c;
        float2 coord=uv;
        float hem=sm(550.,614.,uv.y)*pinned(uv.y,543.,618.)*pinned(uv.x,30.,1158.);
        coord.y+=hem*(1.78*sin(uv.x*.037-1.86*t)+.69*cos(.06*uv.x-3.*t));
        if(port>0.){
            float tree=disc(uv-float2(1524.,69.),float2(193.,146.));
            float wind=sin(uv.y*.03+1.29*t)+.37*sin(.041*uv.x+.6*t);
            float flag=pinned(uv.x,1168.,1350.)*pinned(uv.y,64.,226.);
            coord=uv+float2(tree*wind*1.67+flag*4.5*sin(.147*t),tree*.8*cos(t*1.86));
        }
        float3 col=wall.sample(lin,coord).rgb;
        c=mix(float3(lumin(col)),col,port>0.?.74:.835)*float3(.977,.996,1.018);
        c*=.983+.017*cos(.005*uv.x+.421*t);
    return c;
}
float3 swedishLight(Map wall,float2 uv,float t){
    float3 c;
        float tree=disc(uv-float2(1510.,156.),float2(164.,205.));
        float2 q=uv+tree*float2(1.77*sin(.034*uv.y+1.8*t),.9*cos(.03*uv.x+t));
        float3 color=wall.sample(lin,q).rgb;
        c=mix(float3(lumin(color)),color,.848)*float3(.958,.994,1.023);
        c=mix(c,float3(.62,.74,.86),.056)*(.987+.018*cos(.005*uv.x+.45*t));
    return c;
}
// 重绘人物。广场上 1 骨架单位 = 1.82 像素；r 以脚下为原点。
float3 squareFolk(Map sheet,float3 c,float2 r,float size,int role,float phase,float facing,float shade){
    float contact=.42*disc(r-float2(0.,2.),float2(27.,6.5))+.17*disc(r-float2(-26.,1.),float2(52.,10.));
    float2 u=r/1.82*float2(facing,1.);float zoom=1.82*size/1.1483;
    contact=.4*contact+.5*folkFeet(sheet,uint(role),u,zoom,phase);
    float3 ground=mix(c,float3(.21,.255,.296),contact*shade);
    float4 v=folk(sheet,uint(role),u,zoom,phase);
    float3 rgb=mix(float3(lumin(v.rgb)),v.rgb,.68)*float3(1.012,1.,.972);
    return ground*(1.-v.a)+rgb;
}
// 动作 → 当地人物。4..6 背对观众看货，7 朝右、8 朝左说话，9 向左走，10/11 向右走。
// 朝向靠换人实现，不做镜像：和服左襟在上，镜像过来是丧服。
// seed：看货的是第几位（一座广场最多三位，各用一张脸），说话的是港口号。
int localRole(int pose,float facing,int seed){
    const int backs[3]={24,25,31},right[2]={26,30};
    if(pose<7)return backs[seed%3];
    if(pose<9)return (pose==7)==(facing>0.)?right[seed%2]:27;
    bool goLeft=(pose==9)==(facing>0.);
    return goLeft?(pose==9?9:10):(pose==10?8:23);
}
float3 squareActor(Map sheet, float3 c, float2 p, float2 feet, float scale,
                   int pose, float phase, float facing,int seed=0) {
    float2 r=(p-feet)/scale;
    if(abs(r.x)>132. || r.y<(pose>=16?-250.:-228.) || r.y>26.)return c;    // 主角有 186 厘米的
    if(pose>=16)return squareFolk(sheet,c,r,scale,pose-16,phase,facing,1.);
    return squareFolk(sheet,c,r,scale,localRole(pose,facing,seed),phase,1.,1.);
}
float browsingTime(float t,int j) {
    return fract((t+float(j)*4.2)/(10.6+1.43*j));
}
float3 marketCustomers(Map sheet,float3 c,float2 p,float t,constant float *s){
    if(p.y<665.||p.y>1004.)return c;
    bool sweden=cityOf(s)==2.;
    bool layout=(laidOf(s)>0.);
    if(plateOf(s)>0.){
        // Per-town paths leave the player's stopping points clear. The
        // negative targets label the two sides of a single conversation.
        float meeting=t/(8.63+2.84*fract(.618034*s[46]));int looking=int(s[46]);
        for(int i=0;i<5;i++){
            int off=48+4*i;
            if(s[off]==0.)break;
            float2 feet=float2(s[off],s[off+1]);
            int pose=int(abs(s[off+2])),target=int(s[off+3]),nth=pose<7?looking++:int(s[46]);
            if(abs(p.x-feet.x)>148.)continue;
            float size=1.003+.00122*(feet.y-901.)+.009*float(pose%3);
            float turn=target<0?fract(meeting-(target==-2?.385:0.)):browsingTime(t,target);
            // Lead the reply with a short settling motion. The gesture
            // on the counter follows the customer's raised hand.
            float beat=.79*turn+.21*sm(.33,.67,turn);
            c=squareActor(sheet,c,p,feet,size,pose,beat,sign(s[off+2]),nth);
        }
    }else if(layout){
        c=squareActor(sheet,c,p,float2(119,944),1.04,4,browsingTime(t,0),1.,0);
        c=squareActor(sheet,c,p,float2(833,950),1.03,5,browsingTime(t,1),1.,1);
        c=squareActor(sheet,c,p,float2(409,962),1.,7,t/9.5,1.);
        c=squareActor(sheet,c,p,float2(522,968),1.04,8,t/9.5-.36,1.);
    }else if(sweden){
        c=squareActor(sheet,c,p,float2(182,943),1.04,4,browsingTime(t,0),1.,0);
        c=squareActor(sheet,c,p,float2(1118,946),1.03,5,browsingTime(t,1),1.,1);
        c=squareActor(sheet,c,p,float2(573,951),1.,7,t/8.4,1.);
        c=squareActor(sheet,c,p,float2(677,959),1.05,8,t/8.4-.33,1.);
    }else{
    // The wall meets the floor at 878. Hold back from the timber counter;
    // leave the space on each shop axis for the travelling player.
    c=squareActor(sheet,c,p,float2(787,905),1.025,5,browsingTime(t,1),1.,1);
    c=squareActor(sheet,c,p,float2(126,909),1.055,4,browsingTime(t,0),1.,0);
    c=squareActor(sheet,c,p,float2(1135,917),1.00,6,browsingTime(t,2),1.,2);
    c=squareActor(sheet,c,p,float2(389,923),1.00,7,t/9.5,1.);
    c=squareActor(sheet,c,p,float2(501,930),1.04,8,t/9.5-.36,1.);
    }
    return c;
}
// 主角朝左：图集里有单画的（4 走、5 转身，交领的两位）就用，没有才把朝右的翻过来
void leftward(Map officer,thread int &role,thread float &dir){
    if(dir<0.&&(role==1||role==3)&&round(officer.read(uint2(0,4*8)).r*255.)==82.){role=role==1?4:5;dir=1.;}
}
float3 visitor(Map officer,float3 c,float2 p,float t,constant float *s){
    if(p.y<665.||p.y>1032.)return c;                       // 迈步时脚在 1001，靴底和影子还要往下
    bool sweden=cityOf(s)==2.,layout=(laidOf(s)>0.);
    // Use one physical pose at each point of the turn. Mixing a side-on
    // stride with a rear-facing pose produces double edges at this scale.
    float yaw=s[16]-3.14159265;
    float turn=saturate(abs(yaw)/1.57079633);
    float2 feet=float2(s[4],mix((plateOf(s)>0.?959.:layout?985.:sweden?981.:955.)+16.*s[7],985.,s[80]));    // s[80]：上前跟路人说话，走到他那条道上
    bool step=turn>.85&&(s[7]>.08||s[79]>0.);
    bool reply=s[17]>0.&&s[17]<1.;
    int role=step?1:turn>.016?3:reply?2:0;
    float phase=step?s[5]:role==3?turn*.97:reply?s[17]:t*.19;
    float dir=role==1?s[6]:role==3&&yaw>0.?-1.:1.;
    leftward(officer,role,dir);
    return mix(c,squareActor(officer,c,p,feet,mix(1.09,1.105,s[80]),role+16,phase,dir),s[81]);
}
// 走动的人，按远近排好交过来（host/passer.inc）：第 82 个数是几位，之后每位六个：脚的横竖坐标、身材、哪一位、步子走到哪、浓淡
float3 walkers(Map sheet,float3 c,float2 p,constant float *s){
    for(int i=0;i<int(s[82]);i++){
        constant float *w=s+83+6*i;
        if(abs(p.x-w[0])>150.||p.y<w[1]-250.*w[2]||p.y>w[1]+30.)continue;
        c=mix(c,squareFolk(sheet,c,(p-float2(w[0],w[1]))/w[2],w[2],int(w[3]),w[4],1.,1.),w[5]);
    }
    return c;
}
// Lower edge of each painted stock sprite in its 200 x 200 cell.
constant int stockEdge[]={                                 // coast/stock.py 装 打印
 190,187,188,192,186,185,185,186,191,183,187,173,179,170,177,174,
 186,180,160,179,188,162,181,184,175,173,173,176,171,160,169,176,
 179,174,187,182,186,190,186,191,185,179,171,176,179,171,174,178,
 185,188,183,185,182,181,186,185,186,180,185,171,180,181,172,166,
 187,186,187,186,187,186,187,186,186,186,186,187,187,186,187,186,
 187,186,187,186,186,187,186,186,186,187,187,187,187,186,186,186,
 186,187,187,187,187,186,186,186,186,186,187,186,186,186,186,186
};
float3 wares(Map stock,float3 c,float2 p,int cell,float width){
    if(cell<0||cell>=112||abs(p.x)>width*.61||p.y< -width||p.y>11.)return c;
    c*=1.-.37*disc(p+float2(4.,2.),float2(width*.42,4.3));
    float2 at=p*(200./width)+float2(100.,stockEdge[cell]);
    if(any(at<1.)||any(at>=199.))return c;
    at+=float2(cell%4*200,cell/4*200);
    float4 v=.25*(stock.sample(lin,at+.56)+stock.sample(lin,at-.56)
           +stock.sample(lin,at+float2(-.56,.56))+stock.sample(lin,at+float2(.56,-.56)));
    float3 pigment=mix(float3(lumin(v.rgb)),v.rgb,.69);
    return mix(c,pigment*float3(.858,.855,.832)+.057,sm(.08,.86,v.a));
}
kernel void praca(texture2d<float,access::write> clean[[texture(1)]],Map wall[[texture(2)]],Map signs[[texture(3)]],
        Map stock[[texture(8)]],Map officer[[texture(7)]],Map bank[[texture(4)]],texture2d<float,access::write> boards[[texture(5)]],constant float *s[[buffer(0)]],uint2 g[[thread_position_in_grid]]){
    float2 p=float2(g)+.5;
    bool talk=s[2]>.5;
    float t=s[0]+s[46]*3.753,intro=s[3];

    float2 uv=p*(float2(1672.,941.)/float2(1920.,1080.));
    bool north=cityOf(s)>.5;
    bool sweden=cityOf(s)==2.;
    bool layout=(laidOf(s)>0.);
    int tone=int(toneOf(s));                                    // 加盖过店面的手绘城：1 里斯本 2 阿姆斯特丹 3 斯德哥尔摩 4 伦敦
    bool grown=tone==1;
    int stalls=north||grown?int(stallsOf(s)):4;
    float3 c=0;
    if(grown)c=squareLight(wall,uv,t);                      // 里斯本加盖后仍用自己的光色，与原画同一座城
    else if(tone==2)c=dutchLight(wall,uv,t);
    else if(tone==3)c=swedishLight(wall,uv,t);
    else if(tone==4)c=londonLight(wall,uv,t,0.);
    else if(plateOf(s)>0.){
        float2 q=uv;
        float leaves=disc(uv-float2(1527.,95.),float2(183,132));
        float flutter=sin(.032*uv.y+1.25*t)+.42*sin(.046*uv.x+2.7*t);
        // Only the exposed leaf tips and loose textile hems move. Pin
        // the wooden screen, the eaves and the stall openings in place.
        if(plateOf(s)>=12.){
            float garden=disc(uv-float2(115.,54.),float2(135.,83.));
            if(plateOf(s)==14.)garden+=disc(uv-float2(615.,54.),float2(157.,82.));
            if(plateOf(s)==15.)garden+=disc(uv-float2(970.,70.),float2(120.,110.));
            if(plateOf(s)==30.){
                float3 leaf=wall.sample(lin,uv).rgb;
                garden=disc(uv-float2(1445.,128.),float2(215.,167.))*smoothstep(.018,.096,leaf.g-leaf.b);
            }
            if(plateOf(s)==29.){
                float3 leaf=wall.sample(lin,uv).rgb;
                garden=disc(uv-float2(1322.,32.),float2(425.,109.))*smoothstep(.019,.11,leaf.g-leaf.b);
            }
            if(plateOf(s)==28.){
                garden=disc(uv-float2(1319.,122.),float2(157.,129.));
                q.x+=2.32*flutter*disc(uv-float2(653.,218.),float2(70.,29.));
            }
            if(plateOf(s)==27.){
                float3 base=wall.sample(lin,uv).rgb;
                garden=disc(uv-float2(210.,123.),float2(169.,132.))*smoothstep(.014,.079,base.g-base.b);
                q.y+=1.88*flutter*disc(uv-float2(978.,183.),float2(66.,19.));
            }
            if(plateOf(s)==26.){
                garden+=disc(uv-float2(640.,63.),float2(390.,97.));
                q.y+=1.35*flutter*disc(uv-float2(449.,354.),float2(98.,23.));
            }
            if(plateOf(s)==25.){
                garden=0.;
                float hem=disc(uv-float2(562.,438.),float2(63.,24.));
                q.y+=hem*1.28*flutter;
            }
            if(plateOf(s)==24.){
                garden=0.;leaves=0.;
                float3 wallColor=wall.sample(lin,uv).rgb;
                float vines=smoothstep(.024,.145,wallColor.g-wallColor.b)*pinned(uv.y,121.,506.);
                q.x+=vines*1.24*flutter;
            }
            if(plateOf(s)==22.||plateOf(s)==23.){
                bool single=plateOf(s)==22.;
                garden=single?disc(uv-float2(708.,66.),float2(319.,107.)):0.;
                float hem=single?pinned(uv.x,924.,1063.)*pinned(uv.y,513.,578.):pinned(uv.x,608.,1043.)*pinned(uv.y,474.,536.);
                q.y+=hem*sm(single?512.:472.,single?567.:524.,uv.y)*1.98*flutter;
                if(!single)q.x+=disc(uv-float2(74.,529.),float2(47.,62.))*sm(469.,563.,uv.y)*2.94*sin(t*1.42);
            }
            if(plateOf(s)==19.){
                float lantern=disc(uv-float2(94.,550.),float2(43.,68.));
                q.x+=lantern*sm(488.,590.,uv.y)*(2.8*sin(1.36*t)+1.66*sin(2.43*t));
            }
            if(plateOf(s)==20.){
                garden=disc(uv-float2(238.,293.),float2(47.,45.))
                    +disc(uv-float2(923.,295.),float2(42.,42.));
                leaves=0.;
            }
            if(plateOf(s)==17.||plateOf(s)==18.||plateOf(s)==19.||plateOf(s)==21.){
                garden+=disc(uv-float2(673.,44.),float2(210,70));
                if(plateOf(s)==18.)q.y+=sm(460.,530.,uv.y)*pinned(uv.y,460.,535.)*pinned(uv.x,368.,926.)*1.6*flutter;
            }
            q.xy+=garden*float2(1.94*flutter,1.1*cos(.03*uv.x+1.48*t));
            if(plateOf(s)==13.||plateOf(s)==15.||plateOf(s)==16.){
                float2 hem=plateOf(s)==13.?float2(579.,413.):plateOf(s)==15.?float2(769.,508.):float2(960.,510.);
                float loose=disc(uv-hem+float2(0,27),float2(83,41));
                q.y+=loose*(1.88*sin(uv.x*.051+2.41*t)+.62*flutter);
            }
        }
        q.x+=2.1*flutter*leaves;
        float3 col=wall.sample(lin,q).rgb;
        float l=lumin(col);
        c=mix(float3(l),col,.713)*float3(.953,.988,1.017);
        c=mix(c,float3(.591,.724,.775),.072);
        c*=.98+.017*sin(.004*uv.x+.35*t);
        c*=1.-.036*sm(735.,811.,uv.y)*sm(.46,.85,l)*(.52+.48*cos(.017*uv.x-.03*uv.y+.72*t));
    }else if(layout){
        c=londonLight(wall,uv,t,plateOf(s));
    }else if(sweden){
        c=swedishLight(wall,uv,t);
    }else c=north?dutchLight(wall,uv,t):squareLight(wall,uv,t);
    float fade=sm(.02,.87,intro);
    bool rows=north||grown;
    const float xs[5]={187.,469.,705.,950.,0.};
    const float centers[5]={rows?s[24]:216.,rows?s[25]:538.,rows?s[26]:810.,rows?s[27]:1090.,s[68]};
    const float shelves[5]={s[28],s[29],s[30],s[31],s[28]};
    const float signBaseline=layout||grown?s[32]:sweden?608.:north?573.:616.;
    // Place the shopkeepers behind the stock, one in each doorway.
    for(int j=0;j<stalls;j++){
        float a=j<4?s[8+j]:s[72];
        float shopX=rows?centers[j]*1672./1920.:xs[j];
        float left=abs(uv.x-shopX);
        if(left>111)continue;
        float lamp=disc(float2(uv.x-shopX,uv.y-641.),float2(81,96));
        c+=lamp*a*float3(.088,.066,.033);
        const float vx[5]={202.,469.,704.,956.,0.};
        float px=vx[j];
        float sy=(j==0?709.:j==1?710.:j==2?709.:716.);
        const float header[5]={587.,579.,581.,595.,0.};
        float cut=counter(uv,j)*sm(header[j],header[j]+1.7,uv.y);
        if(grown){
            px=shopX;sy=709.;
            cut=sm(587.,589.,uv.y)*(1.-sm(s[28]-1.,s[28]+1.,uv.y));
        }else if(layout){
            px=shopX;sy=s[33]-(plateOf(s)>0.?12.:0.);
            float top=plateOf(s)>0.?shelves[j]-132.:616.;
            cut=sm(top,top+2.,uv.y)*(1.-sm(shelves[j]-1.,shelves[j]+1.,uv.y));
        }else if(sweden){
            px=shopX+(j==0?4.:-7.);
            sy=787.;
            cut=sm(558.,562.,uv.y)*(1.-sm(711.,713.,uv.y));
        }else if(north){
            px=shopX+(j==0?15.:j==1?7.:-3.);
            sy=755.;
            // Actual stock along the counter edge, measured on this painting.
            float limit=j==0?681.:j==1?649.:652.;
            if(j==1&&uv.x<544.)limit=624.;
            if(j==1&&uv.x>604.)limit=639.;
            cut=sm(540.,545.,uv.y)*(1.-sm(limit-1.,limit+1.,uv.y));
        }
        if(!north)sy+=24.;                                   // 里斯本门洞矮，站低一点头才露出来
        float phase=fract(t*(.144+.013*j)+.26*j);
        float shade=sm(600.,656.,uv.y);
        float sz=north?1.10:(j==3?.790:.804);
        c=person(bank,c,uv,float2(px,sy),sz,j,phase,cut);
        c*=1.-.055*disc(uv-float2(px,631),float2(29,46))*(1.-shade);
        if(p.y>799. && s[2]<.5)c+=float3(.070,.046,.009)*a*disc(p-float2(centers[j],858),float2(90,24));
    }
    if(plateOf(s)>0.||grown){
        float width=grown?(stalls==5?36.:46.):stalls==1?96.:stalls==2?84.:stalls==3?71.:stalls==4?62.:52.;
        for(int j=0;j<stalls;j++){
            float2 origin=float2(centers[j]*1672./1920.,shelves[j]+1.);
            c=wares(stock,c,uv-origin+float2(s[44],0),int(j<4?s[36+j]:s[70]),width);
            c=wares(stock,c,uv-origin-float2(s[44],0),int(j<4?s[40+j]:s[71]),width*.85);
        }
    }
    float bob=.5+.5*sin(t*2.2);
    if(north){
        c=marketCustomers(bank,c,p,t,s);
        c=visitor(officer,c,p,t,s);
        c=walkers(bank,c,p,s);
    }else{
        float hx=s[4];
        // 转身、走路、说话各用一段重绘动作，与其他港同一套主角。
        float yaw=s[16]-3.14159265,turn=saturate(abs(yaw)/1.57079633);
        bool step=turn>.85&&(s[7]>.08||s[79]>0.),reply=s[17]>0.&&s[17]<1.;
        int role=step?1:turn>.13?3:reply?2:0;
        float phase=step?s[5]:role==3?turn*.97:reply?s[17]:t*.19;
        float2 rel=p-float2(hx,mix(899.-.016*hx,960.,s[80]));float tall=mix(1.,1.02,s[80]);
        float dir=role==1?s[6]:role==3&&yaw>0.?-1.:1.;leftward(officer,role,dir);
        float3 beforeWalkers=c;
        if(abs(rel.x)<132.&&rel.y>-255.&&rel.y<30.)c=mix(c,squareFolk(officer,c,rel/tall,tall,role,phase,dir,1.),s[81]);
        c=walkers(bank,c,p,s);
        // The return of the flowered house hides pedestrians. Follow its
        // foot in the paving so the last visible boot stays on the ground.
        float corner=wallEdge(uv.y);
        float weights=1.-sm(corner-1.,corner+.65,uv.x);
        c=mix(beforeWalkers,c,weights);
    }
    if(talk)c*=.82;                                         // 说话时广场压暗，店招不压
    clean.write(float4(saturate(c),1.),g);
    float4 b=0.;
    for(int j=0;j<stalls;j++){
        float a=j<4?s[8+j]:s[72];
        float fit=rows&&s[73]>0.?s[73]:1.;
        float2 pos=p-float2(centers[j]-(j==stalls-1?s[75]:0.),signBaseline+(1.-fade)*12);
        b=plaque(signs,b,pos,j<4?j:5,a,fade,fit);
        if(a>.006)b=marker(b,pos-float2(0.,-40.*fit+2.*bob),a*fade);
    }
    if(!talk){
        b=plaque(signs,b,p-float2(137,1017),4,s[13],fade);
        if(s[13]>.1)b=marker(b,p-float2(137,973),s[13]);
    }
    if(s[76]>.006)b=marker(b,p-float2(s[77],s[78]+2.*bob),s[76]);
    boards.write(b,g);
}
// 里斯本右边近处的房子重新盖回画好的人身上，人从墙后出来、走到墙后去。before 是没画人时的右下一块，从 (1000,600) 起
kernel void wallBack(Map before[[texture(0)]],texture2d<float,access::read_write> square[[texture(1)]],uint2 g[[thread_position_in_grid]]){
    const uint2 at=g+uint2(1000,600);const float2 uv=(float2(at)+.5)*float2(1672./1920.,941./1080.);const float corner=wallEdge(uv.y);
    const float k=sm(corner-1.,corner+.65,uv.x);
    if(k>0.)square.write(mix(square.read(at),before.read(g),k),at);
}
