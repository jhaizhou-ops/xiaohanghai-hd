#include <metal_stdlib>
using namespace metal;
typedef texture2d<float> Picture;
// 底图和它的遮挡图（怎么读见 cities/crowd.metal 的 hidden），一对一起传
struct Painting { Picture paint,cover;float4 sample(sampler s,float2 p)const{return paint.sample(s,p);} };
constexpr sampler ink(coord::pixel,filter::linear,address::clamp_to_edge);
struct Ped { float4 motion,style,air; };
// row、col：画面横竖各切 64 条，每条一个 64 位的数，第 j 位是第 j 个人够不够得着这一条（CPU 算好，ports/live.inc 的 whoNear）
struct Scene { float t,place;uint count,pad;Ped people[40];float4 lens;ulong row[64],col[64]; };
// 一座城一处景编一份：别的城的画法整段去掉，不在每个点上问。没给这两个数就是通用的一份，头一回进城现编时先用它顶着
constant float PAD [[function_constant(0)]];constant float PLACE [[function_constant(1)]];constant bool PAD_=is_function_constant_defined(PAD),PLACE_=is_function_constant_defined(PLACE);      // 每个数各问各的，道理见 square/plaza.metal
uint padOf(constant Scene& s){return PAD_?uint(PAD):s.pad;}
float placeOf(constant Scene& s){return PLACE_?PLACE:s.place;}
// 这一点跟前有哪几个人：没人的地方一个都不用过
ulong nearby(constant Scene& s,float2 p){uint2 i=uint2(clamp(p*float2(64./1672.,64./941.),0.,63.));return s.row[i.y]&s.col[i.x];}
float inside(float2 p,float x,float y,float w,float h){
    return 1-smoothstep(.88,1.05,length((p-float2(x,y))/float2(w,h)));
}
float band(float x,float a,float b){return smoothstep(a,a+4.,x)*(1-smoothstep(b-4.,b,x));}
// Reach of a drifting sky. A hard limit cuts any cloud that crosses it into a
// straight edge, so the motion dies away inside the limit. Limits at or beyond
// the picture edge need no fade.
float skyReach(float v,float a,float b){
    float f=min(96.,.42*(b-a));
    return (a<=0.?1.:smoothstep(a,a+f,v))*(1.-smoothstep(b-f,b,v));
}
// Same for a rigid object standing in the sky: motion dies away outside it.
float aside(float x,float a,float b){return 1.-smoothstep(a-96.,a,x)*(1.-smoothstep(b,b+96.,x));}
// 鸟只画在天上：桅杆、屋檐、树都在它前面，飞过去是被挡住，不是到跟前淡掉。
// 天和云偏蓝或中性且亮；帆、石墙偏暖，瓦和树暗。
float openSky(float3 c){return smoothstep(-.035,.012,c.b-c.r)*smoothstep(.36,.45,dot(c,float3(.3,.59,.11)));}
float3 flight(Picture birds,float3 c,float2 p,float t,float offset,float span,float speed,float height){
    float u=fmod(t+offset,span);
    float x=speed>0.?u*speed-64.:1736.+u*speed;
    float y=height+27.*sin(x*.005+offset)+5.*sin(u*1.4);
    float width=height>70.?37.:24.;
    float2 a=(p-float2(x,y))*float2(sign(speed),1.)*(161./width)+float2(128,192);
    if(any(a<1.)||any(a>float2(254,382)))return c;
    float beat=fmod(u,4.6);
    int n=int(64.*fract(.49+3.*smoothstep(0.,2.,beat)));
    float4 dye=birds.sample(ink,a+float2(n%8*256,n/8*384));
    return mix(c,c*(1.-dye.a)+dye.rgb,.83*openSky(c));
}
float3 cargoBoat(float3,Picture,float2,float,int);
// 重绘人物，见 cities/crowd.metal
float3 folkActor(Picture,float3,float2,Ped,float,float3);
float3 parader(Painting,Picture,float3,float2,Ped,float3);
float3 baySail(float3,Picture,float2,float);
float3 stockholm(Painting,Picture,Picture,float2,constant Scene&);
float3 london(Painting,Picture,Picture,float2,constant Scene&);
float3 anchorage(Painting,Picture,Picture,float2,constant Scene&);
float3 roadstead(Painting,Picture,Picture,float2,constant Scene&);
float3 pineBay(Painting,Picture,Picture,float2,constant Scene&);
float3 hamlet(Painting,Picture,Picture,float2,constant Scene&);
float3 sevilla(Painting,Picture,Picture,float2,constant Scene&);
float3 liguria(Painting,Picture,Picture,float2,constant Scene&);
float3 piraeus(Painting,Picture,Picture,float2,constant Scene&);
float3 bosphorus(Painting,Picture,Picture,float2,constant Scene&);
float3 alexandriaView(Painting,Picture,Picture,float2,constant Scene&);
float3 elminaView(Painting,Picture,Picture,float2,constant Scene&);
float3 windwardView(Painting,Picture,Picture,float2,constant Scene&);
float3 eastView(Painting,Picture,Picture,float2,constant Scene&);
float3 monsoon(Painting,Picture,Picture,float2,constant Scene&);
float3 tradeCoast(Painting,Picture,Picture,float2,constant Scene&);
kernel void north(Picture plate[[texture(0)]],texture2d<float,access::write> output[[texture(1)]],
                  Picture cast[[texture(2)]],Picture birds[[texture(3)]],Picture boats[[texture(4)]],Picture skiffs[[texture(5)]],Picture cover[[texture(6)]],constant Scene& a[[buffer(0)]],
                  uint2 g[[thread_position_in_grid]]){
    Painting base{plate,cover};
    float2 p=(float2(g)+.5)*float2(1672./1920.,941./1080.);
    // Transform pixels once, before every layer including rigging, water
    // and people. The native HUD is composed after the painting pass.
    p+=(a.lens.xy-p)*a.lens.z;
    float x=p.x,y=p.y,t=a.t;
    if(padOf(a)==41||padOf(a)==43){output.write(float4(windwardView(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==35||padOf(a)==37||padOf(a)==39){output.write(float4(eastView(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==29||padOf(a)==31||padOf(a)==33){
        float3 col=monsoon(base,cast,birds,p,a);
        if(padOf(a)==31&&placeOf(a)==11.)col=cargoBoat(col,boats,p,t,31);
        output.write(float4(col,1.),g);return;
    }
    if(padOf(a)==25||padOf(a)==27){output.write(float4(tradeCoast(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==23){output.write(float4(elminaView(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==21){output.write(float4(alexandriaView(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==19){output.write(float4(bosphorus(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==17){output.write(float4(piraeus(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==15){output.write(float4(liguria(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==13){output.write(float4(sevilla(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)>=52){output.write(float4(hamlet(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==50){output.write(float4(baySail(pineBay(base,cast,birds,p,a),skiffs,p,t),1.),g);return;}
    if(padOf(a)==51){output.write(float4(roadstead(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)>=45){
        float3 col=padOf(a)==45?london(base,cast,birds,p,a):anchorage(base,cast,birds,p,a);
        output.write(float4(cargoBoat(col,boats,p,t,int(padOf(a))),1.),g);return;
    }
    if(padOf(a)==2){output.write(float4(london(base,cast,birds,p,a),1.),g);return;}
    if(padOf(a)==1){output.write(float4(stockholm(base,cast,birds,p,a),1.),g);return;}
    bool street=placeOf(a)==12.,quay=placeOf(a)==11.;
    float3 orig=base.sample(ink,p).rgb;
    float elm=0,water=0;
    float2 uv=p;
    if(street){
        elm=max(inside(p,482,617,199,135),inside(p,484,526,116,105));
        elm=max(elm,max(inside(p,1076,483,91,140),inside(p,1226,646,87,164)));
        water=band(y,468.,596.)*band(x,12.+max(0.,543.-y)*3.,720.-(y-510.)*.5)
             +smoothstep(789.,808.,y)*(1.-smoothstep(545.,564.,x));
    }else if(quay){
        water=max(band(x,884.,1690.)*band(y,315.,954.),band(x,792.,919.)*band(y,615.,966.));
        water*=1-max(inside(p,1350,639,193,288),inside(p,1519,333,153,109));
        water*=1.-band(y-.16*(x-868.),365.,456.+.16*(x-868.));
        // A slow swell at anchor. Keep the shore and the masonry fixed.
        float boat=inside(p,1369,638,205,324);
        uv.y+=boat*1.58*sin(1.36*t+.4);
        uv.x+=boat*(.82*sin(t)+(y-742.)*.005*sin(t*.98));
    }else{
        elm=max(inside(p,889,591,153,136),inside(p,281,916,344,147));
        water=max(band(x,744.,887.)*band(y,273.,421.),band(x,1430.,1700.)*band(y,389.,973.));
        water=max(water,band(x,1222.,1440.)*band(y,864.,984.));
    }
    float gust=.62*sin(t*1.34+y*.016)+.3*sin(2.46*t+x*.019)+.17*sin(3.66*t+y*.053);
    float foliage=elm*smoothstep(-.012,.06,orig.g-orig.b);
    uv+=foliage*float2(2.25*gust,.84*sin(.036*x+1.78*t));
    float sky=street?skyReach(x,530.,954.)*skyReach(y,-8.,239.):quay?skyReach(x,880.,1410.)*skyReach(y,-15.,255.):skyReach(x,758.,1230.)*skyReach(y,-8.,158.);
    uv.x+=sky*6.8*sin(.21*t+.004*x);
    float ripple=sin(.139*x+.96*y+2.1*t)+.61*sin(.062*x+.58*y-2.65*t)+.32*sin(.16*x-1.3*y+t);
    water*=smoothstep(-.05,.08,orig.b-orig.r)*(1.-elm);
    uv+=water*float2(1.34*ripple,.71*sin(.07*x+.41*y+t*2.42));
    float3 c=base.sample(ink,uv).rgb;
    c+=water*(.019*ripple+.13*pow(saturate(.5*ripple),9.));
    float grey=dot(c,float3(.26,.59,.15));
    c=mix(float3(grey),c,1.025)*float3(.992,1.,1.012);
    c=mix(c,float3(.69,.796,.829),.018+.025*(1.-smoothstep(200.,470.,y)));
    if(!street && !quay){
        // Keep the new sunlit plaster within the same cool, diffuse palette
        // as the quay. Leave sails, sky, reflections and tree greens alone.
        float building=(1.-smoothstep(727.,764.,x))*(1.-smoothstep(772.-.31*x,805.-.31*x,y));
        float warm=building*smoothstep(.025,.16,c.r-c.b);
        c=mix(c,float3(grey),.155*warm);
        c+=warm*float3(-.011,.007,.019);
    }
    c*=.981+.021*sin(.0046*x+.003*y-.42*t);
    // Coarse per-scene bounds avoid iterating the entire cast over sky/water.
    if(y>(street?352.:399.))
    for(ulong m=nearby(a,p);m;m&=m-1){uint j=ctz(m);
        Ped k=a.people[j];
        if(k.style.w>=90.){c=parader(base,cast,c,p,k,float3(1.02,1.,.98));continue;}
        float2 r=(p-k.motion.xy)/k.motion.z;
        if(abs(r.x)>83.||r.y>17.||r.y< -119.)continue;
        float cover=1.;
        if(k.style.w==1.){
            // Cut feet only where actual painted masonry and irons cover them.
            bool post=abs(x-93.)<9.||abs(x-174.)<8.||abs(x-269.)<10.;
            if(y>669.||((post||abs(y-654.)<2.4||abs(y-663.)<2.)&&y>646.))cover=0.;
            float crown=inside(p,500,600,140,95);
            cover*=1.-max(crown,elm*smoothstep(.032,.07,orig.g-orig.b));
        }
        if(k.style.w==2.){
            // Around the rear corner only the building hides actors. Keep
            // walkers visible in front of the door and below the foundation.
            if(k.motion.y<535. && x<741. && y<527.+.50*(741.-x))cover=0.;
            float foliageEdge=1.-smoothstep(.003,.032,orig.g-orig.r)*smoothstep(.008,.045,orig.g-orig.b);
            float trunk=(1.-smoothstep(5.,10.,abs(x-899.)))*band(y,670.,803.);
            cover*=1.-max(trunk,elm*(1.-foliageEdge));
            if(x<599.&&y>830.)cover*=foliageEdge;
        }
        if(k.style.w==3.){
            if(abs(x-71.)<2.||abs(x-169.)<2.||abs(x-260.)<2.)cover=0.;
            cover*=1.-smoothstep(.04,.1,orig.g-orig.b);
        }
        if(k.style.w==4. && k.motion.y<796.)cover*=1.-elm*smoothstep(.012,.054,orig.g-orig.b);
        c=folkActor(cast,c,p,k,cover,float3(1.02,1.,.98));
    }
    if(y<166.){
        c=flight(birds,c,p,t,2.,street?37.:21.,146.,98.);
        if(!street)c=flight(birds,c,p,t,.5,29.,122.,58.);
    }
    output.write(float4(saturate(c),1),g);
}
