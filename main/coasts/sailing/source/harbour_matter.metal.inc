// 船、炮台、码头共用的几样料：木板、码头条石。u、v 都是米
inline float finishSeed(float a,float b){float3 q=fract(float3(a,b,a)*.1031+float3(.13,.71,.37));q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
// 木板：长短错开的板、捻缝、木钉、每块板自己的纹理和深浅
struct Boarded {float tone;float2 slope;float gap,age,worn,key;};
inline Boarded boarded(texture2d_array<half> craft,float2 m,float width,float span0,float side,float wear){
    float across=m.y/width,row=floor(across),h=finishSeed(row,side),span=span0*(.78+.62*h);
    float zone=m.x/span+h*7.3,cell=floor(zone),key=finishSeed(row+3.,cell+24.),off=finishSeed(cell+31.,row+20.);
    float4 oak=woodGrain(craft,m,key,off),pitch=float4(craft.sample(aniso,m*float2(.146,.296),1));
    float2 edge=abs(fract(float2(zone,across)+.5)-.5)*float2(span,width);
    float aa=max(.0012f,.55*max(fwidth(m.x),fwidth(m.y)));
    float shown=1.-smoothstep(.022,.13,aa),cut=min(edge.x,edge.y)+.004*(pitch.r-.5);
    float gap=(1.-smoothstep(.0045-aa,.0085+aa,cut))*shown;
    float2 pin=float2(edge.x-.06,abs(edge.y-width*.26));
    float peg=(1.-smoothstep(.010-aa,.017+aa,length(pin)))*(1.-smoothstep(.008,.045,aa));
    float lip=fract(across+.5)-.5;
    float age=mix(.5f,.65f*key+.35f*off,shown);
    float value=1.+1.20*(oak.r-.505)+.42*(pitch.r-.51)-.20*exp(-edge.x*9.)*(.35+.65*off)*shown;
    value*=(1.-.60*gap)*(1.-.42*peg);
    float2 slope=(oak.ba-.5)*float2(.49,.64);
    slope.y+=2.6*lip*saturate(1.-4.*abs(lip))*shown;
    return {max(.14f,value),slope*(1.-.45*wear),gap,age,float(saturate(.18+.62*pitch.g+.5*(oak.g-.5))),key};
}
// 码头的石头。墙：一皮皮长短不一的条石，边角磨圆，压顶一道大石；台面：石板，车辙、积水、缝里的草。
// 返回乘在底色上的深浅，slope 是面上的起伏，wet 是潮
struct Quayed {float3 tone;float2 slope;float wet;};
inline Quayed quayStone(float2 q,bool wall,float height,float top,float seed,texture2d<half> noise,texture2d_array<half> skins,float3 base){
    const float aa=max(.003f,.55*max(fwidth(q.x),fwidth(q.y)));Quayed o;o.slope=0.;o.wet=0.;
    const float3 wide=float3(noise.sample(tile,q*.047+seed*.31).rgb),mid=float3(noise.sample(tile,q*.23+wide.xy*.7).rgb);
    const float4 pit=float4(skins.sample(tile,q/1.9,7u,bias(.2)));
    const bool cap=wall&&top<.36;const float h=wall?(cap?.36:.50):.82,y=wall?(cap?top:height+4.):q.y,row=cap?-7.:floor(y/h),k=finishSeed(row,seed+3.),wd=wall?(cap?1.7:.95+.75*k):.80+.75*k;
    const float x=q.x/wd+k*5.3,cell=floor(x),id=finishSeed(cell,row+seed);const float2 e=float2(min(fract(x),1.-fract(x))*wd,min(fract(y/h),1.-fract(y/h))*h);
    const float g=min(e.x,cap?1.:e.y)+.016*(mid.r-.5),shown=1.-smoothstep(.06,.26,aa),joint=(1.-smoothstep(.012-aa,.030+aa,g))*shown,edge=(1.-smoothstep(.02,.10+aa,g))*shown;
    const float2 to=(e.x<e.y||cap?float2(fract(x)<.5?-1.:1.,0.):float2(0.,fract(y/h)<.5?-1.:1.));
    o.tone=mix(1.f,.80+.40*id,shown)*(.74+.44*pit.r*1.4)*(.86+.30*mid.g);o.tone=mix(o.tone,o.tone*float3(1.05,.97,.86),smoothstep(.5,.75,mid.b));
    o.slope=shown*(to*edge*.7+.9*(pit.ba-.5))+.5*(mid.gb-.5);o.tone*=1.-.52*joint;
    if(wall){
        const float run=smoothstep(.40,.72,float(noise.sample(tile,float2(q.x*.33,height*.045+seed*.17)).g)+.3*(mid.r-.5));
        o.tone*=1.-.34*run*smoothstep(.2,1.2,top);if(cap)o.tone*=1.14;
        const float line=height+.36*(mid.r-.5)+.26*(wide.g-.5),weed=1.-smoothstep(.22,.78,line),damp=1.-smoothstep(.5,1.35,line);
        o.tone*=mix(1.f,.60,damp);o.tone=mix(o.tone,mix(float3(.085,.108,.050),float3(.15,.14,.08),smoothstep(.35,.65,mid.g))/max(base,float3(.05)),.85*weed);
        o.tone+=.26*exp(-6.*abs(line-1.45))*smoothstep(.4,.7,mid.b)*(1.-weed);o.wet=damp;
    }else{
        const float rut=exp(-30.*pow(abs(abs(q.y-.4)-.62),2.))*smoothstep(.35,.6,wide.r),grass=joint*smoothstep(.42,.62,mid.g),pool=smoothstep(.40,.66,float(noise.sample(tile,q*.021+seed*.11).g)+.10*(mid.r-.5));
        o.tone*=1.-.16*rut;o.tone=mix(o.tone,float3(.20,.235,.11)/max(base,float3(.05)),.6*grass);o.tone*=1.-.24*pool;o.wet=.40*pool;
        o.tone*=1.-.22*smoothstep(.45,.7,wide.g);
    }
    return o;
}
// 码头上的家什：板条箱、桶、木架、绳、麻袋、铁件。kind 见 terrace.metal.inc 的 goodsKind
inline float3 goodsMatter(uint kind,float2 uv,float seed,float3 base,texture2d_array<half> craft,texture2d<half> noise,thread float2& slope){
    const bool stick=uv.y<0.;const float2 q=float2(uv.x-1.,stick?-uv.y-1.:uv.y-1.)+float2(seed*3.1,0.);const float3 dirt=float3(noise.sample(tile,q*.31+seed).rgb);slope=0.;
    if(kind==0u){
        if(stick){const float4 oak=woodGrain(craft,q*float2(.8,1.7),seed,fract(seed*7.3));slope=(oak.ba-.5)*float2(.5,.6);return mix(base,float3(.52,.475,.40),.22*dirt.g)*max(.25f,1.+1.25*(oak.r-.505)+.35*(dirt.r-.5));}
        const Boarded w=boarded(craft,q,.185,2.1,seed*31.,dirt.r);slope=w.slope;base*=mix(float3(.74,.70,.66),float3(1.22,1.17,1.10),w.age);return mix(base,float3(.52,.475,.40),.22*dirt.g)*w.tone*(1.-.20*smoothstep(.55,.75,dirt.b));
    }
    if(kind==1u){                                                   // 绳、麻布、草席
        const float4 weave=float4(craft.sample(aniso,q*float2(2.4,3.),3));if(stick){const float t=q.x*24.+q.y*30.,aa=fwidth(t);return base*(1.-.30*(1.-smoothstep(.2,.9,aa))*(.5+.5*sin(6.283*t)));}
        slope=.16*(weave.ba-.5)+.6*(dirt.gb-.5);return base*(.88+.7*(weave.r-.53)+.30*(dirt.r-.42));
    }
    if(kind==2u){const float4 forge=float4(craft.sample(aniso,q*float2(.5,.7),2));const float rust=smoothstep(.42,.85,forge.g+.3*(dirt.g-.5));slope=.3*(forge.ba-.5);return mix(base*(.75+.5*forge.r),float3(.27,.135,.075),.55*rust);}
    const float4 pit=float4(craft.sample(aniso,q*float2(.6,.8),2));slope=.3*(pit.ba-.5);return base*(.82+.36*pit.r)*(.88+.24*dirt.g);
}
// 城防的墙料。kind：0 条石 1 乱石 2 砖 3 夯土抹灰 4 凿光的石头（包角、线脚、垛顶） 5 铺地石板。
// q 是墙面上的米数（y 向下为正），below 离墙顶多远，up 离墙脚多高。返回颜色，slope 是起伏
inline float3 fortMatter(uint kind,float2 q,float below,float up,float seed,float3 base,texture2d_array<half> craft,texture2d<half> noise,thread float2& slope){
    const float aa=max(.003f,.55*max(fwidth(q.x),fwidth(q.y)));q+=float2(seed*37.,0.);
    const float3 wide=float3(noise.sample(tile,q*.031+seed).rgb),mid=float3(noise.sample(tile,q*.21+wide.xy).rgb);const float4 pit=float4(craft.sample(aniso,q*float2(.31,.47),2));
    if(kind==5u){
        const float h=.95,row=floor(q.y/h),k=finishSeed(row,5.),wd=.85+.8*k,x=q.x/wd+k*4.7,id=finishSeed(floor(x),row);
        const float g=min(min(fract(x),1.-fract(x))*wd,min(fract(q.y/h),1.-fract(q.y/h))*h)+.03*(mid.r-.5),shown=1.-smoothstep(.05,.30,aa),joint=(1.-smoothstep(.014-aa,.036+aa,g))*shown;
        base*=mix(1.f,.80+.36*id,shown)*(.84+.40*(pit.r-.3));base=mix(base,mix(float3(.16,.145,.115),float3(.17,.20,.09),smoothstep(.4,.6,mid.g)),.75*joint);
        base=mix(base,float3(.23,.245,.13),.45*smoothstep(.54,.74,wide.b+.3*(mid.g-.5)));slope=.45*(pit.ba-.5)+.25*(mid.gb-.5);return base;
    }
    slope=.5*(pit.ba-.5)+.5*(mid.gb-.5);
    // 顺墙往下淌的黑水痕，从线脚底下起，越往下越淡
    const float run=smoothstep(.42,.70,float(noise.sample(tile,float2(q.x*.052,q.y*.0041+seed)).g)+.12*(wide.r-.5))*(kind==4u?.5:smoothstep(-.1,.35,below)*exp(-.13*max(0.f,below)));
    if(kind==0u||kind==1u){
        float shown,joint,id,lip=0.;
        if(kind==0u){                                                // 条石，每皮高 .55，长短错缝
            const float h=.52,y=q.y/h+.30*sin(q.y*1.9+seed*9.)+.16*sin(q.y*4.7),row=floor(y),k=finishSeed(row,seed+7.),wd=.70+.95*k,x=q.x/wd+k*3.1;id=finishSeed(floor(x),row+2.);shown=1.-smoothstep(.06,.34,aa);
            const float2 e=float2(min(fract(x),1.-fract(x))*wd,min(fract(y),1.-fract(y))*h);const float g=min(e.x,e.y)+.02*(pit.r-.5);
            joint=(1.-smoothstep(.012-aa,.032+aa,g))*shown;const float bevel=(1.-smoothstep(.02,.11+aa,g))*shown;
            slope+=(e.x<e.y?float2(fract(x)<.5?-1.:1.,0.):float2(0.,fract(y)<.5?-1.:1.))*bevel*.8;
        }else{                                                       // 乱石，大小不一，缝里抹灰
            const float2 c=q/float2(.74,.46)+.30*(mid.rg-.5),cell=floor(c),f=fract(c),n0=step(.5,f)-1.;float d1=9.,d2=9.;id=0.;shown=1.-smoothstep(.07,.36,aa);
            for(int k=0;k<4;k++){const float2 g=n0+float2(k&1,k>>1),w=cell+g;const float h=finishSeed(w.x,w.y),h2=fract(h*57.31);const float2 o=g+.5+.62*(float2(h,h2)-.5)-f;const float d=max(abs(o.x),abs(o.y))*.6+.4*length(o);if(d<d1){d2=d1;d1=d;id=fract(h*91.7);}else d2=min(d2,d);}
            joint=(1.-smoothstep(.02,.11+aa,d2-d1))*shown;lip=.12;
        }
        base*=mix(1.f,(kind==1u?.82:.76)+(kind==1u?.34:.46)*id,shown)*(.86+.42*(pit.r-.42));base=mix(base,base*float3(1.05,.97,.85),smoothstep(.5,.8,mid.g));
        base=mix(base,kind==1u?mix(base*.5,float3(.42,.39,.33),.35):base*.42,joint*(.85-4.*lip));
        // 补过的墙：一块颜色浅、砌得新的
        base=mix(base,base*1.18+.02,.7*smoothstep(.57,.61,float(noise.sample(tile,q*.0071+.4).r)+.10*(wide.g-.5)));
    }else if(kind==2u){
        const float h=.095,l=.30,row=floor(q.y/h),x=q.x/l+.5*fmod(row,2.),id=finishSeed(floor(x),row),shown=1.-smoothstep(.012,.07,aa);
        const float g=min(min(fract(x),1.-fract(x))*l,min(fract(q.y/h),1.-fract(q.y/h))*h);const float2 c2=floor(q/float2(1.1,.48));const float lot=finishSeed(c2.x+finishSeed(c2.y,3.)*2.,c2.y);
        base*=mix(1.f,.74+.52*id,shown)*(.86+.28*lot)*(.80+.44*pit.r);base=mix(base,float3(.46,.42,.36),.60*(1.-smoothstep(.005-aa,.011+aa,g))*shown);
        base=mix(base,float3(.46,.40,.335),.40*smoothstep(.55,.82,wide.g+.35*(mid.b-.5)));
    }else if(kind==3u){                                              // 抹灰的墙：灰皮斑驳，脱落处露出石头，墙脚掉得多
        const float off=smoothstep(.61,.65,.58*float(noise.sample(tile,q*.0093+.2).g)+.28*wide.g+.14*mid.r+.12*exp(-.5*up));
        const float row=floor(q.y/.42),x=q.x/.8+.37*row,id=finishSeed(floor(x),row),g=min(min(fract(x),1.-fract(x))*.8,min(fract(q.y/.42),1.-fract(q.y/.42))*.42),shown=1.-smoothstep(.05,.26,aa);
        const float3 raw=mix(base,float3(.36,.31,.245),.6)*mix(1.f,.70+.5*id,shown)*(1.-.45*shown*(1.-smoothstep(.02,.05+aa,g)));
        base*=(.88+.30*(mid.b-.35))*(.92+.22*(wide.r-.4));base=mix(base,raw,.85*off);slope+=float2(0.,1.2*off*(1.-off));
    }else{                                                           // 凿光的石头：细缝，块块深浅略有不同
        const float h=.62,row=floor(q.y/h),x=q.x/1.15+.5*fmod(abs(row),2.),id=finishSeed(floor(x),row),shown=1.-smoothstep(.04,.22,aa),g=min(min(fract(x),1.-fract(x))*1.15,min(fract(q.y/h),1.-fract(q.y/h))*h);
        base*=(.86+.34*(pit.r-.42))*(.88+.26*mid.g)*mix(1.f,.88+.22*id,shown)*(1.-.42*shown*(1.-smoothstep(.006-aa,.018+aa,g)));
    }
    base*=1.-(kind==4u?.30:kind==3u?.27:.46)*run;
    // 墙脚：返潮、青苔、溅上来的泥
    if(kind!=4u){const float line=up+1.1*(mid.r-.45)+.6*(wide.g-.5),damp=1.-smoothstep(.1,1.9,line);base*=mix(float3(1.),float3(.80,.80,.72),damp);base=mix(base,float3(.150,.160,.080),.42*(1.-smoothstep(-.3,.7,line))*smoothstep(.40,.64,mid.g));}
    base*=1.13;
    // 缝里、线脚下长出来的草
    base=mix(base,float3(.115,.150,.055),.7*smoothstep(.71,.77,float(noise.sample(tile,q*.43+3.1).g)+.10*(pit.r-.5))*(kind==4u?.4:1.)*exp(-.35*abs(below-.6)));
    return base;
}
