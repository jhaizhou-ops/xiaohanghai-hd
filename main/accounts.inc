 // Own persistent cargo, supplies and roster for each boat and hull choice.
#ifdef VOYAGE97
 static constexpr bool voyage97=true;
#else
 static constexpr bool voyage97=false;
#endif
 ShipAccount books[crowd97][Chart::Count]{};
 bool logManifest=getenv("LOG_MANIFEST")!=nullptr;
 bool showLoad=getenv("OCEAN_TRIM")!=nullptr;
 bool flat=getenv("FLAT_SEA")!=nullptr;
 ShipAccount& book(){return books[0][caravel];}
 // 终极船比哪一型都大：一个船身单位合几米，换成自己的（最大的战列舰是 1.55）
#ifdef VOYAGE97
 unsigned fameAt(int seat)const{const int s=shellOf(gear111(seat).flags);return ownShell(s)&&s!=SHELL_EASEL&&!forge_seq(s)?0:unsigned(s);}      // 图纸没交过来：照底船画
#else
 unsigned ownSeat=0;unsigned fameAt(int k)const{return k?0:ownSeat;}      // 小船厂：旗舰就是正捏着的那条
#endif
 static float metresOf(unsigned h,unsigned fame){return ownShell(int(fame))?forge::metre(int(fame)):fame?SHELL[fame].metres:shipPlan[h].metres;}
 float unit(unsigned h,unsigned fame=0)const{return metresOf(h,fame)/shipPlan[0].metres;}
 // Short of hands. In the original a fleet at sea goes by all its crews taken
 // together, and in a fight only the player's own flagship feels it.
 float hands100(int k)const{
    if(k&&(duel||stranger97(k)))return 1;
    const auto &own=books[0][caravel];if(duel||!own.crew.current)return own.ability();
    int need=0,have=0;
#ifdef VOYAGE97
    for(int i=0;i<=fleet98();i++){auto c=crew100(i);need+=c.required;have+=c.current;}
    // One eagle at a bow speeds the whole fleet, one cursed head slows it.
    return (have<need?.5f+.5f*have/need:1.f)*(wears103(Duel::Eagle103)?1.1f:1.f)*(wears103(Duel::Afloat103)?.8f:1.f);
#else
    for(int i=0;i<=count;i++){
       int h=i?escorts[i-1].view.hull:caravel;auto &b=books[i][h];
       if(b.hull==h){need+=b.crew.required;have+=b.crew.current;}
    }
#endif
    return have<need?.5f+.5f*have/need:1.f;
 }
 Roster watch100[crowd97]{};   // who had the deck when the fight began
 void initAccounts(){
    for(int i=0;i<crowd97;++i)for(int h=0;h<Chart::Count;++h)books[i][h].input.read(i);
 }
 void staff(Params& v,int slot,int type,float t,float dt){
   int h=v.hull;
#ifdef VOYAGE97
   fitOut103(slot,h);
#endif
   ShipAccount &b=books[slot][h];
   int armor=plateFor(h,slot,type);
   int mask=h?((1<<shipPlan[h].batteries)-1):!slot&&banksOverride>=0?banksOverride:guns[type];
   if(b.input.banks>=0 && h!=1)mask=(1<<min(b.input.banks,Chart::groupLimit(h)))-1;
   // A battle outfit has four line batteries and three frigate
   // batteries. A specified lighter outfit overrides that default.
   if(duel && !met97 && !getenv("STOCK_NAVAL") && (h==30||h==29)){
      unsigned full=h==30?15u:7u;
      if(b.input.banks<0)mask=full;
   }
   // A fleet met at sea is armed the way the original arms them.
   if(stranger97(slot)&&b.input.banks<0&&h!=1)mask=(1<<min(armed98(Muster::catalogue[h]).banks,Chart::groupLimit(h)))-1;
   int gun=!slot&&gunOverride>=0?gunOverride:defaults[type];
   if(h>=2)gun=!slot&&pickedGun[h]>=0?pickedGun[h]:Chart::gun(h);
#ifdef VOYAGE97
   if(auto &f=gear111(slot);f.any())gun=f.gun<6?f.gun:0;
#endif
   v.ordnance=gun;
   int ends=h?(!slot&&h>=2?(int[]){0,1,2,3,4,6}[activeEnds()]:0):type==0?2:type>=3?3:0;
   if(Chart::oared(h) && (mask&1))ends&=~1; // The standard chase piece is already crewed.
   int trade=h?shipPlan[h].trade:cargo[type];
   int marine=h?shipPlan[h].marines:berths[type];
   v.rigFit=locker.get(h,slot);v.sails34=v.rigFit?0:sailsOf34(slot,h);v.crest=crestFor(slot);if(kit_dye())v.crest.x|=128;{const unsigned f=fameAt(slot);v.crest.x|=f>KEEL_KING?f<<16:f<<4;}      // 第 4、5 位：哪艘终极船，见 livery.inc 的 legendDye；16 位往上：哪种新船、哪条捏的
#ifdef VOYAGE97
   if(fameAt(slot)==1)v.sails34=Sails::marked(29,Sails::stock(29));      // 九桅的帆不换
#endif
   if(!duel&&slot>trail97){v.crest.x|=64;if(!(v.crest.x&1))v.crest.y=p.hull|p.identity<<8;}      // 俘来拖着的：主桅挂我们的旗，见 insignia.inc 的 ensign104
   // 23 位往上：装了船首像，船首帆往前让几个五十分之一格，着色器里挪（atlasrig.inc）
   if(!v.rigFit&&v.sails34&0x1000)if(const int k=carved(slot),no=mountOf(h,fameAt(slot));k>=0&&k<CARVED_KINDS&&no<CARVED_SHIPS)v.sails34|=unsigned(bowShift[k][no])<<23;

   int extra=h?0:extraHands[type];
   if(v.rigFit){
      ends=Yard::guns(v.rigFit);
      extra=Yard::hands(h,v.rigFit);
      if(!v.frame&&getenv("RIG_LOG"))fprintf(stderr,"FIT seat=%d hull=%d outfit=%06X guns=%d hands=%d\n",slot,h,v.rigFit,ends,extra);
   }
   if((duel||voyage97)&&slot&&!Yard::enabled(h))ends=ends97[slot];
#ifdef VOYAGE97
   if(auto &f=gear111(slot);f.any())ends=f.ends();
#endif
   Outfit kit{armor,mask,ends,gun,trade,extra,marine,v.rigFit};
   const int left=voyage97&&!duel?wounds98[slot].men:0;
   b.update(h,kit,left?left:muster.sailors[slot][h],v.frame>=45?dt:0.f,!v.frame);
   // The fallen are relieved from below: nobody vanishes from the deck.
   if(!duel||v.frame<45)watch100[slot]=b.crew;
   auto a=b.crew;a.onDeck=min(a.current,watch100[slot].onDeck);
   if(!left&&muster.sailors[slot][h]>=0)muster.sailors[slot][h]=a.current;
#ifdef VOYAGE97
   // A stranger is manned as the original mans them, by her own outfit: half
   // to all of the berths beyond what she needs.
   if(!duel&&!left&&stranger97(slot))wounds98[slot].men=min(a.capacity,a.required+5-int(chance97()*6)+(a.capacity-a.required)*(300+int(chance97()*300))/600);
#endif
   v.stow={b.sink,b.trim,metresOf(h,fameAt(slot)),b.target.kg};if(ownShell(int(fameAt(slot))))ownForm(v,int(fameAt(slot)));      // 玩家捏的船：吃水、水线照图纸
   v.freight={b.input.trade,b.input.water,b.input.food,b.input.bias};
   v.holds=b.rooms.holds;
   // Without a battery there are still two guns, one on either side.
   v.batteries=mask||h==1||!(duel||voyage97)?mask:pair98;
   v.duty=duel&&!men114[0].empty()?min(1,int(a.onDeck)):a.onDeck;       // 打仗时只留舵手，别人都上两舷（brawl114.inc）
   v.watchTime=slot*3.27f+.35f*slot*slot;
   if(!v.frame && getenv("ROSTER_LOG"))fprintf(stderr,"WATCH slot=%d hull=%d required=%d aboard=%d max=%d deck=%u phase=%.2f\n",slot,v.hull,a.required,a.current,a.capacity,v.duty,v.watchTime);
   if(logManifest && v.frame>=45)fprintf(stderr,"TRIAL %.6f %d %d %d %d %d %d %d %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %d %s\n",t,slot,h,a.required,a.current,a.capacity,a.onDeck,b.rooms.holds,b.rooms.stores,b.rooms.guns,b.rooms.quarters,b.target.mass,b.target.tonnesCargo,b.sink,b.trim,b.target.kg,b.target.lcg,b.input.trade,b.input.water,b.input.food,b.input.bias,b.ability(),int(b.target.clipped),b.rooms.cells);
 }
