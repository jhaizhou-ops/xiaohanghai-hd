// 海面这一侧：每条船装着哪一件，画在船壳后面，用同一套着色。
struct Carving{Buf v,i;};
std::unordered_map<int,Carving> carvings;                        // 船型、哪一件、远近
int bareFigure=CARVED_NONE;                                      // 单独出海没有账，由 SHIP_FIGURE 定旗舰装什么
int carved(int seat)const{
 if(duel&&fight&&fight->fit103[seat].any())return fight->fit103[seat].figure;
#ifdef VOYAGE97
 if(!duel&&gear111(seat).any())return gear111(seat).figure;
#endif
 return seat?int(CARVED_NONE):bareFigure;
}
// 小到二三十个像素时，雕花的三角比像素还小。落在同一格里的顶点并成一个，缩没了的三角不要；顶点不动，只换次序表
static vector<uint32_t> coarsen117(const CarvedWood &w,float cell){
 std::map<std::array<int,4>,uint32_t> first;vector<uint32_t> to(w.nv),out;const auto at=[&](uint32_t k){return (const uint32_t*)&w.v[k];};
 for(uint32_t k=0;k<w.nv;k++){float q[3];memcpy(q,at(k),12);to[k]=first.try_emplace({int(floorf(q[0]/cell)),int(floorf(q[1]/cell)),int(floorf(q[2]/cell)),int(at(k)[3]>>24)},k).first->second;}
 std::set<std::array<uint32_t,3>> had;
 for(uint32_t i=0;i+2<w.ni;i+=3){const uint32_t a=to[w.i[i]],b=to[w.i[i+1]],c=to[w.i[i+2]];if(a==b||b==c||a==c)continue;std::array<uint32_t,3> k{a,b,c};std::rotate(k.begin(),std::min_element(k.begin(),k.end()),k.end());if(had.insert(k).second)out.insert(out.end(),{a,b,c});}
 return out;
}
// 落点表里的号：34 型用目录号，换了整副船壳的往后排（mount34.h）
static int mountOf(unsigned hull,unsigned fame){return fame?34+int(fame):Muster::catalogue[hull];}
static bool seated(int kind,unsigned hull,unsigned fame){const int no=mountOf(hull,fame);return kind>=0&&kind<CARVED_KINDS&&no<CARVED_SHIPS&&carvedMounts[kind][no].size>0;}
// 船首帆的撑杆：原来正中一根，要从像身上穿过去。换成左右两根，从船头两边伸到帆桁上，像让在中间
static void booms(const BowSpar &s,int shift,float wide,bool rough,vector<CarvedSkin> &v,vector<uint32_t> &ix){
 const float X=s.x+.02f*shift+.03f;const int n=rough?4:7;float z0=s.side,z1=min(2.3f,max(wide+.16f,z0));
 // 翅膀张开的、站得靠后的像会蹭到杆：往外张，离开一拳为止
 for(int turn=0;turn<12;turn++,z1+=.1f,z0+=.05f){const simd_float3 a={s.sx-.5f,s.sy-.25f,z0},b={X,s.top-.03f,z1};const float l=simd_length(b-a);const simd_float3 d=(b-a)/l;float gap=9;for(size_t i=0;i<v.size();i+=3){const simd_float3 q={v[i].x,v[i].y,fabsf(v[i].z)};gap=min(gap,simd_length(q-a-clamp(simd_dot(q-a,d),0.f,l)*d));}if(gap>.13f)break;}
 for(float side:{-1.f,1.f}){
  const simd_float3 a={s.sx-.5f,s.sy-.25f,side*z0},b={X,s.top-.03f,side*z1},d=simd_normalize(b-a),e=simd_normalize(simd_cross(d,simd_float3{0,1,0})),g=simd_cross(e,d);const uint32_t from=uint32_t(v.size());
  for(int k=0;k<=n;k++)for(int end=0;end<2;end++){const float t=6.2831853f*k/n;const simd_float3 q=(end?b:a)+(end?.058f:.092f)*(cosf(t)*e+sinf(t)*g);v.push_back({q.x,q.y,q.z,0x90603du,float(end),float(k)/n});}
  for(uint32_t k=0;k<uint32_t(n);k++){const uint32_t o=from+2*k;for(uint32_t q:{0u,1u,2u,2u,1u,3u})ix.push_back(o+q);}
 }
}
const Carving* carving(unsigned hull,unsigned fame,int kind,int far,int boom=-1){                 // boom：带着船首帆，帆往前让了多少；far：0 近看，1 远看，2 平常航行，只有二三十个像素
 if(!seated(kind,hull,fame))return nullptr;
 const int code=mountOf(hull,fame),key=((code*CARVED_KINDS+kind)*3+far)*2+(boom>=0&&bowSpars[code].x>0);auto at=carvings.find(key);if(at!=carvings.end())return at->second.i?&at->second:nullptr;
 if(carvings.size()>40)carvings.clear();
 Carving made;CarvedWood wood;
 if(carved_stand(&wood,".",kind,far>0,carvedMounts[kind][code])){
  vector<uint32_t> few;if(far>1){few=coarsen117(wood,.2f);if(getenv("STREAM_LOG"))fprintf(stderr,"FIGURE %d 型 %u，%u → %lu 个三角\n",kind,hull,wood.ni/3,few.size()/3);}
  if(key&1){
   vector<CarvedSkin> v(wood.v,wood.v+wood.nv);if(few.empty())few.assign(wood.i,wood.i+wood.ni);float wide=0;for(auto &q:v)wide=max(wide,fabsf(q.z));booms(bowSpars[code],boom,wide,far>0,v,few);
   made={shelf_bytes(dev,v.data(),v.size()*sizeof(CarvedSkin)),shelf_bytes(dev,few.data(),few.size()*4)};
  }else made={shelf_bytes(dev,wood.v,wood.nv*sizeof(CarvedSkin)),shelf_bytes(dev,(few.size()?few.data():wood.i),(few.size()?few.size():wood.ni)*4)};
  carved_free(&wood);
 }
 at=carvings.emplace(key,made).first;return at->second.i?&at->second:nullptr;
}
// 接在 boat() 的船壳后面，贴图和参数都还绑着。pipe 是这一遍用的那种画法，画完顶点放回去
void figurehead(id<MTLRenderCommandEncoder> r,PS pipe,PS bound,unsigned hull,unsigned fame,int seat,int far,Buf positions,int boom){
 auto it=carving(hull,fame,carved(seat),far,boom);if(!it)return;
 if(pipe!=bound)[r setRenderPipelineState:pipe];
 [r setVertexBuffer:it->v offset:0 atIndex:1];
 [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:it->i.length/4 indexType:MTLIndexTypeUInt32 indexBuffer:it->i indexBufferOffset:0];
 [r setVertexBuffer:positions offset:0 atIndex:1];if(pipe!=bound&&bound)[r setRenderPipelineState:bound];
}
