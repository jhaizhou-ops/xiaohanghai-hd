#pragma once
#include <simd/simd.h>
// Damped complex poles in two SIMD groups per hull. Input is the actual
// local contact signal, never the sea, reflected sound, or the other ship.
// Frequencies and decay times are an artistic scale model for these hulls.
struct Oak57 {
 using F=simd_float4;
 struct Modes {
   F real{},imag{},cosine{},sine{},loss{},weight{};
   void setup(F hz,F decay,F strength){
      for(int j=0;j<4;j++){
         float w=6.283185307f*hz[j]/44100.f;
         cosine[j]=cosf(w);sine[j]=sinf(w);
      }
      loss=decay/44100.f;
      weight=loss*strength;
   }
   F tick(float x,float damp){
      F old=real,keep=1.f-loss*damp;
      real=(old*cosine-imag*sine)*keep+x*weight;
      imag=(old*sine+imag*cosine)*keep;
      return real;
   }
   void clear(){real=imag=F{};}
 } keel,ribs;
 float left=.92f,right=.92f,wet=0,split=0;
 unsigned ringing=0;
 void setup(bool frigate){
    keel.setup(frigate?F{71,96,139,185}:F{45,63,91,119},
               frigate?F{9,11,14,16}:F{5.2f,6.4f,8,10},
               frigate?F{1.35f,1.3f,1.15f,.91f}:F{2.2f,2.35f,1.95f,1.65f});
    ribs.setup(frigate?F{206,278,363,477}:F{151,182,233,329},
               frigate?F{19,23,28,32}:F{13,17,19,23},
               frigate?F{1.15f,1,.89f,.69f}:F{1.6f,1.32f,1.14f,.85f});
 }
 void clear(){keel.clear();ribs.clear();wet=split=0;left=right=.92f;ringing=0;}
 void process(float *l,float *r,const float *force,unsigned n,unsigned state,bool driven){
    if(driven)ringing=44100*3;
    if(!ringing)return;
    float pan=(int(state&1023)-512)/640.f;
    float L=sqrtf(1.f-pan),R=sqrtf(1.f+pan);
    float damp=float((state>>10)&1023)/1023.f;
    float tear=float((state>>20)&1023)/1023.f;
    for(unsigned j=0;j<n;j++){
       wet+=.00065f*(damp-wet);split+=.00058f*(tear-split);
       left+=.001f*(L-left);right+=.001f*(R-right);
       float loss=1.f+wet*3.1f;
       F a=keel.tick(force[j],loss+split*2.2f);
       F b=ribs.tick(force[j],loss+.45f*split);
       float low=simd_reduce_add(a)*(1.f-.58f*split);
       float mid=simd_reduce_add(b);
       float z=(low+mid)*(1.f-.87f*wet);
       float body=z/(1.f+1.32f*fabsf(z));
       float scatter=(b.y-b.z)*(.09f+.29f*split)*(1.f-wet);
       l[j]+=(body+scatter)*left;r[j]+=(body-scatter)*right;
    }
    ringing=ringing>n?ringing-n:0;
    if(!ringing)clear();
 }
};
