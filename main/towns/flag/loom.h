// A 3D pennon in local image units. Coordinates +X to leeward, +Y down, +Z towards camera.
// Solve the cloth in material coordinates at an absolute phase to allow game frame seeking.
#include <math.h>
#include <stdint.h>
#include <string.h>
// Lighting, shadow and projection are drawn by the GPU from these points (flagSunV, flagV in assets/breeze.metal).
enum { FBX=55, FBY=37, FBR=3, FBW=108*FBR, FBH=120*FBR, FBS=228 };
typedef float FlVec __attribute__((ext_vector_type(3)));
typedef struct { FlVec cloth[FBY][FBX]; } FlMesh;
static inline float flsat(float a){return fmaxf(0.f,fminf(1.f,a));}
static inline float flstep(float a){a=flsat(a);return a*a*(3.f-2.f*a);}
static inline float fldot(FlVec a,FlVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline void fltie(FlVec *a,FlVec *b,float length,float w,float k){
    FlVec v=*b-*a;
    FlVec corr=v*(k*(1.f-length/sqrtf(fldot(v,v)+.000001f)));
    *a+=w*corr;*b-=(1.f-w)*corr;
}
static inline void flcloth(FlMesh *m,unsigned index,float air){
    const float dx=87.f/(FBX-1),dy=57.f/(FBY-1);
    float t=6.28318530718f*((float)(index%43200)/43200.f);
    float pull=.56f+.35f*air+.07f*sinf(206*t);
    float droop=.096f+.75f*(1.f-pull);
    float yaw=.21f+.56f*(1-pull)+.084f*sinf(174*t+.8f);
    for(int j=0;j<FBY;j++){
        float v=(float)j/(FBY-1),prevY=0;
        FlVec point={2.45f+.43f*sinf(v*6.283185f),v*55.85f,.52f*sinf(v*12.56637f)};
        m->cloth[j][0]=point;
        for(int i=1;i<FBX;i++){
            float u=(float)i/(FBX-1);
            float phase=6.2f*u-377.f*t+.36f*sinf(137*t+2.1f*u)+.29f*v+.21f*sinf(4.2f*v-69*t+2.8f*u);
            float loose=flstep((u-.66f)*3.f);
            float flap=sinf(phase)+.32f*sinf(11.7f*u-713*t+.43f*sinf(811*t))+.125f*cosf(3.f*phase+100.f*t);
            float y=u*(droop*85+6.5f*flap+4*sinf(221*t+.5f*u))+3.5f*sinf(u*3.141593f);
            // Integrate tangent angles along the warp to preserve arc length. In gusts
            // the raised free edge catches the light, while the heavy hoist barely moves.
            float theta=yaw+(.79f-.24f*pull+.34f*loose)*cosf(phase+.31f*v+.21f*sinf(224*t))
                +(.21f+.22f*loose)*cosf(phase*2.06f-1.8f*v+.6f*sinf(61*t)+22.62f*t)
                +loose*.45f*cosf(20*u-978*t+2.1f*v);
            float tilt=.80f*atanf((y-prevY)/dx);
            point+=dx*(FlVec){cosf(theta)*cosf(tilt),sinf(tilt),sinf(theta)*cosf(tilt)};
            prevY=y;
            FlVec pt=point;
            // Tension ridges fan out from both fastening eyes. The lower hem is slacker.
            float tuck=flstep(u*9.f);
            float root=tuck*expf(-3.6f*u);
            
            
            // Short gathering at the heading, with converging diagonal tension creases.
            float bend=1.2f*expf(-1.6f*u)*sinf(7.5f*v+5.2f*u+.65f*sinf(144*t-2.5f*u));
            float r1=(v-.04f-u*(.84f+.18f*cosf(217*t-3*u)));
            float r2=(v-.93f+u*(.61f+.17f*sinf(232*t-2.5f*u)));
            float fans=2.55f*expf(-r1*r1*95.f)-1.92f*expf(-r2*r2*140.f);
            pt.z+=tuck*(bend+fans*expf(-1.36f*u)
                  +.48f*sinf(11.f*v+1.42f*phase-7.f*u+158.34f*t)
                  +.5f*sinf(6.f*v+2.3f*phase-2.f*u+113.1f*t)
                  +.36f*sinf(18.f*v-7.f*u+.6f*cosf(238*t-8*u))*expf(-3*u))
                  +root*.58f*sinf(29.f*v+4.9f*u+phase)
                  +loose*(1.0f*sinf(12*v+7*u-498*t)+.59f*sinf(18*v-711*t+5*u));
                        pt.y-=v*u*(4.f+2.f*(1.f-pull));
            // Long shallow breaks in the loose canvas, away from the sewn insignia.
            float ridge=17.1f*u-9.8f*v-391.f*t+1.4f*sinf(v*4+127*t);
            float crimp=.5f+.5f*cosf(ridge);
            pt.z+=tuck*(.51f+.48f*loose)*crimp*crimp*crimp;
            pt.z+=root*.57f*sinf(34*v+10*u-4*u*cosf(365*t))+.62f*loose*sinf(21*v+10*u-445*t);
            pt.x-=1.53f*loose*flstep((u-.90f)*10.f)*(.44f+.5f*cosf(16*v))*(.5f+.5f*sinf(22*v+18.7f));
            m->cloth[j][i]=pt;
        }
    }
    // Project tensile and bias constraints, alternating sweep direction to avoid a directional drift.
    float diag=sqrtf(dx*dx+dy*dy);
    for(int iter=0;iter<6;iter++){
        for(int y=0;y<FBY;y++)for(int x=0;x<FBX-1;x++){
            int j=(iter&1)?FBY-1-y:y,i=(iter&1)?FBX-1-x:x+1;
            FlVec *p=&m->cloth[j][i];
            fltie(p-1,p,dx,i==1?0.f:.5f,.86f);
            if(j){
                fltie(&m->cloth[j-1][i],p,dy,.5f,.83f);
                fltie(&m->cloth[j-1][i-1],p,diag,i==1?0:.5f,.47f);
                fltie(&m->cloth[j-1][i],p-1,diag,i==1?1.f:.5f,.47f);
            }
        }
    }
}
