#pragma once
// In the hull frame, positive roll lowers the +Z rail. Only the rendered
// pose responds here. The helm, drift and permanent flood list stay separate.
struct Impact53 {
 Q pose{},velocity{};      // roll, pitch, yaw, lateral displacement
 Q flex{},rate{};          // fore/aft mast lag, beam lag, crew brace, heave
 V contact{};
 float age=10,force=0;
 void hit(P point,P v,const Boat& boat,V origin){
   float speed=max(1.f,len(v.xz));
   float beam=dot(boat.side(),v.xz)/speed,along=dot(boat.f(),v.xz)/speed;
   float lever=clamp(point.x/13.f,-1.f,1.f),height=sat(point.y/5.5f);
   float down=clamp(-4.f*v.y/speed,-.36f,1.f);
   float mass=boat.scale<.9f?1.f:.62f;
   float power=mass*clamp(speed/64.f,.5f,1.23f);
   // Roll from momentum above the keel and vertical impulse at the rail.
   // A descending shot drives the struck end down. A raking shot yaws it.
   float roll=power*(-beam*(.24f+.29f*height)+.023f*down*point.z);
   float pitch=-power*(lever*(.132f+.08f*down)+along*.09f*height);
   float yaw=power*(lever*beam-point.z*along/13.f)*.15f;
   velocity+=Q{roll,pitch,yaw,beam*power*2.68f};
   // The tall spars lag the initial movement, then overshoot on recovery.
   rate+=Q{pitch*21.f,roll*19.f,power*13.f,power*(.85f+.72f*down)};
   contact=origin;age=0;
   force=power*(1.12f-.67f*height);
 }
 void step(float dt){
   age+=dt;
   // Semi-implicit substeps also cover long display frames and 30 Hz capture.
   int n=clamp(int(ceilf(dt*120.f)),1,24);
   float h=min(.2f,dt)/n;
   for(int j=0;j<n;j++){
      velocity-=(pose*Q{75,98,45,38}+velocity*Q{7,9,7,7})*h;
      rate-=(flex*Q{171,146,71,113}+rate*Q{7,6,15,10})*h;
      pose+=velocity*h;flex+=rate*h;
      const Q limit={.111f,.047f,.046f,1.14f}, tip={.81f,1.27f,1.f,.34f};
      for(int i=0;i<4;i++){
        if(fabsf(pose[i])>limit[i]){pose[i]=copysignf(limit[i],pose[i]);velocity[i]=0;}
        if(fabsf(flex[i])>tip[i]){flex[i]=copysignf(tip[i],flex[i]);rate[i]=0;}
      }
   }
 }
};
