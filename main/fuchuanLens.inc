    if(caravel==7&&!count&&!p.drydock&&(shot==24||(shot>=27&&shot<=29))){
       float a=cosf(p.yaw),b=sinf(p.yaw);
       float x=shot==24?0.f:shot==27?-4.42f:shot==28?14.1f:-12.59f;
       float y=shot==24?16.25f:shot==27?17.3f:shot==28?4.58f:6.68f;
       float z=shot==24?0.f:shot==27?0.f:shot==28?-2.f:-1.35f;
       float range=shot==24?112.0f:shot==27?44.f:shot==28?30.f:34.f;
       p.scale=2.52f;
       p.distance=range-p.scale*(x*b+z*a);
       p.focus={-p.scale*(x*a-z*b),p.distance};
       p.horizon=shot==24?.505f:shot==27?.49f:.318f;
       p.eye=y*p.scale+range*(.50f-p.horizon);
    }
