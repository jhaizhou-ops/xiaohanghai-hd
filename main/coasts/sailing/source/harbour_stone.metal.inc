    // 炮台的料，夹在 nearCraftF 里：石墙、砖、瓦、灰泥、石板地、草皮、碎石。u、v 都是米
    else if(m>=20&&m<=31){
        const float2 q=a.uv;const float aa=max(.0015f,.55*max(fwidth(q.x),fwidth(q.y)));
        const float3 wide=m==20||m==27?float3(.4):float3(noise.sample(tile,at*.031).rgb),mid=float3(noise.sample(tile,q*.21+wide.xy).rgb);
        const float4 pit=float4(craft.sample(aniso,q*float2(.31,.47),2));
        // 噪声图一粒约占 6/256：频率 .05 一粒半米，.005 一粒五米
        // 顺墙往下淌的黑水痕：粗细不一，成片地有、成片地没有，长短也不同，免得像挂了布帘
        float run=0.;
        if(side>=.4){
            const float broad=float(noise.sample(tile,float2(q.x*.037+.3,P.y*.0032)).g),thin=float(noise.sample(tile,float2(q.x*.13,P.y*.0061+.51)).r),where=float(noise.sample(tile,float2(q.x*.0051,P.y*.0043+.6)).b);
            run=smoothstep(.38,.62,.50*broad+.50*thin)*smoothstep(.28,.52,where);
        }
        const bool wallish=m<=21||m==23||m==24||m==26||m==27||m==29||m==30;if(wallish)base*=float3(a.wall);
        const float upright=smoothstep(.45,.9,side);
        gloss=.015;hard=22.;
        if(m==20){
            // 粗面方石：每皮高 .52，石块长短不一、错缝；四边打斜，灰缝凹进去
            const float h=.52,row=floor(q.y/h),k=finishSeed(row,7.),wd=1.05+.55*k;const float x=q.x/wd+k*3.1,cell=floor(x),id=finishSeed(cell,row+2.);
            const float2 e=float2(min(fract(x),1.-fract(x))*wd,min(fract(q.y/h),1.-fract(q.y/h))*h);const float g=min(e.x,e.y)+.012*(pit.r-.5);
            const float shown=1.-smoothstep(.05,.24,aa),joint=(1.-smoothstep(.012-aa,.024+aa,g))*shown,bevel=(1.-smoothstep(.02,.095+aa,g))*shown;
            const float2 to=float2(fract(x)<.5?-1.:1.,fract(q.y/h)<.5?-1.:1.)*(e.x<e.y?float2(1,0):float2(0,1));
            base*=mix(1.f,.77+.44*id,shown)*(.88+.40*(pit.r-.42));
            base=mix(base,base*float3(1.04,.97,.86),smoothstep(.55,.8,mid.g));
            slope=to*bevel*.75+shown*.55*(pit.ba-.5)+.55*(mid.gb-.5);
            base*=1.-.60*joint;ao*=1.-.35*joint;
        }else if(m==21){
            // 砖：近了看得见一块块和灰缝，远了只剩一片片深浅
            const float h=.082,l=.27,row=floor(q.y/h),x=q.x/l+.5*fmod(row,2.),id=finishSeed(floor(x),row);
            const float2 e=float2(min(fract(x),1.-fract(x))*l,min(fract(q.y/h),1.-fract(q.y/h))*h);const float g=min(e.x,e.y),shown=1.-smoothstep(.010,.055,aa);
            const float mortar=(1.-smoothstep(.004-aa,.009+aa,g))*shown;
            const float2 c2=floor(q/float2(.9,.42));const float lot=finishSeed(c2.x+finishSeed(c2.y,3.)*2.,c2.y);
            base*=mix(1.f,.74+.52*id,shown)*(.91+.18*lot)*(.80+.44*pit.r);
            base=mix(base,float3(.60,.555,.48),.62*mortar);
            base=mix(base,float3(.60,.52,.445),.46*smoothstep(.55,.82,wide.g+.35*(mid.b-.5)));        // 返碱、残灰
            slope=.4*(pit.ba-.5)+.4*(mid.gb-.5);
        }else if(m==22){
            // 筒瓦：一垄垄圆的，一片压一片，颜色有新有旧，瓦沟里发黑长苔
            const float w=.24,l=.40,x=q.x/w,col=floor(x),t=fract(x)*2.-1.,y=q.y/l+.4*finishSeed(col,1.),lap=fract(y),id=finishSeed(col,floor(y));
            const float shown=1.-smoothstep(.045,.16,aa),barrel=sqrt(max(0.f,1.-t*t));
            base*=mix(.90f,(.60+.52*barrel)*(1.-.34*smoothstep(.86,1.,lap)),shown)*mix(1.f,.72+.50*id,1.-smoothstep(.08,.30,aa));
            base=mix(base,float3(.50,.43,.34),.40*smoothstep(.52,.80,mid.g+.2*(id-.5)));
            base=mix(base,float3(.175,.185,.105),.50*smoothstep(.50,.72,wide.r+.25*(mid.r-.5))*(1.1-barrel));
            slope=float2(.95*t*shown,.22*shown*(lap-.5));ao*=.72+.28*mix(.8f,barrel,shown);
        }else if(m==23){
            // 灰泥：水渍、裂、掉了皮露出底下的砖
            const float off=smoothstep(.58,.62,.58*float(noise.sample(tile,q*.0093+.2).g)+.28*wide.g+.14*mid.r);
            base*=.86+.30*(mid.b-.3);base=mix(base,mix(float3(.37,.31,.25),base*.62,.35)*(.7+.6*pit.r),.75*off);slope=.35*(pit.ba-.5)+float2(0,.5*off*(1.-off));
        }else if(m==24){
            // 石板地：大小不一，缝里长草，走熟的地方磨亮
            const float h=.92,row=floor(q.y/h),k=finishSeed(row,5.),wd=.85+.8*k,x=q.x/wd+k*4.7,id=finishSeed(floor(x),row);
            const float2 e=float2(min(fract(x),1.-fract(x))*wd,min(fract(q.y/h),1.-fract(q.y/h))*h);const float g=min(e.x,e.y)+.03*(mid.r-.5),shown=1.-smoothstep(.05,.22,aa);
            const float joint=(1.-smoothstep(.014-aa,.032+aa,g))*shown;
            base*=mix(1.f,.80+.36*id,shown)*(.84+.40*(pit.r-.3));base=mix(base,mix(float3(.18,.165,.13),float3(.20,.235,.105),smoothstep(.4,.6,mid.g)),.78*joint);
            base=mix(base,float3(.25,.27,.135),.42*smoothstep(.56,.74,wide.b+.3*(mid.g-.5)));slope=.45*(pit.ba-.5)+.25*(mid.gb-.5);
        }else if(m==25){
            const float3 blade=float3(noise.sample(tile,q*float2(1.7,1.3)).rgb);const float3 tuft=float3(noise.sample(tile,q*float2(5.1,4.3)).rgb);base*=.50+.62*blade.g+.55*(tuft.r-.3);base=mix(base,float3(.37,.325,.215),.60*smoothstep(.44,.70,wide.g+.4*(blade.r-.5)));slope=1.7*(blade.gb-.5)+1.1*(tuft.gb-.5);gloss=.0;
        }else if(m==26){
            base*=.72+.60*pit.r;slope=1.2*(pit.ba-.5)+1.1*(mid.gb-.5);
        }else if(m==28){
            // 茅草、棕榈叶：一层压一层，草茎顺坡，底边毛糙
            const float3 stem=float3(noise.sample(tile,q*float2(5.3,.55)).rgb),fine=float3(noise.sample(tile,q*float2(13.,.9)).rgb);
            const float lay=fract(q.y/.46+.35*(mid.r-.5)),shown=1.-smoothstep(.06,.22,aa);
            base*=.52+.62*stem.r+.40*(fine.g-.35);base*=mix(1.f,.70+.42*lay,shown);base=mix(base,base*float3(.62,.66,.60),smoothstep(.45,.72,wide.g));
            slope=float2(1.3*(fine.g-.5)+.9*(stem.g-.5),.35*shown*(lay-.5));gloss=.006;
        }else if(m==29){
            // 夯土、三合土：一板一板夯出来的横层，雨水冲出沟，墙脚返潮
            const float lift=q.y/.38,g=abs(fract(lift+.06*(mid.r-.5)+.5)-.5)*.38,shown=1.-smoothstep(.03,.16,aa);
            base*=(.80+.36*mid.g)*(.90+.26*(pit.r-.42));base*=1.-.15*shown*smoothstep(.35,.6,mid.b)*(1.-smoothstep(.006,.024+aa,g));base*=.95+.10*finishSeed(floor(lift),2.)*shown+.05*(1.-shown);
            base=mix(base,base*float3(.70,.67,.62),.45*run*upright);
            // 掉了一层皮的地方，露出里头夹着碎石的粗土
const float shed=smoothstep(.53,.60,.62*float(noise.sample(tile,q*.0087+.37).b)+.26*float(noise.sample(tile,q*.031).g)+.12*float(noise.sample(tile,q*.13).r));
            base*=.90+.24*float(noise.sample(tile,q*.0061+.11).r);base=mix(base,base*float3(.86,.81,.74)*(.86+.26*pit.r),.75*shed);slope=(.55+.8*shed)*(pit.ba-.5)+.35*(mid.gb-.5)+float2(0.,.9*shed*(1.-shed));
        }else if(m==30){
            // 乱石：大小不一的石块拼着砌，缝是黑的
            const float2 c=q/float2(.66,.47)+.35*(mid.rg-.5),cell=floor(c),f=fract(c);float d1=9.,d2=9.,id=0.;
            const float2 near=step(.5,f)-1.;                       // 只看最近的四块
            for(int k=0;k<4;k++){const float2 g=near+float2(k&1,k>>1),w=cell+g;const float h=finishSeed(w.x,w.y),o_=fract(h*57.31);const float2 o=g+.5+.62*(float2(h,o_)-.5)-f;const float d=max(abs(o.x),abs(o.y))*.6+.4*length(o);if(d<d1){d2=d1;d1=d;id=fract(h*91.7);}else d2=min(d2,d);}
            const float shown=1.-smoothstep(.06,.26,aa),joint=(1.-smoothstep(.02,.10+aa,d2-d1))*shown;
            base*=mix(1.f,.70+.56*id,shown)*(.84+.44*(pit.r-.42));base=mix(base,base*float3(1.05,.98,.88),smoothstep(.5,.8,mid.g));base*=1.-.44*joint;ao*=1.-.30*joint;
            slope=.7*(pit.ba-.5)+.7*(mid.gb-.5)+shown*.5*(1.-smoothstep(.05,.35,d2-d1))*float2(f.x-.5,f.y-.5);
        }else if(m==31){
            // 石板瓦：小片平铺，错缝压着
            const float h=.21,w=.17,row=floor(q.y/h),x=q.x/w+.5*fmod(row,2.),id=finishSeed(floor(x),row),lap=fract(q.y/h),shown=1.-smoothstep(.03,.11,aa);
            const float gap=min(fract(x),1.-fract(x))*w;base*=mix(1.f,(.72+.50*id)*(1.-.40*smoothstep(.84,1.,lap))*(1.-.35*(1.-smoothstep(.004,.012+aa,gap))),shown)*(.90+.24*(mid.g-.3));
            base=mix(base,float3(.20,.215,.14),.34*smoothstep(.52,.74,wide.r+.2*(mid.r-.5)));slope=float2(.12*(id-.5),.16*(lap-.5))*shown;gloss=.07;hard=30.;
        }else{
            // 光面白石：柱、线脚、券石
            base*=(.90+.26*(pit.r-.42))*(.93+.16*mid.g);slope=.28*(pit.ba-.5)+.25*(mid.gb-.5);
        }
        // 白石晒雨的地方发白，避雨的地方结黑垢；水平的面落灰长苔
        const float pale=float(m==20||m==27||m==30);
        base=mix(base,float3(.225,.215,.195),pale*saturate(.60*run*upright+.62*(1.-smoothstep(.35,.82,ao)))*.62);
        base*=1.-(1.-pale)*float(m<=23||m==29)*.30*run*upright;
        base=mix(base,float3(.30,.29,.235),pale*(1.-upright)*.55*smoothstep(.38,.62,mid.g+.35*(pit.r-.42)));
        // 潮水：水线下长海草，往上一截湿，再上去一道盐霜
        if(P.y<3.2){
            const float line=P.y+.42*(mid.r-.5)+.30*(salt.g-.5);
            const float weed=1.-smoothstep(.18,.62,line),damp=1.-smoothstep(.45,1.15,line);
            base*=mix(1.f,.62,damp);base=mix(base,mix(float3(.085,.105,.048),float3(.135,.125,.07),smoothstep(.35,.65,mid.g)),.86*weed);
            base=mix(base,float3(.66,.645,.59),.34*exp(-6.*abs(line-1.22))*upright*smoothstep(.35,.7,mid.b+.2*pit.r));
            wet=max(wet,.85*damp);slope+=weed*1.2*(mid.gb-.5);
        }
    }else if(m==96){base=float3(.012);gloss=0.;ao=.3;}
