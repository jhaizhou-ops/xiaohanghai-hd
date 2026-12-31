 // ---------- 玩家捏的船 ----------
 // 网、遮挡图、船形表都是照图纸现长的（forge/own.h），占船壳表最后几格；画法用另编的那份着色器（FORGE_SHIP），一条捏的船也没有时那份根本不装
 struct OwnShip{std::shared_ptr<const forge::Own> made;Buf rows;Tex art;Buf muzzles;int gunsOf=-1;bool spotted=false;std::vector<simd_float2> spots;Buf tinyMesh,tinyIndex;std::vector<Part> tinyParts;};OwnShip ownShips[SHELLS-SHELL_OWN];
 id<MTLLibrary> ownLib=nil;struct Named{NSString *vs,*fs;unsigned kin;};std::unordered_map<const void*,Named> names;std::unordered_map<const void*,PS> ownTwin;std::unordered_map<const void*,CS> ownStep;Buf kinForms;unsigned kinAt=~0u;CS watchPS;PS fumePS,stuffPS[2][2];
 static inline bool alone=false;                              // 小船厂 app：海上只有正捏着的那条，旧船的船模、遮挡图一样也不装
 void (*ownLens)(Params&)=nullptr;                          // 小船厂开到海上时镜头归它自己
 void named(PS c,NSString *vs,NSString *fs,unsigned kin){names[(__bridge void*)c]={vs,fs,kin};}
 id<MTLLibrary> ownLibrary(){if(!ownLib){ownLib=goods_lib(dev,duel?@"bin/duel_own.metallib":@"bin/ocean_own.metallib");ownLib.label=duel?@"duel_own":@"ocean_own";}return ownLib;}
 // 同一样画法，换成认得捏船的那份。船身的顶点整个换掉，别的只换里头查船形的几处
#ifdef PLAIN_GPU
#define DREW mac_own_drew();      // 正画着捏的船：显卡这时候停了，就记它头上（port/mac/fell.mm）
#else
#define DREW
#endif
 PS ownPass(PS was){DREW 
   auto &to=ownTwin[(__bridge void*)was];if(to)return to;if(was==touchPS88)return to=touchPass88(@"forgeTouchV",ownLibrary());const auto it=names.find((__bridge void*)was);if(it==names.end()){fprintf(stderr,"[RED] 捏的船：不认得这样画法\n");abort();}
   static NSDictionary *const swap=@{@"shipV":@"forgeV",@"mirrorV":@"forgeMirrorV",@"castV":@"forgeCastV",@"layerV":@"forgeLayerV",@"castV51":@"forgeCastV51",@"submergedV83":@"forgeSubmergedV",@"touchV88":@"forgeTouchV"};
   return to=render(swap[it->second.vs]?:it->second.vs,it->second.fs,ownLibrary(),it->second.kin);
 }
 CS ownRun(CS was,NSString *name){DREW auto &to=ownStep[(__bridge void*)was];return to?to:to=compute(name,ownLibrary());}
 // 拿捏的船的参数去跑底船那份着色器之前，先抹掉船壳号。那份里按壳号查的表（model/shells.metal.inc）只有 17 格，捏的从 17 号起，读到表外；
 // 底船是竹帆的（7、8、9 号，29 型就是 9 号）还拿读出来的数再当下标，一下跳到 52 GB 外，Windows 上显卡当场停（2026-12-29 内测 某位玩家，都是 29 型做底）。苹果上读表外不吭声，走查看不出来
 static void asBase(Params &v){if(ownShell(int(fameOf(v))))v.crest.x&=~(31u<<16);}
 bool crafted(int seat)const{return ownShell(int(fameOf(seat?escorts[seat-1].view:p)));}
 // 船照捏的画、海上别的都照底船算：有的老驱动画捏船船身没事，一出海就停（内测 某位玩家，UHD 630），停在捏船那份着色器里只有海上才跑的某一道。这一档把那些道全换回原来那份，倒影、值更的人、冒的烟、船灯没有能换的，先不画
 static bool plainSea(){static const bool on=getenv("OWN_SEA")!=nullptr;return on;}
 bool craftedSea(int seat)const{return crafted(seat)&&(p.drydock||!plainSea());}
 bool craftedSea()const{return craftedAny()&&(p.drydock||!plainSea());}
 bool craftedAny()const{if(crafted(0))return true;EACH104(j)if(crafted(j+1))return true;return false;}
 OwnShip &ownAt(unsigned f){return ownShips[int(f)-SHELL_OWN];}
 bool ownStale()const{for(int f=SHELL_OWN;f<SHELLS;f++)if(auto &o=ownShips[f-SHELL_OWN];o.made&&loadedFame>>f&1&&o.made->seq!=forge_seq(f))return true;return false;}      // 图纸换过了
 void dropOwn(){for(int f=SHELL_OWN;f<SHELLS;f++){auto &o=ownShips[f-SHELL_OWN];if(!o.made||o.made->seq==forge_seq(f))continue;o={};shelter[39+f]=nil;const int base=legendMesh(f);for(int i=base;i<base+2;i++){hullMesh[i]=hullIndex[i]=nil;parts[i].clear();}}}
 const forge::Own &takeOwn(unsigned f){
   auto &o=ownAt(f);if(o.made)return *o.made;o.made=forge::own(int(f));const auto &b=*o.made->near;o.rows=[dev newBufferWithBytes:b.rows.data() length:sizeof b.rows options:MTLResourceStorageModeShared];o.art=forge::picture(dev,queue,o.made->plan.art);return *o.made;
 }
 // 船台上正捏着的：每动一下就换一条，不走登记处。live 是船台自己要的样子，不看船速和收帆
 struct{bool on=false,still=false;float sail=1,wing=1,oars=0,lean=0;}ownLive;
 void putOwn(int f,std::shared_ptr<const forge::Own> made){auto &o=ownAt(unsigned(f));const Tex art=o.art;o={made,nil,art};const auto &b=*made->near;o.rows=[dev newBufferWithBytes:b.rows.data() length:sizeof b.rows options:MTLResourceStorageModeShared];const int at=legendMesh(unsigned(f));loadOwn(at,unsigned(f),false);if(made->far!=made->near)loadOwn(at+1,unsigned(f),true);else hullMesh[at+1]=hullIndex[at+1]=nil;if(b.shade.size()||!shelter[39+f])shadeOwn(39+f);}
 void loadOwn(int at,unsigned f,bool far){
   const auto &own=takeOwn(f);fillOwn(far?*own.far:*own.near,hullMesh[at],hullIndex[at],parts[at]);
   if(auto &o=ownAt(f);far&&own.tiny&&!o.tinyMesh)fillOwn(*own.tiny,o.tinyMesh,o.tinyIndex,o.tinyParts);
 }
 // 头一回要才交给显卡，往后谁要都给这一份；交出去了，自己那份放掉
 template<class F> static auto once(const forge::Built &b,std::shared_ptr<void> &kept,F make)->decltype(make()){
   static std::mutex m;std::lock_guard<std::mutex> l(m);if(!kept){kept=std::shared_ptr<void>((__bridge_retained void*)make(),[](void *p){CFRelease(p);});if(b.spare){auto &w=const_cast<forge::Built&>(b);if(&kept==&b.gpuV)std::vector<forge::Vertex>().swap(w.v);else if(&kept==&b.gpuI)std::vector<uint32_t>().swap(w.i),std::vector<uint8_t>().swap(w.who);else std::vector<uint8_t>().swap(w.shade);}}
   return (__bridge decltype(make()))kept.get();
 }
 void fillOwn(const forge::Built &b,Buf __strong &mesh,Buf __strong &index,std::vector<Part> &L){
   mesh=once(b,b.gpuV,[&]{return [dev newBufferWithBytes:b.v.data() length:b.v.size()*24 options:MTLResourceStorageModeShared];});index=once(b,b.gpuI,[&]{return [dev newBufferWithBytes:b.i.data() length:max<size_t>(4,b.i.size()*4) options:MTLResourceStorageModeShared];});L.clear();const auto one=[&](int start,int count,int stuff,bool still,bool hard){if(count<=0)return;Part q{};q.start=start;q.n=count;q.id=q.armor=q.battery=-1;q.bits=31;q.still108=still;q.hard124=hard;q.canvas34=!hard;q.clip=!hard&&b.form[198]>.01f;q.stuff=stuff;q.seq=int(L.size());L.push_back(q);};
   const auto add=[&](forge::Range r,bool still,bool hard){const int a=r.count-r.stuff-r.gem;one(r.start,a,0,still,hard);one(r.start+a,r.stuff,1,still,hard);one(r.start+a+r.stuff,r.gem,2,still,hard);};      // 换了料的几块单画
   add(b.shell,true,true);add(b.solid,true,true);add(b.live,false,true);add(b.cloth,false,false);
 }
 static const std::vector<uint8_t> &plainShade(){static const std::vector<uint8_t> v(256*128*96);return v;}      // 手正拖着的那一刻还没算遮挡
 void shadeOwn(int i){
   const auto &b=*takeOwn(unsigned(i-39)).near;auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:256 height:128 mipmapped:NO];td.textureType=MTLTextureType3D;td.depth=96;td.storageMode=MTLStorageModeShared;td.usage=MTLTextureUsageShaderRead;
   const auto make=[&]{Tex t=[dev newTextureWithDescriptor:td];[t replaceRegion:MTLRegionMake3D(0,0,0,256,128,96) mipmapLevel:0 slice:0 withBytes:b.shade.size()?(const void*)b.shade.data():plainShade().data() bytesPerRow:256 bytesPerImage:256*128];return t;};
   shelter[i]=b.spare?once(b,b.gpuShade,make):make();      // 台上那条随捏随烤，不留
 }
 // 头重脚轻的船歪着：图纸上的一点歪过去在哪儿，和 forgeV 里那一步一样
 static forge::V3 ownTilt(const forge::Built &b,forge::V3 q){const float c=cosf(b.form[5]),s=sinf(b.form[5]),y=q.y-b.form[2];return {q.x,b.form[2]+c*y-s*q.z,s*y+c*q.z};}
 float ownBroad(int f)const{const auto *m=ownShips[f-SHELL_OWN].made.get();return m?m->near->broad:5.4f;}      // 从中线到最外头：船身、边上的窄船、桨
 float ownPeak(int f){return takeOwn(unsigned(f)).near->peak;}
 // 值更的人站哪儿：站得住的几处里匀着挑，左右轮着来，头一个尽量靠船尾
 std::vector<simd_float2> ownSpots(int f){
   auto &o=ownAt(unsigned(f));if(o.spotted)return o.spots;o.spotted=true;const auto &b=*takeOwn(unsigned(f)).near;std::vector<int> room;for(int j=0;j<37;j++)if(b.stand[j][0])room.push_back(j);const int n=min(8,int(room.size())/2);
   for(int i=0;i<n;i++){const int j=room[size_t((i+.5f)*room.size()/n)];o.spots.push_back(simd_make_float2(float(j-18),float(i&1?-1:1)*max(0.f,.01f*b.stand[j][1]-.95f/b.metre)));}return o.spots;
 }
 void ownWatch(id<MTLComputeCommandEncoder> e,const Params &v){
   const unsigned f=fameOf(v);const auto spots=ownSpots(int(f));const auto &b=*takeOwn(f).near;simd_float4 to[16]{};const float grow=shipPlan[v.hull].metres/b.metre;
   for(int i=0;i<8;i++){const auto s=spots.empty()?simd_float2{0,0}:spots[size_t(i)%spots.size()];const int j=clamp(int(lroundf(s.x))+18,0,36);const auto q=ownTilt(b,{s.x,.01f*b.stand[j][0],s.y});to[i]={q.x,spots.empty()?-40.f:q.y,q.z,grow};
     const forge::V3 *m=nullptr;for(auto &t:b.masts)if(!m||fabsf(t.x-s.x)<fabsf(m->x-s.x))m=&t;if(m){const auto a=ownTilt(b,{m->x,m->y+.46f*(m->z-m->y),0});to[8+i]={a.x,a.y,a.z,1};}}      // 手里拽的索通到最近那根桅上；没桅的船不拽
   if(!watchPS)watchPS=compute(@"forgeWatch",ownLibrary());[e memoryBarrierWithScope:MTLBarrierScopeBuffers];[e setComputePipelineState:watchPS];[e setBytes:to length:sizeof to atIndex:9];[e dispatchThreads:MTLSizeMake(8,1,1) threadsPerThreadgroup:MTLSizeMake(8,1,1)];
 }
 // 船形表跟着这条船的参数走：水线、浪、尾迹都照它
 void ownForm(Params &v,int f){const auto &b=*takeOwn(unsigned(f)).near;v.stow.x=b.sink;v.stow.y=b.trim;v.duty=min(v.duty,unsigned(ownSpots(f).size()));forge::pack(reinterpret_cast<float*>(v.aimC),b.form.data());}
 // 水面一次认好几条船：旗舰排头，后面照 p.escorts 的次序，每条六十格。第二格末位 1 是捏的
 void bindKin(id<MTLComputeCommandEncoder> e){[e setBuffer:kinBuffer() offset:0 atIndex:19];}
 Buf kinBuffer(){
   if(kinAt==pics120+1&&kinForms)return kinForms;kinAt=pics120+1;constexpr int N_=10;kinForms=[dev newBufferWithLength:N_*960 options:MTLResourceStorageModeShared];auto *to=static_cast<float*>(kinForms.contents);
   const auto put=[&](int k,const Params &v){if(k<N_&&ownShell(int(fameOf(v))))memcpy(to+240*k,takeOwn(fameOf(v)).near->form.data(),960);};
   put(0,p);EACH104(j)if(const int s=slot104(j);s>=0)put(s+1,escorts[j].view);return kinForms;
 }
 // 这一张里随时在变的几样：桨划多快、帆开几成、翅膀张几成，停在船台上的不动
 Params ownNow(const Params &v){
   Params q=v;const auto &b=*takeOwn(fameOf(v)).near;const bool dock=v.drydock;float sail=dock?1.f:clamp((v.reef.x-.02f)/.96f,0.f,1.f),row[4]={b.form[4],dock?0.f:b.form[5],b.form[6],dock?0.f:clamp(fabsf(v.speed)*.4f,0.f,1.f)},still[2]={dock?1.f:0.f,sail},wing=dock?1.f:max(.25f,sail);
   auto *to=reinterpret_cast<float*>(q.aimC);forge::pack(to,row,4,4);forge::pack(to,still,14,2);forge::pack(to,&wing,199,1);
   if(b.form[196]<.5f&&v.crest.x&1){const float mark[2]={4,1};forge::pack(to,mark,196,2);}      // 帆上没自己画过，印船队的纹章
   if(ownLive.on){const auto &l=ownLive;const float now[4]={row[0],b.form[5]*l.lean,row[2],l.oars},hold[2]={l.still?1.f:0.f,l.sail};forge::pack(to,now,4,4);forge::pack(to,hold,14,2);forge::pack(to,&l.wing,199,1);}
   q.hull=29;return q;                                       // 着色里还有不少按船型分的小处，一律借 29 号的，和小船厂里看见的一个样
 }
 // 海战：船形表照旧占前三十格，后三十格是六十门炮各指着哪儿、开火多久了，每个数 16 位
 void ownAims(Params &v,int k){
   auto &g=*fight;const auto &form=takeOwn(fameOf(v)).near->form;auto *to=reinterpret_cast<float*>(v.aimC);forge::pack(to,form.data());auto *s=reinterpret_cast<int16_t*>(v.aimC+30);
   for(int i=0;i<60;i++){const auto a=g.aimC[k][i];const float age=g.stampC[k][i]>0?min(30.f,g.clock-g.stampC[k][i]):-1.f;s[4*i]=int16_t(lroundf(clamp(a.x,-1.f,1.f)*32767));s[4*i+1]=int16_t(lroundf(clamp(a.y,-1.f,1.f)*32767));s[4*i+2]=int16_t(lroundf(clamp(a.z,-1.f,1.f)*32767));s[4*i+3]=int16_t(lroundf(age*1000));}
 }
 // 几门炮、打多重照底下那条船，从哪儿打出去照捏的：每门炮找同一面、前后最靠近的炮口。这一面一个炮口也没开，就从船舷上打
 Buf ownMuzzles(const Params &v,int k){
   auto &o=ownAt(fameOf(v));if(o.muzzles&&o.gunsOf==k)return o.muzzles;const auto &b=*takeOwn(fameOf(v)).near;const auto &s=fight->ship(k);struct Dot{float x,y,z;uint32_t shade;float u,w;}dot[60]{};
   for(int i=0;i<s.count&&i<60;i++){
     const auto pin=s.pins[i];const bool flank=i<s.sides;const int face=flank?0:pin.x>0?1:2;const float side=pin.z<0?-1:1;float best=1e9f;forge::V3 at{pin.x,b.form[160+18]*.7f,side*b.form[16+18]};
     if(flank){const float u=clamp((pin.x-b.form[0])/(b.form[1]-b.form[0]),.03f,.97f);const int n=int(u*35);at={b.form[8]+(b.form[9]-b.form[8])*u,b.form[160+n]*.7f,side*(b.form[124+n]+.6f)};}else at={face==1?b.form[1]+.8f:b.form[0]-.8f,b.form[160+(face==1?34:1)]*.8f,0};
     for(auto &m:b.muzzles)if(m.face==face&&(!flank||m.at.z*side>0)){const float d=fabsf(m.at.x-pin.x)+.35f*fabsf(m.at.y-pin.y)+(flank?0:fabsf(m.at.z-pin.z));if(d<best)best=d,at=m.at;}
  at=ownTilt(b,at);dot[i]={at.x,at.y,at.z,0,1,0};}
   o.gunsOf=k;return o.muzzles=[dev newBufferWithBytes:dot length:sizeof dot options:MTLResourceStorageModeShared];
 }
 void ownBoat(id<MTLRenderCommandEncoder> r,PS pipe,Escort *mate){
   const Params &v=mate?mate->view:p;const int seat=mate?int(mate-escorts)+1:0;const unsigned f=fameOf(v);if(!ownAt(f).made){unready104(v,seat);return;}
   const bool hero=count==4&&((shot==21&&(!mate||mate==&escorts[0]||mate==&escorts[2]))||(shot==20&&mate==&escorts[2])),shade=pipe==cast||pipe==layerPS;
   const bool least=!v.drydock&&plainSea();if(least&&pipe!=vessel&&!shade)return;
   if(duel&&v.damage51.x>49.f)return;const bool apart=duel&&v.fracture52.y>0.f;
   int lod=duel?int(shade||distant113(seat,pipe==mirror||pipe==transmit83||pipe==touchPS88,shade)):(!v.drydock&&(shade||(mate&&!hero)||shot==1||pipe==mirror||(!mate&&plain116)))?1:0;const int base=legendMesh(f);if(!hullMesh[base+lod])lod^=1;const int at=base+lod;if(!hullMesh[at]||!hullIndex[at]){unready104(v,seat);return;}
   const Params q=ownNow(v);auto &o=ownAt(f);const Buf body=mate?mate->body:motion,marks=mate?mate->paint:this->marks,crew=mate?mate->palette:this->crew;const Tex ink=o.art?:q.crest.x&1?crestInk:marco;
   // tiny：一个船身单位不到 6.6 个像素，船身、影子、倒影都换最粗的网
   if(pipe!=touchPS88)[r setDepthStencilState:ztest];[r setVertexBytes:&q length:sizeof q atIndex:0];auto &cut=apart?sectionMesh(at,lod,seat,v):wrecks97[seat].cut[0];const bool tiny=lod&&!apart&&!v.drydock&&o.tinyMesh&&small113[seat]>=(duel?3:2);const Buf points=apart?cut.points:tiny?o.tinyMesh:hullMesh[at],order=apart?cut.triangles:tiny?o.tinyIndex:hullIndex[at];[r setVertexBuffer:points offset:0 atIndex:1];[r setVertexBuffer:body offset:0 atIndex:2];
   if(pipe==layerPS){[r setFragmentBytes:&q length:sizeof q atIndex:0];[r setFragmentTexture:ink atIndex:8];}
   if(duel&&pipe==cast)[r setFragmentBytes:&q length:sizeof q atIndex:0];
   if(pipe!=cast&&pipe!=layerPS){[r setFragmentTexture:(mate?mate->clothDepth:clothDepth) atIndex:9];[r setFragmentTexture:(mate?mate->solidDepth:solidDepth) atIndex:10];[r setFragmentTexture:ink atIndex:8];[r setFragmentTexture:craft atIndex:7];[r setFragmentBuffer:crew offset:0 atIndex:8];[r setFragmentTexture:seen86 atIndex:6];[r setFragmentTexture:skytex atIndex:5];
     [r setFragmentBuffer:marks offset:0 atIndex:2];[r setFragmentTexture:shelter[39+f] atIndex:4];[r setFragmentTexture:(mate?mate->depthMap:castMap) atIndex:0];[r setFragmentTexture:light atIndex:1];[r setFragmentTexture:noise atIndex:2];[r setFragmentTexture:dis atIndex:3];[r setFragmentBuffer:body offset:0 atIndex:1];[r setFragmentBytes:&q length:sizeof q atIndex:0];}
   const bool far=!least&&pipe==vessel&&!q.drydock&&farPS126&&(plain126>>seat&1);PS bound=nil;
#if defined(PLAIN_GPU)
   for(int turn=pipe==layerPS&&peel44<3?0:1;turn<(pipe==layerPS&&peel44<3?1:2);turn++){      // 剥布的两遍都比着深度，见 sea.h 的 layers44
#else
   for(int turn=pipe==layerPS?0:1;turn<2;turn++){if(pipe==layerPS)[r setDepthStencilState:turn?ztest:zfree];
#endif
     for(auto &part:apart?cut.ranges:tiny?o.tinyParts:parts[at]){
       if(!turn&&part.hard124)continue;PS next=!turn?sheetPS:pipe==layerPS?part.hard124?pipe:mixedPS:pipe==vessel&&part.canvas34&&duel?far?farWholePS126:wholePS34:pipe==vessel&&(!part.clip||least)?far?farPS126:opaqueVessel:pipe;if(part.stuff&&pipe==vessel){auto &s=stuffPS[part.stuff-1][part.still108];if(!s)s=render(@"forgeV",part.stuff>1?@"gemF":@"stuffF",ownLibrary(),part.still108);next=s;}else next=ownPass(of108(next,part.still108));
       if(next!=bound)[r setRenderPipelineState:bound=next];if(count120)drawn120[pipe==cast?1:pipe==layerPS?2:pipe==mirror?3:0]+=part.n/3;[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:part.n indexType:MTLIndexTypeUInt32 indexBuffer:order indexBufferOffset:part.start*4];}}
#if defined(PLAIN_GPU)
   if(pipe==layerPS&&peel44<3)return;
#endif
   // 值更的人：用原来那份着色器和人模型，站位在 ownWatch 里已经挪好
   if(v.duty&&!least&&pipe!=mirror&&pipe!=transmit83&&pipe!=touchPS88&&pipe!=aimPS&&!apart){
     const bool afar=!hero&&(mate||count||shot==1),east=v.hull>=7&&v.hull<=9,jp=Chart::jp(v.hull);const int slot=jp?afar?45:44:east?afar?25:24:afar?5:2;const unsigned n=jp?dutyJPIndices[afar?0:1][v.duty]:east?dutyEastIndices[afar?0:1][v.duty]:dutyIndices[afar?0:1][v.duty];
     if(n&&hullMesh[slot]&&hullIndex[slot]){[r setRenderPipelineState:of108(pipe==vessel?opaqueVessel:pipe,2)];if(pipe==layerPS)[r setDepthStencilState:ztest];[r setVertexBytes:&v length:sizeof v atIndex:0];if(pipe!=cast||duel)[r setFragmentBytes:&v length:sizeof v atIndex:0];if(duel)[r setVertexTexture:dis atIndex:9];
       [r setVertexBuffer:hullMesh[slot] offset:0 atIndex:1];[r setVertexBuffer:(mate?mate->cloth:fabric) offset:0 atIndex:4];[r setVertexBuffer:marks offset:0 atIndex:7];[r setVertexBuffer:crew offset:0 atIndex:8];[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32 indexBuffer:hullIndex[slot] indexBufferOffset:0];}}
 }
 // 冒的烟、火、流萤：天和水都画完以后
 void ownFumes(id<MTLRenderCommandEncoder> r){
   for(int j=-1;j<stern104();j=j<0?bow104():hop104(j)){
     Escort *mate=j<0?nullptr:&escorts[j];const Params &v=mate?mate->view:p;const unsigned f=fameOf(v);if(!ownShell(int(f))||!ownAt(f).made||(mate&&idle97(j)))continue;const auto &puffs=ownAt(f).made->near->puffs;if(puffs.empty())continue;
     if(!fumePS)fumePS=render(@"forgeFumeV",@"forgeFumeF",ownLibrary());const Params q=ownNow(v);struct Smoke{simd_float4 at,dir,ink;}list[20];int n=0;
     for(int turn=0;turn<2;turn++)for(auto &s:puffs)if((s.kind==2)==!turn&&n<20)list[n++]={{s.at.x,s.at.y,s.at.z,float(s.kind)},{s.dir.x,s.dir.y,s.dir.z,s.size},{(s.ink>>16&255)/255.f,(s.ink>>8&255)/255.f,(s.ink&255)/255.f,1}};
     [r setRenderPipelineState:fumePS];[r setDepthStencilState:zread];[r setVertexBytes:&q length:sizeof q atIndex:0];[r setFragmentBytes:&q length:sizeof q atIndex:0];[r setVertexBytes:list length:n*sizeof *list atIndex:1];[r setVertexBuffer:(mate?mate->body:motion) offset:0 atIndex:2];[r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:36*n];}
 }
