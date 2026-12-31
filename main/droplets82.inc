// The same rising core feeds a shoulder, an eroding head, then a
// descending veil. No luminous velocity-aligned quads above the plume.
float phase=t*7.8/up;
if(phase>=1.)return v;
float crown=smoothstep(.008,.21,phase);
float fall=smoothstep(.39,.96,phase);
float2 n=cis(6.2831853*r);
float frac=.12+.90*(float(part%8)+h)/8.;
float plume=t*(up-7.8*t);
float run=bias*radius*(.24+2.25*phase);
float drift=.16+.65*crown+.45*fall;
float2 point=local+axis*(run*(.46+.56*frac)+bias*.19*plume*frac)
    +(axis*n.x+side*n.y)*radius*drift*(.48+.62*z)
    +wind*(.024*t*t*frac);
float2 xz=p.focus+p.scale*point;
float height=mix(sea77(point,p,waves,grid)/p.scale,s.start.y,frac*crown);
P=float3(xz.x,(height+plume*frac)*p.scale-p.eye,xz.y);
float2 uv=float2(k&1,(k-50)>>1)*2.-1.;
float width=radius*(.43+.54*z)*(.28+.72*crown+.41*fall);
P.xy+=p.scale*width*float2(uv.x+uv.y*.16*axis.x,uv.y*(.89+.52*frac));
alpha=(.65+.24*energy)*smoothstep(.0,.07,t)*(1.-smoothstep(.54,1.,phase));
shade=.49+.33*frac+.23*h;
layer=6;
v.st=uv*.19+float2(h+.041*t,r-.23*t);v.uv=uv;
