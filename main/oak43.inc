    float3 grit=float3(noise.sample(tile,(P.xy+float2(P.z*.31,.21*P.z))/1.37).rgb);
    float obstruction=float(shelter.sample(lin,(P+localN*.31+float3(22,4,9))/float3(48,24,18),level(0)).x);
    // The same body-space marks survive heave, rolls and changes of light.
    // Use the deck section at this station, including stepped quarterdecks.
    float3 rail=m==1?plankAt(p,P.x):float3(-30.,0.,0.);
    float deckLevel=rail.x;
    float deckGap=abs(P.y-deckLevel);
    float ao=clamp(1.09-1.49*obstruction,.32,1.)-.085*exp2(-deckGap*3.);
    bool trim=m==0 && base.r>.64 && base.b<.53 && base.g>.41;
    bool metal=m==2||m==9||trim;
    float side=1.-abs(localN.y);
    float grazing=1.-saturate(dot(N,V));
    grazing*=grazing; grazing*=grazing;
    float3 halfVec=normalize(L+V);
    float3 finishN=N;
    float draw=0.,wear=0.,stain=0.;
    float patch=smoothstep(.30,.71,.73*salt.r+.27*grit.r);
    float exposed=saturate(1.08-1.65*obstruction-.52*covered);
    float above=smoothstep(.16,3.12,P.y);
    float trails=smoothstep(.37,.76,salt.g+.29*(grit.r-.5));
    float gloss=.045,hardness=42.;
    // The closed leaf uses the hull's own timber shader and rest coordinates.
    // On a raised lid the caulking must rotate with the board.
    bool eastLeaf=(eastBattery(p.hull)||arabHull(p.hull)||yard34(p.hull)) && m==11u;
    if(m==1||eastLeaf){
      // Varied plank lengths, scarf joints, end darkening and streaks of
      // wet grain. Filter the fine lines before they recede below a pixel.
      float sheer=.94*(P.x-1.)*(P.x-1.)/324.+.27*max(0.f,-P.x-13.);
      if(p.hull)sheer=deckSheer(P.x,p);
      bool deck=!eastLeaf && abs(localN.y)>.73;
      float across=deck?P.z:(eastLeaf?v.y:P.y)-sheer;
      float along=eastLeaf?v.x:abs(localN.x)>(shellOf(p)>4u?.7f:.88f)?P.z:P.x;
      float plank=deck?across*3.47:(across-.14)/.305;
      float row=floor(plank);
      float stagger=boardSeed(row,deck?17.:(P.z<0?11.:23.));
      float span=3.72+stagger*3.08;
      float zone=along/span+stagger;
      float board=boardSeed(row+3.,floor(zone)+24.);
      float offset=boardSeed(floor(zone)+31.,row+20.);
      float2 metres=float2(along,across);
      float4 oak=woodGrain(craft,metres,board,offset);
      float4 pitch=float4(craft.sample(aniso,metres*float2(.146,.296),1));
      float2 seamDist=abs(fract(float2(zone,plank)+.5)-.5)*float2(span,.305);
      float cut=min(seamDist.x,seamDist.y);
      float aa=max(.001f,.49*max(fwidth(across),fwidth(along)));
      // A seam and its raised lip share a footprint. Filter both the
      // colour and the normal, retaining the broad caulk shadow.
      float small=remote?1.:max(fine60,smoothstep(.012,.054,aa));
      float caulk=1.-smoothstep(.004-aa,.009+aa,cut+.006*(pitch.r-.49));
      float resolution=remote?0.:(1.-smoothstep(.021,.145,aa))*(1.-.52*small);
      float treenail=length(float2(seamDist.x-.065,seamDist.y-.064));
      float dowel=1.-smoothstep(.013-aa,.020+aa,treenail);
      float joint=exp(-seamDist.x*8.);
      float lip=fract(plank+.5)-.5;
      float bright=8.*lip*saturate(1.-4.*abs(lip))*resolution;
      float3 axis=abs(localN.x)>(shellOf(p)>4u?.7f:.88f)?q.c:q.a;
      float3 tangent=normalize(axis-N*dot(axis,N));
      float3 acrossAxis=cross(N,tangent);
      float2 relief=(oak.ba-.5)*float2(.49,.64);
      relief.y+=.38*bright*resolution;
      float rowFace=remote?0.:(1.-smoothstep(.064,.19,aa))*(1.-.43*small);
      float age=mix(.50,.65*board+.35*offset,rowFace);
      float openDeck=deck?saturate(localN.y)*(1.-smoothstep(.12,.70,deckGap)):0.;
      float width=max(.56f,rail.y);
      float path=abs(abs(P.z)-.47*width-.32*(salt.r-.5));
      float walked=openDeck*(1.-smoothstep(.17,.84,path))*(.39+.61*patch);
      float chafe=side*(1.-smoothstep(.08,.59,abs(deckLevel-P.y-.46+.21*(salt.r-.5))));
      float rub=saturate(walked+chafe*(.27+.64*patch)+side*smoothstep(8.,17.,P.x)*.32*above);
      float endGrain=joint*(.35+.65*offset)*rowFace;
      wear=saturate(.16+.57*pitch.g+.48*(oak.g-.5)+.22*patch+.22*endGrain);
      trails=smoothstep(.33,.79,pitch.g+.30*(salt.g-.45));
      float bleach=above*exposed*(.12+.36*patch+.26*age+.28*wear);
      float value=1.+(1.15*(oak.r-.505)+.41*(pitch.r-.51))*(1.-.47*small)-.23*endGrain;
      float3 ash=deck?float3(.76,.673,.552):float3(.67,.573,.436);
      base*=mix(float3(.72,.65,.59),float3(1.22,1.17,1.09),age);
      base=mix(base,ash,bleach*(deck?.27:.39)+.18*rub);
      base*=mix(float3(.78,.82,.85),float3(1.),max(above,openDeck));
      base*=1.-side*(.13*trails+.085*(1.-exposed));
      base+=float3(.093,.067,.037)*rub*(.39+.61*wear);
      // Apply recesses after bleaching, so the caulking stays dark.
      value*=1.-resolution*(.62*caulk+.40*dowel)-.027*small;
      base*=max(.14f,value+.23*bright);
      if(p.hull<7 && p.hull!=1)yardPlanks(base,P,deck,wear,pitch.r,patch,walked,above,p);
      relief*=(1.-.44*rub)*(1.-.54*small);
      finishN=normalize(N+tangent*relief.x+acrossAxis*relief.y);
      float2 lobe=float2(dot(halfVec,tangent),dot(halfVec,acrossAxis))-relief;
      draw=exp(-dot(lobe*lobe,float2(84.,19.)))*saturate(dot(halfVec,finishN));
      draw*=(.52+.82*rub)*(1.-.54*wear);
      gloss=.018+.039*rub;
      ao*=1.-.18*openDeck*smoothstep(.78,1.,abs(P.z)/width);
      if(deck&&p.scale>.58 && p.wing.w!=1.){
          float foot=footAO(crew,P,p.duty);
          float props=0;
          if(!p.hull && abs(P.x)<8.){
            float dz=abs(P.z)-2.24;
            float dx=min(min(abs(P.x-3.45),abs(P.x+4.3)),abs(P.x-6.99));
            if(p.holds==3)props+=.37*exp(-3.85*(dx*dx+dz*dz));
            props+=.33*exp(-2.4*length_squared(P.xz-float2(2.56,0)));
          }
          base*=1.-min(.72f,.71*foot+props);
          ao*=1.-.38*foot;
      }
      float inlayAA=aa*(1.+.89*small);
      if(!remote && p.scale>.56 && inlayAA<.105 && (deck||abs(P.z)>2.1))plankInlay(base,wear,craft,metres,zone,span,board,offset,inlayAA,deck,shellOf(p)>4u);
      // Local occlusion below deck furniture and along the bulwarks.
      if(!p.hull && abs(N.y)>.71&&P.y>3.85){
        ao*=.94-.25*smoothstep(2.94,4.6,abs(P.z));
        float nearMast=min(min(abs(P.x+.58),abs(P.x-9.25)),abs(P.x+10.92));
        ao*=.95-.34*exp(-1.03*length(float2(nearMast,P.z)));
      }
    }
    bool layeredHull=rebated(p.hull);
    if(m==9 || m==2){
       // Separate polished lips from pitted faces. Small bronze fittings
       // keep their original pigment and do not grow iron oxide.
       float2 coords=float2(abs(localN.x)>.8?P.z:P.x,P.y+.64*P.z*abs(localN.y));
       float4 forge=float4(craft.sample(aniso,coords*float2(.218,.44),2));
       float seam=0.,rim=0.,crevice=0.;
       bool brass=m==2 && base.r>base.b*1.38 && base.g>.28;
       if(m==9 && layeredHull){
          #include "forged15.inc"
       }else{
       if(m==9){
          float2 edge=min(v,1.-v);
          float bevel=min(edge.x,edge.y);
          float aa=fwidth(bevel);
          float vis=1.-smoothstep(.061,.27,aa);
          seam=(1.-smoothstep(.009,.032+aa,bevel))*vis;
          rim=(1.-smoothstep(.009,.032+aa,abs(bevel-.048)))*vis;
          float2 pin=v-(v.y<.5?float2(.13,.15):float2(.87,.85));
          pin.x+=.022*(salt.y-.5);
          float drip=exp2(-810.*pin.x*pin.x-6.*abs(pin.y))*(1.-smoothstep(.0,.08,pin.y));
          crevice=(1.-smoothstep(.015,.20,bevel))*.65+.53*drip;
          base=mix(float3(.146,.174,.191),float3(.363,.394,.407),.24+.52*salt.r+.22*grit.y)*(.73+.7*base.b);
       }
       stain=smoothstep(.33,.89,forge.g+.31*crevice+.24*(salt.y-.5));
       stain*=saturate(.26+.72*crevice+.29*(1.-above)+.17*patch);
       base*=.77+.49*forge.r;
       base=mix(base,brass?float3(.138,.281,.225):float3(.409,.181,.091),stain*(brass?.39:.86));
       base=base*(1.-.43*seam)+rim*(.056+.138*forge.r)*(1.-stain);
       finishN=normalize(N+.31*(q.b*(forge.a-.5)+q.a*(forge.b-.5)));
       hardness=mix(49.,12.,stain);
       gloss=(.43+.30*rim)*(1.-.86*stain);
       wear=forge.g;
       }
    }else if(m==0 && !trim){
       // Weather lacquer of every colour, including the dark blue paint.
       // Exposed edges lose pigment first. Unbroken enamel keeps a tight lobe.
       float2 uv=float2(P.x+.43*P.z,P.y+.61*P.z*abs(localN.y));
       float4 coat=float4(craft.sample(aniso,uv*float2(.173,.334),1));
       float corners=smoothstep(.30,.92,abs(localN.y));
       float chip=smoothstep(.61,.85,coat.g+.28*(grit.r-.5)+.15*(patch-.5));
       wear=saturate(chip*(.38+.33*corners+.26*exposed));
       float chalk=exposed*above*smoothstep(.41,.72,.69*coat.r+.31*salt.y);
       base*=.83+.35*coat.r-.078*trails;
       base=mix(base,float3(.68,.596,.475),chalk*.14);
       base=mix(base,float3(.395,.252,.149),wear*.65);
       finishN=normalize(N+.17*(q.a*(coat.b-.5)+q.b*(coat.a-.5)));
       gloss=(.085+.034*exposed)*(1.-.83*wear);
       hardness=61.-40.*wear;
    }
    if((m==1||m==9) && side>.26){
       // Iron oxide tracks start at installed sills only. Keep removed
       // gun bays clear, including manual battery overrides.
       if(!p.hull && P.x> -11.6 && P.x<11.25){
          uint bank=P.x<-.19?0:1;
          float dx=(P.x-(bank==0?-10.91:.64))/1.647;
          float edge=abs(abs(dx-round(dx))*1.647-.356);
          float below=P.y-.94*(P.x-1.)*(P.x-1.)/324.;
          float bands=0;
          if(p.batteries&(1u<<bank))bands+=exp(-2.4*abs(below-.87));
          if(p.batteries&(4u<<bank))bands+=exp(-2.6*abs(below-2.61));
          float bleed=saturate(bands*(.21+.79*exp(-36.*edge*edge))*(.34+.91*trails));
          base=mix(base,float3(.225,.104,.051),bleed);
          float smoke=exp(-2.45*abs(dx-round(dx)))*bands;
          base*=1.-.20*smoke*(.56+.44*patch);
          stain=max(stain,bleed);
       }
    }
    if(eastBattery(p.hull) && (m==1u||eastLeaf||m==13u)){
       float wash=1.-smoothstep(.05,1.86,P.y+.25*grit.g);
       float saltline=exp(-3.6*abs(P.y-.41-.17*grit.g));
       float worn=saturate(.23+grit.r*.33+.61*salt.g-.24*obstruction);
       if((m==1u||eastLeaf) && side>.41){
         float frames=abs(fract(P.x/3.72+.5)-.5);
         if(p.hull==8u)frames=abs(fract((P.x+2.4)/3.2+.5)-.5);
         float drips=exp(-25.*frames)*trails*smoothstep(.56,2.74,P.y);
         base*=1.-.30*drips-.19*wash;
         base=mix(base,float3(.307,.325,.184),.34*wash*worn);
         base+=float3(.13,.105,.077)*saltline*worn;
       }else if(m==13u){
         float loss=smoothstep(.57,.81,salt.b*.57+grit.g*.43);
         base=mix(base,float3(.423,.267,.148),loss*.33);
         base*=.86+.17*worn+.19*(grit.r-.37);
         gloss=.056+.033*exposed;
       }
    }
    if(m==3)base=mix(base,float3(.153,.15,.139),.47);
    if(m==3 && p.hull<7 && p.hull!=1){
      constant YardFinish &yard=yardFinishes[yardIndex(p)];
      base*=mix(float3(1.26,1.13,.96),float3(.48,.52,.57),yard.navy);
    }
    if(trim){
      base*=.92+.19*grit.y;
      base=mix(base,float3(.18,.315,.266),.23*smoothstep(.55,.75,salt.y));
      gloss=.41;
      hardness=62.;
    }
    #include "timber15.inc"
    #include "lateenWood.inc"
    #include "season34.inc"
    diffuse=saturate(dot(finishN,L));
    // A painted rail is usually only a few pixels across. Share a small
    // amount of the illumination of its sunward face with the other facets.
    if(m==0)diffuse=mix(diffuse,.32,.32*fine60);
    float spec=powr(saturate(dot(finishN,halfVec)),hardness);
    #include "deck44.inc"
    if(fittedRig(p.hull) && m==11){
       col=strakeD(col,base,grit,fine60,direct,clearDay59(p),ao,side);
       if(p.hull==30u && p.load>.70){
          // Keep the wooden shutter, but temper the pale lacquer inside
          // the metal surround. Use the rest ordinate during rotation.
          col*=float3(.674,.675,.656);
       }
    }
    if(m==1||eastLeaf){
       // Warm fill from the deck and dry rails reaches the upper planks.
       // Keep the wet lower strakes cool and the underside of the lip dark.
       float day=clearDay59(p);
       float railShade=smoothstep(.17,.96,deckLevel-P.y);
       float upper=railShade*smoothstep(.64,1.94,P.y)*side*(.35+.65*abs(localN.z));
       float timber=smoothstep(.0,.125,base.r-base.b);
       float returnDay=day*timber*(.36+.64*direct)*(.29+.71*ao);
       float lee=1.-.73*beam*diffuse;
       float3 fill=mix(float3(1.29,1.17,.68),sky*E.ambient,.24*fine60);
       float painted=fittedRig(p.hull)?smoothstep(.20,.70,side):0.;
       float scatterD=mix(1.f,.36f,painted);
       col+=base*fill*returnDay*(.17+upper*lee)*scatterD;
       if(fittedRig(p.hull) && side>.55){
          float chipped=smoothstep(.42,.82,grit.g+.17*salt.y);
          float saltD=exp(-abs(P.y-.48-.39*(salt.y-.5))*3.6);
          float fade=.090*chipped*saltD;
          col+=float3(.92,.87,.62)*fade*direct;
       }
    }
    if(m==0 && !trim)col+=base*ao*fine60*(.08*sky*E.ambient+.055*solar*direct);
    if(trim)col+=.136*float3(1.,.817,.53)*(.54*E.ambient+.46*beam);
    float w=saturate(wet+.22*(salt.r-.44)*(1.-smoothstep(0.,2.,h)));
    float waterMark=tide.z+.56*(salt.x-.44)+.21*(grit.y-.56);
    float dampness=(1.-smoothstep(waterMark-.26,waterMark+.45,P.y))*smoothstep(.48,1.,abs(P.z)+max(.0,P.x-16.));
    // The gun and immersion probes run before the pressure pass. Sample
    // its resolved surface here, leaving those probes and deck wash alone.
    float pressure61=0.,aero61=0.,recede61=0.,side61=0.;
    float above61=P.y-tide.x;
    if(!remote&&!fitting&&!p.drydock&&(m==1||m==9||m==0)&&above61<4.2&&side>.12){
       float sign61=P.z<0.?-1.:1.;
       float2 out61=q.c.xz*sign61;
       float2 pos61=(world.xz-p.focus)/p.scale;
       float4 edge61=localTrail(wake,pos61+.19*out61,p);
       float4 patch61=atSide58(marks+sideBase58+(p.frame&1)*512+(P.z<0.?0:256),P.x);
       float2 crestAt61=pos61+out61*clamp(patch61.y-patch61.x,.63f,7.4f);
       float4 crest61=localTrail(wake,crestAt61,p);
       float shell61=smoothstep(.12,.50,side)*(1.-smoothstep(3.1,4.2,above61));
       shell61*=smoothstep(-1.5,-.29,abs(P.z)-patch61.x)*(1.-smoothstep(.36,1.96,p.damage51.x));
       side61=shell61*(1.-.56*p.orbit.w);
       // Keep the reference waterline in the rolled hull frame. Resolve
       // short peaks without applying the long displacement a second time.
       above61+=side61*clamp(h/p.scale-edge61.x-above61,-.58f,.58f);
       float foam61=saturate(.80*edge61.z+.36*edge61.w);
       pressure61=side61*saturate(.73*foam61+.41*tide.w+.31*max(edge61.x,0.f)+.056*max(tide.y,0.f));
       aero61=side61*saturate(.82*crest61.z+.29*crest61.w+.50*max(crest61.x,0.f));
       recede61=side61*smoothstep(-.31,2.72,-tide.y)*dampness;
       // Wet patches track the falling sheet before being absorbed by oak.
       float front61=above61-.43*pressure61+.26*(grit.y-.5)+.42*(salt.y-.5);
       w=mix(w,1.-smoothstep(-.06,1.17,front61),side61);
    }
    float runoff=0,glaze=0;
    float soak=0;
    if(!remote && !p.drydock && (m==1||m==9) && abs(localN.y)<.77 && P.y<7.45){
       soak=absorbed(marks,P.x,P.z,P.y+.31*(salt.x-.5)+.12*(grit.y-.5));
       soak*=1.-smoothstep(6.3,7.45,P.y);
    }
    if(!remote && !p.drydock && abs(localN.y)>.8 && m==1 && abs(P.y-deckLevel)<.16){
       float4 film=deckSample(marks,P.xz,p.frame,p.hull);
       float wetPlank=film.y*saturate(.88+.54*(grit.x-.5));
       w=max(w,.73*wetPlank);
       glaze=film.x*(.26+.68*spec*beam)+wetPlank*.09;
    }else if(dampness>.002 && P.y>tide.x-.17){
       // Gravity moves beads down a hull-fixed grain channel after a strike.
       float2 down=float2(P.x*.72+.04*grit.y,(P.y+p.t*1.78)*.27);
       float drip=remote?.5f:float(noise.sample(tile,down,level(1.)).x);
       runoff=smoothstep(.48,.75,grit.x+.28*(salt.y-.5))*dampness;
       glaze=runoff*smoothstep(.43,.67,drip)*(.35+.65*tide.w);
    }
    w=saturate(max(w,.74*dampness)+.19*runoff);
    w=max(w,recede61*(.61+.36*trails));
    float after=max(0.f,soak-w);
    // Water runs off plate quickly. Absorbed water darkens oak long
    // after a crest leaves, without a persistent painted specular stripe.
    if(m==1)col*=1.-after*float3(.42,.351,.29);
    if(m==9)w=max(w,.57*soak*soak);
    col*=1.-w*(metal?float3(.29,.24,.21):float3(.51,.418,.361));
    float3 beforeReflection=col;
    #include "reflection44.inc"
    if(m==9 && layeredHull){
       #include "ironReturn.inc"
    }
    if(m==1&&!p.drydock){
       // The wet bilge loses broad sky fill near the swell, while a
       // breaking crest still throws light back onto the curved boards.
       float contact=clearDay59(p)*wall*(1.-smoothstep(.04,1.32,gap));
       col*=1.-contact*float3(.33,.30,.24);
       col+=waterLight*ao*contact*.74;
    }
    if(side61>.001){
       float near61=1.-smoothstep(.02,.71,above61);
       float curl61=above61-.26*pressure61+.21*(grit.x-.5)+.34*(salt.g-.5);
       float film61=1.-smoothstep(.035,.20+.27*pressure61,abs(curl61));
       float wet61=pressure61*film61*smoothstep(.24,.74,grit.g+.40*(salt.b-.5));
       // A dark contact shadow under broken waterlets. Leave sound oak
       // visible between them, even on a sunlit foaming crest.
       col*=1.-near61*side61*float3(.42,.38,.33);
       col=mix(col,whiteWater(E,.48,.62),wet61*(.57+.21*beam));
    }
    if(fitting){
       float brine=(1.-smoothstep(.025,.152,abs(h)/p.scale))*(.24+.41*tide.w);
       col=mix(col,whiteWater(E,.55,.42),brine);
    }
    float skin=exp(-abs(P.y-tide.x-.1-.18*grit.y)*4.);
    col=mix(col,whiteWater(E,.48,.62),skin*tide.w*(.12+.35*salt.y)*(1.-.82*side61));
    col*=(.81+.19*ao)*(1.-.66*covered);
    if(!fitting && P.x>7.7 && (m==0||m==1||m==2||m==9))
       col=railContact(col,P,salt,E,marks,p);
#ifndef FORGE_SHIP
    if(p.drydock){
       float key=.66+.46*saturate(dot(N,normalize(float3(-.52,.51,-.73))));
       float edge=smoothstep(.58,.98,1.-abs(dot(V,N)));
       col=mix(col,base*key,.64)+edge*float3(.114,.124,.138);
       col=mix(col,float3(.74,.9,.814),.78*(1.-smoothstep(.016,.034,abs(P.y))));
       float actual=p.stow.x-P.x*p.stow.y;
       float boundary=1.-smoothstep(.017,.041,abs(P.y-actual));
       col=mix(col,float3(1.,.61,.12),.93*boundary);
       col=mix(col,float3(.021,.168,.212),.29*(1.-smoothstep(-.05,.01,P.y-actual)));
    }
#endif
