// Included in Duel::Fight. A single reserve of ready charges per ship.
// The six exposure histories compete for this reserve, never for the
// gunnery dice. Damage elsewhere cannot arm a cold, intact gun deck.
struct Powder54 {
   P local{};
   V origin{};
   float dose[6]{},age=99,power=0;
   int count=0,cell=-1,port=-1;
   bool echo=false,lit=false;
} blast54[Ships];
unsigned burstSeed54=214871;
void blastDebris54(int k,int phase,V wind){
   auto &p=blast54[k];auto &a=b[k];
   float side=p.local.z>0?1.f:-1.f;
   V normal=side*a.side(),along=a.f();
   float size=a.scale*p.power;
   P rim=place51(k,p.local)+lift(normal*(.42f*a.scale),0);
   P vent=rim+lift(-normal*(1.3f*a.scale),a.scale*(this->side[k]?1.54f:1.38f));
   unsigned saved=dice;dice=burstSeed54;
   if(!phase){
      // Brief spits leaking from the hot gun port.
      for(int n=0;n<5;n++)
        fx(Ember,rim,lift(a.vel+normal*(2+random()*4)+along*signedRandom(),1+3*random()),.28f+random()*.17f,size*.066f);
   }else{
      // First blow vents broadside, then the deck lifts and a second,
      // steeper shower emerges above the rail. Keep the core unobscured.
      bool echo=phase==2;
      P root=echo?vent:rim;
      V drift=a.vel+wind*.037f;
      flare84(root+P{0,1.4f,0},(echo?1.9f:3.f)*size,5.5f);
      fx(Glow,root,lift(a.vel,0),echo?.18f:.23f,size*(echo?5.2f:8.8f));
      for(int n=0;n<(echo?20:38);n++){
         bool chip=n%4==0;
         V out=normal*(echo?2+8*random():7+13*random())+along*signedRandom()*(echo?7.f:11.f);
         float rise=echo?10+10*random():1+12*random();
         P offset=lift(along*signedRandom()*.65f,.16f*signedRandom());
         float radius=chip?.17f+.32f*random():.056f+.076f*random();
         fx(chip?Chip:Ember,root+offset,lift(drift+out*size,rise*size),chip?2.7f:.32f+.71f*random(),size*radius);
      }
      for(int n=0;n<(echo?9:7);n++){
         V v=normal*(echo?2+3*random():7+4*random())+along*signedRandom()*3;
         // The white burst clears like any gun smoke. Only the soot lingers.
         bool white=n%3==2;
         puff84(white?Powder84:Soot84,root+lift(normal*size,.19f),lift(drift+v,echo?9+5*random():3+4*random()),
                white?1.3f+1.1f*random():7.5f+4.f*random(),size*(white?.8f:1.1f+.5f*random()),size*(white?1.9f+random():3.4f+2.f*random()),white?.8f:.62f);
      }
   }
   burstSeed54=dice;dice=saved;
}
// 炸开：船身一震，那一处的板裂开
void blow54(int k,V wind){
   auto &p=blast54[k];auto &w=wreck[k];auto &c=w.cell[p.cell/3][p.cell%3];
   p.age=0;p.count=1;p.origin=place51(k,p.local).xz;
   auto &r=reaction[k];float side=p.local.z>0?1.f:-1.f;
   float force=p.power*(this->side[k]?1.f:.69f),lever=p.local.x/8.f;
   // Momentum opposite the vent. The rig is pulled over after the hull.
   r.velocity+=Q{1.22f*side,-.24f*lever,-.31f*lever*side,-6.8f*side}*force;
   r.rate+=Q{-5.f*lever,20.f*side,22.f,2.8f}*force;
   // The structural effect is local, with no synthetic shot or HP event.
   w.powderHit(p.local,p.power);
   c.breach+=.12f*p.power;
   for(int n=0;n<w.used;n++){
      auto &hole=w.holes[n];
      if(hole.z*side>0.f&&fabsf(hole.x-p.local.x)<2.4f)
         hole.w=min(1.68f,hole.w+.31f*p.power);
   }
   blastDebris54(k,1,wind);
   if(log)fprintf(stderr,"BLAST54 %.4f %d %d %.3f %.3f %.3f %.3f\n",clock,k,p.cell,p.power,p.local.x,p.local.y,p.local.z);
}
// 一股火从舱口冲上甲板，哪一侧都看得见
void pillar54(int k,V wind){
   auto &p=blast54[k];auto &a=b[k];const float size=a.scale;const P root=place51(k,P{clamp(p.local.x,-11.f,11.f),ship(k).deck+.7f,p.local.z*.2f});
   unsigned saved=dice;dice=burstSeed54;const V drift=a.vel+wind*.05f;
   flare84(root+P{0,2.2f*size,0},4.4f*size,3.2f);
   fx(Glow,root+P{0,1.2f*size,0},lift(a.vel,3.f),.34f,11.f*size);fx(Flash,root,lift(a.vel,5.f),.16f,4.2f*size);
   for(int n=0;n<46;n++){const float up=9+17*random();fx(n%7?Ember:Chip,root,lift(drift+nose(6.2832f*random())*(1.f+5.f*random()),up),.7f+1.1f*random(),size*(n%7?.07f+.09f*random():.2f+.25f*random()));}
   for(int n=0;n<11;n++){const bool white=n%4==3;puff84(white?Powder84:Soot84,root+P{0,(.4f+.35f*n)*size,0},lift(drift+nose(6.2832f*random())*(1.2f+1.6f*random()),6.f+7.f*random()),white?1.5f+random():5.f+3.f*random(),size*(1.f+.4f*random()),size*(2.8f+1.8f*random()),white?.7f:.6f);}
   burstSeed54=dice;dice=saved;
}
// 炮台的火药着了（blaze117.h）：不等木头烧透，下一步就炸。挨着打中的地方找一门炮，没有炮就在打中的地方
void kindle54(int k,P hit){
   auto &p=blast54[k];p={};const int side=hit.z>0?1:0;p.cell=side*3+(hit.x>5?2:hit.x<-5?0:1);p.local=hit;float near=9;
   for(int g=0;g<guns(k);g++)if(const int n=2*g+side;mountedG(k,n)){const P m=pinG(k,n);if(const float d=fabsf(m.x-hit.x);d<near)near=d,p.port=n,p.local=m;}
   p.power=.95f;p.age=0;p.lit=true;
}
void blastStep54(int k,float dt,V wind){
   if(dt<=0)return;
   auto &p=blast54[k];auto &w=wreck[k];auto &a=b[k];
   if(p.lit){p.lit=false;blow54(k,wind);pillar54(k,wind);return;}
   if(p.count){
      p.age=min(99.f,p.age+dt);
      if(!p.echo&&p.age>=.13f){
         p.echo=true;
         if(w.sink>1.8f||place51(k,p.local).y<.08f)return;
         blastDebris54(k,2,wind);
         auto &r=reaction[k];float force=p.power*a.scale;
         r.rate.w+=2.2f*force;r.rate.z+=9.f*force;
         r.velocity.y-=.51f*force*p.local.x/8.f;
         r.rate.x-=6.f*force*p.local.x/8.f;
         if(log)fprintf(stderr,"ECHO54 %.4f %d %d\n",clock,k,p.cell);
      }
      return;
   }
   bool fresh=valid&&sampleAge<.12f&&wetTime53>=0&&clock-wetTime53<max(.13f,dt*3.25f);
   auto clear=[&](int idx){
      auto q=sample[k].ports[idx];
      return q.w>0&&q.w-q.z>.12f;
   };
   int candidate=-1,port=-1;
   float best=0;
   for(int j=0;j<6;j++){
      int i=k*6+j;
      auto &c=w.cell[j/3][j%3];auto &f=burn53[i];auto &probe=wet53[i];
      bool dry=fresh&&probe.w<-.08f&&probe.w> -100&&fabsf(probe.x-f.x)<1&&f.w<.14f;
      float fire=ease51(.25f,.73f,f.y)*ease51(.32f,.63f,c.heat);
      float exposed=ease51(.19f,.72f,c.breach);
      float damp=ease51(.20f,.56f,c.water);
      float supply=fire*exposed*(1-damp);
      float &dose=p.dose[j];
      bool safe=result||lost[k]||!dry||w.sink>1.5f||c.water>=.5f;
      if(!safe) dose+=dt*supply*(.58f+.42f*f.z);
      dose=max(0.f,dose-dt*((safe?1.6f:.16f*(1-fire))+.42f*damp));
      if(p.cell>=0&&p.cell!=j)continue;
      // The single battery has less ready powder exposed than the
      // two-decker. Neither may ignite before the frame burns through.
      if(safe||supply<.07f||!scorch53[i]||dose<(this->side[k]?7.65f:6.f))continue;
      // Match the damaged frame to an actual battery, upper deck first.
      // A primed charge cannot jump sideways to escape a passing crest.
      int idx=p.port;
      if(idx<0){
         float nearest=5.8f;
         for(int g=guns(k)-1;g>=0;g--){
            int n=2*g+j/3;
            if(!mountedG(k,n))continue;
            P mount=pinG(k,n);
            float distance=fabsf(mount.x-f.x);
            if(distance<nearest&&clear(n)){idx=n;nearest=distance;}
         }
      }
      if(idx>=0&&clear(idx)&&dose>best){candidate=j;port=idx;best=dose;}
   }
   if(candidate<0){
      if(p.cell>=0){
         if(log)fprintf(stderr,"DAMP54 %.4f %d %d\n",clock,k,p.cell);
         p.dose[p.cell]*=.68f;p.cell=p.port=-1;p.age=99;p.power=0;
      }
      return;
   }
   auto &c=w.cell[candidate/3][candidate%3];
   if(p.cell<0){
      p.cell=candidate;p.port=port;p.age=-.42f;
      p.local=pinG(k,port);
      p.power=(this->side[k]?.89f:1.03f)+.17f*sat(c.breach*.73f)-.24f*c.water;
      blastDebris54(k,0,wind);
      if(log)fprintf(stderr,"PRIME54 %.4f %d %d %.3f %.3f %.3f %.3f\n",clock,k,p.cell,p.power,p.local.x,p.local.y,p.local.z);
      return;
   }
   float prev=p.age;p.age+=dt;
   if(prev<-.16f&&p.age>=-.16f)blastDebris54(k,0,wind);
   if(p.age<0)return;
   blow54(k,wind);
}
