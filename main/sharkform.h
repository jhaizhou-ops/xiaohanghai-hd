#pragma once
// A great shark, made from its measurements alone. Lengths are fractions of
// the whole fish: s runs from the snout to the fork of the tail, y up, z to
// starboard. The spine it hangs on is bent by shark.h, once every tick.
#include <vector>
#include <functional>
#include <cmath>
#include <algorithm>
#include <simd/simd.h>
namespace Shark {
enum Part {Skin,Tooth,Gullet,Eye,Web=6,Sinew=7,Lower=8,Upper=16};       // the last two swing with the jaws
struct Point {float s,y,z,ns,ny,nz,u,v;unsigned part,spare=0;};
constexpr float hinge=.142f,hingeY=-.030f,lip=.040f;     // where the jaws turn, and where the mouth begins
// How far a point swings when the mouth opens. The swing dies out behind the
// corner of the mouth, so that head and trunk stay one skin.
inline float swing(float s,float y,unsigned part){
 float t=std::clamp((s-.105f)/.115f,0.f,1.f),w=1-t*t*(3-2*t);
 if(part&Lower)return w;
 if(part&Upper)return -.38f*w;
 float k=std::clamp((y+.050f)/.035f,0.f,1.f);k=k*k*(3-2*k);return w*(1-1.38f*k);
}
struct Form {std::vector<Point> points;std::vector<unsigned> faces;};
inline float line(const float (*t)[4],int n,float s,int c){
 int i=0;while(i<n-2&&s>t[i+1][0])i++;
 // Monotone cubic through the stations, so no girth ever bulges between two.
 auto slope=[&](int a){return (t[a+1][c]-t[a][c])/(t[a+1][0]-t[a][0]);};
 auto tan=[&](int a){if(a==0)return slope(0)*1.6f;if(a==n-1)return slope(n-2);float x=slope(a-1),y=slope(a);return x*y<=0?0.f:2*x*y/(x+y);};
 float h=t[i+1][0]-t[i][0],u=std::clamp((s-t[i][0])/h,0.f,1.f),v=u*u,w=v*u;
 return (2*w-3*v+1)*t[i][c]+(w-2*v+u)*h*tan(i)+(3*v-2*w)*t[i+1][c]+(w-v)*h*tan(i+1);
}
// Station, back above the spine, belly below it, half the breadth.
inline const float girth[][4]={{0,.0006f,.0006f,.0006f},{.0035f,.0080f,.0062f,.0082f},{.012f,.0155f,.0118f,.0165f},{.035f,.027f,.020f,.030f},{.075f,.042f,.035f,.046f},{.13f,.058f,.054f,.060f},
 {.20f,.074f,.076f,.072f},{.29f,.087f,.094f,.080f},{.37f,.090f,.098f,.081f},{.47f,.083f,.089f,.074f},{.58f,.066f,.069f,.059f},{.69f,.046f,.047f,.041f},
 {.79f,.028f,.028f,.026f},{.86f,.0185f,.0175f,.021f},{.905f,.0160f,.0150f,.018f},{.935f,.0125f,.0115f,.010f},{.958f,.0015f,.0015f,.0012f}};
inline float body(float s,int c){return line(girth,17,s,c);}
// Half the breadth of the mouth: a deep U under the snout.
inline float gape(float s){float t=std::clamp((s-lip)/(hinge-lip),0.f,1.f);return .90f*body(hinge,3)*std::pow(1-std::pow(1-t,2.4f),1/2.4f);}
inline float seam(float s){float t=std::clamp((s-lip)/(hinge-lip),0.f,1.f);return -.0155f+(hingeY+.0155f)*t*t+.004f*std::sin(3.14f*t);}
inline simd_float3 ring(float s,float a){
 // Rounder than an ellipse above, a little flat below.
 float c=std::cos(a),d=std::sin(a),e=d>0?.96f:.86f;
 float y=std::copysign(std::pow(std::fabs(d),e),d),z=std::copysign(std::pow(std::fabs(c),.94f),c);
 return simd_make_float3(s,d>0?y*body(s,1):y*body(s,2),z*body(s,3));
}
// Where round a hoop a point of a jaw's sheet lies. The columns are moved up so
// that one of them runs along the lip and the next along the edge of the gum:
// drawn anywhere else, the lip would be a saw. `hoop_` gives the hoop at an
// angle, m the height of the lip, w half the breadth of what is flesh.
template<class R> float lipped(float v,float m,float w,bool upper,R hoop_){
 constexpr float pi=3.14159265f;auto find=[&](float lo,float hi,auto f){for(int i=0;i<22;i++){const float k=(lo+hi)/2;(f(k)?hi:lo)=k;}return (lo+hi)/2;};
 const float th=find(-pi/2,pi/2,[&](float a){return hoop_(a).y>m;});float ph;
 if(upper)ph=std::fabs(hoop_(th).z)<=w?th-.03f:find(-pi/2,th,[&](float a){return std::fabs(hoop_(a).z)>w;});
 else{const float from=std::max(th,0.f);ph=std::fabs(hoop_(from).z)<=w?th+.03f:std::max(th+.03f,find(from,pi/2,[&](float a){return std::fabs(hoop_(a).z)<w;}));}
 float a=v*2*pi,b=a-pi/2;if(b>pi)b-=2*pi;const float side=b<0?-1.f:1.f,t=std::fabs(b)/pi;       // from the crown, 0, to the chin, 1
 const float B1=pi/2-(upper?th:ph),B2=pi/2-(upper?ph:th),k1=upper?.56f:.40f,k2=upper?.64f:.48f;
 b=t<k1?B1*t/k1:t<k2?B1+(B2-B1)*(t-k1)/(k2-k1):B2+(pi-B2)*(t-k2)/(1-k2);return pi/2+side*b;
}
template<class F> void sheet(Form &o,int m,int n,unsigned part,bool flip,F at){
 // at(u,v) gives a point; normals come from its neighbours.
 unsigned base=unsigned(o.points.size());
 for(int i=0;i<=m;i++)for(int j=0;j<=n;j++){
   float u=float(i)/m,v=float(j)/n,e=.004f;unsigned kind=part;
   simd_float3 a=at(std::max(0.f,u-e),v,nullptr),b=at(std::min(1.f,u+e),v,nullptr),c=at(u,std::max(0.f,v-e),nullptr),d=at(u,std::min(1.f,v+e),nullptr),q=at(u,v,&kind);
   simd_float3 k=simd_cross(b-a,d-c);float l=simd_length(k);k=l>1e-12f?k/l:simd_make_float3(-1,0,0);if(flip)k=-k;
   o.points.push_back({q.x,q.y,q.z,k.x,k.y,k.z,u,v,kind});
 }
 for(int i=0;i<m;i++)for(int j=0;j<n;j++){unsigned a=base+i*(n+1)+j,b=a+n+1;for(unsigned x:{a,b,a+1,a+1,b,b+1})o.faces.push_back(x);}
}
// A fin: thin foil from its root to its tip, both faces in one sheet.
template<class F> void fin(Form &o,int m,int n,float thick,F edge){
 // edge(v,lead,trail) in body measures, v from the root to the tip.
 simd_float3 p,q,a1,b1,out0;edge(.3f,p,q,out0);edge(.32f,a1,b1,out0);
 const bool flip=simd_dot(simd_cross(a1-p,q-p),out0)<0;
 sheet(o,m,2*n,Web,flip,[&](float v,float w,unsigned*)->simd_float3{
   float side=w<.5f?-1.f:1.f,c=std::fabs(2*w-1);c=c*c*(3-2*c);       // round the leading edge
   simd_float3 a,b,out;edge(v,a,b,out);
   float t=thick*(1-.72f*v)*2.6f*std::sqrt(c)*(1-c)*(1-.2f*c);
   t*=std::min(1.f,simd_length(b-a)/(3.2f*thick));                    // never thicker than its own breadth, or the tip puckers
   return a+(b-a)*c+out*(side*t);
 });
}
inline Form make(){
 Form o;const float tau=6.2831853f;
 // Trunk, from the corner of the mouth to the tail.
 sheet(o,84,48,Skin,false,[&](float u,float v,unsigned*){return ring(hinge+u*(.958f-hinge),v*tau);});
 // Snout and upper jaw. Below the seam lies the palate.
 // Both jaws carry in v that they are lips, and in u how much of a point is flesh.
 auto fleshy=[&](unsigned from,int m,auto f){for(int i=0;i<=m;i++)for(int j=0;j<=100;j++){auto &p=o.points[from+i*101+j];p.u=f(i/float(m),j/100.f);p.v=2;}};
 auto top_=[&](float s,float v){return lipped(v,seam(std::max(s,lip)),gape(std::max(s,lip+.004f)),true,[&](float a){return ring(s,a);});};
 auto along=[](float u){return hinge*u*u*(2-u);};
 {const unsigned from=unsigned(o.points.size());
 sheet(o,44,100,Skin|Upper,false,[&](float u,float v,unsigned*){
   float s=along(u);auto q=ring(s,top_(s,v));
   if(s>lip){float m=seam(s),w=gape(s);if(q.y<m){float x=std::fabs(q.z)/std::max(w,1e-4f);
     bool in=x<1;q.y=in?m+.016f*(1-x*x)*std::min(1.f,(s-lip)/.03f):m+(q.y-m)*std::min(1.f,(x-1)*2.2f);}}
   return q;});
 fleshy(from,44,[&](float u,float v){const float t=std::fabs(v<.75f?v-.25f:v-1.25f)*2;return std::clamp((t-.63f)*50,0.f,1.f)*std::clamp((along(u)-lip)/.006f,0.f,1.f);});}
 // Lower jaw: the belly side of the same head, floored at the seam.
 {const unsigned from=unsigned(o.points.size());
 sheet(o,40,100,Skin|Lower,false,[&](float u,float v,unsigned*){
   float t=u*u*(3-2*u),s=lip+.004f+(hinge+.012f-lip-.004f)*t,w=gape(s),m=seam(std::min(s,hinge));auto q=ring(s,lipped(v,m,.90f*std::max(body(s,3),1e-4f),false,[&](float a){return ring(s,a);}));
   float wide=std::max(body(s,3),1e-4f);q.z*=w/wide*1.06f;float deep=std::min(1.f,std::sqrt(t*5.f)+.04f);
   if(q.y>m){float x=std::fabs(q.z)/std::max(w,1e-4f);q.y=m-.011f*std::max(0.f,1-x*x)*std::min(1.f,t*4);}
   else q.y=m+(q.y-m)*deep;
   return q;});
 fleshy(from,40,[&](float,float v){const float t=std::fabs(v<.75f?v-.25f:v-1.25f)*2;return std::clamp((.41f-t)*50,0.f,1.f);});}
 // The back of the throat.
 sheet(o,8,32,Gullet,true,[&](float u,float v,unsigned*){auto q=ring(hinge+.002f,v*tau);q.x+=.020f*(1-u*u);q.y*=u;q.z*=u;return q;});
 // Eyes, well forward and level with the seam of grey and white.
 for(float h:{-1.f,1.f}){auto c=ring(.083f,h>0?.20f:3.14159f-.20f);
   sheet(o,8,12,Eye|Upper,false,[&](float u,float v,unsigned*){float a=u*3.14159f,b=v*tau,r=.0066f;return c+simd_make_float3(r*std::sin(a)*std::cos(b),r*std::sin(a)*std::sin(b),r*std::cos(a)*.7f-h*.0022f);});}
 // Teeth: broad triangles leaning back, a second row behind the first.
 for(int jaw=0;jaw<2;jaw++)for(int row=0;row<2;row++){
   int n=jaw?20:21;
   for(int i=0;i<n;i++){
     float t=(i+.5f+.5f*row)/n*2-1;if(std::fabs(t)>.97f)continue;
     auto rim_=[&](float x){float a=std::fabs(x);float s=lip+.006f+(hinge-.022f-lip)*(1-std::cos(a*1.5708f))+.007f*row;float c=std::max(0.f,std::cos(a*1.5708f));return simd_make_float3(s,seam(s),std::copysign(.84f*body(hinge,3)*std::pow(1-std::pow(c,2.4f),1/2.4f)*(1.f-.10f*row),x));};
     // Set by the length of the jaw, not by the angle, or they crowd at the front.
     static float worn[2][2][65];static bool laid[2][2]{};auto &L=worn[jaw][row];if(!laid[jaw][row]){laid[jaw][row]=true;L[0]=0;for(int k=1;k<=64;k++)L[k]=L[k-1]+simd_length(rim_(k/64.f)-rim_((k-1)/64.f));}
     auto rim=[&](float x){const float want=std::min(1.f,std::fabs(x))*L[64];int k=1;while(k<64&&L[k]<want)k++;return rim_(std::copysign((k-1+(want-L[k-1])/std::max(1e-6f,L[k]-L[k-1]))/64.f,x));};
     auto a=rim(t-(jaw?.74f:.97f)/n),b=rim(t+(jaw?.74f:.97f)/n),c=rim(t);float dir=jaw?1.f:-1.f,tall=(jaw?.0125f:.0158f)*(1.08f-.55f*std::fabs(t))*(row?.55f:1.f)*(.88f+.28f*std::fmod(i*.618f+.3f*jaw,1.f));
     auto tip=c;tip.y+=dir*tall;tip.x+=.0045f;tip.z*=.97f;a.y-=dir*.002f;b.y-=dir*.002f;
     auto fat=c;fat.x-=.0028f;fat.z*=1.035f;auto back=c;back.x+=.004f;back.z*=.95f;
     auto tri=[&](simd_float3 p,simd_float3 q,simd_float3 r){auto k=simd_cross(q-p,r-p);float l=simd_length(k);if(l<1e-14f)return;k/=l;if(simd_dot(k,(p+q+r)/3.f-(c+tip)*.5f)<0)k=-k;
       for(auto v:{p,q,r}){o.faces.push_back(unsigned(o.points.size()));o.points.push_back({v.x,v.y,v.z,k.x,k.y,k.z,float(simd_equal(v,tip)),0,unsigned(Tooth|(jaw?Lower:Upper))});}};
     tri(a,fat,tip);tri(fat,b,tip);tri(b,back,tip);tri(back,a,tip);
   }}
 auto v3=[](float s,float y,float z){return simd_make_float3(s,y,z);};
 // The great fin: a leaning triangle with a hollow back edge, a loose lobe behind its root, and one old nick.
 fin(o,46,14,.0090f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){
   v=1-std::pow(1-v,1.6f);const float y=.074f+.122f*v,tip=std::sqrt(std::max(0.f,1-std::pow(v,9.f)));
   const float lead=.334f+.118f*std::pow(v,1.16f)+.010f*(1-tip);
   float trail=.452f-.030f*std::sin(3.1416f*std::pow(v,.80f))+.016f*v+.020f*std::exp(-std::pow((v-.10f)/.075f,2.f));
   trail-=.0065f*std::exp(-std::pow((v-.63f)/.028f,2.f));trail=lead+(trail-lead)*tip;
   a=v3(lead,y,0);b=v3(std::max(a.x+.0010f,trail),y-.006f*std::exp(-std::pow((v-.10f)/.09f,2.f)),0);n=v3(0,0,1);});
 // Tail: a crescent, the upper horn a little the longer and notched below its point.
 fin(o,64,12,.0078f,[&](float w,simd_float3&a,simd_float3&b,simd_float3&n){
   float v=w*2-1;v=std::copysign(1-std::pow(1-std::fabs(v),1.6f),v);const float h=std::fabs(v),y=v>0?.142f*v:.116f*v,end=std::sqrt(std::max(0.f,1-std::pow(h,7.f)));
   const float lead=.902f+(v>0?.118f:.090f)*std::pow(h,1.18f);float trail=.962f+(v>0?.076f:.050f)*std::pow(h,1.55f);
   if(v>0)trail-=.0085f*std::exp(-std::pow((h-.79f)/.035f,2.f));
   a=v3(lead,y,0);b=v3(lead+std::max(.0010f,(trail-lead)*end),y,0);n=v3(0,0,1);});
 // A small hooked fin: root from s0 to s1, so high, its point so far behind.
 auto hook=[&](float s0,float s1,float back,float thick,std::function<simd_float3(float,float)> at,simd_float3 n_){
   fin(o,18,6,thick,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){v=1-std::pow(1-v,1.5f);const float end=std::sqrt(std::max(0.f,1-std::pow(v,6.f))),lead=s0+back*std::pow(v,1.1f),trail=s1-.30f*(s1-s0)*std::sin(3.1416f*std::pow(v,.8f))+(back-(s1-s0)*.72f)*v+.10f*(s1-s0)*std::exp(-std::pow((v-.12f)/.10f,2.f));
     a=at(lead,v);b=at(lead+std::max(.0008f,(trail-lead)*end),v);n=n_;});};
 for(float h:{-1.f,1.f}){
   // Long stiff wings under the shoulder.
   fin(o,28,10,.0095f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){
     float out=.052f+.185f*v,y=-.050f-.062f*v-.016f*v*v;a=v3(.222f+.150f*std::pow(v,1.18f),y,h*out);
     float hollow=.318f-.014f*std::sin(v*3.1f)+.054f*v*v;b=v3(a.x+std::max(.0015f,(hollow-a.x)+.018f*std::sqrt(std::max(0.f,1-v*v))*v),y-.004f,h*(out-.010f*v));n=simd_normalize(v3(0,1,h*.34f));});
   hook(.588f,.648f,.052f,.005f,[=](float s,float v){return simd_make_float3(s,-.046f-.034f*v,h*(.026f+.056f*v));},simd_normalize(v3(0,1,h*.6f)));
   // The keel on each side of the root of the tail.
   fin(o,8,4,.004f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){float z=.012f+.016f*v;a=v3(.842f+.02f*v,0,h*z);b=v3(.940f-.03f*v,0,h*z);n=v3(0,1,0);});
 }
 hook(.752f,.784f,.030f,.0032f,[](float s,float v){return simd_make_float3(s,.031f+.021f*v,0);},v3(0,0,1));
 hook(.772f,.803f,.030f,.0032f,[](float s,float v){return simd_make_float3(s,-.029f-.021f*v,0);},v3(0,0,1));
 return o;
}
}
