    if(caravel>=7 && caravel<=9 && !count && !p.drydock && shot>=36 && shot<=39){
       // Side detail over the first battery, plus end and whole-port checks.
       float signLens=(shot==36||shot==39) && cosf(p.yaw)<0.f ? 1.f:-1.f;
       float a=cosf(p.yaw),b=sinf(p.yaw);
       float x=caravel==8?-2.16f:7.43f;
       float y=caravel==8?1.32f:caravel==7?2.51f:3.34f;
       float z=signLens*(caravel==8?5.04f:caravel==7?4.63f:5.4f);
       float range=shot==36?20.4f:shot==39?58.2f:28.f;
       if(shot==37||shot==38){
         x=shot==37?16.9f:-16.4f;z=shot==37?0.f:-1.f;
         y=shot==37?(caravel==8?4.9f:caravel==7?7.2f:8.77f):(caravel==8?5.3f:caravel==7?9.6f:11.24f);
       }else if(shot==39)x=0.f;
       // Keep the entire foreground beyond the renderer's ten-unit near plane.
       p.scale=shot==36?(caravel==8?3.65f:3.25f):2.75f;range*=p.scale/2.52f;
       p.distance=range-p.scale*(x*b+z*a);
       p.focus={-p.scale*(x*a-z*b),p.distance};
       p.horizon=shot==36?(caravel==8?.233f:caravel==7?.332f:.365f):shot==39?.32f:.311f;
       p.eye=y*p.scale+range*(.5f-p.horizon);
    }
