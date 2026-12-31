// Scorch lives in material space. The same charred foot and failed seams
// are visible from both sides of a sail, including its projected shadow.
inline float canvasFault(float2 uv,uint tag,constant Params& p){
 if(any(uv<0.)||any(uv>1.)||!(tag>>10&63u)||p.battery50.x<.18)return 4.;
 uint m=mast54(tag);
 float x=stepX34[p.hull][m];
 int j=x>5.?2:x< -5.?0:1;
 float charred=max(p.hearth53[j].z,p.hearth53[j+3].z);
 float loss=smoothstep(.18,.98,p.battery50.x);
 float part=smoothstep(.1,3.8,p.damage51.w);
 float along=abs(x-p.hearth53[j].x),other=abs(x-p.hearth53[j+3].x);
 float exposure=max(p.hearth53[j].z*(1.-smoothstep(2.,8.,along)),
                    p.hearth53[j+3].z*(1.-smoothstep(2.,8.,other)));
 float damage=saturate(.57*exposure+.22*charred+.12*loss+.42*part);
 if(damage<.045)return 4.;
 bool bamboo=eastBattery(p.hull)||(p.hull==17u && m==1u);
 float u=uv.x,foot=bamboo?uv.y:1.-uv.y;
 float seed=fract(x*.719+float(m)*.37+float(p.hull)*.123);
 float peel=abs(u-(.08+.80*seed)+.055*sin(foot*8.+seed*29.));
 float stripe=fract((floor((bamboo?foot:u)*39.)+seed)*.754877);
 float edge=.071*sin(u*28.+seed*31.)+.046*sin(u*71.-seed*13.)+.09*stripe;
 float gap=.016*sin(197.*foot+17.*u)+.012*sin(161.*u);
 // A few charred panels part along their sewn edges. Reinforced battens
 // interrupt propagation where cloth meets bamboo.
 float rib=bamboo?.048*smoothstep(.35,.49,abs(fract(foot*float(panelCount(p.hull,int(m))))-.5)):0.;
 float depth=damage*(.28+.21*seed+edge)-.17;
 float split=foot+.62*peel+gap+rib-depth;
 float trail=length(float2((u-(.84-.61*seed)+.027*sin(foot*12.)) *2.52,foot-.29-.23*seed));
 float tear=trail+.041*stripe+gap+.017*sin(283.*u)+rib+.16-.31*damage;
 return min(split,tear)+.19*(1.-smoothstep(.045,.41,damage));
}
inline float3 burnedCanvas(float3 col,float2 uv,uint tag,constant Params& p){
 float d=canvasFault(uv,tag,p);
 if(d>.36)return col;
 float x=stepX34[p.hull][mast54(tag)];
 int i=x>5.?2:x< -5.?0:1;
 float power=max(p.hearth53[i].y,p.hearth53[i+3].y);
 float st=uv.x*68.+uv.y*18.;
 float fibres=.73+.20*sin(st*5.)+.15*cos(st);
 float hot=power*(.81+.18*sin(p.draft53.z*9.+st))*(1.-smoothstep(.002,.043,d));
 col=mix(float3(.037,.017,.009)*fibres,col,smoothstep(.011,.238,d));
 return col+float3(1.73,.41,.042)*hot*fibres;
}
