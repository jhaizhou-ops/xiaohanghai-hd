// Track each station until its last exposed rail or overturned bottom
// crosses the datum. Once underwater, entrained air rises at that position,
// independent of the subsequently accelerating wreck and of the camera.
void gulp84(Duel::Fight& g,int k,Duel::V at,float size,float power){
 using namespace Duel;
 unsigned saved=g.dice;g.dice=g.cosmetic51;
 for(int i=0;i<5;i++){
    V spread=nose(6.2832f*g.random())*(.5f+1.3f*g.random());
    g.fx(Water,lift(at+spread*(.5f*size),.05f),lift(spread,(1.2f+2.6f*g.random())*(.5f+.6f*power))*sqrtf(size),.34f+.3f*g.random(),size*(.07f+.10f*g.random()));
 }
 g.cosmetic51=g.dice;g.dice=saved;
 auto &w=wrecks97[k];w.gulps[w.gulpCursor++%6]={at,g.gone[k],power};
}
// `out` as in Fate97: from the box on, two places in.
void sound82(int k,simd_float4* out){
 using namespace Duel;
 auto& g=*fight;
 auto &w=wrecks97[k];const float finish=g.gone[k];
 w.rising=0;
 if(finish>44.f)return;
 const float size=g.b[k].scale;
 V lower={1.e6f,1.e6f},upper=-lower;
 for(int j=0;j<7;j++){
    float x=(j-3)*4.45f;
    float deck=g.ship(k).deck;
    float beam=max(.62f,g.beam54(k,x,deck-.18f));
    auto a=g.place51(k,P{x,deck,-beam}),b=g.place51(k,P{x,deck,beam});
    if(a.y>b.y)std::swap(a,b);
    auto floor=g.place51(k,P{x,-1.36f,0});
    if(floor.y>b.y)b=floor;
    auto& v=w.vent[j];
    float clearance=b.y/size;
    // Filter the actual high-rail descent over a short physical time.
    // A repeated async sample contributes a zero step, never a second hit.
    float dt=finish-v.last;
    if(!v.time && dt>0){
       float closing=v.last>0?(v.clearance-clearance)/dt:0.f;
       v.rate+=(clamp(closing,-4.f,22.f)-v.rate)*(1.f-expf(-dt*8.5f));
       v.clearance=clearance;v.last=finish;
    }
    float footprint=Duel::sat((size*beam-.4f)/4.7f);
    float power=.67f+.24f*Duel::sat(beam/3.2f)+.21f*footprint;
    if(!v.time)v.impulse=(.24f+.76f*ease51(.2f,6.8f,v.rate))*(.64f+.48f*footprint);

    if(!v.time && clearance<=0.f){
       v.time=finish;v.center=.67f*b.xz+.33f*a.xz;
       if(g.log)fprintf(stderr,"PLUNGE83 %d %d %.4f %.4f %.4f\n",k,j,v.time,v.rate,v.impulse);
       if(g.log)fprintf(stderr,"VENT82 %d %d %.4f %.3f %.3f\n",k,j,v.time,v.center.x,v.center.y);
    }
    float age=v.time?finish-v.time:-1.f;
    V bubble=(v.time?v.center:b.xz)-track;
    out[3+j]={bubble.x,bubble.y,age,power};
    // A short, broken return crest rises after the void closes, not
    // at the same instant that the timber crossed the surface.
    // Match the inward-running lips in founder.inc. A broad, fast
    // section leaves more water to cross before it can be ejected.
    float closure=.28f+.26f*power*v.impulse;
    float rise=age-closure;
    if(rise>=0.f && rise<1.64f && v.impulse>.19f){
       w.rebound[w.rising++]={bubble.x,bubble.y,rise,v.impulse};
    }
    // Uneven intervals, widening as the hold empties.
    if(age>=0.f&&!w.gulpNext[j])w.gulpNext[j]=closure+1.3f*fmodf(.37f+j*.7548777f,1.f);
    if(age>w.gulpNext[j]&&w.gulpNext[j]&&age<15.f){
       float seed=fmodf(w.gulpNext[j]*7.31f+j*.618f,1.f);
       w.gulpNext[j]=age+.55f+1.5f*seed+.13f*age;
       V off=nose(6.2832f*seed+j)*(size*(.4f+2.6f*fmodf(seed*5.7f,1.f)));
       gulp84(g,k,v.center+off,size,(.35f+.6f*seed)*(1.f-age/19.f));
    }
    lower=simd_min(lower,bubble);upper=simd_max(upper,bubble);
 }
 int count=0;
 for(unsigned i=0;i<w.made;i++){
    auto &b=w.pieces[i];
    float press=b.wet*(1.f-ease51(b.life,b.life+.68f,b.age));
    if(press<.01f)continue;
    V origin=b.at-track;
    float load=press*(.33f+.50f*Duel::sat(simd_length(b.velocity)*.48f));
    out[18+count++]={origin.x,origin.y,b.size,load};
    lower=simd_min(lower,origin);upper=simd_max(upper,origin);
 }
 out[17].x=float(count);
 V mid=.5f*(lower+upper);
 out[2]={mid.x,mid.y,size,.5f*simd_length(upper-lower)+19.f*size};
}
