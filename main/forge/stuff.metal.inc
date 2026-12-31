// 玩家给船换的料：铁铜金钢银、玉、冰、骨、琉璃、熔岩、鬼火。木头和漆照旧走游戏原来那套。
// 记号在 uv.y：-10200 往下，每种料六百，前三百是整件、后三百是一块块拼的板；里头的数是露出多少（0–255）
constexpr constant float forgeMark=-10199.5;
struct ForgeStuff{float3 f0,body;float rough,grime;};
constant ForgeStuff forgeStuffs[]={
 {float3(.20,.205,.22),float3(.030,.032,.036),.46,.80},{float3(.97,.46,.25),float3(.075,.022,.010),.17,.62},{float3(1.,.62,.17),float3(.085,.034,.004),.13,.42},{float3(.50,.53,.57),float3(.016,.018,.021),.15,.45},{float3(.95,.94,.92),float3(.020,.020,.022),.07,.50},
 {float3(.05),float3(.085,.33,.17),.12,.2},{float3(.04),float3(.5,.7,.8),.1,0.},{float3(.04),float3(.66,.58,.42),.55,.5},{float3(.07),float3(.03,.16,.36),.05,0.},{float3(.05),float3(.030,.016,.012),.6,0.},{float3(.05),float3(.035,.050,.045),.6,.4},{float3(.05),float3(.5),.12,.15},{float3(.04),float3(.5),.5,.3}};
// 映出来的世界。金属好不好看全在这儿：要有云、有一道利落的天际线、有暗的地，转一转船，它们就在船身上滑过去。rough 越大越糊
inline float3 forgeSky(float3 r,float rough,float3 sky,float3 sea,float3 solar,float3 L,float beam,float ambient,bool dock){
 const float y=r.y,soft=.020+.42*rough*rough+.16*rough;const float day=dot(sky,float3(.3,.5,.2));const float2 q=r.xz/(abs(y)+.24);
 const float puff=iceSoft(float3(q*1.55+3.1,1.7)),cover=smoothstep(.47-.22*rough,.60+.30*rough,puff)*smoothstep(.02,.22,y);
 const float3 zenith=sky*mix(float3(.20,.30,.50),float3(.42),rough*.6),low=sky*1.28+solar*.10*beam;float3 up=mix(low,zenith,pow(saturate(y),.55f));const float lit=.72+.55*smoothstep(.5,.72,puff)+.25*saturate(dot(r,L));up=mix(up,float3(day)*1.55*lit+solar*.16,cover*(1.-.55*rough));
 const float band=iceAt(float3(q.x*.7,q.y*.7,4.)),glitter=dock?0.:smoothstep(.62,.80,iceAt(float3(q*float2(3.,9.),7.)))*(1.-rough);float3 down=sea*(dock?mix(1.05f,.24f,smoothstep(.02f,.70f,-y)):mix(.62f,.16f,smoothstep(.0f,.5f,-y)))*(.62+.76*band)+solar*glitter*.35*beam;
 float3 c=mix(down,up,smoothstep(-soft,soft,y));const float hills=smoothstep(-soft,soft*.4,y)*(1.-smoothstep(.035+.05*band,.055+.05*band+soft,y));c*=1.-(dock?.72:.55)*hills*(1.-.75*rough);      // 天际线上压一道暗的：远山、海平线
 c*=.52+.42*ambient;return c+solar*beam*(1.6*(1.-rough)*powr(saturate(dot(r,L)),220.f)+.42*powr(saturate(dot(r,L)),mix(26.f,4.f,rough)));}
// set：1 金属、漆、木头　2 玉、冰、骨、琉璃、熔岩、鬼火。两类各编一份，草稿纸才小
template<int set> float3 forgeSkin(float mark,float3 rgb,float3 P,float3 N,float3 V,float3 L,float3 Up,float3x3 own,float3 sky,float3 sea,float3 solar,Lighting E,float beam,float3 grain,constant Params& p,thread float3& glow){
 const float code=-10200.-mark;const int kind=clamp(int(code/600.),0,12);const float in1=code-600.*float(kind);const bool plates=in1>=299.5;const float open=saturate((in1-(plates?300.:0.))/255.);
 {float3 g=cross(dfdx(P),dfdy(P));const float3 v=own*V;if(dot(g,v)<0.)g=-g;if(dot(own*N,g)<-.2*length(g))N=-N;}      // 有的面绕反了，朝着人看的那面才算正面
 if(set==2&&kind==6)return iceSkin(P,own*N,own*V,own*L,own*Up,sky,sea,solar,E,beam,.90*open,false);
 const ForgeStuff s=forgeStuffs[kind];
 sea=p.drydock?float3(.30,.24,.17)*dot(sky,float3(.3,.5,.2)):mix(sea,float3(dot(sea,float3(.3,.5,.2))),kind<5?.62:.2);      // 船台上映的是沙地；下了水，金属别把海水的蓝绿全染上来
const float m=formRow(p,1).z,t=p.t/.82;const float px=max(length(dfdx(P)),length(dfdy(P)))*m;const float fine=1.-smoothstep(.02,.09,px),mid=1.-smoothstep(.10,.40,px);
 // 一块块的板：错缝排，每块各有一点朝向；边上一道缝，缝边一排铆钉
 float seam=0.,rivet=0.,lot=.5;float3 tilt=0.;
 if(plates&&mid>0.){const bool flat=abs(dot(N,own[0]))>.0&&abs((own*N).y)>.75;const float a=((abs((own*N).x)>.75?P.z:P.x)*m)/4.4,b=(flat?P.z*m:(P.y-forgeSheer(P.x,p))*m)/1.12,row=floor(b),x=a+iceHash(float3(row,2.7,5.1))*.6+.37*row,col=floor(x);const float2 f=float2(fract(x),fract(b)),e=min(f,1.-f)*float2(4.4,1.12);
  lot=iceHash(float3(col,row,3.1));tilt=(float3(iceHash(float3(col,row,7.)),iceHash(float3(col,row,11.)),iceHash(float3(col,row,17.)))-.5)*(kind<5?.075:.02)*mid;if(kind<5)tilt+=(own[1]*(f.y-.5)*.30+own[0]*(f.x-.5)*.16)*mid;      // 每块板都微微鼓着，映出来的天才会一块一块地弯
  seam=max(1.-smoothstep(.006,.020+px*.7,e.y),.55*(1.-smoothstep(.004,.012+px*.6,e.x)))*mid*(kind<5?1.:.38);
  if(kind<5){const float2 q=float2(e.x<e.y?f.y*1.12:f.x*4.4,min(e.x,e.y)-.062)/.17;const float d=length(float2(fract(q.x)-.5,q.y))*.17;rivet=(1.-smoothstep(.018,.026+px*.5,d))*fine;const float lip=(1.-smoothstep(.0,.05,abs(d-.02)))*fine;tilt+=own[1]*lip*.18*sign(q.y+.001);}}
 const float cloud=iceSoft(P*.55*m),streak=iceAt(P*float3(1.6,9.,3.)*m);
 float3 bump=(float3(iceAt(P*1.9*m),iceAt(P*1.9*m+5.),iceAt(P*1.9*m+13.))-.5)*(kind==0?.16:kind==3?.050:kind<5?.045:kind==7?.18:.05)*mid;
 if(set==1&&(kind==1||kind==2||kind==4)){                                             // 金银铜是一锤一锤敲出来的：一个个浅坑，坑边挤出一道亮棱
  const float3 q=P*m*(kind==4?2.6:3.6),i=floor(q),f=q-i;float best=9.;float3 to=0.;for(int a=0;a<8;a++){const float3 o=float3(a&1,a>>1&1,a>>2&1)-step(f,.5),c=i+o,h=float3(iceHash(c),iceHash(c+19.),iceHash(c+37.));const float3 d=o+.2+.6*h-f;const float l=dot(d,d);if(l<best)best=l,to=d;}bump+=(own[0]*to.x+own[1]*to.y+own[2]*to.z)*(kind==4?.055:.085)*fine;}
 if(set==1&&(kind==3||kind==0)){const float comb=iceAt(P*float3(1.1,46.,46.)*m)-.5;bump+=own[1]*comb*(kind==3?.10:.07)*fine;}      // 钢是拉过丝的，顺着船长一道道
 float3 n=normalize(N+tilt+bump);if(dot(n,V)<.03)n=normalize(n+(.06-dot(n,V))*V);
 const float NV=saturate(dot(n,V)),face=saturate(dot(n,L)),up=saturate(.5+.5*dot(n,Up)),glint=saturate(dot(n,normalize(V+L)));const float3 r=reflect(-V,n);const float hollow=(.30+.70*open)*(1.-.62*seam);const bool dock=p.drydock!=0;
 const float3 air=mix(sea*.8,sky,.15+.85*up)*(.44+.32*E.ambient);float3 c;
 // 玉和琉璃共用的两样提出来只算一回：各写各的，手机的编译器会溢出一千多字节
 float3 dive=0.,gloss=0.;if(set==2&&(kind==5||kind==8)){const bool jade=kind==5;dive=refract(-(own*V),own*n,1./(jade?1.55f:1.52f));gloss=forgeSky(r,jade?.05f:.02f,sky,sea,solar,L,beam,E.ambient,dock);}
 if(set==1&&kind<5){
  const float edge=smoothstep(.62,1.,open)*(1.-seam),low=smoothstep(1.4,-.3,P.y*m);const float grime=saturate(s.grime*(smoothstep(.50,.78,cloud)*.75+.95*seam*mid+.65*smoothstep(.55,.10,open)+.35*low));const float rough=saturate(s.rough*(.70+.6*streak)+.50*grime);
  const float3 F=s.f0+(1.-s.f0)*pow(1.-NV,5.f)*(1.-rough);const float3 world=forgeSky(r,rough,sky,sea,solar,L,beam,E.ambient,dock);c=F*world*(.86+.28*lot)*(.25+.75*hollow)*(1.+.22*edge);
  const float3 h=normalize(V+L);if(kind==3||kind==0){const float along=dot(own[0],h),across=dot(own[1],h);c+=F*solar*beam*face*.55*exp(-(across*across*9.+along*along*70.))*hollow;}      // 拉丝的高光是横着拉长的一条
  c+=F*solar*beam*step(.001,face)*(2.6*(1.-rough)*powr(glint,mix(420.f,30.f,rough))+.22*powr(glint,mix(44.f,9.f,rough)))*hollow;c+=s.body*(air*.8+solar*face*beam*.85)*hollow;
  const float3 dirt=kind==0?float3(.17,.062,.026):kind==1?float3(.050,.190,.150):kind==2?float3(.105,.040,.008):kind==4?float3(.030,.028,.030):float3(.050,.040,.034);c=mix(c,dirt*(air*1.15+solar*face*beam)*hollow,saturate(grime*(kind==0?.72:kind==1?.70:.62)));c*=1.+.6*rivet;
  if(kind==2){const float v=dot(c,float3(.45,.45,.10));c=v*mix(mix(float3(1.75,.50,.030),float3(1.62,.80,.12),smoothstep(.015,.20,v)),float3(1.30,.98,.52),smoothstep(.35,1.35,v));}      // 金子自己映自己：暗处沉成红棕，亮处才发白
 }else if(set==2&&kind==5){                                                        // 玉：往里看有三层，云絮沉在底下，光从薄的地方透出来，面上一层油润的光
  const float3 q0=P*float3(.42,.95,.7)*m;const float w=iceSoft(q0+2.),w1=iceSoft((P+dive*.30/m)*float3(.62,1.2,.9)*m+7.),w2=iceSoft((P+dive*.85/m)*float3(.45,.8,.6)*m+15.);const float vein=exp(-abs(iceSoft(q0*1.7+1.6*w+11.)-.5)*46.)*mid;
  const float3 deep=float3(.012,.125,.062),mild=float3(.060,.330,.165),snow=float3(.42,.66,.48);const float3 body=mix(mix(deep,mild,smoothstep(.30,.72,.5*w1+.5*w2)),snow,  .38*smoothstep(.60,.84,w1)+.28*vein)*(.90+.20*lot);
  const float wrap=saturate((dot(n,L)+.60)/1.60),thin=pow(1.-NV,2.2f)*.55+smoothstep(.5,1.,open)*.35,through=powr(saturate(dot(-V,L)*.5+.5),3.f);const float F0=.085+.85*pow(1.-NV,4.f);
  c=body*(air*.80+solar*beam*(.62*wrap*wrap+.55*through*(.4+thin)))*hollow+mild*(air*.35+solar*beam*.40*wrap)*thin;c+=F0*gloss*(.4+.6*hollow)*1.7+solar*beam*step(.001,face)*(2.6*powr(glint,340.f)+.30*powr(glint,34.f));
 }else if(set==1){                                                       // 漆：颜色照调的来，面上一层亮；木头：有纹，磨得半亮
  const bool wood=kind==12;const float grain_=iceSoft(P*float3(.55,3.4,3.4)*m+1.7*iceAt(P*.8*m)),ring=abs(fract(grain_*5.)-.5)*2.;const float3 dye=rgb*rgb*(wood?mix(.62f,1.18f,ring)*(.85+.3*streak):.94+.10*cloud);const float wrap=saturate((dot(n,L)+.25)/1.25);
  const float3 fair=mix(air,float3(dot(air,float3(.3,.5,.2))),.65);c=dye*(fair*1.10+solar*beam*(.92*wrap*wrap+.06))*(.30+.70*hollow);      // 天光偏蓝，全照上去黄漆会发绿，收掉大半
  const float F0=(wood?.035:.050)+(wood?.35:.80)*pow(1.-NV,5.f);c+=F0*forgeSky(r,wood?.42:.10,sky,sea,solar,L,beam,E.ambient,dock)*(wood?.8:1.3)*(.4+.6*open)+solar*beam*step(.001,face)*(wood?.10*powr(glint,26.f):.95*powr(glint,240.f)+.14*powr(glint,30.f));
 }else if(kind==7){                                                        // 骨：哑的，细裂纹
  const float crack=(1.-smoothstep(.0,.045,abs(iceSoft(P*float3(.30,1.5,.8)*m)-.5)))*mid*smoothstep(.42,.62,cloud);c=s.body*(.80+.34*streak)*(1.-.55*crack)*(air+solar*beam*(.72*face+.10))*hollow;c+=solar*beam*.05*powr(glint,18.f);
 }else if(kind==8){                                                        // 琉璃：看得进去。折进去的天被颜色滤过，里头有流纹和气泡，边上厚处颜色最浓，面上一层硬光
  const float3 out=refract(-V,n,1./1.52);const float high=saturate(P.y*m/7.+.30*(cloud-.5));const float3 qa=(P+dive*.35/m)*float3(.22,1.15,.45)*m,qb=(P+dive*1.1/m)*float3(.30,.85,.5)*m;const float swirl=smoothstep(.28,.72,iceSoft(qa+1.4*iceSoft(qa*.6+3.))),deepSwirl=iceSoft(qb+9.);
  const float3 tint=mix(mix(float3(.006,.060,.46),float3(.012,.50,.62),swirl),mix(float3(.16,.03,.52),float3(.74,.10,.30),smoothstep(.35,.65,deepSwirl)),smoothstep(.34,1.05,high+.35*(swirl-.5)));const float3 bq=(P+dive*.22/m)*1.7*m,bi=floor(bq);const float3 bc=bq-bi-.25-.5*float3(iceHash(bi),iceHash(bi+3.),iceHash(bi+8.));const float bd=length(bc),bs=.05+.05*iceHash(bi+21.);const float bubble=step(.66,iceHash(bi+31.))*fine*(1.-smoothstep(bs*.55,bs,bd))*(.35+.65*smoothstep(bs*.45,bs*.85,bd));const float path=.55+.9*pow(1.-NV,1.5f)+.4*deepSwirl;const float3 filterd=pow(max(tint,.004f),float3(path*.85));
  const float3 beyond=forgeSky(normalize(out+float3(0,-.10,0)),.12,sky,sea,solar,L,beam,E.ambient,dock);const float through=powr(saturate(dot(-V,L)*.5+.5),4.f);c=filterd*(beyond*1.05+solar*beam*(.10+.62*face*smoothstep(.45,.75,deepSwirl)+1.6*through))*(.40+.60*hollow)+tint*air*.035;c+=bubble*(solar*beam*.35+air*.3);
  c+=(.045+.955*pow(1.-NV,5.f))*gloss*1.9+solar*beam*step(.001,face)*(3.6*powr(glint,900.f)+.16*powr(glint,40.f));
 }else{                                                                    // 熔岩、鬼火：黑壳子，缝里自己亮
  const bool fire=kind==9;const float3 q=P*m*(fire?.62:.80)+float3(0,-.05*t*(fire?1.:2.2),0)*(fire?.3:1.);const float a=abs(iceSoft(q)-.5),b_=abs(iceSoft(q*2.3+7.)-.5);const float wide=fire?.030:.024,crack=(1.-smoothstep(.0,wide,a))+.55*(1.-smoothstep(.0,wide*.6,b_))*mid,halo=exp(-a*(fire?30.:28.));const float beat=.72+.28*sin(1.7*t+3.*cloud)+.10*sin(5.3*t+P.x);
  const float e=.05/m,h0=smoothstep(.0,.16,a),hx=smoothstep(.0,.16,abs(iceSoft(q+float3(e*m*.62,0,0))-.5)),hy=smoothstep(.0,.16,abs(iceSoft(q+float3(0,e*m*.62,0))-.5));const float3 nn=normalize(n-(own[0]*(hx-h0)+own[1]*(hy-h0))*(fire?2.6:1.8)*mid);const float ff=saturate(dot(nn,L)),gg=saturate(dot(nn,normalize(V+L)));      // 壳子一块块鼓起来，缝是凹的
  c=s.body*(1.+1.3*streak)*(air*1.1+solar*ff*beam*1.7)*hollow*(1.-.5*crack)+solar*beam*(.10*powr(gg,18.f)+.12*powr(gg,90.f))*(fire?1.:.5)+.05*pow(1.-NV,4.f)*sky;c+=(fire?mix(float3(2.6,.42,.03),float3(3.6,1.9,.42),smoothstep(.55,1.,crack))*crack+float3(1.05,.13,.010)*halo:float3(.16,1.55,1.05)*crack+float3(.020,.36,.29)*halo)*beat*(fire?1.:.85);if(plates)c+=(fire?float3(1.4,.25,.02):float3(.05,.7,.5))*seam*beat;
  glow=(fire?float3(1.,.34,.05):float3(.22,1.,.74))*saturate(crack+.35*seam*float(plates))*beat+(fire?float3(.42,.07,.01):float3(.02,.26,.21))*halo*beat;
 }
 const float wet=(1.-smoothstep(.0,.7,P.y*m-.25*grain.x))*step(.5,1.-float(p.drydock));if(kind<5)c*=1.-.28*wet;
 return sqrt(max(c,0.f));
}
