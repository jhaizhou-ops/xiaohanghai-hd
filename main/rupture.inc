// Visual history only. No entry here changes a wound, water, fire or HP.
// Each strike contributes to several adjoining frames. The winning section
// is located along the continuous keel, not at a predefined bulkhead.
struct Scar {
 float x, z, weight, low, side, height, transfer;
};
Scar blows[96]{};
int blowCount=0;
float powderX=0,charge=0;
float splitX[2]{-32,32};
float sectionLoad[2]{},peakX=0,peakLoad=0;
void observe(P p,float side,float depth,bool jamb){
 if(blowCount>=96)return;
 float foot=1-ease51(.08f,min(1.62f,deckHeight*.55f),p.y);
 float energy=(.25f+.75f*depth+.54f*foot)*(jamb?.93f:1.f);
 // Once a round has punched out a plank, another through the same
 // bore can still work the edges, but cannot shear the same wood twice.
 float transfer=1;
 for(int j=0;j<blowCount;j++){
    auto &a=blows[j];if(side*a.side<0)continue;
    float separation=hypotf(a.x-p.x,1.35f*(a.height-p.y));
    transfer=min(transfer,.12f+.88f*ease51(.04f,.18f,separation));
 }
 blows[blowCount++]={p.x,fabsf(p.z),energy,foot,side,p.y,transfer};
}
void powderHit(P at,float strength){
 powderX=at.x;charge=max(0.f,strength);
}
float loadAt(float x)const{
 float port=0,star=0,width=0,n=0,low=0,spread=0,level=0;
 // Smooth footprint of a torn length of planking across adjacent ribs.
 for(int j=0;j<blowCount;j++){
    const auto &b=blows[j];
    float d=(x-b.x)/2.12f;
    if(fabsf(d)>=1)continue;
    float w=(1-d*d)*(1-d*d)*b.transfer;
    // Distributed failure of more than one strake removes the load
    // path around the hole. Opposite faces share the same section.
    spread+=w*(b.height*b.height);level+=w*b.height;
    (b.side<0?port:star)+=b.weight*w;
    n+=w;width+=b.z*w;low+=b.low*w;
 }
 if(n<.1f)return 0;
 int band=x>5?2:x< -5?0:1;
 float fatigue=sat((cell[0][band].burn+cell[1][band].burn)*.36f);
 float blast=charge*(1-ease51(.6f,4.6f,fabsf(x-powderX)));
 // Cross-section resistance grows with beam and depth. The keel must
 // also have suffered low, opposed, burnt or explosive damage.
 float beam=clamp(width/n,.6f*halfBeam,1.1f*halfBeam);
 float strength=1.85f+.225f*beam+.18f*deckHeight+(armored?.86f:0);
 float demand=port+star+.69f*min(port,star)+fatigue*.47f+blast*2.25f;
 float variance=max(0.f,spread/n-(level/n)*(level/n));
 float support=.73f+.27f*ease51(.001f,.025f,variance);
 // Outboard of the last major deck supports, a short overhang exerts
 // much less bending load even if the end is riddled with holes.
 float lever=clamp((17.f-fabsf(x))/7.75f,0.f,1.f);
 float bending=(1.f-.17f*x*x/180.f)*lever*lever;
 float vulnerable=sat((low+1.5f*min(port,star)+fatigue+blast*2.f)/.84f);
 return demand*support*bending*(.70f+.30f*vulnerable)/strength;
}
void locateBreaks(){
 // Find maxima, then refine their abscissae. Requiring a sound saddle
 // avoids counting two neighbouring peaks in the same wound twice.
 constexpr int N=209;
 constexpr float h=.125f;
 float f[N];int first=0;
 auto pos=[](int i){return -13.f+.125f*i;};
 for(int i=0;i<N;i++){f[i]=loadAt(pos(i));if(f[i]>f[first])first=i;}
 auto refine=[&](int i){
    if(!i||i==N-1)return pos(i);
    float d=2*f[i]-f[i-1]-f[i+1];
    return pos(i)+(d>1.e-6f?clamp(.5f*(f[i+1]-f[i-1])/d,-.5f,.5f)*h:0);
 };
 peakX=refine(first);peakLoad=loadAt(peakX);
 if(peakLoad<1.f)return;
 int second=-1;
 for(int i=0;i<N;i++){
    if(f[i]<1.f||abs(i-first)*h<6.f||(second>=0&&f[i]<=f[second]))continue;
    if((i&&f[i]<f[i-1])||(i+1<N&&f[i]<f[i+1]))continue;
    float valley=*std::min_element(f+min(i,first),f+max(i,first)+1);
    if(valley<.65f*f[i])second=i;
 }
 int end=second<0?(peakX>0):(first>second);
 cuts=1<<end;
 splitX[end]=peakX;sectionLoad[end]=peakLoad;
 fallEnd=end?1.f:-1.f;
 if(second>=0){
    splitX[1-end]=refine(second);sectionLoad[1-end]=loadAt(splitX[1-end]);
    cuts=3;
 }
 cutDelay=clamp(1.55f-.78f*peakLoad,.08f,.86f);
}
float tearX(int n)const{return splitX[(fallEnd>0)^n];}
