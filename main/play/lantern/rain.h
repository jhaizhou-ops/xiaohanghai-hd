// 雨夜的雨和灯影（Metal）。glass.metal 引进来，整页合好以后在成品上再走一遍，见 rain.inc。
// 画只铺一次，雨丝、石板上的水花、灯火的明暗都在这里按时间算。纸条那一块不淋雨。
struct Rain{float4 slip;float2 deck;float time,wick;};     // slip：纸条占的地方，几分之几；deck：远景、近景各有几成（换画时两张一起化）；time 秒；wick 灯火这会儿比平常亮多少
static float rainRoll(float2 p){p=fract(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}
static float rainFall(float2 p,float2 cell,float speed,float tall,float thin,float often,float t){   // 一层雨丝，往左下斜，头亮尾淡
    const float x=(p.x+.17*p.y)/cell.x,col=floor(x),y=p.y/cell.y-t*speed/cell.y+rainRoll(float2(col,7.7))*9,row=floor(y);const float2 id=float2(col,row);
    if(rainRoll(id+3.1)>often)return 0;const float away=abs(fract(x)-.2-.6*rainRoll(id+5.3))*cell.x,up=(1-fract(y))*cell.y-cell.y*.3*rainRoll(id+8.9);
    return up<0||up>tall?0:(1-up/tall)*(1-smoothstep(thin*.4,thin,away))*(.6+.4*rainRoll(id+1.3));
}
static float rainSplash(float2 p,float t){                  // 石板地上的水花：一小圈，四分之一秒就没；近处的大
    const float low=p.y/1080;if(low<.6)return 0;const float2 cell=float2(96,34)*(.6+low),id=floor(p/cell);const float k=t/.26+rainRoll(id)*7,born=floor(k),u=k-born;
    if(rainRoll(id+born*float2(1.7,2.9))>.16)return 0;const float2 at=(id+.3+.4*float2(rainRoll(id+born),rainRoll(id+born+4.4)))*cell;
    return (1-u)*(1-smoothstep(.4,1.8,abs(length((p-at)*float2(1,3.1))-(3+9*u)*(low*2-.6))));
}
kernel void rain(texture2d<float,access::read_write> o[[texture(0)]],constant Rain& f[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
    const float2 z(o.get_width(),o.get_height()),s=(float2(i)+.5)/z;if(all(s>f.slip.xy&&s<f.slip.zw))return;
    float4 c=o.read(i);const float2 p=(float2(i)+.5)*(1080/z.y);
    const float warm=saturate((c.r-c.b-.086)*4)*smoothstep(.13,.21,c.r);c.rgb*=1+f.wick*warm;
    // 近景里人站在门洞底下，雨只下在外头。门洞有四套样子，不描轮廓：外头是夜的蓝，墙、人、灯都不是
    const float open=f.deck.x+f.deck.y*smoothstep(.030,.085,c.b-c.r)*smoothstep(.05,.10,c.b);
    if(open>0){
        float a=.19*rainFall(p,float2(22,150),1350,34,1.3,.42,f.time)+.15*rainFall(p+91,float2(15,96),980,20,1.1,.34,f.time);
        a+=f.deck.x*.24*rainFall(p,float2(70,430),2350,84,1.9,.5,f.time);a*=open;a+=f.deck.x*.30*rainSplash(p,f.time);c.rgb=mix(c.rgb,float3(.67,.74,.84),saturate(a));
    }
    o.write(c,i);
}
