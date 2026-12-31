 // Own persistent cargo, supplies and roster for each boat and hull choice.
 ShipAccount books[5][9]{};
 bool logManifest=getenv("LOG_MANIFEST")!=nullptr;
 bool loadDrill=getenv("LOAD_DRILL")!=nullptr;
 bool showLoad=getenv("OCEAN_TRIM")!=nullptr;
 bool flat=getenv("FLAT_SEA")!=nullptr;
 ShipAccount& book(){return books[0][caravel];}
 float unit(unsigned h)const{return shipPlan[h].metres/shipPlan[0].metres;}
 void initAccounts(){
    for(int i=0;i<5;++i)for(int h=0;h<9;++h)books[i][h].input.read(i);
 }
 void staff(Params& v,int slot,int type,float t,float dt){
   int h=v.hull;
   ShipAccount &b=books[slot][h];
   int armor=h?(slot||h==1?0:activePlate()):!slot&&armorOverride>=0?armorOverride:plating[type];
   int mask=h?((1<<shipPlan[h].batteries)-1):!slot&&banksOverride>=0?banksOverride:guns[type];
   if(b.input.banks>=0 && h!=1)mask=(1<<min(b.input.banks,h==2||h==3||h==8?2:4))-1;
   int gun=!slot&&gunOverride>=0?gunOverride:defaults[type];
   if(h>=5)gun=slot?3:hullGun[h-5];
   v.ordnance=gun;
   int ends=h?(!slot&&h>=2?(int[]){0,1,2,3,4,6}[activeEnds()]:0):type==0?2:type>=3?3:0;
   int trade=h?shipPlan[h].trade:cargo[type];
   int marine=h?shipPlan[h].marines:berths[type];
   Outfit kit{armor,mask,ends,gun,trade,h?0:extraHands[type],marine};
   if(loadDrill && !slot){
     auto ramp=[](float u){return SailPlan::ease(u);};
     b.input.trade=ramp((t-1.f)/3.f)-.5f*ramp((t-6.f)/1.5f);
     b.input.water=b.input.food=.25f+.75f*ramp((t-1.f)/3.f);
     b.input.bias=ramp((t-7.5f)/1.f)-2.f*ramp((t-10.5f)/1.f)+ramp((t-13.5f)/1.f);
   }
   b.update(h,kit,muster.sailors[slot][h],v.frame>=45?dt:0.f,!v.frame);
   auto a=b.crew;
   muster.sailors[slot][h]=a.current;
   v.stow={b.sink,b.trim,shipPlan[h].metres,b.target.kg};
   v.freight={b.input.trade,b.input.water,b.input.food,b.input.bias};
   v.holds=b.rooms.holds;
   v.batteries=mask;
   v.duty=a.onDeck;
   v.watchTime=slot*3.27f+.35f*slot*slot;
   if(!v.frame && getenv("ROSTER_LOG"))fprintf(stderr,"WATCH slot=%d hull=%d required=%d aboard=%d max=%d deck=%u phase=%.2f\n",slot,v.hull,a.required,a.current,a.capacity,v.duty,v.watchTime);
   if(logManifest && v.frame>=45)fprintf(stderr,"TRIAL %.6f %d %d %d %d %d %d %d %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %d %s\n",t,slot,h,a.required,a.current,a.capacity,a.onDeck,b.rooms.holds,b.rooms.stores,b.rooms.guns,b.rooms.quarters,b.target.mass,b.target.tonnesCargo,b.sink,b.trim,b.target.kg,b.target.lcg,b.input.trade,b.input.water,b.input.food,b.input.bias,b.ability(),int(b.target.clipped),b.rooms.cells);
 }
