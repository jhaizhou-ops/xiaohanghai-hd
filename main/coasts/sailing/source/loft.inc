// 镜头随快慢升降（作者 2026-12-28）：一倍挂在船边，越快升得越高，最快时从高处往下看，两边的岸都在画面里。从头到尾是同一片海、同一条船，不切画面。
// 一个数 lofted97：0 在船边，1 最高。跟着倍率的对数走，所以画面里水和岸掠过的快慢大致不变。眼睛升到 Top 个单位高，地平线从画面上沿推出去，俯角跟着变大。
// 越高越省的那些画法都认 p.loft，见 sea.h 的 Params。
static constexpr double Top97=800;            // 最高时眼睛离水多少个海图单位
Lens97 hoist97;double lofted97=0;       // 升降的规矩在 lens.hpp
double lofting97()const{static const char *fix=getenv("LOFT");if(fix)return atof(fix);return duel||nav.berthed||nav.cameraRig.fixed?0:Lens97::height(nav.haste,nav.pace);}
// 高处的标记：港口、补给站、名胜、别家船队。样子在 loft.metal.inc
PS beaconPS;
float lift97=1;                                      // 眼睛比船边高几倍，上一张画的
struct Flown{float x,z,up,tall;} flown97[64];int flying97=0;      // 这一张里插着的旗：横、远、旗脚多高、杆多高（海图单位）。喊话的字照它让开
void beacons97(id<MTLRenderCommandEncoder> r){
    flying97=0;const float up=passage::smooth(.22,.55,lofted97);if(up<=0)return;
    [r setRenderPipelineState:beaconPS];[r setDepthStencilState:ztest];[r setCullMode:MTLCullModeNone];[r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setFragmentBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:elevations offset:0 atIndex:2];[r setFragmentTexture:light atIndex:0];
    const float unit=p.chart.z,ship=p.focus.y/unit;
    auto fly=[&](passage::V d,int kind,bool fresh,float code,float seat,simd_float3 ink){
        const float x=float(d.x)*p.world.z+float(d.y)*p.world.w+p.focus.x/unit,z=float(d.x)*p.world.w-float(d.y)*p.world.z+ship;if(z<ship*.35f||z>ship*4.2f||fabsf(x)>(slope()+.05f)*z)return;if(getenv("LOFT_LOG")&&p.frame%50==0)fprintf(stderr,"BEACON %d 横 %.0f 远 %.0f 船 %.0f 高 %.0f\n",kind,x,z,ship,up);
        const float tall=up*(kind==3?.105f:fresh?.175f:.125f)*powf(ship,.4f)*powf(z,.6f)/focal();if(flying97<64)flown97[flying97++]={x,z,seat,tall};
        const simd_float4 g[4]={{float(d.x),float(d.y),seat,tall},{p.windSea.x,p.windSea.y,float(p.t),code},{float(kind),float(fresh),up,0},{ink.x,ink.y,ink.z,0}};
        [r setVertexBytes:g length:sizeof g atIndex:1];[r setFragmentBytes:g length:sizeof g atIndex:1];
        [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:144 instanceCount:1 baseInstance:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:1 baseInstance:2];
    };
    for(int i=0;i<CHART_SITES;i++)if(i<97?!nav.shut[i]:true)fly(passage::rel(nav.sea.ports[i].town,nav.pos),i<97?0:2,!nav.discovered[i],i<97?fortOf[i].flag:0,0,simd_float3{});
    for(int s=0;s<SIGHTS;s++){const int k=sightMark(s);if(sights[k].done>0)fly(passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},nav.pos),1,!nav.charted[k],0,0,simd_float3{});}
    for(auto &q:marks104()){const unsigned c=TIE_INK[q.tie&7];auto lin=[&](int s){const float v=(c>>s&255)/255.f;return v*v*.8f;};fly(passage::rel(q.at,nav.pos),3,false,0,30,simd_float3{lin(16),lin(8),lin(0)});}
}
void raise97(float dt,unsigned frame){
    p.loft={1,0};hoist97.step(nav,lofting97(),dt,frame<=45||getenv("LOFT"),duel||nav.cameraRig.fixed);lofted97=hoist97.at;
    nav.cameraRig.aloft=lofted97;nav.roof=duel||getenv("LOFT")?1e9:hoist97.roof(nav.pace);
    static const bool tell=getenv("LOFT_LOG");if(tell&&frame>=45)fprintf(stderr,"LOFT %u %.3f %.2f %.2f %.3f %.1f %.1f %.2f %.3f %.3f %.0f %.2f %d %.3f\n",frame-45,lofted97,nav.haste,nav.speed,nav.time/90,nav.pos.x,nav.pos.y,nav.lastGap,nav.view,nav.course,min(9999.,nav.leash),lift97,nav.berthed?-1:nav.swing?int(passage::Pilot::Turning):int(nav.curb),CACurrentMediaTime());      // 倒数第二列是谁压着快慢（pilot.hpp 的 Curb），末一列是真时间，机器挤的时候一秒不到六十张
    lift97=1;if(lofted97<1e-4)return;
    const float low=p.eye,high=float(Top97)*p.scale/.699f,k=powf(high/low,float(lofted97)),t=float(lofted97),level=p.horizon+(-.27f-p.horizon)*t*t*(3-2*t)*.5f+(-.27f-p.horizon)*t*.5f;      // 高度按倍数升，地平线匀着往上推
    const float foot=p.horizon+1.015f*p.eye/p.focus.y;       // 船脚落在画面几分之几高
    const float to=foot+(.66f-foot)*t;p.focus.x*=powf(k,.4f)*(1-t);p.eye*=k;p.horizon=level;p.focus.y=p.distance=1.015f*p.eye/(to-level);
    lift97=k;p.loft.x=1/k;p.loft.y=passage::clamp(min(log2f(k)/log2f(1.25f),1+log2f(.8f*k)),0.f,2.f);      // 网格铺到 1920 再乘这几级，得盖过看得见的远近 1530k；所以 1.25 倍高就要粗一级，2.5 倍粗两级
}
