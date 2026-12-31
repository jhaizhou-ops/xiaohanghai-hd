    if(Plating::forged(caravel)&&!count&&!p.drydock&&shot>=40&&shot<=45){
       // A fixed lens per angle. No lift, zoom or centre correction for mass.
       struct PlateView {float x,y,z,span,horizon;};
       static constexpr PlateView views[]={
          {0,3.6f,-2.,25.65f,.408f},{6.92f,2.69f,-4.83f,8.45f,.341f},
          {13.68f,3.67f,-2.71f,12.9f,.343f},{-12.52f,3.61f,-3.02f,15.4f,.35f},
          {0.f,17.75f,0.f,47.f,.486f},{5.94f,2.058f,-4.827f,4.978f,.285f}
       };
       auto v=views[shot-40];float a=cosf(p.yaw),b=sinf(p.yaw);
       if(caravel==30 && ironTrial && shot==40){v.span=32.6f;v.z=0;v.y=4.14f;}
       if(caravel==30 && shot==41){v.x=5.68f;v.z=-4.59f;}
       if(caravel==9 && shot==45){v.x=7.26f;v.y=2.39f;v.z=-5.07f;v.span=5.65f;}
       if(caravel==9 && ironTrial && shot==40){v.span=32.6f;v.z=0;v.y=4.42f;}
       if(caravel==9 && shot==44){v.y=18.96f;v.span=49.f;}
       if(caravel!=30 && caravel!=9){
         const float h=caravel==8?1.27f:caravel==5?2.65f:!caravel?2.59f:2.48f;
         const float u=caravel==8?6.5f:!caravel?5.44f:caravel==29?6.65f:7.42f;
         if(shot==40){v.y=h+1.48f;v.span=ironTrial?32.6f:26.65f;if(ironTrial)v.z=0;}
         if(shot==41){v.x=u;v.y=h+.17f;v.span=!caravel?9.03f:7.92f;}
         if(shot==45){v.x=u;v.y=h+.03f;v.span=!caravel?6.46f:4.93f;}
         if(shot==42||shot==43)v.y=h+1.03f;
       }
       if(caravel>=15&&caravel<=17){
         if(shot==40)v={0,4.58f,0,31.8f,.36f};
         if(shot==41)v={12.36f,3.37f,-3.72f,8.65f,.38f};
         if(shot==42)v={13.16f,4.1f,-2.7f,14.3f,.335f};
         if(shot==43)v={-10.3f,6.49f,-2.22f,16.84f,.315f};
         if(shot==45)v={2.f,2.72f,-3.86f,8.77f,.36f};
       }
       if(caravel==14){
         if(shot==40)v={0,3.42f,0,29.6f,.397f};
         if(shot==41)v={12.25f,2.64f,-2.76f,8.36f,.389f};
         if(shot==42)v={13.80f,3.f,-1.40f,14.20f,.351f};
         if(shot==43)v={-12.34f,3.66f,-1.84f,13.25f,.354f};
         if(shot==45)v={1.38f,2.44f,-2.87f,8.54f,.383f};
       }
       if(caravel>=18&&caravel<=20){
         float h=caravel==18?1.21f:caravel==19?2.2f:2.36f;
         float u=caravel==18?5.98f:6.82f;
         if(shot==40)v={0,4.08f,0,32.9f,.383f};
         if(shot==41)v={u,h+.32f,-3.54f,8.65f,.38f};
         if(shot==42)v={14.21f,3.82f,-1.48f,14.85f,.363f};
         if(shot==43)v={-13.35f,5.26f,-1.91f,15.76f,.346f};
         if(shot==44)v={0,14.94f,0,39.8f,.485f};
         if(shot==45)v={-1.87f,h+2.94f,-2.52f,15.83f,.302f};
       }
       if(Plating::fleet34(caravel)){
         bool oar=Chart::oared(caravel);
         float h=oar?(caravel==13?3.3f:2.2f):caravel==6?4.78f:caravel>=21?3.88f:3.32f;
         float x=oar?(caravel==11?11.45f:12.6f):6.26f;
         float z=oar?(caravel==13?-2.86f:-2.03f):caravel==6?-5.45f:-3.84f;
         if(shot==40)v={0,h,0,oar?37.4f:33.02f,.327f};
         if(shot==41)v={x,oar?2.01f:h-1.524f,z,oar?9.76f:10.45f,.345f};
         if(shot==42)v={13.49f,h+.147f,-1.57f,oar?18.6f:16.37f,.311f};
         if(shot==43)v={-12.35f,h+(oar?1.09f:1.674f),-1.47f,oar?17.6f:17.23f,.325f};
         if(shot==45)v={-.18f,h-.19f,z,16.92f,.291f};
       }
       if(a<0)v.z=-v.z;
       p.scale=shot==45?5.64f:shot==41?3.16f:shot==44?1.02f:2.1f;
       p.distance=p.scale*(v.span-v.x*b-v.z*a);
       p.focus={-p.scale*(v.x*a-v.z*b),p.distance};
       p.horizon=v.horizon;p.eye=p.scale*(v.y+v.span*(.5f-v.horizon));
    }
