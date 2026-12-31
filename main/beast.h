// A fight with a beast of the sea. It has seat 1 to itself: what aims, scores
// and settles goes by that seat as ever, but it has no guns, no crew and no
// timbers. Figures are the original's; see qa/寻宝.
bool beast=false;
Shark::Swim fish;
int kin=0xcc;bool calmly=false,departed=false;                // which of the four; a trial where nobody fires; a whale left alone long enough
int hide=500;                                                 // points it can take
int harsh()const{return kin==0xca?5:kin==0xcb?4:kin==0xcd?10:1;}
int kindred()const{return kin==0xca?1:kin==0xcb?2:kin==0xcd?3:0;}
int nips=0,torn=0;                                             // bites, and the points they cost
std::string carved;float eaten=0;                              // the figurehead she carries, and when it went
V shoal{};
bool finned(int k)const{return beast&&k==1;}
// Three to five points a bite, halved, and now and then half as much again.
int nip(){
 int r=3+cast102(3),points=r/2;if(cast102(100)<harsh())points+=r/4;return points;
}
void rouse(V at,V f,int side){hide=kin==0xca?800:kin==0xcb?600:kin==0xcd?999:500;fish.place(at,f,side,kin);
 // Every tooth by its point, and the lips by what lies between them.
 if(kin!=0xcb){const auto form=Shark::shape(kin);unsigned k=0;for(auto &v:form.points){const int part=v.part&7;const bool tip=part==Shark::Tooth&&v.u>.7f;if(v.s>.26f||(!tip&&(part!=Shark::Skin||(k++)%(v.s<.07f?6:23))))continue;
   if(tip&&!fish.feelers.empty()){auto &w=fish.feelers.back();if(fabsf(w.s-v.s)+fabsf(w.y-v.y)+fabsf(w.z-v.z)<.004f)continue;}
   fish.feelers.push_back({v.s,v.y,v.z,bool(v.part&8),bool(v.part&16),tip});}if(log)fprintf(stderr,"FEELERS %zu\n",fish.feelers.size());}
}
// 海怪和船同一本账，照原版（dd060 里 dd458 那一支）：它自己游自己的，朝着旗舰去，不跟着船速走。节拍三拍一格（177da0），四格一段，几段一轮：
// 头三段每拍冲 0 到 rush-1，后几段只挪 0 到 19，单位都是 1/128 格。平均下来鲨鱼 39.5、怪鱼 24.5、大墨鱼 15.5、白鲸 43，帆船是 110 到 360，顶风才 32。
// 两边中心离得比两个身量还近才算贴上（dfa50，十四到十六格）。贴着的时候六十拍判六回，回回都咬：它那一轮三回，旗舰那一轮三回（df4e0）。
static constexpr int round128[4]={6,5,5,8},rush128[4]={80,40,120,200};
int who128()const{return kin==0xca?0:kin==0xcb?1:kin==0xcd?3:2;}
float gait128(int most)const{return (most-1)*.5f*unit112()*brisk112();}                  // 一拍 0 到 most-1，折成我们的单位每真秒
float mean128()const{const int w=who128();return (3*gait128(rush128[w])+(round128[w]-3)*gait128(20))/round128[w];}
float touch128()const{return sqrtf(float(breadth111(0)+121))*span102;}
// 咬多久、一阵子掉多少，照原函数真咬出来的数定（d2960、d3280 各跑 60 局取平均，走查是 HP_TEST 的 gnaw，表在 交接/交付/海战.md）：
// 它一停一冲，转弯又慢，贴着的拍数只有一部分。船停着差不多回回咬得到；船快到和它差不多，只剩六成；船比它快，滑开六格就松口，追不回来。
// 画面上两秒多一口，这一口顶这段时间里该判的几回
float slip128=0,due128=0,urged128=-99;
// 海怪冒头时船正在赶路，照直开三秒就出了战场，什么都没看见。所以先收住：玩家一打舵就走，不动就等它扑上来、最多十二秒，再自己起帆。没惹它的白鲸跟得上，不用等
bool hove128=false;float laid128=0;
void heave128(float yaw,bool open){
 if(open){hove128=beast&&fish.w0.id==kin&&fish.roused;laid128=yaw;return;}
 if(hove128&&(result||clock>12||fabsf(remainderf(yaw-laid128,2*pi))>.05f||fish.mood==Shark::Lunge||fish.mood==Shark::Hold))hove128=false;
}
bool gripped128()const{return beast&&!fish.dead()&&(fish.mood==Shark::Lunge||fish.mood==Shark::Hold||(fish.mood==Shark::Dive&&fish.age<1.6f));}
void cling128(float dt){
 if(fish.mood!=Shark::Lunge&&fish.mood!=Shark::Hold){slip128=due128=0;fish.clings=false;return;}
 const float v=simd_length(b[0].vel),mean=mean128();slip128+=max(0.f,v-mean)*dt;fish.clings=slip128<6*span102;
 if(fish.clings)due128+=dt*brisk112()/.11f*.1f*(1-.5f*min(1.f,v/mean))*(kin==0xcd?.8f:1.f);
}
void hunt(float dt){
 if(dt<=0)return;
 const int w128=who128();fish.gait=gait128(int(war/.11f)/12%round128[w128]<=2?rush128[w128]:20);fish.mean=mean128();cling128(dt);
 if(whole<0&&clock>0)whole=points102(0);
 if(fish.away&&!departed){departed=adrift102=true;}
 auto &a=b[0];auto &s=ship(0);
 fish.level=heave(1);
 // Over the bulwark, a little inboard: that is where the snout comes to lie.
 const float x=fish.along,deck=s.deck;
 P inner=place51(0,P{x,deck+1.9f,fish.hand*(beam54(0,x,deck*.9f)-2.5f)});
 Shark::Prey prey{a.at,a.vel,a.f(),a.side(),inner-P{0,fish.level,0},a.side()*float(fish.hand),shoal};prey.touch=touch128();
 if(kin==0xcd)prey.rail=place51(0,P{x,deck*.5f,fish.hand*(beam54(0,x,deck*.5f)+.4f)})-P{0,fish.level,0};
 // The mouth takes her side between its jaws: the upper over the rail, the lower beneath her.
 if(kin==0xca)prey.rail=place51(0,P{x,deck-2.6f,fish.hand*(beam54(0,x,deck*.9f)-4.9f)})-P{0,fish.level,0};
 prey.half=beam54(0,0,deck*.9f);prey.deck=deck;prey.place=[this](float x,float z,float y){return clock<=0||!valid?Shark::Swim::lift(b[0].at+b[0].f()*x+b[0].side()*z,y):place51(0,P{x,y,z})-P{0,fish.level,0};};
 if(clock<=0||!valid)prey.rail=Shark::Swim::lift(a.at+a.side()*5.f*float(fish.hand),4.f);
 // Her timbers, for whatever would close on them: down to the keel, as wide as she is there.
 if(clock>0&&valid){
   const P O=place51(0,P{0,0,0}),X=place51(0,P{1,0,0})-O,Y=place51(0,P{0,1,0})-O,Z=place51(0,P{0,0,1})-O;const float k=1/simd_dot(X,X),up=fish.level,size=simd_length(X);
   prey.into=[=](P q,bool over,P &way)->float{             // what comes from above goes back up
     q-=O-P{0,up,0};const float lx=simd_dot(q,X)*k,ly=simd_dot(q,Y)*k,lz=simd_dot(q,Z)*k;if(fabsf(lx)>17||ly<-2.6f||ly>deck)return 0;
     const float wide=beam54(0,lx,clamp(ly,.03f,deck))*sqrtf(max(0.f,1-max(0.f,-ly)/2.6f)),side=wide-fabsf(lz),top=deck-ly;if(side<=0)return 0;
     if(top<(over?3.f*side:side)){way=Y/size;return top*size;}way=Z*((lz<0?-1.f:1.f)/size);return side*size;};
 }
 fish.step(dt,prey,clock<=0||result);
 if(fish.bit)pose=clock+.10f;else if(fish.mood!=mood_&&clock>0){if(fish.mood==Shark::Lunge)pose=clock+.6f;else if(fish.mood==Shark::Dying)pose=clock+.5f;}
 if(fish.mood!=mood_){static const char *say[]={"prowl","charge","lunge","hold","dive","shy","dying","breach","leave"};mood_=fish.mood;const V d=fish.mid()-a.at;if(log)fprintf(stderr,"FISH %.2f %s at %.0f %.0f ship=%.1f gap=%.0f\n",clock,say[mood_],d.x,d.y,simd_length(a.vel),wide116(b[1].at-b[0].at));}
 unsigned saved=dice;dice=cosmetic51;
 if(kin==0xcb){haunt(dt);cosmetic51=dice;dice=saved;return;}
 const float big=.45f+.55f*fish.span/31;
 const P nose=fish.bone(0),jaws=fish.spine(.09f);const V way=fish.heading();
 if(fish.bit)bite51(x,way);
 // 咬到第二口还甩不脱、船又跑不起来：有人喊一声该转舵了，隔九秒才再喊。停泊着的不喊，那是玩家自己要停
 if(fish.bit&&fish.clings&&nips>1&&!moor127&&!hove128&&clock-urged128>9&&simd_length(a.vel)<1.2f*mean128())urged128=clock,speak119(Turn119,post119(1));
 if(fish.breach)burst51(fish.spine(.16f));
 if(fish.slap)burst51(fish.spine(.97f));
 if(fish.plunge)burst51(nose);
 if(fish.mood!=Shark::Breach)rose=false;else if(!rose&&nose.y>.5f){rose=true;pose=clock+.6f;burst51(nose);}
 // Water runs off it while it is out, and the shaking throws more.
 if(fish.mood==Shark::Lunge||fish.mood==Shark::Hold||(fish.mood==Shark::Dive&&fish.age<1.2f)||(fish.mood==Shark::Breach&&fish.aloft>0)){
   const bool leaps=fish.mood==Shark::Breach;shed+=dt*(leaps?330.f*(1-.75f*Duel::ease51(.3f,2.4f,fish.aloft)):fish.mood==Shark::Hold?24.f:70.f);
   for(;shed>1;shed-=1){
     float u=.05f+(leaps?.75f:.42f)*random();P at=fish.spine(u);if(at.y<.5f)continue;
     at+=P{signedRandom(),signedRandom(),signedRandom()}*(.62f*fish.w0.girth());
     fx(Water,at,lift(a.vel*.7f+across(way)*signedRandom()*3.4f,1.5f*random()),.5f+.4f*random(),(.07f+.11f*random())*big);
   }
 }
 // Tail: when the upper horn comes clear and swings, it throws water aside.
 const P tip=fish.spine(1)+fish.up(Shark::joints-1)*(.15f*fish.span);
 const float beat=cosf(fish.phase-5.4f);
 if(tip.y>.7f&&!fish.w0.fluke&&!fish.dead()&&fish.speed>6){
   lash+=dt*(5.f+1.4f*fish.speed)*fabsf(beat)*Duel::sat((tip.y-.5f)*.5f);
   for(;lash>1;lash-=1)fx(Water,lift(fish.spine(1).xz,.15f),lift(across(way)*(beat*(2.f+5.f*random()))+way*signedRandom()*2.f,2.f+4.5f*random()),.4f+.4f*random(),.07f+.12f*random());
 }
 // The fin opens the surface and throws a thin sheet to each side.
 const P root=fish.spine(.36f)+fish.up(9)*(.085f*fish.span);
 const float bare=Duel::sat((root.y+.135f*fish.span-.2f)/2.f)*Duel::sat((1.4f-root.y)/1.f);
 if(bare>.1f&&kin==0xcc&&fish.speed>8&&!fish.dead()){
   comb+=dt*bare*(fish.speed-7.f)*3.1f;
   for(;comb>1;comb-=1){float hand=random()<.5f?-1.f:1.f;
     fx(Water,lift(root.xz-way*.7f*random(),.12f),lift(way*(fish.speed*.32f)+across(way)*(hand*(1.4f+2.2f*random())),1.2f+2.6f*random()),.28f+.3f*random(),.05f+.08f*random());}
 }
 // Water strings down from its lips while the jaws stand open over the sea.
 if(fish.jaw>.3f&&(kin==0xca||kin==0xcc)&&!fish.dead()){
   const float hs=kin==0xca?.305f:.142f,hy=kin==0xca?-.060f:-.030f,raise=kin==0xca?.66f:.38f,open=kin==0xca?1.02f:.66f,half=kin==0xca?.105f:.050f;
   drool+=dt*(kin==0xca?210.f:60.f)*fish.jaw;for(;drool>1;drool-=1){const int k=int(random()*13);const float t=(k+.35f*random())/12*2-1,s=hs*(.10f+.78f*(1-sqrtf(max(0.f,1-t*t))));   // always from the same few teeth, so that it falls in strings
     const P at=fish.lip(s,t*half,true,hs,hy+.050f*(1-s/hs),raise,open);if(at.y<1.5f)continue;fx(Water,at,lift(a.vel*.4f+way*.6f,-.8f*random()),.7f+.5f*random(),(.05f+.10f*random()*random())*(kin==0xca?1.5f:1.f));}
 }
 // The last breaths of a whale are red.
 if(kin==0xcd&&fish.dead()&&fish.age<6.4f&&fmodf(fish.age,1.3f)<.70f){
   const P brow=fish.spine(.03f)+fish.up(1)*(.075f*fish.span);if(brow.y>-1.f)for(blow+=dt*150;blow>1;blow-=1){const V v=way*(fish.speed*.85f+4.f+4*random())-across(way)*3.f+across(way)*(signedRandom()*2.6f);fx(random()<.70f?Gore:Water,lift(brow.xz,max(brow.y,.3f)),lift(v*(.5f+.6f*random()),9.f+7*random()),.7f+.5f*random(),.09f+.17f*random()*random());}}
 // Flukes hung up in the air stream like a weir.
 if(fish.flukes>.3f){const P tail=fish.spine(.97f);if(tail.y>1.f)for(weir+=dt*170;weir>1;weir-=1){const P s=simd_cross(fish.up(Shark::joints-1),lift(way,0));fx(Water,tail+s*(signedRandom()*.13f*fish.span),lift(way*signedRandom(),-1.f*random()),.7f+.5f*random(),.06f+.13f*random());}}
 // A whale breathes: every so often it blows, low and forward, a little to the left.
 if(kin==0xcd&&!fish.dead()){
   const P brow=fish.spine(.03f)+fish.up(1)*(.075f*fish.span);if(brow.y>2.2f&&clock>blown){blown=clock+7+3*random();puff=1.1f;}
   if(puff>0&&brow.y>.8f){puff-=dt;blow+=dt*420;for(;blow>1;blow-=1){const float k=.62f+.5f*random();const V v=way*(fish.speed*.85f+12.5f*k)-across(way)*(7.f*k)+V{signedRandom(),signedRandom()}*(4.6f*k);const P hole=brow-lift(across(way)*(.030f*fish.span),0);const float z=random();
     if(z<.30f)fx(Steam,hole+lift(way*2.f-across(way),1.5f+2.5f*random()),lift(v*.8f,10.f+7*random()),1.1f+.8f*random(),.7f+1.1f*random());else fx(Water,hole,lift(v,18.f*k),1.1f+.7f*random(),.09f+.20f*random()*random());}}
 }
 cosmetic51=dice;dice=saved;
}
int mood_=-1;float blown=2,puff=0,blow=0,wept[Shark::Swim::arms]{};bool stood[Shark::Swim::arms]{};
// The squid: arms break the surface, stream with water, and come down on her.
void haunt(float dt){
 const V way=fish.heading();
 if(fish.breach)burst51(fish.spine(.55f));
 if(fish.slap)for(int i=0;i<4;i++)burst51(fish.armAt(2*i,20));
 for(int i=0;i<Shark::Swim::arms;i++){
   int j=fish.leaves(i);const bool up=j>=0&&fish.limb[i][min(24,j+3)].y>2.5f;
   if(up&&!stood[i]&&fish.mood!=Shark::Prowl)burst51(fish.armAt(i,j));stood[i]=up;
   if(!up)continue;
   wept[i]+=dt*(fish.mood==Shark::Lunge?46.f:14.f);
   for(;wept[i]>1;wept[i]-=1){int k=min(24,j+1+int(random()*(24-j)));P at=fish.armAt(i,k);if(at.y<1)continue;float r=fish.stout(k/24.f);
     fx(Water,at+P{signedRandom(),-.6f,signedRandom()}*r,lift(b[0].vel*.5f+V{signedRandom(),signedRandom()}*1.5f,.6f*random()),.6f+.6f*random(),.10f+.16f*random());}
 }
 static const float grip[3]={-9.f,7.f,-1.f};
 if(fish.bit){const int k=nips%3,h=fish.hand;if(k==2)fish.hand=-h;bite51(grip[k],-way);fish.hand=h;
   // Her deck is struck across, not only her side.
   for(int i=0;i<3;i++)for(int j=0;j<9;j++){P at=place51(0,P{grip[i]+signedRandom()*2.2f,ship(0).deck+.8f,signedRandom()*3.6f});fx(j%3?Wood:Chip,at,lift(b[0].vel+V{signedRandom(),signedRandom()}*7.f,4.f+8.f*random()),.9f+.9f*random(),b[0].scale*(j%3?.07f+.1f*random():.24f+.2f*random()));}}
}
bool rose=false;float shed=0,lash=0,comb=0,drool=0,weir=0;
float pose=0;int whole=-1;                                     // when to look up for a picture of the fight; her points when it began
// The sound of it. The water itself is beaten up by its body, see beastsea.metal.inc.
void burst51(P at){at.y=.15f;record56(3,1,0,at,1);}
// The jaws close on her side.
void bite51(float x,V way){
 int points=nip();for(due128-=1;due128>=1;due128-=1)points+=nip();due128=max(0.f,due128);nips++;torn+=points;
 auto &a=b[0];auto &h=hp[0];auto &s=ship(0);const float hand=float(fish.hand);
 const float y=s.deck*.80f;const P local{x,y,hand*beam54(0,x,y)},at=place51(0,local);const V off=a.side()*hand;
 const int left=points102(0);h.hull=max(0.f,h.hull-100.f*points/stout101(0));chip115(0,left);waver102(0,true);
 // One bite in three takes the figurehead, if she carries one.
 if(kin==0xcc&&!cast102(3)&&!eaten&&!carved.empty()){eaten=max(clock,.01f);fit103[0].figure=13;speak119(Ate119,post119(1),-2);if(log)fprintf(stderr,"EATEN %.3f %s\n",clock,carved.c_str());}
 h.hit=.12f;h.hitSide=hand;h.lastHit=local;
 // Teeth tear planking; they set nothing alight.
 float warm[6];for(int i=0;i<6;i++)warm[i]=wreck[0].cell[i/3][i%3].heat;
 for(int i=-1;i<2;i++){P p{clamp(x+1.05f*i,-15.f,15.f),y-.34f*(i&1),0};p.z=hand*beam54(0,p.x,p.y);wreck[0].strike(p,hand,jamb54(0,p));}
 for(int i=0;i<6;i++)wreck[0].cell[i/3][i%3].heat=warm[i];
 reaction[0].hit(local,lift(-off*42.f,-6.f),a,at.xz+off*.4f);
 for(int j=0;j<34;j++){
   const bool plank=j<5;V v=off*(1.5f+7.f*random())+a.f()*(signedRandom()*6.f);
   fx(plank||j%3==0?Chip:Wood,at+lift(a.f()*signedRandom()*1.5f,.7f*signedRandom()),lift(v+a.vel,plank?6.f+5.f*random():2.f+9.f*random()),plank?2.6f:.7f+.9f*random(),
      a.scale*(plank?.26f+.24f*random():.05f+.10f*random()));
 }
 kick=max(kick,kin==0xcc?.20f:.30f);record56(1,0,0,at,1);
 if(log)fprintf(stderr,"BITE %.3f points=%d hull=%.3f\n",clock,points,h.hull);
}
// It bleeds into the sea for as long as it is newly hurt, and most when it dies.
// The cloud follows the body and hangs where it was.
float bleed=0;V blood[2]{};
void bleeds(float dt){
 if(bleed<.02f&&!fish.dead())return;
 const V from=fish.spine(.3f).xz;if(bleed<.02f)blood[0]=blood[1]=from;
 bleed=fish.dead()&&fish.age<12?bleed+(1-bleed)*(1-expf(-.5f*dt)):bleed*expf(-dt/9);
 blood[0]+=(from-blood[0])*(1-expf(-1.2f*dt));blood[1]+=(blood[0]-blood[1])*(1-expf(-.22f*dt));
}
// Something that big going under drags the sea down after it. The eddy opens
// where it went and turns for some seconds more.
float eddy=0;V sunk{};float eddyWas=0;
void whirl(float dt){
 if(dt<=0)return;
 const float big=clamp((fish.w0.girth()-4.5f)/5.5f,0.f,1.f);const P c=fish.spine(kin==0xcb?.35f:.22f);const float fall=(eddyWas-c.y)/dt,top=c.y+fish.w0.girth();eddyWas=c.y;
 const float go=big*Duel::ease51(.8f,3.2f,fall)*Duel::ease51(3.f,-1.f,top)*Duel::ease51(-16.f,-7.f,top);
 if(go>eddy)eddy+=(go-eddy)*(1-expf(-1.1f*dt));else eddy*=expf(-dt/3.2f);
 if(go>.05f||eddy<.03f)sunk+=(c.xz-sunk)*(eddy<.03f?1.f:1-expf(-1.5f*dt));
}
// The holes made in it: how far along, how far round, when, how wide. They stay;
// when there is no more room a new one opens the nearest wider.
simd_float4 cut[12]{};int cuts=0;
void gash(P p,int j,float worth){
 const P up=fish.up(j),t=Shark::Swim::unit(fish.bone(j+1)-fish.bone(j-1)),d=p-fish.bone(j);const float x=float(j)/(Shark::joints-1)+.03f*signedRandom(),turn=atan2f(simd_dot(d,up),simd_dot(d,simd_cross(up,t)));
 const float slim=clamp((1.02f-x)*3.2f,.22f,1.f);                  // no wider than the tail that bears it
 const float wide=(.55f+.35f*random())*(kin==0xcc?.85f:1.2f)*min(1.6f,.8f+.1f*worth)*slim;
 if(cuts<12){cut[cuts++]={x,turn,clock,wide};return;}
 int k=0;float best=1e9f;for(int i=0;i<12;i++){float r=remainderf(cut[i].y-turn,6.2831853f)*fish.w0.thick,e=cut[i].x-x,l=e*e+r*r;if(l<best){best=l;k=i;}}
 cut[k].w=min(2.4f*slim,cut[k].w*1.18f);
}
// Whether a ball meets the fish between two instants.
bool strikeFish(Ball &shot,P old,float dt){
 if(fish.dead())return false;
 P go=shot.pos-old;
 // A ball ploughs on a few feet under water before it is spent.
 if(shot.pos.y<.1f&&old.y>=.1f)go+=simd_normalize(go)*4.5f;
 const int n=1+int(simd_length(go)/.5f);
 const float top=kin==0xcb?46.f:9.f+.35f*(fish.span-31);
 for(int i=1;i<=n;i++){
   const P p=old+go*(float(i)/n);if(p.y>top||p.y<-2.4f)continue;
   bool arm=false;if(kin==0xcb)for(int l=0;l<Shark::Swim::arms&&!arm;l++)for(int j=2;j<24;j++){const P c=fish.armAt(l,j);if(c.y>-2&&simd_length(p-c)<fish.stout(j/24.f)+1.3f){arm=true;break;}}
   for(int j=1;j<Shark::joints-1;j++){
     const float u=float(j)/(Shark::joints-1);const P c=fish.bone(j);
     if(c.y<-3.f-fish.w0.girth()*.65f&&!arm)continue;                                    // too deep for a ball to reach
     const float r=fish.span*(fish.w0.thick*sqrtf(sinf(3.1416f*min(1.f,u*.86f+.08f))))+.45f;
     const float high=kin==0xcc&&u>.31f&&u<.50f?fish.span*.17f:r;
     if(!arm&&(len(p.xz-c.xz)>r||p.y>c.y+high))continue;
     ++hp[shot.from].hits;if(home111(shot)){const int left=points102(1);hp[1].hull=max(0.f,hp[1].hull-100.f*salvo111[shot.salvo].points/hide);chip115(1,left);}hp[1].hit=.52f;
     fish.hurt(p,shot.bite);if(bleed<.02f)blood[0]=blood[1]=p.xz;bleed=min(1.f,bleed+.10f+.05f*shot.bite);
     unsigned saved=dice;dice=cosmetic51;
     V back=-simd_normalize(shot.vel.xz);
     for(int s=0;s<16;s++)fx(Water,p,lift(back*(1.f+5.f*random())+across(back)*signedRandom()*5.f,3.f+8.f*random()),.4f+.6f*random(),.09f+.17f*random());
     for(int s=0;s<9;s++)fx(Gore,p,lift(back*(1.f+4.f*random())+across(back)*signedRandom()*3.4f,2.f+5.5f*random()),.35f+.45f*random(),.07f+.12f*random());
     if(!arm)gash(p,j,shot.bite);
     cosmetic51=dice;dice=saved;
     record56(3,1,0,p,shot.from);
     if(log)fprintf(stderr,"HIDE %.3f bite=%.2f left=%.2f\n",clock,shot.bite,hp[1].hull*.01f*hide);
     return true;
   }
 }
 return false;
}
