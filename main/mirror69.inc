// The mirror is a low-frequency colour source. The water, fresnel, foam,
// wetness and hull geometry are still evaluated for every presentation.
// Reuse the previous draw for one tick, or two on a stable wide fleet
// lens at 120 Hz. The wave normal and the reflective footprint stay live.
struct Mirror69 {
    struct Frame {
       simd_float2 focus{};
       float angle=0.f,scale=0.f;
       unsigned hull=0,rig=0,battery=0,identity=0,outfit=0;
       bool match(const Params& v){
          bool same=hull==v.hull && rig==v.rigFit && battery==v.batteries &&
              identity==v.identity && outfit==v.outfit && scale==v.scale &&
              fabsf(angle-v.yaw)<.0042f && simd_length(focus-v.focus)<.108f;
          *this={v.focus,v.yaw,v.scale,v.hull,v.rigFit,v.batteries,v.identity,v.outfit};
          return same;
       }
    } last[5]{};
    unsigned lens=0,sequence=0;
    simd_float4 light{};
    simd_float2 eye{};
    bool prime=true;
    unsigned phase=0;
    bool have=false,held=false,alternate=false,wide=false;
    simd_float4 brace{},fill{},reef{};
    const bool shadowTest=getenv("SHADOW_CHECK72")!=nullptr;
    const bool shadowFull=getenv("SHADOW_FULL72")!=nullptr;
    const bool test=getenv("MIRROR_CHECK69")!=nullptr;
    bool reuse(const Params& p,const Escort* mates,unsigned shot,bool allowed){
       if(!allowed){prime=wide;have=held=alternate=wide=false;phase=0;return false;}
       simd_float2 anchor={p.eye,p.horizon};
       simd_float4 key={p.orbit.x,p.orbit.y,p.overcast,p.climate.w};
       bool ok=p.frame==sequence+1 && shot==lens &&
          fabsf(eye.x-p.eye)<.058f && fabsf(eye.y-p.horizon)<.00038f &&
          simd_length(light-key)<.018f;
       ok&=last[0].match(p);
       for(int j=0;j<4;++j)ok&=last[j+1].match(mates[j].view);
       bool still=ok && simd_length(brace-p.brace-p.fend107)<.006f
           && simd_length(fill-p.fill)<.012f && simd_length(reef-p.reef)<.005f;
       brace=p.brace+p.fend107;fill=p.fill;reef=p.reef;
       // Split the five ship-space jobs into three batches: reflection,
       // two escort pairs. Refresh flagship shadows every second tick.
       // Prime all maps before entry. A gap invalidates all batches.
       bool next=shot==0 && still && !shadowFull && p.scale<.8f && p.dt<=.009f;
       bool fresh=next!=wide;
       if(next){
          phase=wide?(phase+1)%3:0;
          alternate=wide && !alternate;
          ok=phase!=0;
          have=held=false;
       }else{
          phase=0;
          alternate=held && still && !shadowFull;
          ok &= have;
          held=ok;have=!ok;
       }
       prime=fresh || !still;
       wide=next;lens=shot;sequence=p.frame;eye=anchor;light=key;
       return ok;
    }
} mirror69;
