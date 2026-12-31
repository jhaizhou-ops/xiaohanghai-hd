// Two ships alongside lie closer than their yards are long. Their crews brace
// the yards out of each other's way: only the picture turns them, on top of the
// trim, which is what drives the ships and stays as it was.
struct Spar107 {int brace=0,by=0;float heel=0,low=0,high=0,gain=0,stop=0,turn=0;simd_float2 tip[2]{};};
// brace：它在哪一组桅上，断没断、让多少都问这组。by：跟着哪一档帆转，旧船和 brace 是同一个数，捏的船不是
struct Rig107 {uint64_t key=~0ull;vector<Spar107> spar;float fore=0,aft=0,top=0;};
Rig107 rigs107[seats97];
CS sparsPS107;
simd_float4 fends107[seats97]{},wants107[seats97]{};unsigned turns107=0;
static simd_float2 turned107(simd_float2 v,float a){float c=cosf(a),s=sinf(a);return {c*v.x-s*v.y,s*v.x+c*v.y};}
// Take the reach of every spar from the ship as she is drawn, once she is
// fitted out: untrimmed, trimmed a little, trimmed as far as she goes, fended.
// later：航行里边走边量，放到后台，没量好先不管；海战开场当场等
struct Known107{std::mutex gate;std::unordered_map<uint64_t,Rig107> rig;std::unordered_set<uint64_t> busy;};static Known107 &known107(){static Known107 *k=new Known107;return *k;}
void measure107(int k,bool later=false){
 auto &rig=rigs107[k];auto &v=view97(k);int lod=meshOf(v);if(!hullMesh[lod]&&hullMesh[lod+1])lod++;      // 僚舰只装粗的那张，桁的两头一样
 const bool own=ownShell(int(fameOf(v)));if(own&&!ownAt(fameOf(v)).made)return;
 const uint64_t key=v.hull|uint64_t(v.rigFit)<<8|uint64_t(v.liftStock>.5f)<<40|uint64_t(v.sails34)<<41^uint64_t(fameOf(v))*0x9E3779B97F4A7C15ull^uint64_t(own?ownAt(fameOf(v)).made->seq:0)*0xC2B2AE3D27D4EB4Full;      // 船壳号有五位，挪到高位会挤掉；捏的船还要认是哪一张图纸
 if(rig.key==key||!hullMesh[lod])return;
 // 同一型同一身帆装量出来都一样，哪片海先量过就用哪份
 auto &known=known107();
 {std::lock_guard<std::mutex> l(known.gate);if(auto i=known.rig.find(key);i!=known.rig.end()){rig=i->second;return;}if(later&&!known.busy.insert(key).second)return;}
 if(!own&&!sparsPS107){                                         // 这一道只编在海战那份里，航行也借它的
   NSString *tag=[NSString stringWithFormat:@"plate 1 %d 0 spars107 ",samples];if(!(sparsPS107=shelf_find(tag))){NSError *err=nil;id<MTLLibrary> from=duel?lib:[dev newLibraryWithURL:[NSURL fileURLWithPath:@"bin/duel.metallib"] error:&err];from.label=@"duel";
     sparsPS107=[dev newComputePipelineStateWithFunction:made108(from,@"spars107") error:&err];if(!sparsPS107){NSLog(@"spars107 %@",err);abort();}shelf_put(tag,sparsPS107);}}
 const Buf mesh=hullMesh[lod],order=hullIndex[lod];auto worn=std::make_shared<vector<Part>>();for(auto &part:parts[lod])if(part.fitPart<0||worn34(v,part.fitPart))worn->push_back(part);
 const auto run=[own,key,mesh,order,worn,v,body=body97(k),paint=paint97(k),dev=dev,queue=queue,ps=sparsPS107]{auto got=own?ownReach107(key,mesh,v.hull):reach107(key,mesh,order,*worn,v,body,paint,dev,queue,ps);auto &known=known107();std::lock_guard<std::mutex> l(known.gate);known.rig[key]=got;known.busy.erase(key);return got;};
 if(later){dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{@autoreleasepool{run();}});return;}
 rig=run();
 if(fight->log){
   fprintf(stderr,"RIG107 %d hull=%u spine=%.1f..%.1f top=%.1f\n",k,v.hull,rig.aft,rig.fore,rig.top);
   for(auto &s:rig.spar)fprintf(stderr,"SPAR107 %d brace=%d heel=%.2f y=%.1f..%.1f gain=%.2f stop=%.2f turn=%.0f tip=%.1f,%.1f / %.1f,%.1f\n",k,s.brace,s.heel,s.low,s.high,s.gain,s.stop,s.turn,s.tip[0].x,s.tip[0].y,s.tip[1].x,s.tip[1].y);
 }
}
// 显卡量回来的数不像样（非数、大得离谱、两头重在一起），就当没量到：桁不躲，帆照原来的画，一根也不丢。看位不看比较：编的时候许它当作没有非数，isfinite 会被省掉
static bool sound107(float x){uint32_t b;memcpy(&b,&x,4);return (b&0x7f800000u)!=0x7f800000u&&fabsf(x)<400.f;}
static bool sound107(const Rig107 &rig){
 for(float x:{rig.fore,rig.aft,rig.top})if(!sound107(x)&&fabsf(x)!=1e6f)return false;      // 一个不动的点都没有时，两头停在正负一百万
 for(auto &s:rig.spar){for(float x:{s.heel,s.low,s.high,s.gain,s.stop,s.tip[0].x,s.tip[0].y,s.tip[1].x,s.tip[1].y})if(!sound107(x))return false;if(s.high<s.low||fabsf(s.gain)>8.f||simd_length(s.tip[0]-s.tip[1])<.5f)return false;}
 return true;
}
// 玩家捏的船：顶点的记法和旧船不是一套，拿旧船那道去量，量出来的全不作数（“最费”的龙骨量出过 356010）。船模里记着每张帆绕哪儿转、转多少（ship.metal.inc 的 forgeTurn），照着算就是准的，不用问显卡。船头挂在索上的三角帆不算：它转不开
static Rig107 ownReach107(uint64_t key,Buf mesh,unsigned hull){
 struct Dot{float x,y,z;uint32_t shade;float u,w;};const auto *d=(const Dot*)mesh.contents;const int n=int(mesh.length/sizeof(Dot));Rig107 rig;rig.key=key;rig.fore=-1e6f;rig.aft=1e6f;
 struct Yard{Spar107 spar;vector<simd_float2> arm;};std::map<std::tuple<int,int,int>,Yard> yards;Yard *kept[512]{};bool barred[512]{};const double t0=CACurrentMediaTime();                 // 哪组桅、哪种帆、绕哪儿转：同一根桅上几层合成一根，取最长的
 for(int i=0;i<n;i++){const auto &h=d[i];const unsigned joint=h.shade>>28;
   if(joint==9u&&h.u>=0&&h.y>9&&fabsf(h.z)<1){rig.fore=max(rig.fore,h.x);rig.aft=min(rig.aft,h.x);rig.top=max(rig.top,h.y);}
   if(joint!=1u&&joint!=2u&&joint!=7u)continue;const int id=joint==2u?int(h.u+.5f):int(floorf((h.w+3.5f)/8));if(id<0||id>511||4*id+3>=n)continue;
   auto *&slot=kept[id];if(!slot){if(barred[id])continue;const Dot *t=d+4*id;const int kind=int(t[1].u+.5f),mast=(int(t[3].u+.5f)>>3)-1;const float pivot=t[0].u;const bool jib=kind==2&&t[2].x==t[3].x&&t[2].y==t[3].y&&t[2].z==t[3].z;if(kind>4||jib||mast<0||mast>2){barred[id]=true;continue;}
   auto &y=yards[{mast,kind,int(lroundf(pivot*16))}];if(y.arm.empty()){auto &s=y.spar;s.brace=mast;s.by=kind==1||kind==3;s.heel=pivot;s.gain=-t[1].w*(s.by?.8f:kind==2?.5f:1.f);s.stop=kind==0||kind==4?.62f:.60f;s.turn=1;s.low=1e6f;}slot=&y;y.arm.reserve(1<<14);}
   auto &y=*slot;const float pivot=y.spar.heel;y.arm.push_back(simd_float2{h.x-pivot,h.z});y.spar.low=min(y.spar.low,h.y);y.spar.high=max(y.spar.high,h.y);}
 for(auto &[at,y]:yards){const auto far=*std::max_element(y.arm.begin(),y.arm.end(),[](auto a,auto b){return simd_length_squared(a)<simd_length_squared(b);});if(simd_length(far)<2.4f)continue;
   const auto out=simd_normalize(far);y.spar.tip[0]=far;y.spar.tip[1]=*std::min_element(y.arm.begin(),y.arm.end(),[&](auto a,auto b){return simd_dot(a,out)<simd_dot(b,out);});rig.spar.push_back(y.spar);}
 if(rig.fore<rig.aft)rig.fore=rig.aft=rig.top=0;             // 一根桅也没有
 std::string o;char b[120];for(auto &s:rig.spar){snprintf(b,sizeof b," %d/%.1f,%.1f/%.1f,%.1f",s.brace,s.tip[0].x,s.tip[0].y,s.tip[1].x,s.tip[1].y);o+=b;}fprintf(stderr,"[桁] 量完捏的船（底船 %u 号）%zu 根，龙骨 %.1f 到 %.1f：%s｜%.1f 毫秒\n",hull,rig.spar.size(),rig.aft,rig.fore,o.c_str(),1e3*(CACurrentMediaTime()-t0));
 if(!sound107(rig)){fprintf(stderr,"[RED] 捏的船量出来的桁不像样，当没量到\n");rig.spar.clear();rig.fore=rig.aft=rig.top=0;}return rig;
}
static Rig107 reach107(uint64_t key,Buf mesh,Buf order,const vector<Part> &fitted,const Params &v,Buf body,Buf paint,id<MTLDevice> dev,id<MTLCommandQueue> queue,CS ps){
 Rig107 rig;rig.key=key;
 const int n=int(mesh.length/24);
 vector<bool> worn(n);
 for(auto &part:fitted){
   auto at=(const unsigned*)order.contents+part.start;
   for(int i=0;i<part.n;i++)worn[at[i]]=true;
 }
 constexpr float nip=.2f,most=1.4f;
 Params look=v;
 look.damage51=look.rig51=look.fracture52=look.flex=look.flex53=look.flow=0;look.pressure=look.trianglePressure=0;
 look.reef=1;look.rudder=look.t=0;for(auto &f:look.fuse54)f=0;
 // 大船近两百万个点，四种姿势一起存要一百多兆。分段算，算完一段看一段，只留用得着的
 constexpr int most107=1<<17;const int room=min(n,most107);
 Buf out=[dev newBufferWithLength:4*room*16 options:MTLResourceStorageModeShared];
 const auto at=(const simd_float4*)out.contents;
 vector<bool> moves(n);
 struct Arm {simd_float2 v;float heel,y;int i;simd_float2 trim[2];};
 struct Stay {int i;float x,y;};vector<Stay> stays;               // 船中线上高处不动的点
 for(int j=0;j<3;j++){
 vector<Arm> reach[2];int tally[2]{};                             // 先横帆，后三角帆
 for(int from=0;from<n;from+=room){
 const int m=min(room,n-from);if(std::find(worn.begin()+from,worn.begin()+from+m,true)==worn.begin()+from+m)continue;
 Cmd cb=[queue commandBuffer];auto e=[cb computeCommandEncoder];
 [e setComputePipelineState:ps];[e setBuffer:mesh offset:24*from atIndex:1];
 [e setBuffer:body offset:0 atIndex:2];[e setBuffer:paint offset:0 atIndex:3];
 for(int s=0;s<4;s++){
   look.brace=look.fend107=0;
   if(s==1||s==2)look.brace[j]=s==1?nip:most;
   if(s==3)look.fend107[j]=nip;
   [e setBytes:&look length:sizeof(look) atIndex:0];[e setBuffer:out offset:s*room*16 atIndex:4];
   [e dispatchThreads:MTLSizeMake(m,1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
 }
 [e endEncoding];[cb commit];[cb waitUntilCompleted];
 for(int i=0;i<m;i++)if(worn[from+i]){
   if(j==2&&at[i].y>9.f&&fabsf(at[i].z)<1.f&&at[i].w>0)stays.push_back({from+i,at[i].x,at[i].y});
   // The axis a point has gone round, if it has gone round one amidships.
   simd_float2 a=at[i].xz,b=at[3*room+i].xz;float go=simd_length(b-a);
   if(go<.02f)continue;
   moves[from+i]=true;
   for(float s:{nip,-nip}){
     auto mid=(a+b)*.5f,half=turned107((b-a)*.5f,s>0?.5f*float(M_PI):-.5f*float(M_PI))/tanf(.5f*nip);
     auto c=mid+half;
     if(fabsf(c.y)<.04f&&simd_length(a-c)>.6f){
       Arm arm{a-c,c.x,at[i].y,s>0?from+i:-(from+i)-1,{at[room+i].xz,at[2*room+i].xz}};
       const int kind=fabsf(arm.v.y)>fabsf(arm.v.x)?0:1;
       reach[kind].push_back(arm);if(fabsf(arm.v.y)>.03f)tally[kind]+=s>0?1:-1;
     }
   }
 }
 }
 for(int kind:{0,1}){
   auto &arms=reach[kind];const int votes=tally[kind];
   // A point amidships could have gone round either way: go by those that could not.
   arms.erase(std::remove_if(arms.begin(),arms.end(),[&](auto &a){return (a.i>=0)!=(votes>0);}),arms.end());
   if(arms.size()<8)continue;
   auto far=*std::max_element(arms.begin(),arms.end(),[](auto&a,auto&b){return simd_length(a.v)<simd_length(b.v);});
   auto out=simd_normalize(far.v);
   auto back=*std::min_element(arms.begin(),arms.end(),[&](auto&a,auto&b){return simd_dot(a.v,out)<simd_dot(b.v,out);});
   if(simd_length(far.v)<2.4f)continue;
   Spar107 spar;spar.brace=spar.by=j;spar.tip[0]=far.v;spar.tip[1]=back.v;spar.heel=.5f*(far.heel+back.heel);
   spar.turn=far.i>=0?1:-1;spar.low=1e6f;spar.high=0;
   for(auto &a:arms){spar.low=min(spar.low,a.y);spar.high=max(spar.high,a.y);}
   auto angle=[&](int s){auto w=far.trim[s-1]-simd_float2{far.heel,0};return atan2f(far.v.x*w.y-far.v.y*w.x,simd_dot(far.v,w));};
   spar.gain=angle(1)/nip;spar.stop=fabsf(spar.gain)>.01f?fabsf(angle(2)/spar.gain):0;
   rig.spar.push_back(spar);
 }
 }
 rig.fore=-1e6f;rig.aft=1e6f;
 for(auto &s:stays)if(!moves[s.i]){rig.fore=max(rig.fore,s.x);rig.aft=min(rig.aft,s.x);rig.top=max(rig.top,s.y);}
 {std::string o;char b[120];for(auto &s:rig.spar){snprintf(b,sizeof b," %d/%.1f,%.1f/%.1f,%.1f",s.brace,s.tip[0].x,s.tip[0].y,s.tip[1].x,s.tip[1].y);o+=b;}fprintf(stderr,"[桁] 量完 %u 号船 %zu 根，龙骨 %.1f 到 %.1f：%s\n",v.hull,rig.spar.size(),rig.aft,rig.fore,o.c_str());}      // 一型船一回。和画船用同一段顶点算法，显卡把它算坏了，这行看得出来
 if(!sound107(rig)){fprintf(stderr,"[桁] %u 号船量出来的数不像样，当没量到：%zu 根，龙骨 %.1f 到 %.1f\n",v.hull,rig.spar.size(),rig.aft,rig.fore);rig.spar.clear();rig.fore=rig.aft=rig.top=0;}
 return rig;
}
// 航行：侧逆风时桁斜到底，跟随的镜头又总在船后偏一点，风从那一侧来，看过去正好顺着帆面，满帆只剩一条线，玩家以为一直落着帆（某位玩家，2026-12-27）。
// 看过去离帆边不到二十六度，桁就多转一点躲开；只转画面，航速、吃风、罗盘照旧。镜头绕过去时挑近的一边，换边是慢慢转过去的
void faceOn104(float dt,unsigned frame){
 for(int j=mine97();j<count;j++)escorts[j].view.fend107=0;
 const int n=min(mine97(),seats97-1);
 for(int k=0;k<=n;k++){
   measure107(k,true);auto &v=view97(k);auto &now=fends107[k];const auto &rig=rigs107[k];
   const float eye=atan2f(v.focus.y,v.focus.x)-v.yaw;
   for(int b=0;b<3;b++){
     float best=1e9f,want=0,rest[8],trim[8],sign[8];int n=0;
     for(auto &s:rig.spar)if(s.brace==b&&n<8){const auto arm=s.tip[0]-s.tip[1];trim[n]=s.gain*clamp(v.brace[s.by],-s.stop,s.stop);sign[n]=s.turn;rest[n++]=atan2f(arm.y,arm.x)-eye;}
     if(n&&v.focus.y>1)for(int c=-18;c<=18;c++){
       const float turn=c*.05f;float cost=.1f*turn*turn+.12f*fabsf(turn-now[b]);
       for(int i=0;i<n;i++){
         const float swung=trim[i]+sign[i]*turn,thin=max(0.f,.45f-fabsf(remainderf(rest[i]+swung,float(M_PI))));cost+=40*thin*thin;if(c&&fabsf(swung)>1.2f)cost+=9;
       }
       if(cost<best)best=cost,want=turn;
     }
     const float step=(want-now[b])*(1.f-expf(-5.f*dt));now[b]=frame<60?want:now[b]+clamp(step,-1.1f*dt,1.1f*dt);if(!sound107(now[b]))now[b]=0;
   }
   v.fend107=now;
   if(static const bool told=getenv("FACE104");told&&frame%60==0&&v.focus.y>1){fprintf(stderr,"FACE104 %u 座 %d 型 %u 壳 %u 视 %.0f",frame,k,Muster::catalogue[v.hull],fameOf(v),eye*57.3f);for(auto &s:rig.spar){auto thin=[&](float turn){const auto arm=s.tip[0]-s.tip[1];return fabsf(remainderf(atan2f(arm.y,arm.x)+s.gain*clamp(v.brace[s.by],-s.stop,s.stop)+s.turn*turn-eye,float(M_PI)))*57.3f;};fprintf(stderr," %d:%.0f→%.0f（多转 %+.0f，原来 %+.0f）",s.brace,thin(0),thin(now[s.brace]),now[s.brace]*57.3f,s.gain*clamp(v.brace[s.by],-s.stop,s.stop)*57.3f);}fprintf(stderr,"\n");}
 }
}
struct Beam107 {simd_float2 a,b;float low,high;};
Beam107 beam107(const Hull97 &o,const Params &v,const Spar107 &s,float fend){
 float angle=s.gain*clamp(v.brace[s.by],-s.stop,s.stop)+s.turn*fend;
 auto put=[&](simd_float2 t){t=turned107(t,angle);return o.at+o.size*(o.axis*(s.heel+t.x)+across(o.axis)*t.y);};
 return {put(s.tip[0]),put(s.tip[1]),o.size*s.low,o.size*s.high};
}
// How far one has gone through the other; less than nothing, how far they are apart.
static float through107(const Beam107 &p,const Beam107 &q){
 if(p.low>q.high||q.low>p.high)return -99;
 auto u=p.b-p.a,w=q.b-q.a,d=q.a-p.a;
 auto cross=[](simd_float2 a,simd_float2 b){return a.x*b.y-a.y*b.x;};
 float det=cross(u,w);
 if(fabsf(det)>1e-4f){
   float s=cross(d,w)/det,t=cross(d,u)/det;
   if(s>=0&&s<=1&&t>=0&&t<=1)return min(min(s,1-s)*simd_length(u),min(t,1-t)*simd_length(w));
 }
 auto near=[](simd_float2 x,simd_float2 a,simd_float2 b){auto v=b-a;return simd_length(x-a-v*clamp(simd_dot(x-a,v)/max(1e-4f,simd_length_squared(v)),0.f,1.f));};
 return -min(min(near(p.a,q.a,q.b),near(p.b,q.a,q.b)),min(near(q.a,p.a,p.b),near(q.b,p.a,p.b)));
}
void fend107(float dt){
 auto &g=*fight;
 if(!fleetFrame||g.clock<=0){for(auto &f:fends107)f=0;for(auto &w:wants107)w=0;turns107=0;}
 const unsigned turn=turns107++;
 for(int k=0;k<g.n;k++)@autoreleasepool{measure107(k);}
 auto stands=[&](int k,int j){return g.wreck[k].angle(j)<.03f;};
 auto spine=[&](int k){auto o=hull97(k);auto &r=rigs107[k];return Beam107{o.at+o.axis*(o.size*r.fore),o.at+o.axis*(o.size*r.aft),9*o.size,r.top*o.size};};
 simd_float4 next[seats97];
 for(int k=0;k<g.n;k++){
   auto &v=view97(k);auto now=fends107[k];next[k]=now;
   if(g.went(k)>0)continue;                    // no hands left to haul
   auto me=hull97(k);
   // 往哪儿让，每条船三拍想一回，几条船错开；转过去是每拍都转的
   if(turn<3||(turn+k)%3==0){
   static thread_local vector<Beam107> others,close;others.clear();
   for(int j=0;j<g.n;j++){
     auto o=hull97(j);
     if(j==k||simd_length(o.at-me.at)>30.f*(o.size+me.size)||g.wreck[j].sink>4.f)continue;
     // Yards take time to haul: look at where the two will lie shortly as well,
     // up to the moment their sides meet.
     for(float ahead:{0.f,.75f,1.5f}){
       auto drift=(o.vel-me.vel)*ahead;
       if(ahead>0&&g.gap102(k,j,Duel::V{drift.x,drift.y})<-.5f)break;
       auto add=[&](Beam107 q){q.a+=drift;q.b+=drift;others.push_back(q);};
       add(spine(j));
       for(auto &s:rigs107[j].spar)if(stands(j,s.brace))add(beam107(o,view97(j),s,fends107[j][s.brace]));
     }
   }
   for(int b=0;b<3;b++){
     float best=1e9f,want=0;
     // 这根桁怎么转都够不着的先筛掉，下面要试 49 个角度
     float reach=0,low=1e9f,high=-1e9f;simd_float2 foot=me.at;bool one=true;
     for(auto &s:rigs107[k].spar)if(s.brace==b){auto at=me.at+me.axis*(me.size*s.heel);if(one)foot=at,one=false;reach=max(reach,simd_length(at-foot)+me.size*max(simd_length(s.tip[0]),simd_length(s.tip[1])));low=min(low,me.size*s.low);high=max(high,me.size*s.high);}
     close.clear();for(auto &o:others){auto w=o.b-o.a;auto q=foot-o.a;if(o.low<=high&&o.high>=low&&simd_length(q-w*clamp(simd_dot(q,w)/max(1e-4f,simd_length_squared(w)),0.f,1.f))<reach+3.1f*me.size)close.push_back(o);}
     if(!others.empty()&&stands(k,b))for(int c=-24;c<=24;c++){
       float fend=c*.05f,cost=.05f*fend*fend+.02f*(fend-now[b])*(fend-now[b]);bool can=true,any=false;
       for(auto &s:rigs107[k].spar)if(s.brace==b){
         any=true;
         can&=fabsf(s.gain*clamp(v.brace[s.by],-s.stop,s.stop)+s.turn*fend)<1.2f||!c;
         auto beam=beam107(me,v,s,fend);
         for(auto &o:close){
           float d=through107(beam,o)/me.size;
           if(d>-3.f)cost+=.03f*(d+3.f)*(d+3.f);
           if(d>-1.3f)cost+=(d+1.3f)*(d+1.3f);
         }
         // Nor foul her own next mast.
         for(auto &w:rigs107[k].spar)if(w.brace!=b&&stands(k,w.brace)){
           float d=through107(beam,beam107(me,v,w,now[w.brace]))/me.size;
           if(d>-.3f)cost+=(d+.3f)*(d+.3f);
         }
       }
       if(any&&can&&cost<best){best=cost;want=fend;}
     }
     wants107[k][b]=want;
   }
   }
   for(int b=0;b<3;b++)next[k][b]=now[b]+clamp((wants107[k][b]-now[b])*(1.f-expf(-4.f*dt)),-dt,dt);
 }
 for(int k=0;k<g.n;k++)view97(k).fend107=fends107[k]=next[k];
 if(!g.log||g.went(0)>0)return;
 // How many spars stand through one another, as trimmed and as drawn.
 int raw=0,shown=0;float deepRaw=0,deep=0;
 for(int k=0;k<g.n;k++)for(int j=0;j<g.n;j++)if(j!=k&&!(g.went(k)>0)&&!(g.went(j)>0)&&simd_length(hull97(k).at-hull97(j).at)<60.f*max(hull97(k).size,hull97(j).size)){
   for(auto &s:rigs107[k].spar)if(stands(k,s.brace))for(int f=0;f<2;f++){
     auto a=beam107(hull97(k),view97(k),s,f?view97(k).fend107[s.brace]:0.f);
     auto tell=[&](const Beam107 &q,float share){float d=through107(a,q);if(d>.1f){if(f&&d>1&&int(g.clock*4)!=int((g.clock-dt)*4))fprintf(stderr,"PAIR107 %.2f %d.%d/%.0f %d d=%.2f share=%.0f fend=%.2f brace=%.2f\n",g.clock,k,s.brace,s.turn,j,d,share,view97(k).fend107[s.brace],view97(k).brace[s.by]);if(f){shown+=share;deep=max(deep,d);}else{raw+=share;deepRaw=max(deepRaw,d);}}};
     tell(spine(j),2);
     if(j>k)for(auto &w:rigs107[j].spar)if(stands(j,w.brace))tell(beam107(hull97(j),view97(j),w,f?view97(j).fend107[w.brace]:0.f),2);
   }
 }
 if(raw||shown)fprintf(stderr,"FEND107 %.3f %d %.2f -> %d %.2f\n",g.clock,raw/2,deepRaw,shown/2,deep);
}
