    // finishHull supplies a camera-facing normal from the *deformed* mesh,
    // filtered rig shadows, cloud transmission and the sea's reflected light.
    bool canvas=m<=6;
    bool matting=canvas&&((p.hull>=7&&p.hull<=9)||(p.hull==17&&!course));
    float3 bundle=float3(in.soft);
    const bool added=matting&&bundle.y<-1.5;                      // 加装在硬帆船上的帆，见 reedrig.inc
    float4 cane108=0.;                                            // 它的竹条：颜色、盖住多少。染完纹章再压上去
    bool wound=canvas&&!matting&&bundle.y>=-.0005;
    uint piece=in.kind>>7&7u;
    float2 material=v;
    float clew=.5;
    if(m==5){
       float3 a=p.hull?cvCorner(piece,p.hull,0):triAnchors[0];
       float3 b=p.hull?cvCorner(piece,p.hull,1):triAnchors[1];
       float3 c=p.hull?cvCorner(piece,p.hull,2):triAnchors[2];
       clew=clamp(dot(c-a,b-a)/max(.0001f,dot(b-a,b-a)),.24f,.75f);
       material.x=mix(v.x,clew,v.y);
    }
    // Invert the screen-to-cloth Jacobian. The sign keeps the weave
    // attached on either tack and cancels the view-facing flip of N.
    float3 smoothN=float3(in.canvasNormal);
    if((p.hull>=18||isGalleon(p.hull))&&canvas&&!wound&&length_squared(smoothN)>.34){
       smoothN=normalize(smoothN);
       float check=dot(smoothN,N);
#if defined(DUEL_DAMAGE)
       float smoothWeight=.93*smoothstep(.32,.85,abs(check));
       smoothWeight*=1.-smoothstep(.1,1.65,p.damage51.w);
       N=normalize(mix(N,smoothN*sign(check),smoothWeight));
#else
       N=normalize(mix(N,smoothN*sign(check),.93*smoothstep(.32,.85,abs(check))));
#endif
    }
    float2 dx=dfdx(material),dy=dfdy(material);
    float detSign=sign(dx.x*dy.y-dx.y*dy.x);
    float3 du=dfdx(in.rel)*dy.y-dfdy(in.rel)*dx.y;
    float3 across=du*(detSign*rsqrt(max(1.e-18f,dot(du,du))));
    float side=detSign*sign(dot(D,N));
    across-=N*dot(across,N);
    float3 along=cross(N,across)*side;
    float4 clothTex=float4(craft.sample(aniso,material*float2(1.39,2.03),3));
    float yarnLuma=clothTex.r-.53;
    float sailWear=smoothstep(.24,.80,clothTex.g+.08*yarnLuma);
    float2 edge=min(v,1.-v);
    if(m==5)edge.x*=1.-v.y;
    float rim=min(edge.x,edge.y);
    float rimAA=max(.0003f,.56*fwidth(rim));
    float hem=(1.-smoothstep(.003,.023+rimAA,rim))*(1.-smoothstep(.018,.065,rimAA));
    float thickness=.31*hem;
    float contact=0.;
    float2 slope=.047*(clothTex.ba-.5);
    float gain=1.+.395*yarnLuma+.104*(clothTex.g-.44)+.036*(salt.x-.5);
    if(matting){
       const float bays=added?round(fract(bundle.z)*32.):float(panelCount(p.hull,int(min(2u,uint(bundle.z)))));
       float strips=added?5.:p.hull==8?9.:bundle.z<.5?8.:5.;
       float3 cloth=in.rgb;
       if(added){                                                 // 主帆的旧色、补过的格子烤在船模上，这里没有，照它的比例现挑
          constant ReedCloth& own=reedCloth(p);const float2 at=floor(float2(v.x*strips*.5,bundle.x));
          const float lot=fract(sin(dot(at,float2(12.99,78.23))+7.*float(uint(bundle.z))+3.*bays)*43758.5);
          cloth=mix(cloth*(.88+.24*fract(lot*7.3)),own.patch.rgb,lot<own.patch.w*.8?.85f:0.f);
       }
       uint j=min(2u,uint(bundle.z));
       float exposure=saturate(abs(p.pressure[j]));
       base=reedFace(cloth,v,float2(v.x*strips,bundle.x),clothTex.g,sailWear,beam,exposure,p.climate.y);
       if(p.hull>=7u && p.hull<=9u){
          // The strips run through each individual mat. Worn sides, doubled
          // seams and stitched reinforcement all move with its bamboo edges.
          float2 sheet=float2(v.x*strips,bundle.x);
          float2 cell=fract(sheet);
          float2 halfcell=abs(cell-.5);
          float2 pix=fwidth(sheet);
          float pace=fract(dot(floor(sheet),float2(.372,.691))+.21);
          float braid=reedBand(sheet.x+.024*sin(5.*sheet.y),.026,pix.x);
          float edgeSpan=1.-smoothstep(.018,.044+pix.x/strips,min(v.x,1.-v.x));
          float seam=reedBand(sheet.y,.058,pix.y);
          float stitch=reedBand(sheet.y*15.,.13,pix.y*15.)*braid;
          float apron=1.-smoothstep(.046,.165+pix.y,min(bundle.x,bays-bundle.x));
          float mended=smoothstep(.86,.89,pace)*(1.-smoothstep(.314,.345+pix.x,halfcell.x))*(1.-smoothstep(.24,.26+pix.y,halfcell.y));
          float fold=sin(3.141593*cell.y);
          float2 woven=float2(sheet.x*1.7,sheet.y*1.9);
          float4 rush=float4(craft.sample(aniso,woven,3));
          float3 rimColour=float3(.92,.564,.236);
          float battenMark=reedBand(sheet.y+.104,.019,pix.y);
          float corner=(1.-smoothstep(.042,.28,min(sheet.x,strips-sheet.x)))*(1.-smoothstep(.05,.39,.5-halfcell.y));
          float rub=saturate(.19+.48*rush.g+.36*sailWear+.37*hem);
          base=mix(base,cloth*float3(1.11,1.18,1.20),.27);
          base*=1.+.092*fold+.055*(pace-.44)+.11*yarnLuma-.11*braid+.29*(rush.r-.49);
          base=mix(base,rimColour,.27*battenMark+.14*corner+.08*rub);
          slope+=.074*(rush.ba-.5);
          
          base=mix(base,base*float3(1.24,1.37,1.43),.61*mended);
          base=mix(base,float3(.374,.157,.073),.29*seam+.59*max(edgeSpan,apron));
          base+=float3(.18,.118,.072)*(stitch+.65*reedBand(sheet.y+.084,.014,pix.y));
          slope.x+=.05*sin(31.416*sheet.x)*(1.-smoothstep(.03,.17,pix.x));
          if(p.hull==9u){
             // Double selvage following the hem. No European charges on the mats.
             float inch=min(v.x,1.-v.x);
             float stripe=(1.-smoothstep(.003,.006+fwidth(v.x),abs(inch-.029)))*(1.-smoothstep(.009,.033,fwidth(v.x)));
             float crown=1.-smoothstep(.005,.015+fwidth(v.y),abs(v.y-.962));
             base=mix(base,float3(.99,.625,.269),.63*max(stripe,crown));
             base*=float3(1.04,.84,.78);
          }
          if(p.hull==8u)base=mix(base,float3(.88,.765,.478),.11+.105*rub);
          thickness+=.39*edgeSpan+.29*seam+.16*mended;
       }
       float row=2.*fract(bundle.x)-1.;
       float visible=1.-smoothstep(.18,.58,fwidth(bundle.x));
       float joint=row*row*visible;
       slope.y+=.115*row*visible*exposure;
       contact=.26*joint+.18*(1.-junkSpread(int(j),p));
       thickness+=.62+.31*joint;
       if(added&&bundle.y>-2.5){                                  // 竹条：一根圆杆的明暗，底下一道影子，隔一段一个绑扣
          const float2 at=float2(bundle.x,v.x*strips*2.);const float2 aa=max(fwidth(at),1e-4f);
          const float off=at.x-round(at.x),r=.075f,seen=saturate(1.6-aa.x*2.4),in1=(1.-smoothstep(r-aa.x,r+aa.x,abs(off)))*seen;
          const float under=(1.-smoothstep(0.f,.13f,off-r))*step(0.f,off)*seen,tie=(1.-smoothstep(.045f,.045f+aa.y,abs(fract(at.y)-.5)))*in1*saturate(1.2-aa.y*5.);
          const float roundness=sqrt(max(0.f,1.-off*off/(r*r)));
          base*=1.-.34*under;cane108=float4(mix(reedCloth(p).cane.rgb*(.50+.56*roundness),float3(.71,.54,.31),.8*tie/max(in1,1e-3f)),in1);
          slope.y=mix(slope.y,.9*off/r,in1);thickness=max(thickness,1.6*in1);
       }
    }else if(canvas){
       // The warp is cut straight in the plane of the linen. Slight bowing
       // of the stitched edges varies with the width of each individual bolt.
       float count=p.hull==17?13.:p.hull==16?17.:p.hull==15?15.:(m==5||p.hull==14)?13.:12.;
       float cut=material.x*count;
       float bow=v.y*(1.-v.y);
       float stripes=cut+.16*bow*sin(1.73*cut+.81*piece+2.2*v.y);
       float aa=max(.002f,.57*fwidth(stripes));
       float seen=1.-smoothstep(.105,.48,aa);
       float s=fract(stripes+.5)-.5;
       float stitch=(1.-smoothstep(.005,.026+aa,abs(s)))*seen;
       float bolt=floor(stripes)+17.*float(piece)+3.*float(m);
       float panel=fract((bolt*.173+.317)*bolt+.16)-.5;
       float bar=v.y-.621-.015*sin(6.283185*material.x);
       float barAA=fwidth(bar);
       float reef=(1.-smoothstep(.002,.007+barAA,abs(bar)))*(1.-smoothstep(.007,.021,barAA));
       float ties=(1.-smoothstep(.004,.027,abs(bar)))*lineAt(s,.016)*seen;
       float seamTape=(1.-smoothstep(.001,.004+rimAA,abs(rim-.031)))*(1.-smoothstep(.006,.016,rimAA));
       base*=1.+.082*panel*seen-.074*reef-.14*ties;
       #include "lateenCloth.inc"
       #include "flax34.inc"
       float doubling=p.hull<7&&p.hull!=1&&!isGalleon(p.hull)?yardCanvas(base,p,v,material,m,piece,course,sailWear,seen,panel,yarnLuma,clothTex.g):0.;
       if(fittedRig(p.hull)){
          float blot=grit15(material*float2(2.42,1.02)+float2(.37*piece,.21*m),noise);
          float foldwear=(1.-smoothstep(.0,.129,rim))+.38*reef;
          float soil=saturate(.25*foldwear+.16*(1.-v.y)+.32*blot+.12*(panel+.5));
          base=mix(base,float3(.57,.41,.23),soil*.37);
          gain*=1.+.067*panel-.17*foldwear*blot-.11*reef-.12*ties;
       }
       gain-=.072*stitch+.075*seamTape;
       // A shallow rounded shoulder beside each stitched, doubled edge.
       gain+=.042*seen*(1.-smoothstep(.014,.115,abs(s-.076)));
       thickness+=.51*stitch+.21*reef+.29*ties+.54*doubling+.16*seamTape;
       // The raised lip catches light from one side only. Width limits
       // remove the fine relief in fleet and distant shots.
       float lip=saturate(1.-abs(s)*9.);
       slope.x+=seen*(s*6.4*lip*lip+.068*(fract(stripes)-.5)*(1.+panel));
       float bay=bundle.x*6.+.08*sin(13.*bundle.x);
       float tie=1.-smoothstep(.01,.19,abs(fract(bay+.5)-.5));
       if(wound){
          float phase=bundle.z*2.+.7*bay;
          float ridges=cos(phase)*(1.-smoothstep(.8,3.,fwidth(phase)));
          gain+=.073*ridges-.146*tie;
          base*=float3(.972,.944,.90);
          contact=.16+.22*tie;
          thickness=1.;
       }else{
          float packed=smoothstep(.032,.56,abs(bundle.z));
          float nip=1.-smoothstep(.012,.14,-bundle.y);
          contact=packed*nip*(.32+.24*tie);
          thickness+=.65*packed*nip;
          // Pull lines converge at the actual triangular clew, or the two
          // square clews. Their directions differ with sheet load and tack.
          float pressure=m==5&&!p.hull?p.trianglePressure.x:p.pressure[min(piece,3u)];
          float slack=1.-saturate(abs(pressure));
          float x=m==5?material.x-clew:v.x<.5?v.x:v.x-1.;
          float y=1.-v.y;
          float hand=x<0.?-1.:1.;
          float r=abs(x)+y;
          float pull=1.-smoothstep(.045,.47+.065*hand*pressure,r);
          float ray=abs(x)/(.029+r);
          float a=ray*(19.+hand*2.3)+r*(4.7+2.*pressure)+.84*sin(9.*ray+hand);
          float fan=sin(a)*pull*(1.-smoothstep(.65,2.7,fwidth(a)));
          slope+=float2(hand*(1.-ray),ray)*fan*(.195+.082*slack);
          float gather=1.-smoothstep(.01,.26,-bundle.y);
          float ripple=36.*material.x+2.4*sin(9.*material.x+v.y)+v.y*(3.+pressure*4.);
          slope.x+=sin(ripple)*(.062+.086*slack+.127*gather)*(1.-smoothstep(.68,2.5,fwidth(ripple)));
       }
    }
    if(course){
       base=selvedge(base,v);
       if(!crested(in.kind)&&!(p.crest.x>>4&3u))base=sailInsignia(base,frontPigment(v,m,p,q),p.identity,m,p.hull,piece,p.rigFit?!(p.rigFit&32u):p.liftStock>.5,command46(p),lion);
    }
#ifdef FORGE_SHIP
    if(crested(in.kind))base=forgePaint(base,in.rgb,in.art,p,lion);
#else
    if(crested(in.kind))base=crestPaint(base,in.rgb,v,in.kind,p,lion);
#endif
    if(added)base=mix(base,cane108.rgb,cane108.w);
    if(canvas && !wound && fittedRig(p.hull)){
       base=linenD(base,material,sailWear,float(piece)*.9+1.2,course,bundle.x<1.5);
    }
    if(!canvas&&!crested(in.kind)&&!(p.crest.x>>4&3u)){const uint2 e=ensign104(p);base=e.x>=7u&&e.x<=9u&&e.y!=0u?eastPennant(v,m):flagInsignia(frontPigment(v,m,p,q),e.y,m,e.x,command46(p)&&!(p.crest.x&64u),lion);}
    if(!canvas&&(m==7||m==8)&&warSide(p)&&!crested(in.kind))base=warCloth(base,v,m,p);
    if(!p.hull&&course&&p.scale>.52)thickness+=.58*stitchRepairs(base,v,m,yarnLuma,clothTex.g);
    base*=mix(float3(1.),float3(.898,.824,.71),sailWear*(.15+.33*v.y+.24*hem));
    // Broad modelling comes exclusively from the loaded mesh. Normal
    // relief only resolves folds narrower than the simulation grid.
    float3 face=normalize(N+side*(across*slope.x+along*slope.y));
    float nl=dot(face,L);
    float skyViewFactor=saturate(.5+.5*face.y);
    float front=saturate(nl);
    float back=saturate(-nl);
    float dye=saturate(1.14-1.24*dot(base,float3(.25,.62,.13)));
    float thin=saturate(.96-thickness+.074*(salt.y-.5))*(1.-.72*dye);
    // A grazing ray travels through more fibres. Keep light through an
    // individual bolt distinct from its folded edge or the pigment above it.
    float through=back*thin*(.19+.81*back);
    // Unoccluded solar rays and rays already filtered through other sails
    // are disjoint. Dye and local backlighting still act on both paths.
    float passed=direct*shade44.through;
    float totalBeam=beam+passed;
    float sheltering=1.-.43*contact-.085*hem-.087*max(0.f,direct-totalBeam);
    // A cool overhead hemisphere, brighter towards the solar horizon,
    // and a separate swell-modulated lower hemisphere.
    float horizonLight=saturate(.5+.5*dot(face.xz,L.xz));
    float3 indirect=sky*(.204+.51*skyViewFactor+.16*horizonLight*(1.-.6*E.veil));
    indirect*=1.-.24*totalBeam;
    indirect+=bounce*(.47-.39*skyViewFactor);
    indirect*=sheltering;
    float3 key=solar*(1.06*front+.049*back);
    key+=solar*float3(.908,.768,.52)*through*(1.+.47*forwardScatter(-V,L));
    // Reduce direct irradiance along the long path through the atmosphere.
    // Warm channel compression otherwise flattens the foil at sunset.
    float lowSun=p.skyTime.z*(1.-p.overcast);
    float pathLight=1.-lowSun*(.47+.24*(1.-abs(nl)));
    float depthTint=saturate(shade44.layers-1.);
    // Multiple sheets reduce the angular aperture to the sky. Do not
    // count another sheet when the only blocker is a spar or a stay.
    float shadeWeight=saturate(1.-light)*saturate(shade44.layers)*direct;
    indirect*=1.-shadeWeight*(.047+.145*depthTint);
    float3 filtered=passed*mix(float3(1.,.82,.54),float3(1.,.68,.35),depthTint);
    // The upstream sheet is also a broad diffuse emitter. Estimate its
    // contribution on the lee face without creating a second sharp sun.
    float3 linenReturn=filtered*(.33+.21*skyViewFactor)*solar*(1.-.41*dye);
    float3 lit=indirect*(1.-.085*lowSun)+(beam*key+(.81*filtered)*key+linenReturn)*pathLight;
    // A fold facing the cooler vault gets more blue skylight. Along the
    // horizontal weave the terminator moves when the yard swings.
    float lift=saturate(.5+.5*dot(face,normalize(float3(-L.x,.54,-L.z))));
    float returnLight=totalBeam*lift*(1.-.48*dye);
    lit+=float3(.039,.068,.122)*returnLight;
    if(canvas&&!matting&&!wound){
       // Scattering in the flax softens the terminator, even when the
       // beam meets the cloth at a shallow angle. Use the same projected
       // blockers as the key, preserving the moving shadows of the rig.
       float day=clearDay59(p);
       float flax=day*(1.-.83*dye);
       float cool=smoothstep(-.19,.012,base.b-base.r);
       float yarn=flax*(.28+.72*cool);
       float transmit=thin*(beam+.52*passed);
       float wrap=1.-.49*abs(nl);
       float head=1.-smoothstep(.012,.22,-bundle.y);
       float peak=smoothstep(.34,.91,abs(nl));
       lit+=float3(.43,.252,.081)*solar*(transmit*wrap*yarn);
       lit+=float3(.025,.13,.24)*(peak*transmit*yarn);
       lit*=1.+yarn*float3(.27,-.051,-.28);
       lit*=1.-flax*(.31*head+.17*(1.-light)*direct);
    }
    float grazing=1.-saturate(abs(dot(face,V)));
    float albedo=canvas?.901:.969;
    col=base*albedo*(gain-.063*hem)*sqrt(max(lit,float3(.035)));
    if(canvas){
       float inclined=abs(nl);
       float angleShade=smoothstep(.29,.98,inclined);
       col*=1.+(.148+.139*lowSun)*totalBeam*(angleShade-.67);
       col*=1.-.113*lowSun;
    }
    col+=sky*(.039*grazing*grazing*grazing)*sheltering;
    col*=1.-.079*E.veil*(1.-.49*skyViewFactor);
