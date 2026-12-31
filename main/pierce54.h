// Flight through the target is a cosmetic event in body space. Keep the
// carrier separate from cannon balls: no additional hit, flooding or heat.
struct Through54 {
 P point,ray;
 float due,side,energy;
 int ship;
};
Through54 pending54[60]{};
int passing54=0,exits54=0;
unsigned chips54=7046029;

bool jamb54(int k,P hit)const{
 for(int i=0;i<ship(k).sides;i++){
    auto port=pinG(k,i);
    if(mountedG(k,i)&&port.z*hit.z>0&&fabsf(port.x-hit.x)<.81f&&fabsf(port.y-hit.y)<.72f)return true;
 }
 return false;
}
void transit54(int k,const Ball &shot,P hit,float side){
 if(ironSkin[k]||passing54==60||fabsf(hit.x)>10.6f)return;
 auto &a=b[k];auto &w=wreck[k];
 P incoming=shot.vel-lift(a.vel,0);
 P ray={dot(incoming.xz,a.f()),incoming.y,dot(incoming.xz,a.side())};
 if(valid&&sampleAge<.12f){
    auto &s=sample[k];
    ray={simd_dot(incoming,s.a.xyz),simd_dot(incoming,s.b.xyz),simd_dot(incoming,s.c.xyz)};
 }
 float speed=-side*ray.z;
 if(speed<54.f||fabsf(ray.x)>.38f*speed||fabsf(ray.y)>.26f*speed)return;
 bool frame=jamb54(k,hit);
 // The larger ship has a thicker double battery. An undamaged solid
 // frame there resists a light shot, unlike a port or a fractured frame.
 int band=hit.x>5?2:hit.x< -5?0:1;
 float weakness=sat(w.cell[side>0][band].breach*1.1f);
 float drive=(speed-56.f)*.033f+(frame?.14f:0)+weakness*.19f;
 if(drive<.19f)return;
 float clear=beam54(k,hit.x,hit.y);
 float span=clear+beam54(k,hit.x+2*clear*ray.x/speed,hit.y);
 float time=span*a.scale/speed;
 P out=hit+ray*(time/a.scale);
 out.y-=5.6f*time*time/a.scale;
 out.z=-side*beam54(k,out.x,out.y);
 // A round that intersects a deck, the keel, a tapered end or a
 // flooded section expends itself inside; do not light the opposite rail.
 float top=ship(k).deck;
 auto inside=[&](P p){return p.y>.79f&&p.y<top&&fabsf(p.x)<10.8f;};
 if(!inside(hit)||!inside(out))return;
 // Match the intermediate floors baked by model/interiorC.py.
 int levels=max(1,int(nearbyintf((top+.42f)/1.92f)));
 float floorY=code[k]==15?2.55f:code[k]==14?1.41f:(top-.17f+max(-.59f,top-4.37f))*.5f;
 if((levels>=2||code[k]==14||code[k]==15)&&
    min(hit.y,out.y)<floorY+.10f&&max(hit.y,out.y)>floorY-.21f)return;
 int acrossBand=out.x>5?2:out.x< -5?0:1;
 if(w.cell[side>0][band].water>.52f||w.cell[side<0][acrossBand].water>.52f)return;
 // Only an existing exit can vent splinters. The ball must cross the
 // local hold without encountering a deck, bulkhead or intact far planks.
 if(band!=acrossBand)return;
 bool aperture=false;
 for(int j=0;j<w.used;j++){
   auto h=w.holes[j];
   if(h.z*side<0 && hypotf(.85f*(h.x-out.x),1.28f*(h.y-out.y))<.59f*h.w)aperture=true;
 }
 if(!aperture)return;
 pending54[passing54++]={out,ray/speed,clock+time*(1.34f-.24f*sat(drive)),-side,sat(drive),k};
}
void release54(){
 for(int n=passing54-1;n>=0;n--){
   Through54 e=pending54[n];
   if(clock<e.due)continue;
   pending54[n]=pending54[--passing54];
   int k=e.ship;auto &a=b[k];
   P at=place51(k,e.point);
   if(at.y<.08f)continue;
   // Delayed egress never manufactures another hole or a second hit.
   exits54++;
   unsigned save=dice;dice=chips54;
   V dir=a.f()*e.ray.x+a.side()*e.side;
   for(int i=0;i<12;i++){
      float gain=.67f+.4f*e.energy;
      V drift=dir*(3.1f+random()*9.6f)+a.f()*signedRandom()*5.6f;
      float up=1.f+random()*8.9f+2.f*e.ray.y;
      float size=(i<3?.31f:.07f)+random()*(i<3?.24f:.14f);
      fx(Chip,at,lift(a.vel+drift*gain,up),1.42f+.91f*random(),size*a.scale);
   }
   // The burst is pale oak dust and tumbling wood, not another muzzle flash.
   for(int i=0;i<3;i++)
      puff84(Dust84,at,lift(a.vel+dir*(2.1f+random()*4.f),.8f+random()*2.7f),1.5f+random(),.3f*a.scale,1.5f*a.scale,.8f);
   chips54=dice;dice=save;
   if(log)fprintf(stderr,"PIERCE54 %.4f %d %.3f %.3f %.3f %.3f\n",clock,k,e.point.x,e.point.y,e.point.z,e.energy);
 }
}
