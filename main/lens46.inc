// Store the lens in flagship space (screen centre offset, range, eye,
// horizon). Keeping a moving origin lets the fleet sail through a handoff.
int mode46=-1;
float change46=0, reel46=0;
simd_float4 from46{}, last46{};

void lens46(float t,float dt,unsigned frame){
 if(count!=4){mode46=-1;return;}
 auto ease=[](float u){
    u=clamp(u,0.f,1.f);
    return u*u*(3.f-2.f*u);
 };
 auto blend=[](simd_float4 a,simd_float4 b,float u){return a+(b-a)*u;};
 bool initial=!frame||mode46<0;
 bool panorama=shot==0 && (wheelActive||frontDemo||room47>.001f);
 int state=panorama?22:shot;
 bool replay=shot==21 && turn46 && signalTime46>reel46 && signalTime46<=t;
 if(initial||mode46!=state||replay){
    from46=last46;
    change46=initial?1.f:0.f;
    reel46=initial?0.f:t;
    mode46=state;
 }
 if(change46<1.f)change46=min(1.f,change46+dt/2.6f);
 simd_float4 lens={p.focus.x,p.focus.y,p.eye,p.horizon};

 simd_float2 crossing{};
 if(shot==20){
    // Keep the original wake crossing composition, including direct
    // SHOT=20 captures. Only a live handoff needs a transition.
    auto& v=escorts[2].view;
    float s=unit(v.hull,fameOf(v));
    crossing=simd_float2{-.65f*s,27.8f*s+1.5f}-v.focus;
    lens={p.focus.x+crossing.x,p.focus.y+crossing.y,16.8f*s+1.2f,.077f};
 }else if(shot==21||panorama){
    float sec=t-reel46;
    auto ramp=[&](float a,float b){return ease((sec-a)/(b-a));};

    // Frame the actual turning formation. Allow for the changing extent
    // of a hull along the view axis as it swings from beam to quarter.
    float left=0,right=0,range=0;
    for(int j=-1;j<count;++j){
       const Params& v=j<0?p:escorts[j].view;
       simd_float2 at=v.focus-p.focus;
       float dx=v.scale*hypotf(20.f*cosf(v.yaw),5.f*sinf(v.yaw));
       float dz=v.scale*hypotf(19.f*sinf(v.yaw),5.f*cosf(v.yaw));
       left=min(left,at.x-dx);
       right=max(right,at.x+dx);
       range=max(range,dz-at.y);
    }
    float centre=-.5f*(left+right)-2.f*cosf(course);
    simd_float4 wide={centre,37.5f+range+3.6f*room47,30.7f+2.4f*room47,.057f};

    // A broadside of the leader, then the two ships on the near side.
    // Retain room for mastheads and the nearer end of each waterline.
    auto beside=[&](const Params& v,float lead,float space){
       float top=v.hull>=Chart::First?Chart::ship(v.hull).top:
                 Chart::oared(v.hull)?28.f:35.f;
       float eye=max(11.f,v.scale*(top+2.05f));
       float depth=v.scale*hypotf(19.f*sinf(v.yaw),5.f*cosf(v.yaw));
       float z=eye*1.28f+depth+space;
       auto at=v.focus-p.focus;
       return simd_float4{-at.x-lead*cosf(v.yaw),z-at.y,eye,.078f};
    };
    auto leader=beside(p,1.4f-2.4f*ramp(2.f,7.f),-.58f);
    auto wing=beside(escorts[0].view,1.7f-2.f*ramp(8.f,12.f),2.2f);
    auto rear=beside(escorts[2].view,2.4f,3.4f);
    lens=blend(wide,leader,ramp(1.4f,5.1f));
    float pass=ramp(5.8f,9.6f);
    lens=blend(lens,wing,pass);
    // Give the forward escort's rig space as it enters the foreground.
    lens+=simd_float4{0,5.f,1.2f,0}*(4.f*pass*(1.f-pass));
    lens=blend(lens,rear,ramp(10.8f,14.9f));
    lens=panorama?wide:blend(lens,wide,ramp(16.f,21.8f));
 }
 if(change46<1.f)lens=blend(from46,lens,ease(change46));
 last46=lens;
 if(shot!=20&&shot!=21&&!panorama&&change46>=1.f)return;

 // A shared translation preserves cam + focus for every vessel. Leave
 // the observer's foam atlas shift to the caller and oar shifts to formation.
 simd_float2 delta=shot==20&&change46>=1.f?crossing:lens.xy-p.focus;
 p.cam-=delta;
 auto apply=[&](Params& v){
    v.cam=p.cam;v.focus+=delta;v.distance=v.focus.y;
    v.eye=lens.z;v.horizon=lens.w;
 };
 apply(p);
 for(auto& ship:escorts)apply(ship.view);
}
