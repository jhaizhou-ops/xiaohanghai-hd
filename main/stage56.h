#pragma once
// Same event mapping for live play and the film soundtrack. Camera-relative
// pan, perspective and direct-to-diffuse ratio follow the actual shot.
struct Stage56 {
 using M=Mixer56;
 struct Source{
   float shot=-9,frame=-9,hit=-9,wet=-9,slap=-9,stoke=-9;
   int salvo=0,cracks=0,broken=0;
   float stress=0,flex=-9;
   bool warning=false,burst=false,echo=false,lit[3]{};float spent=99;
   int ending=0;
 } ship[Duel::Fight::Ships];
 struct{int told=0;float roar=-9,ring=-9;} melee114[Duel::Fight::Ships];
 int wash=0,quench=0;
 float creak=1.22f,prior=-1.f;
 unsigned seed=68123,events[M::N]{};
 float jitter(){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f;}
 void update(M &mix,const Duel::Fight &g,const Params &p,bool mute){
   float t=g.clock;
   if(t==prior)return;
   if(t<prior){mix.stop();*this=Stage56{};}
   float dt=prior<0?0.f:t-prior;prior=t;
   for(auto &h:ship)h.stress*=expf(-dt*1.35f);
   // Type order follows the six outfit slots, not the two ammunition keys.
   constexpr float throw57[6]={.85f,.93f,.65f,1.f,1.15f,.81f};
   constexpr float return57[6]={.27f,.29f,.14f,.32f,.395f,.165f};
   auto pan=[&](Duel::V pos){
      auto v=p.focus+(pos-g.b[0].at)*p.scale;
      return std::clamp(1.35f*v.x/std::max(12.f,v.y),-.79f,.79f);
   };
   auto play=[&](int key,float gain,float x,float pitch=1.f,float delay=0.f,float clear=.84f,int hull=-1,float send=0.f){
      if(!mute&&mix.play(key,gain,x,pitch,delay,clear,hull,send))++events[key];
   };
   // How far she is, and how much of her is left to hear at that distance.
   // The body resonance has two voices: our own ship, and all the others.
   auto range=[&](int k){return g.n==2?g.dist:Duel::len(g.b[k].at-g.b[0].at);};
   auto carry=[&](int k){return g.n==2?1.f:std::min(1.f,62.f/std::max(1.f,range(k)));};
   float speed=Duel::sat(Duel::len(g.b[0].vel)*.12f);
   float bow=.064f+speed*.061f;
   if(!mute){
      mix.ambience(M::BowL,bow,.018f);mix.ambience(M::BowR,.018f,bow);
      mix.ambience(M::Wind,.055f,.055f);
   }
   for(unsigned i=0;i<g.notes56;i++){
      auto &c=g.cues56[i];int k=c.ship;
      Source &s=ship[k];float x=pan(c.at);
      // The camera is between ships. Delay the other ship just enough
      // to cue range without moving an attack outside the animation.
      float far=k?Duel::sat(range(k)/66.f):0;const int hull=k?1:0;
      float clear=.86f-.60f*far,delay=.058f*far;
      float proximity=(1.f-.32f*far)*carry(k);
      int kind=std::clamp(c.weapon,0,5);
      if(c.kind==0){
         bool first=t-s.shot>1.1f;s.shot=t;
         if(first){
            s.salvo=0;
            play(M::Return,proximity*return57[kind],-x*.47f,1.36f-.4f*throw57[kind]+.12f*jitter(),delay+.094f,.39f);
            play(M::Fly,k?.176f:.094f,x*.12f,.92f+.13f*jitter(),delay+.18f,.62f);
         }
         float level=first?.84f:(s.salvo%3==0?.405f:.177f+.116f*jitter());
         // Lower and upper decks of the line ship have distinct beds.
         bool lower=!k&&c.index<12;
         float pitch=(lower?.932f:.987f)+.064f*jitter();
         int take=(s.salvo*3+c.index/2+int(t*.7f))&3;
         play(M::gunKey(kind,take),level*proximity*(.78f+.22f*throw57[kind]),x,pitch,
              delay+.006f*jitter(),clear,hull,(lower?.59f:.32f)*throw57[kind]);
         s.salvo++;
      }else if(c.kind==1||c.kind==2){
         bool spar=c.kind==2;
         bool lead=t-s.hit>.24f;s.hit=t;
         float waist=1.f-Duel::sat(fabsf(c.station)/14.f);
         float drive=(.72f+.28f*throw57[kind])*(.76f+.43f*waist);
         float gain=proximity*(lead?.565f:.175f+jitter()*.139f);
         play(spar?M::Chain:M::Oak+s.cracks++%4,gain,x,.79f+.34f*jitter(),delay,clear,
              hull,spar?.23f:drive*(1.31f+.18f*s.stress));
         if(!spar){
            s.stress=std::min(3.6f,s.stress+.73f*drive);
            if(t-s.frame>.46f){
               play(M::Frame,(k?.36f:.50f)*proximity,x,(k?1.03f:.83f)+.13f*jitter(),
                    delay+.023f,.73f,hull,1.31f);s.frame=t;
            }
            // Stress adds secondary wood give after a cluster, without
            // creating additional hits or replacing any previous ring.
            if(s.stress>1.62f&&t-s.flex>.34f){
               float press=std::min(1.f,s.stress*.41f);
               play(M::Strain+(c.station<0),press*proximity*(k?.31f:.48f),x*.84f,
                    (k?1.04f:.82f)+.12f*jitter(),delay+.064f,.76f,hull,1.57f);
               s.flex=t;
            }
         }
      }else if(t-s.wet>.14f){
         play(M::Splash,.34f*proximity,x,.81f+.35f*jitter(),delay,clear);s.wet=t;
      }
   }
   // 接舷混战：判一次磕一声（原作就是这条），刚打起来一阵喊杀，没分开以前金铁声不断
   for(int k=0;k<g.n;k++)if(!g.side[k]&&g.clash114[k]){
      const int j=g.held102[k];const float x=pan((g.b[k].at+g.b[j].at)*.5f),near=std::max(.34f,carry(k));auto &m=melee114[k];
      if(m.told!=g.clash114[k]){if(t-m.roar>2.2f){m.roar=t;play(M::Roar,.62f*near,x,.94f+.12f*jitter(),0,.9f);}m.told=g.clash114[k];play(M::Clash,.70f*near,x,.92f+.18f*jitter(),0,.95f);}
      if(t-g.clashAt114[k]<1.3f&&t-m.ring>.11f&&jitter()<.35f){m.ring=t;play(M::Steel,(.20f+.22f*jitter())*near,x+.2f*(jitter()-.5f),.86f+.36f*jitter(),0,.95f);}
   }
   // The others share one resonance and one fire bed: the loudest has it.
   float wet=0,split=0,wetAt=0,blaze=0,blazeAt=0;
   for(int k=0;k<g.n;k++){
      const int hull=k?1:0;
      auto &s=ship[k];float x=pan(g.b[k].at);
      auto &powder=g.blast54[k];auto &w=g.wreck[k];
      float far=k?Duel::sat(range(k)/68.f):0,delay=.051f*far;
      float direct=(1.f-.23f*far)*carry(k);
      float flooding=Duel::sat(.39f*w.load+.83f*Duel::ease51(2.5f,10.f,w.sink));
      float release=g.went(k)>0?.47f*Duel::ease51(.42f,1.1f,w.breakClock(g.went(k)))+.53f*Duel::ease51(1.64f,2.3f,w.breakClock(g.went(k))):0.f;
      if(!k){if(!mute)mix.structure(0,x*.81f,flooding,release);}
      else if(k==1||(flooding+release)*carry(k)>wet+split){wet=flooding*carry(k);split=release*carry(k);wetAt=x*.81f;}
      float heat=0;
      for(int n=0;n<6;n++)heat+=g.burn53[6*k+n].y;
      for(int m=0;m<3;m++){
         auto f=g.fuse54[3*k+m];heat+=.55f*f.y;
         if(f.x>=1&&!s.lit[m]){
            s.lit[m]=true;play(M::Canvas,.17f*direct,x,.82f+.31f*jitter(),delay);
         }
      }
      float fire=.285f*direct*Duel::sat(heat*.44f);
      if(!k){if(!mute)mix.ambience(M::FireA,fire*sqrtf(1-x),fire*sqrtf(1+x));}
      else if(k==1||fire>blaze){blaze=fire;blazeAt=x;}
      if(w.broken>s.broken){
         play(M::Mast,.59f*direct,x,.84f+.25f*jitter(),delay,.85f,hull,.98f);
         s.broken=w.broken;
      }
      bool prime=powder.age>=-.45f&&powder.age<0;
      if(prime&&!s.warning)play(M::Prime,.29f*direct,x);
      s.warning=prime;
      if(powder.age<s.spent)s.burst=s.echo=false;s.spent=powder.age;      // 又一处着了：再响一回
      if(powder.count&&!s.burst){
         s.burst=true;
         play(M::Vent,.91f*direct*powder.power,x,k?1.06f:.92f,delay,.86f,hull,1.83f);
         play(M::Strain,.49f*direct,x*.72f,k?1.08f:.78f,delay+.061f,.72f,hull,1.22f);
         play(M::Return,.37f,-x*.56f,.77f,.21f,.46f);
      }
      if(powder.echo&&!s.echo){
         s.echo=true;play(M::Deck,.91f*direct*powder.power,x,k?1.05f:.92f,delay,.84f,hull,1.47f);
         play(M::Fracture+1,.43f*direct,x*.84f,k?1.17f:.97f,delay+.104f,.70f,hull,1.4f);
      }
      if(w.sink<4.f&&t>=creak&&k==0){
         play(M::Creak,.046f+.047f*speed,x,.76f+.35f*jitter());creak=t+5.f+jitter()*5.f;
      }
   }
   if(!mute){
      mix.structure(1,wetAt,wet,split);
      mix.ambience(M::FireB,blaze*sqrtf(1-blazeAt),blaze*sqrtf(1+blazeAt));
   }
   if(g.mastImpacts52>wash){
      wash=g.mastImpacts52;
      for(int k=0;k<g.n;k++){
         float power=0;Duel::V at{};
         for(int m=0;m<3;m++){
            auto &v=g.poles52[3*k+m];
            if(t-v.rippleTime<.12f&&v.rippleStrength>power){power=v.rippleStrength;at=v.ripple;}
         }
         if(power>.095f&&t-ship[k].slap>.51f){
            play(M::Wash,.49f*power*carry(k),pan(at),.75f+.31f*jitter());ship[k].slap=t;
         }
      }
   }
   if(g.quenches53>quench){
      quench=g.quenches53;
      float closest=-5;int source=0;
      for(int i=0;i<6*g.n;i++)if(g.nextSteam53[i]>closest){source=i/6;closest=g.nextSteam53[i];}
      auto &s=ship[source];
      if(t-s.stoke>.41f){s.stoke=t;play(M::Steam,.22f*carry(source),pan(g.b[source].at),.78f+.31f*jitter());}
   }
   for(int k=0;k<g.n;k++){
      const float finish=g.went(k);if(finish<=0||finish>30.f)continue;
      const int hull=k?1:0;const float near=carry(k);auto &w=g.wreck[k];int &ending=ship[k].ending;
      float x=pan(g.b[k].at);
      float rate=k?1.04f:.84f;
      if(!ending){
         play(M::Founder,.43f*near,x,rate,0,.71f,hull,.55f);
         play(M::Creak,.29f*near,x,rate*.71f,.043f,.54f,hull,.84f);ending=1;
      }
      // Follow the same low-end and high-end release times as section52.
      for(int j=0;j<(w.cuts==3?2:w.cuts?1:0);j++)if(ending==1+j&&w.cutClock(finish)>=(j?1.64f:.42f)){
         float joint=w.tearX(j);
         float at=pan(g.b[k].at+g.b[k].f()*(joint*g.b[k].scale));
         play(M::Fracture+j,(k?.53f:.68f)*near,at,rate*(j?1.08f:.94f),0,.86f,hull,2.1f);
         play(M::Split,(k?.32f:.43f)*near,at,rate*(j?1.19f:.97f),j?.14f:.086f,.74f,hull,1.34f);
         ending++;
      }
   }
 }
};
