// Body of the jet. Use a connected column, a sheared cap and a returning
// skirt. Keep the foot on the moving surface but launch the head from
// the original impact elevation. Gravity and entrainment shorten the jet.
float flight=up/7.8;
if(t>=flight)return v;
float phase=t/flight;
float crown=smoothstep(.014,.24,phase);
float fall=smoothstep(.39,.93,phase);
float run=bias*radius*(.24+2.25*phase);
float plume=t*(up-7.8*t);
// No two sides of it stand equally high: a ragged crown, not a pipe.
float irregular=.40+.50*h*h+.13*sin(n.x*3.7+n.y*1.4+float(seed%53u));
float top=plume*(irregular+.15*fan);
float width=radius*(.22+.62*crown+.34*fall);
float core=1.-.57*f+.22*f*f+.14*fall*f;
float lip=exp(-11.*(f-.76)*(f-.76));
width*=core+.19*lip*fall+.41*(1.-f)*(1.-f);
float2 center=axis*(run*(.46+.56*f)+bias*.19*plume*f);
point=local+center+outward*width*(.53+.63*r+.22*fan+.19*sin(21.*r+6.*f-9.*phase))+wind*(.022*t*t*f);
float root=sea77(point,p,waves,grid)/p.scale;
lift=mix(-.15f,max(.05f,top+(s.start.y-root)*crown),f);
alpha=(.53+.15*energy)*smoothstep(0.,.036,t)*(1.-smoothstep(.45,1.,phase))*(1.-.62*f*f);
shade=clamp(.38+.49*f+.14*fan+.16*(r-.5),.37f,1.f);
v.st=n*.23+float2(.074*t,.48*f-.37*t)+hash(uint3(seed,5,1));
v.uv=float2(f,h);
layer=5;
