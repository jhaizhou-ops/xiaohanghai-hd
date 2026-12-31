// 打仗时船上挂的旗号：着色器那头在 pennant.inc 的 flyClear 和 insignia.inc 的 warCloth。1 敌船 2 敌方旗舰 3 我方
// 离远了旗跟着长大：我方只保住细细一条，敌船保住一眼看得出红，旗舰保住看得出是面大旗。变得慢，看不出旗在变
float fly127[crowd97]{};
int banner127()const{return duel&&!fight->beast&&!fight->walled(1)&&!fight->finned(1)?1:-1;}      // 敌方旗舰坐第几个位子；她没了这一仗就打完，没有谁来接替
// 主桅的旗挂在船上哪里：x 往船头、y 多高，按船身单位。从船模里旗子贴旗杆的那几个顶点量，一种船只量一回；旗是着色器里现摆的那几型，取全船最高的地方
simd_float2 truck127(int k){
 static std::map<int,simd_float2> kept;const Params &v=k?view97(k):p;int at=meshOf(v);if(!hullMesh[at]&&hullMesh[at+1])at++;if(!hullMesh[at])return {0,26};
 auto it=kept.find(at);if(it!=kept.end())return it->second;
 const auto q=(const float*)hullMesh[at].contents;const size_t n=hullMesh[at].length/24;simd_float2 flag={0,0},top={0,0};std::vector<simd_float2> hoist;
 for(size_t i=0;i<n;i++){const float *h=q+6*i;const uint32_t w=((const uint32_t*)h)[3],m=w>>24&15u;if(!std::isfinite(h[1])||h[1]>90)continue;if((m==7||m==8)&&h[4]<.02f&&h[5]<.02f)hoist.push_back(simd_make_float2(h[0],h[1]));if(m<7&&h[1]>top.y)top={h[0],h[1]};}
 float high=0;for(auto &h:hoist)high=max(high,h.y);for(auto &h:hoist)if(h.y>high-5&&(!flag.y||fabsf(h.x)<fabsf(flag.x)))flag=h;      // 差不多高的几根里挑当中那根，就是主桅
 return kept[at]=flag.y>12&&flag.y>top.y-6?flag:top;
}
void colours127(float dt){
 for(int k=0;k<crowd97;k++){
   Params &v=k?view97(k):p;unsigned mark=0;
   static const bool plain=getenv("NO_COLOURS");if(!plain&&duel&&k<fight->n&&!fight->walled(k)&&!fight->finned(k)){
     const unsigned side=!fight->side[k]?3:k==banner127()?2:1;const float size=fight->b[k].scale*(p.scale/max(12.f,p.focus.y+(fight->b[k].at-track).y*p.scale)),want=clamp((side==2?.024f:side==1?.0068f:.0040f)/max(1e-5f,size*(side==2?4.2f:1.5f)),1.f,side==2?3.f:side==1?3.4f:2.f);      // size：船身一个单位占中间那块画面高的几分之几
     float &big=fly127[k];big=big>0&&dt>0?big+(want-big)*(1-expf(-dt*.9f)):want;mark=side<<21|unsigned(lround(clamp(big,1.f,7.9f)*32))<<24;
   }else fly127[k]=0;
   v.crest.x=(v.crest.x&0x1fffffu)|mark;
 }
}
