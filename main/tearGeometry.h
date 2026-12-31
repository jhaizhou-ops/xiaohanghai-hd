#pragma once
// Post-defeat CPU geometry shared by color, mirrors, lighting and shadow.
// Never modify the source mesh: both combatants may be the same model.
namespace Tear {
struct Vertex {float x,y,z; uint32_t shade; float u,v;};
static_assert(sizeof(Vertex)==24);
struct Poly {unsigned id[8];int n=0;};
struct Mesh {
 std::vector<Vertex> verts;
 std::vector<unsigned> indices;
 float seams[2]{};
 int count=0;
 unsigned splitFaces=0;
 Mesh(const Vertex *src,size_t n,size_t size,const Duel::Casualty& w) {
    verts.reserve(n+36000);verts.insert(verts.end(),src,src+n);
    indices.reserve(size+80000);
    for(int i=0;i<2;i++)if(w.cuts&(1<<i))seams[count++]=w.splitX[i];
 }
 static bool planking(Vertex a){
    unsigned j=a.shade>>28;
    return (j==0||j==7) && !(a.v>=440&&a.v<900);
 }
 unsigned append(Vertex v){auto i=unsigned(verts.size());verts.push_back(v);return i;}
 void emit(Poly p){
    for(int j=2;j<p.n;j++){
       indices.push_back(p.id[0]);indices.push_back(p.id[j-1]);indices.push_back(p.id[j]);
    }
 }
 void clip(Poly p,int k){
    if(k==count){emit(p);return;}
    float cut=seams[k],lo=verts[p.id[0]].x,hi=lo;
    for(int j=1;j<p.n;j++){float x=verts[p.id[j]].x;lo=std::min(lo,x);hi=std::max(hi,x);}
    if(hi<cut||lo>cut){clip(p,k+1);return;}
    ++splitFaces;
    for(float side:{-1.f,1.f}){
       Poly out;
       unsigned a=p.id[p.n-1];
       auto put=[&](Vertex v){
          v.x=cut+side*.00006f;
          out.id[out.n++]=append(v);
       };
       for(int j=0;j<p.n;j++){
          unsigned b=p.id[j];Vertex u=verts[a],v=verts[b];
          float dx=(u.x-cut)*side,dy=(v.x-cut)*side;
          if((dx<0&&dy>0)||(dx>0&&dy<0)){
             float t=dx/(dx-dy);
             auto lerp=[&](float x,float y){return x+(y-x)*t;};
             const float across=lerp(u.u,v.u);      // 负号是“这块是船肚子里”的记号，两头都带就得留着：负零和负零一插值会变成正零
             put({cut,lerp(u.y,v.y),lerp(u.z,v.z),t<.5f?u.shade:v.shade,
                  std::signbit(u.u)&&std::signbit(v.u)?-std::fabs(across):across,lerp(u.v,v.v)});
          }
          if(dy>0)out.id[out.n++]=b;
          if(dy==0)put(v);
          a=b;
       }
       if(out.n>=3)clip(out,k+1);
    }
 }
 void batch(const unsigned *ids,int length){
   int from=0;
   for(int j=0;j<length;j+=3){
      auto a=ids[j],b=ids[j+1],c=ids[j+2];
      auto &v=verts[a];
      if(!planking(v))continue;
      float lo=std::min(v.x,std::min(verts[b].x,verts[c].x));
      float hi=std::max(v.x,std::max(verts[b].x,verts[c].x));
      if((hi<seams[0]||lo>seams[0])&&(count<2||hi<seams[1]||lo>seams[1]))continue;
      indices.insert(indices.end(),ids+from,ids+j);
      clip(Poly{{a,b,c},3},0);from=j+3;
   }
   indices.insert(indices.end(),ids+from,ids+length);
 }
 // Intersect the local displacement skin to recover actual section widths,
 // including the keel and the lower return under an overhanging deck.
 void faces(const Vertex *shell,int length,float cut,int dir,unsigned slot){
   using P=Duel::P;
   std::vector<P> section;
   float bottom=1.e5f,top=-1.e5f;
   for(int i=0;i<length;i+=3)for(int j=0;j<3;j++){
      Vertex a=shell[i+j],b=shell[i+(j+1)%3];
      if((a.x<cut)==(b.x<cut))continue;
      float t=(cut-a.x)/(b.x-a.x);
      float y=a.y+(b.y-a.y)*t,z=a.z+(b.z-a.z)*t;
      bottom=std::min(bottom,y);top=std::max(top,y);
      section.push_back(P{cut,y,fabsf(z)});
   }
   if(!(bottom<top))abort();
   auto width=[&](float y){
      float w=.08f;
      for(auto p:section)if(fabsf(p.y-y)<.32f)w=std::max(w,p.z);
      return w;
   };
   // Uneven ends of planks. The sequence only varies the splinters, never
   // the position, classification or time of the break.
   unsigned grain=unsigned((cut+16)*911.f)+slot*883;
   auto fibre=[&](){grain=grain*1664525u+1013904223u;return float(grain>>8)*(1.f/16777216.f);};
   for(int piece:{0,dir}){
      float normal=piece?-dir:dir,x=cut-normal*.058f;
      auto quad=[&](P a,P b,P c,P d,unsigned color){
         unsigned n=unsigned(verts.size());
         for(P p:{a,b,c,d})append({p.x,p.y,p.z,color,float(piece),2000.f+dir});
         indices.insert(indices.end(),{n,n+1,n+2,n+2,n+3,n});
      };
      auto board=[&](P a,P b,float width,float height,unsigned color,float taper){
         P pt[8];
         for(int i=0;i<8;i++){
            float r=(i<4?1.f:taper)*.5f;
            pt[i]=(i<4?a:b)+P{0,height*(i&1?r:-r),width*(i&2?r:-r)};
         }
         for(int i:{0,4})quad(pt[i],pt[i+1],pt[i+3],pt[i+2],i?0xb17c49:0x432416);
         for(int j:{0,1,3,2}){
            int k=(int[]){1,3,0,2}[j];
            quad(pt[j],pt[k],pt[4+k],pt[4+j],j==1?color:0x57341c);
         }
      };
      float lo=bottom,w0=.09f;
      for(int i=1;i<=32;i++){
         float y=bottom+(top-bottom)*i/32.f,w=width(y)*.977f;
         quad(P{x,lo,-w0},P{x,y,-w},P{x,y,w},P{x,lo,w0},i%3==0?0x361e11:0x28170f);
         lo=y;w0=w;
      }
      float beam=width(top);
      for(int j=0;j<3;j++){
         float y=top-.19f-j*1.83f;
         if(y<bottom+.36f)break;
         board(P{x,y,0},P{x+.116f*normal,y,0},width(y)*1.91f,.18f,0x91572c,1.f);
      }
      for(int i=-3;i<=3;i++){
         float z=i*beam*.255f;
         float low=std::max(bottom,-.42f),mid=(top+low)*.5f;board(P{x,mid,z},P{x+.12f*normal,mid,z},.16f,top-low,0x78472b,1.f);
      }
      int runs=std::max(7,int(beam*3.45f)|1);
      for(int j=0;j<runs;j++){
         float y=top-.18f,z=(j-runs/2)*1.88f*beam/runs;
         board(P{x,y,z},P{x+normal*(.28f+1.62f*fibre()),y+.54f*(fibre()-.5f),z+.31f*(fibre()-.5f)},
            1.82f*beam/runs,.16f,0xad7341,.13f+.5f*fibre());
      }
      for(int s:{-1,1}){
         for(float y=-.25f;y<top;y+=.30f){
            float z=s*.967f*width(y);
            board(P{x,y,z},P{x+normal*(.23f+1.68f*fibre()),y+.38f*(fibre()-.5f),z+s*.41f*(fibre()-.5f)},
                  .19f,.165f+.112f*fibre(),fibre()>.5f?0xa06737:0x754127,.17f);
         }
         if(slot>=15&&slot<=17 && fabsf(cut)<10.3f){
            float z=s*(beam-.11f),upper=slot==15?4.06f:slot==16?4.20f:4.16f;
            board(P{x,(top+upper)*.5f,z},P{x+normal*.17f,(top+upper)*.5f,z},.17f,upper-top,0x825731,1.f);
            board(P{x,upper,z},P{x+normal*(.17f+fibre()),upper-.12f,z},.20f,.21f,0x996239,.32f);
         }
      }
   }
 }
};
}
