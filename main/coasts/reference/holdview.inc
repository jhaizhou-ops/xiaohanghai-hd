// Instance data is rebuilt only after a load or layout change.
struct Joinery {simd_float4 o,extent;};
Buf timbers=nil; int pieces=0; PS cutPS;
unsigned long long previousJoinery=0;
void outfitting(id<MTLRenderCommandEncoder> r){
 const auto &a=book();
 auto &layout=shipPlan[p.hull];
 bool open=p.drydock==2;
 if(!open && (count || shot==1 || p.hull==1 || p.drydock || (!p.batteries && (a.rooms.holds==0 || a.input.trade<.04f))))return;
 unsigned long long key=(1+p.hull)*2+open;
 for(int j=0;j<layout.n;j++)key=key*131+a.rooms.cells[j];
 for(float v:{a.input.water,a.input.food,a.input.trade,a.input.bias})key=key*201+int((v+1)*100);
 if(key!=previousJoinery){
   vector<Joinery> boxes;
   auto box=[&](float x,float y,float z,float dx,float dy,float dz,int color,float slope=0.f){
     boxes.push_back({{x,y,z,float(color)},{dx,dy,dz,slope}});
   };
   auto crate=[&](float x,float y,float z,float side){
     box(x,y+.42f*side,z,side,.84*side,.74*side,0xad7545);
     for(float dir:{-1.f,1.f}){
       box(x+dir*.36f*side,y+.42f*side,z,.087*side,.91*side,.81*side,0x543925);
       box(x,y+(.42f+.35f*dir)*side,z,1.03*side,.08*side,.79*side,0xd7a469);
     }
     box(x,y+.43*side,z-.393*side,.98*side,.092*side,.042*side,0x714429,.62);
   };
   if(!open){
     // Quarter and bow fire are separate fittings. Side ports stay
     // shut under green water, and move with their actual rib.
     if(p.hull&&p.hull<5)for(int i=0;i<layout.n;i++)if(a.rooms.cells[i]=='B'){
       auto c=layout.cells[i];
       for(int s:{-1,1}){
         float z=c.mount+.17f;
         box(c.x,c.bore,s*z,1.13,.98,.26,0x512c1b);
         box(c.x,c.bore,s*(z+.14),.94,.78,.09,0x1c1715);
         box(c.x,c.bore+.46,s*(z+.16),1.19,.098,.16,0xd29a56);
         box(c.x,c.bore,s*(z+.39),.31,.31,1.24,0x283337,10);
         box(c.x,c.bore,s*(z+1.02),.38,.38,.10,0x786048,10);
         box(c.x,c.bore,s*(z+1.08),.24,.24,.05,0x0e1416,10);
         box(c.x,c.bore,s*(z+.23),.97,.81,.09,0x994729,11);
       }
     }
     // Lash working cargo at the hatch coamings, away from the walking lanes.
     const float hatch[]={-4.46f,7.19f,0};
     const float nao[]={-3.41f,6.67f,.61f};
     const float light[]={-4.7f,3.f,6.8f},carrack[]={-5.3f,-2.96f,2.65f,6.48f};
     const float gal[]={-4.3f,3.45f,6.99f,-2.25f,5.35f};
     const float junk[]={-5.3f,1.1f,6.43f},coast[]={-3.38f,6.2f};
     const float *centres=p.hull==7?junk:p.hull==8?coast:p.hull==6?carrack:p.hull==5?light:p.hull==4?nao:p.hull?hatch:gal;
     for(int i=0;i<a.rooms.holds;i++){
       float x=centres[i];
       float z=p.hull?0:2.24;
       float t=x-(p.hull==7?-2.8f:p.hull==8?.15f:p.hull==6?.55f:p.hull==2||p.hull==3||p.hull==5?1.5f:1.f);
       float y=layout.deck+(p.hull==7?1.93f:p.hull==8?.895f:p.hull==6?1.08f:p.hull==5?.62f:p.hull==4?.91f:p.hull?.68f:.94f)*t*t/324+(p.hull?.284f:.055f);
       int rank=0;
       for(int j=0;j<a.rooms.holds;j++){
          float xx=centres[j];
          rank+=xx<x;
       }
       float f=a.input.trade+min(a.input.trade,1-a.input.trade)*a.input.bias*((rank==a.rooms.holds-1)-(rank==0));
       for(int k=0;k<3;k++)if(f>(float[]){.035f,.46f,.85f}[k]){
          float dx=k==2?0.f:(k?.45f:-.45f);
          crate(x+dx,y+(k==2?.75f:0.f),z,.84f);
          if(!p.hull)crate(x+dx,y+(k==2?.75f:0.f),-z,.84f);
       }
     }
   }else{
    for(int i=0;i<layout.n;i++){
     auto c=layout.cells[i];char role=a.rooms.cells[i];
     float x=c.x,y=c.floor,w=c.length/.88f,h=c.ceiling-y;
     float z=min(.62f,.35f*c.width);
     // Bulkheads, double floor, knees and deck beams.
     box(x,y+.5*h,z,w,h,.08,0x553526);
     for(int k=0;k<7;k++)box(x+w*(k-3)/7,y+.5*h,z-.06,w*.137,h-.2,.05,k%2?0x775037:0x6a422d);
     box(x,y+.06,0,w,.12,2*z,0xb17c4c);
     box(x,y+h-.065,0,w,.13,2*z,0x8a5734);
     for(float sign:{-1.f,1.f}){
       box(x+sign*(w*.5-.065),y+h*.5,0,.135,h,z*2,0x94653c);
       box(x+sign*(w*.5-.29),y+h-.32,-z*.81,.77,.098,.113,0xc49259,.83*sign);
     }
     if(role=='C'){
       float f=ShipAccount::fill(layout,a.rooms,a.input,x);
       for(int k=0;k<6;k++)if(f>(k+.16)/6.)crate(x+(k%3-1)*w*.292,y+.16+(k/3)*.74,-.04,.825);
     }else if(role=='S'){
       for(int k=0;k<3;k++){
         float f=k==1?a.input.food:a.input.water;
         if(f<(k==2?.57f:.08f))continue;
         float at=x+(k-1)*w*.29;
         box(at,y+.73,0,.86,1.13,.83,k==1?0xac8348:0x966442);
         for(float dy:{.28f,.68f,1.13f})box(at,y+dy,0,.91,.08,.88,0x2e3837);
         box(at,y+.72,-.437,.33,.27,.04,k==1?0xf5ce83:0x66c9c0);
       }
     }else if(role=='B'){
       float bore=c.bore;
       box(x,y+.37,0,2.1,.35,.92,0x944327);
       box(x,bore,-.05,1.53,.40,.84,0x2c3535);
       box(x,bore,-.50,.66,.61,.45,0x8f7546);
       box(x,bore,-.745,.48,.46,.06,0x1b2224);
       for(float dir:{-.78f,.78f})box(x+dir,y+.30,-.53,.36,.35,.20,0x532d1e);
     }else if(role=='M'){
       for(float dy:{.62f,1.33f}){
        box(x,y+dy,0,.73*w,.13,.76,0xa46b42);
        box(x,y+dy+.13,0,.66*w,.18,.77,0x346464);
        box(x-.21*w,y+dy+.26,0,.48,.13,.72,0xe2ce9f);
       }
     }else if(role=='A'){
       for(float sign:{-1.f,1.f})box(x+sign*.4,y+.5*h,0,.09,h,.11,0xd6a669);
       for(int k=1;k<6;k++)box(x,y+h*k/6.,0,.83,.07,.18,0xdca968);
     }else if(h*layout.metres<1.8f){crate(x,y+.15,0,.85f);
     }else if(role!='X'){
       box(x,y+.45,0,.64*w,.55,.61,0x925831);
       box(x,y+.79,0,.71*w,.12,.7,0xdcad73);
       box(x,y+1.19,z-.15,.41*w,.56,.08,0x30555e);
       box(x,y+1.17,z-.21,.033,.50,.06,0xe8ba75);
       box(x,y+1.17,z-.21,.41*w,.04,.06,0xe8ba75);
     }
    }
   }
   pieces=int(boxes.size());
   timbers=pieces?[dev newBufferWithBytes:boxes.data() length:pieces*sizeof(Joinery) options:MTLResourceStorageModeShared]:nil;
   previousJoinery=key;
 }
 if(!pieces)return;
 [r setDepthStencilState:ztest];[r setRenderPipelineState:cutPS];
 [r setVertexBuffer:marks offset:0 atIndex:3];
 [r setVertexBuffer:timbers offset:0 atIndex:7];
 [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36 instanceCount:pieces];
}
