    // Wet grain is smoother than dry grain. Keep the film attached to the
    // rotating hull. Wave displacement belongs to the reflector below it.
    float3 filmN=normalize(mix(finishN,N,w*(m==1?.46:.22)));
    float3 ray=reflect(-V,filmN);
    bool enamel=m==0&&!trim;
    float polish=metal?(1.-.83*stain):enamel?(1.-.77*wear):0.;
    float sheen=saturate(.72*w+.28*polish);
    float3 bank=sky;
    if(sheen>.015 && ray.z>.12 && ray.y>0.){
       float inv=1./max(.17f,ray.z);
       const float at=.5+ray.x*focal*p.height/p.width*inv;
       float match=smoothstep(.12,.48,ray.z)*(1.-smoothstep(.39,.5,abs(at-.5)));
       if(!remote&&match>.001)bank=mix(sky,float3(skyView.sample(skyRound,skyLook(ray,p),level(0)).rgb),
                              match*(.42+.46*polish)*p.skyTime.y);
    }
    float3 seaReturn=bounce;
    float3 waterLight=0.;
    float gap=max(0.f,above61);
    float wall=saturate(1.-localN.y);
    if(remote){                                               // 远船：水面往船壳上反的光按平静的水算个平均
       const float near=exp2(-gap*.73)*wall*(1.-smoothstep(5.,7.,gap));
       waterLight=near*(blue*E.ambient*.27+solar*float3(.51,.79,.86)*(.045*direct));seaReturn=mix(bounce,blue*(.60+.60*E.ambient),near);
    }else if(!p.drydock && m!=3 && wall>.01 && gap<7.){
       // Intersect a broad cone around the flat-sea solar return with the
       // local waterline. Keep the footprint offshore even on the lee side.
       float reach=gap*p.scale;
       float2 source=L.xz+N.xz*(.38+max(0.f,-dot(N.xz,L.xz)));
       float2 tap=xz-swell.xz+.32*p.scale*N.xz+source*(reach/(.45+L.y+.14*gap));
       // For each FFT band, horizontal displacement is proportional to
       // slope divided by wave number. Use the two peak wave numbers and
       // widen the filter with height to integrate unresolved ripples.
       float3 chop=seaVector(float3(d.sample(tile,spectralUV(tap,1,p),1,level(1.+min(1.6f,.34*reach))).xyz),p);
       float2 slope=(.78*chop.xz+.15*swell.xz)/p.chop;
       float3 face=normalize(float3(-slope.x,1.,-slope.y));
       float3 toSea=reflect(L,face);
       float returnUp=smoothstep(-.04,.31,-toSea.y);
       float incidence=saturate(dot(N,toSea));
       // Unobstructed and sail-filtered rays occupy disjoint filter taps.
       // Some of the offshore footprint lies clear of the hull's own shadow.
       float transmission=shade44.light+shade44.through;
       float beamPath=returnUp*saturate(dot(face,L))*direct*(.38+.62*transmission);
       float crest=saturate(.22+.39*chop.y+.10*swell.y+.058*tide.y+.34*tide.w);
       float strength=crest*(.54+.46*crest);
       float near=exp2(-gap*(.84-.38*strength))*wall*(1.-smoothstep(5.,7.,gap));
       // The patch subtends more sky on an incoming slope. This broad
       // component survives cloud shadows, the focused return does not.
       float facing=saturate(.45+1.72*dot(slope,N.xz)-.61*N.y);
       float scatter=(.17+.49*strength)*(.35+.65*facing);
       float3 flood=blue*E.ambient*scatter;
       float3 sunBack=solar*float3(.51,.79,.86)*beamPath;
       float focus=incidence*(.08+.54*strength)*(.43+.57*facing);
       waterLight=near*(flood+sunBack*focus);
       // The near side of a rolling lip brightens the lower strakes,
       // even where sail or rail shadow removes the direct sun.
       float scatter61=aero61*(.43+.57*facing)*near;
       waterLight+=scatter61*(E.ambient*float3(.118,.285,.35)+sunBack*.29);
       // Broader return on wet planking, tighter on sound lacquer or clean iron.
       float align=saturate(dot(ray,toSea));
       float glint=exp2((align-1.)*(10.+26.*polish));
       float3 reflected=blue*(.51+.52*E.ambient)+flood+sky*(.17*strength*facing*E.ambient);
       reflected+=sunBack*(.19+.61*strength)*glint;
       seaReturn=mix(bounce,reflected,saturate(near*1.42));
    }
    // Integrate the horizon across small dry facets. Preserve a sharper
    // reflection and full solar highlights on the wet lower strakes.
    float facets=fine60*(1.-w);
    float blur=.34-.16*polish-.05*w+.29*facets*polish;
    float3 pool=mix(seaReturn,bank,smoothstep(-blur,blur,ray.y));
    if(metal)col=mix(col,pool*(.57+.21*grit.r)*ao,(.24+.34*grazing)*polish);
    float reflectance=.038*grazing+(.14+.29*grazing+.047*runoff)*w;
    if(enamel)reflectance+=polish*(.036+.11*grazing);
    col+=pool*ao*reflectance*(1.-.35*stain)+waterLight*ao;
    col+=solar*beam*(spec*(gloss*(1.-.53*facets)+.18*w)+draw*(.113*(1.-.37*facets)+.33*w));
    col+=glaze*(.17*sky+.14*solar*beam);
    float return61=glaze*recede61*(.46+.54*trails);
    col+=return61*ao*(.22*seaReturn+.13*sky*E.ambient+.07*solar*beam);
    if(!p.drydock && (m==1||m==9)){
       float margin=abs(P.y-tide.z-.19-.29*(salt.x-.5));
       float deposit=exp2(-3.26*margin)*wear*side*(1.-w)*(.34+.66*patch);
       col+=float3(.176,.166,.127)*deposit*ao*E.ambient;
    }
