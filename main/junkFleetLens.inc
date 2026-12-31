    // Same physical camera for all three junks. Apply after the per-ship
    // auto-framing. Only the length of a loft unit is allowed to vary.
    if(caravel>=7 && caravel<=9 && !count && !p.drydock && shot>=30 && shot<=35){
       struct Lens{float along,above,beam,range,sky;};
       static constexpr Lens view[]={
         {0,23.4f,0,63.8f,.515f}, {0,19.f,0,68.4f,.278f},
         {-15.4f,7.8f,0,23.4f,.282f}, {16.8f,5.3f,0,22.6f,.284f},
         {0,12.5f,0,45.f,.44f}, {0,20.f,0,28.f,.487f}
       };
       auto l=view[shot-30];float a=cosf(p.yaw),b=sinf(p.yaw);
       constexpr float meter=2.52f;
       p.scale=meter*metresOf(caravel,fameOf(p));
       p.distance=meter*(l.range-l.along*b-l.beam*a);
       p.focus={-meter*(l.along*a-l.beam*b),p.distance};
       p.horizon=l.sky;p.eye=meter*(l.above+l.range*(.50f-l.sky));
    }
