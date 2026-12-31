// One immutable instance per released timber bundle, in the moving water
// frame. Airborne spin gives way to wet drag and then to pitch and roll on
// the actual local sea. No CPU water readback is needed by this pass.
struct Timber52 {simd_float4 origin,shape,motion;};
PS ribPS52,ribWetPS83;
void drift52(float dt){for(int k=0;k<fight->n;k++)drift52(k,dt);}
void drift52(int k,float dt){
  using namespace Duel;
  auto &g=*fight;auto &own=wrecks97[k];
  auto &pieces52=own.pieces;auto &made52=own.made;auto &loose82=own.loose;
  if(!g.sinking(k)){
    loose82=made52=0;
    for(auto &q:own.ends)q=simd_float4{};
    return;
  }
  if(dt<=0||g.gone[k]>60.f)return;
  const float finish=g.gone[k];
  auto &h=g.wreck[k];auto &a=g.b[k];
  // Track the moving contact band of each chunk, including the section
  // that is still afloat when the central keel is already underwater.
  for(int j=0;j<3;j++){
    float x=(j-1)*12.77f;
    auto at=g.place51(k,P{x,g.side[k]?2.3f:2.95f,0});
    float wet=Duel::ease51(.36f,2.f,finish)*(1-Duel::ease51(3.6f,7.6f,fabsf(at.y)));
    own.ends[j]={at.x-track.x,at.z-track.y,wet,a.scale};
  }
  // An intact hull sheds loose deck planks from its low rail as it
  // floods. Pieces already awash have no airborne jump or impact jet.
  if(!h.cuts&&finish>.45f){
    for(unsigned j=0;j<7;j++){
       if(loose82&(1u<<j))continue;
       float seed=fmodf(.318f+j*.618f,1.f);
       float x=(float(j)-3.f)*4.35f,deck=g.ship(k).deck;
       float beam=g.beam54(k,x,deck-.14f);
       float side=(j%3==1?-1.f:1.f)*h.fallSide;
       auto point=g.place51(k,P{x,deck,side*beam});
       if(point.y>.14f*a.scale)continue;
       loose82|=1u<<j;
       V kick=a.side()*side*(2.4f+3.2f*seed)*a.scale+a.f()*(seed-.41f)*3.5f;
       pieces52[made52++]={point.xz,a.vel*.43f+kick,.08f,0,a.yaw+seed*4.8f,
            seed-.52f,a.scale*(.39f+.29f*seed),seed,13.f+seed*8.f,0,1};
       if(g.log)fprintf(stderr,"LOOSE82 %.4f %d %u %.2f\n",g.clock,k,j,x);
    }
  }
  constexpr float when[]={.89f,1.36f,1.55f,2.02f,2.61f,2.9f,3.6f,3.91f,4.46f,4.80f,5.01f,5.43f};
  while(h.cuts&&made52<(h.cuts==3?12u:6u)&&h.cutClock(finish)>=when[made52]){
    unsigned i=made52++;
    auto &piece=pieces52[i];
    float seed=fmodf(i*.618034f+.327f,1.f);
    float side=h.fallSide*((i%3==0)?1.f:-1.f);
    float x=h.tearX(i<6?0:1)+(seed-.5f)*2.72f;
    float deck=g.top34(k,x);
    auto at=g.place51(k,P{x,deck-.18f,side*.92f*g.beam54(k,x,deck)});
    V impulse=a.side()*side*(2.45f+seed*4.75f)+a.f()*(seed-.48f)*6.f;
    bool awash=at.y<=-.17f;
    piece={at.xz,a.vel+impulse,max(.1f,at.y),awash?0.f:1.4f+seed*2.7f,a.yaw+(seed-.5f)*1.14f,
          (i%2?-1:1)*(.7f+seed),a.scale*(.50f+.37f*seed),seed,13.f+seed*7.f,0,awash?1.f:0.f};
    if(g.log)fprintf(stderr,"TIMBER52 %.4f %d %u %.2f %.2f\n",g.clock,k,i,x,side);
  }
  for(unsigned i=0;i<made52;i++){
    auto &q=pieces52[i];if(q.age>q.life+3)continue;
    q.age+=dt;
    if(q.wet==0){
       q.vertical-=11.2f*dt;q.height+=q.vertical*dt;
       if(q.height<.16f){q.wet=.001f;q.height=.12f;}
    }else{
       q.wet=min(1.f,q.wet+dt*3.5f);
       V ebb=p.windSea.xy*.017f+a.side()*(.29f*sinf(.87f*q.age+17.f*q.seed));
       q.velocity+=(ebb-q.velocity)*(1-expf(-dt*(.89f+.49f*q.seed)));
       q.spin*=expf(-dt*1.43f);
    }
    q.at+=q.velocity*dt;
    q.heading+=(q.spin+.075f*sinf(q.age*1.41f+q.seed*20.f))*dt;
  }
}
void drawTimbers52(id<MTLRenderCommandEncoder> r,bool wet=false){for(int k=0;k<fight->n;k++)drawTimbers52(k,r,wet);}
void drawTimbers52(int k,id<MTLRenderCommandEncoder> r,bool wet){
 auto &pieces52=wrecks97[k].pieces;const unsigned made52=wrecks97[k].made;
 if(!made52)return;
 Timber52 pieces[12];unsigned n=0;
 for(unsigned i=0;i<made52;i++){
   const auto &j=pieces52[i];if(j.age>j.life+3.f)continue;
   float s=p.scale*j.size;
   auto c=p.focus+(j.at-track)*p.scale;
   float dive=Duel::ease51(j.life,j.life+3.f,j.age);
   float tip=(1.f-j.wet)*j.age;
   pieces[n++]={{c.x,c.y,j.height*p.scale,dive*9.f*s},
       {s,float(i%3!=1),cosf(j.heading),sinf(j.heading)},
       {tip*(j.seed-.5f)*3.4f+dive*.41f,tip*4.8f+.23f*sinf(j.age*3.3f+j.seed*14.f),j.seed,j.wet}};
 }
 if(!n)return;
 [r setDepthStencilState:ztest];[r setRenderPipelineState:wet?ribWetPS83:ribPS52];
 [r setVertexBytes:&p length:sizeof(p) atIndex:0];
 [r setVertexBytes:pieces length:n*sizeof(Timber52) atIndex:1];
 [r setVertexTexture:dis atIndex:0];[r setVertexTexture:seen86 atIndex:1];
 [r setFragmentBytes:&p length:sizeof(p) atIndex:0];
 [r setFragmentTexture:noise atIndex:0];
 if(wet){[r setFragmentTexture:dis atIndex:3];[r setFragmentTexture:seen86 atIndex:6];}
 [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:216 instanceCount:n];
}
// Follow muzzle flash and the hottest still-exposed deck bay. The water
// pass distorts the reflected light by the actual short-wave normal.
void glints52(){
 auto &g=*fight;int lit=0;
 for(int k=0;k<g.n;k++){
   auto &h=g.hp[k];auto &w=g.wreck[k];
   Duel::P local{};
   float weight=0,heat=0;
   for(int j=0;j<3;j++)for(int side=0;side<2;side++){
      auto &c=w.cell[side][j];
      auto fire=g.burn53[k*6+side*3+j];float q=fire.y*fire.y;
      local+=q*Duel::P{fire.x,g.side[k]?3.5f:4.85f,side?3.2f:-3.2f};
      weight+=q;heat=max(heat,fire.y);
   }
   local/=max(.001f,weight);
   float energy=heat*(.68f+.12f*sinf(17*g.clock+3*k));
   if(h.hit>.23f){local=h.lastHit;energy=max(energy,h.hit*2.1f);}
   if(h.flash>.01f){local=h.lastGun;energy=max(energy,12.f*h.flash);}
   float flash=view97(k).blastInfo54.y;
   if(flash>.04f){local=g.blast54[k].local;energy=max(energy,flash*4.1f);}
   auto pt=g.place51(k,local);
   auto centre=pt.xz-track;
   float shine=energy*Duel::ease51(-.28f,1.f,pt.y);
   if(shine>=.025f)p.glint52[lit++]={centre.x,centre.y,shine,pt.y};
 }
 if(lit<seats97)p.glint52[lit]={};
}
