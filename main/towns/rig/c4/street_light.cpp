#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
using namespace std;
struct V {float x,y,z,a,b,c,d,e,f,mask;};
inline float ed(V a, V b, V c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
extern "C" void draw(int w,int h,V *v,int *tri,int n,unsigned char *out0,unsigned char *out1,int S,const uint8_t* atlas, float ox, float oy, float sx, float sy, unsigned char *sunmask){
 
 // Cast the moving figure onto the painting's street plane using the same camera.
 // Extra border pixels accommodate soft cast-shadow ends outside the figure crop.
 const int sw=w+64*S;const int sh=h;
 vector<V> plane;
 int maxIndex=0;
 for(int k=0;k<n*3;k++) maxIndex=max(maxIndex,tri[k]);
 plane.reserve(maxIndex+1);
 for(int k=0;k<=maxIndex;k++){
    V p=v[k];
    float depth=100-p.z;
    float height=10.82802548f-(oy+p.y/S-480)*depth/1400.f;
    float X=(ox+p.x/S-960)*depth/1400.f;
    V q={};
    q.x=(960+(X-height*sx)*1400/(depth+height*sy)-ox+32)*S;
    q.y=(480+10.82802548f*1400/(depth+height*sy)-oy)*S;
    q.z=height;
    plane.push_back(q);
 }
 vector<float> cast(sw*sh,-3.f);
 for(int j=0;j<n;j++){
    V a=plane[tri[j*3]],b=plane[tri[j*3+1]],c=plane[tri[j*3+2]];
    float area=ed(a,b,c);if(fabs(area)<.0001) continue;
    int xx=max(0,int(min({a.x,b.x,c.x}))),yy=max(0,int(min({a.y,b.y,c.y})));
    int X=min(sw,int(max({a.x,b.x,c.x}))+1),Y=min(sh,int(max({a.y,b.y,c.y}))+1);
    float ia=1/area;
    for(int y=yy;y<Y;y++)for(int x=xx;x<X;x++){
       V p={x+.5f,y+.5f};float u=ed(b,c,p)*ia,t=ed(c,a,p)*ia,s=1-u-t;
       if(min({u,t,s})<-.00001)continue;
       int i=y*sw+x;cast[i]=max(cast[i],u*a.z+t*b.z+s*c.z);
    }
 }
 for(int i=0;i<sw*sh;i++)sunmask[i]=cast[i]>-.005f ? 255:0;
 vector<V> pix(w*h);
 for(int j=0;j<n;j++,tri+=3){
    V a=v[tri[0]],b=v[tri[1]],c=v[tri[2]];
    float area=ed(a,b,c);if(fabs(area)<.0001) continue;
    int xx=max(0,int(min({a.x,b.x,c.x}))),yy=max(0,int(min({a.y,b.y,c.y})));
    int X=min(w,int(max({a.x,b.x,c.x}))+1),Y=min(h,int(max({a.y,b.y,c.y}))+1);
    float ia=1/area;
    if (a.c < 0 && max({a.a,b.a,c.a})-min({a.a,b.a,c.a})>.5f){
        if(a.a<.5f)a.a+=1; if(b.a<.5f)b.a+=1; if(c.a<.5f)c.a+=1;
    }
    for (int y=yy;y<Y;y++) for(int x=xx;x<X;x++){
       V p={(float)x+.5f,(float)y+.5f};
       float u=ed(b,c,p)*ia,t=ed(c,a,p)*ia,s=1-u-t;
       if(min({u,t,s})<-.00001)continue;
       V& r=pix[y*w+x];float z=u*a.z+t*b.z+s*c.z;if(r.z>=z)continue;
       r.z=z; r.mask=a.mask;
       for(int i=3;i<9;i++) ((float*)&r)[i]=u*((float*)&a)[i]+t*((float*)&b)[i]+s*((float*)&c)[i];
    }
 }
 for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){
    int i=y*w+x;V r=pix[i];if(!r.mask)continue;

    float depth=100-r.z;
    float height=10.82802548f-(oy+(y+.5f)/S-480)*depth/1400.f;
    float X=(ox+(x+.5f)/S-960)*depth/1400.f;
    float fx=960+(X-height*sx)*1400/(depth+height*sy);
    float fy=480+10.82802548f*1400/(depth+height*sy);
    auto smooth=[](float x){x=clamp(x,0.f,1.f);return x*x*(3-2*x);};
    // Broken edge of building shade in the source artwork, including the
    // penumbra by the left end. Test the actual point on the road hit by the ray.
    float border=932.9f-.006f*(fx-1100)+.48f*sinf(fx*.154f);
    float nearShade=smooth(.5f+(fy-border)/(4.f+height*2.6f))*smooth(.5f+(fx-(1091.f-.094f*(fy-933.f)))/(46.f+height*4));
    float farEdge=790.f+.33f*(fx-968.f);
    float farShade=smooth(.5f+(farEdge-fy)/10.f)*smooth((fx-920.f)/53.f);
    // Diffuse skylight is also obstructed close to the building.
    float floorX=960+X*1400/depth, floorY=480+10.82802548f*1400/depth;
    float skyOcc=smooth((floorY-932.f)/23.f)*smooth((floorX-1077.f)/36.f);
    float shadow=max(farShade,nearShade+skyOcc*(1-nearShade)*.55f);
    int px=int((fx-ox+32)*S),py=int((fy-oy)*S);
    float cover=0;
    if(px>=S && py>=S && px<sw-S && py<sh-S){
      for(int yy=-S;yy<=S;yy+=S)for(int xx=-S;xx<=S;xx+=S)
       cover+=smooth((cast[(py+yy)*sw+px+xx]-height-.04f)*9.f)/9.f;
    }
    // Give the line width a screen-space floor; vary it with exposure and depth.
    float ink=0;
    for(int k:{-1,1,-w,w}){
      for(int s=1;s<=S && x>=s && y>=s && x<w-s && y<h-s;s++){
         V f=pix[i+s*k];
         float alpha=smooth(1.20f-1.12f*(s-.5f)/S);
         if(!f.mask){ink=max(ink,alpha);break;}
         if(r.z-f.z>.085f+(k==w||k==-w)*.014f*s)ink=max(ink,.68f*alpha);
         else if(r.mask!=f.mask && r.z>f.z+.014f)ink=max(ink,.50f*alpha);
      }
    }
    float color[3];
    for(int j=0;j<3;j++){
       float C=(&r.d)[j];
       if(r.c<0) {
           float x=r.a*256, y=clamp(r.b*255,0.f,254.999f);
           int u=(int)x&255,v=(int)y,ux=(u+1)&255;
           float dx=x-floorf(x),dy=y-v;
           const uint8_t* row=atlas+((int(-r.c+.5f)-1)*65536+v*256)*3+j;
           float col=(row[3*u]*(1-dx)+row[3*ux]*dx)*(1-dy)+(row[768+3*u]*(1-dx)+row[768+3*ux]*dx)*dy;
           C=col+C;
       }
       out0[4*i+j]=(r.mask==12+j && j<2) ? 255 : 0;
       color[j]=C;
    }
    float Y=.2126f*color[0]+.7152f*color[1]+.0722f*color[2];
    float light=(1.f-shadow);
    // Source painting: warm limestone in sun; cool skylight between buildings.
    float haze=clamp(.092f+(986.f-(480+1400*10.82802548f/depth))*.00094f,.074f,.33f);
    float sat=.46f-.088f*shadow;
    float tint[3]={-6.9f-5.2f*shadow,4.2f,2.1f+7.5f*shadow};
    float paper[3]={182,200,197},pigment[3]={51,68,65};
    float luma=(Y-155)*(1.014f-.117f*shadow)+160.f-23.f*shadow-(6.f+12.f*light)*cover;
    if(r.mask==12||r.mask==13)luma+=8.f;
    if(r.mask==22) { sat+=.24f; tint[0]+=3.f; }
    if(r.mask==20 || r.mask==32 || r.mask==33 || r.mask==8 || r.mask==9) {
       tint[0]+=4.5f; tint[1]-=1.2f;
    }
    if(r.mask==5||r.mask==6||r.mask==10||r.mask==11)luma+=6.f;
    float edge=ink*(.78f-.0010f*(Y-120.f));
    if(r.mask==12||r.mask==13)edge*=.71f;
    if(r.mask==20 || r.mask==21 || r.mask==22)edge*=.78f;
    for(int j=0;j<3;j++) {
       float c=luma+(color[j]-Y)*sat+tint[j];
       c=c*(1-edge)+edge*pigment[j];
       out1[i*4+j]=clamp(c*(1-haze)+paper[j]*haze+.5f,0.f,255.f);
    }
    out0[i*4+2]=(unsigned char)(shadow*255+.5f);
    out0[4*i+3]=out1[4*i+3]=255;
 }
}
