// 画布页：一帧怎么画，从远到近。由 table.m 包含一次
static LiveLook liveLook(void){LiveLook l={0};if(live){const uint8_t *c=CREST_DYE[live->c];l.b0=(simd_float4){live->x,live->y,1/live->s,live->f};l.b1=(simd_float4){cos(live->r),sin(live->r),liveGrow,1};l.b2=(simd_float4){c[0]/255.f,c[1]/255.f,c[2]/255.f,1};}return l;}
static double rowZ(void){return phone?22:26;}
static double lit(NSString *id){return glow[id].doubleValue;}
static int held(NSString *id){return [press isEqual:id];}
static int early(NSString *id){                            // 从前那幅还没显全，照样能动的：返回、换段、挑笔、蘸颜色。别的晃一下，不办
    static NSSet *a;if(!a)a=[NSSet setWithObjects:@"home",@"left",@"right",@"rag",@"b0",@"b1",@"b2",nil];return [a containsObject:id]||[id hasPrefix:@"p"];
}
static void hit(NSString *id,double x,double y,double w,double h,dispatch_block_t fn){CrestHit *q=[CrestHit new];q->id=id;q->x=x;q->y=y;q->w=w;q->h=h;q->fn=!coming||early(id)?fn:^{shrug(id,0);};[hits addObject:q];}
static double shake(NSString *id){return [nag.id isEqual:id]?sin(nag.t*20)*6*nag.t:0;}
enum{PLAIN=0xf6e8c8,WARM=0xffd98f};
static unsigned hue(int on){return on?WARM:PLAIN;}
// ---------- 场景、帆、旗 ----------
static int rolling(void);
static double lift__;                                       // 这一面压暗几成：正挑另一面的时候
static void sailMat(int isFlag,double asp,const float *base,int lay,double near__,double t,const double *n){
    Mat m={0};m.a[0]=simd_make_float4(base[0],base[1],base[2],asp);m.a[1]=simd_make_float4(tint[2][0],tint[2][1],tint[2][2],rolling()&&!isFlag?0:dress.hem);m.a[2]=(simd_float4){lay,isFlag,fmod(t,1000),cut(1.3-sail.wind)};m.a[3]=(simd_float4){near__,sewn&&!isFlag&&fin.on,trans.use,lift__};if(n)m.a[4]=(simd_float4){n[0],n[1],n[2],n[3]};
    const unsigned e=CREST_NEAR[dress.base]|CREST_NEAR[dress.flag];for(int d=0,i=0;d<CREST_DYES&&i<4;d++)if(e>>d&1){const uint8_t *c=CREST_DYE[d];const uint32_t v=c[0]|c[1]<<8|c[2]<<16|(d==7?2u:1u)<<24;memcpy((float*)&m.a[5]+i++,&v,4);}   // 要镶细边的颜料，最多四种（两卷布合起来）
    with(SAIL,m);
}
static Cam sewingCam(double by,int last);
static void scene(double t,double dt){
    const double by=L.yy+L.sh*.42,f=fin.on?fin.ui:0,fz=1.14,ftx=fmax(UW*.56,UW-(L.X0+1536*L.q-L.mx)*fz+1),z=mix(1,fz,f),tx=mix(L.mx,ftx,f),low=fin.low*L.low;
    sail.oy=L.yy+low;flag.oy=L.fy0+fmin(1,fin.low*1.5)*L.low*1.25;clStep(&sail,dt);clStep(&flag,dt);clMesh(&sail);clMesh(&flag);
    Cam c={{L.mx,by,z,0},{tx,by,UW,UH},{L.mx,by,2000,0}};far_=c;
    if(fin.on&&fin.k>0&&rolling())far_=c=sewingCam(by,fin.i);else if(fin.on&&fin.k>0){const double e=fin.k,qx=fin.foc[0]+(fin.foc[0]-L.mx)*fin.foc[2]/2000,qy=fin.foc[1]+(fin.foc[1]-by)*fin.foc[2]/2000;const Pt p=toScreen(fin.foc);c.cam=(simd_float4){qx,qy,z*exp(log(fin.fz/z)*e),0};c.to.x=mix(p.x,UW*.5,e);c.to.y=mix(p.y,UH*(phone?.52:.50),e);far_=c;}
    look(c);Mat m={0};m.a[0].w=1;m.a[1].x=1;m.a[1].y=fmod(t,3600);with(SPRITE,m);bind(0,Tscene);const double q=L.q;quad(L.X0,L.Y0,1536*q,1024*q,0,0,0,1,1);if(fin.k>0)quad(L.X0+1536*q-1,L.Y0,1536*q,1024*q,0,1,0,0,1);   // 推近时会看到右边外头去：接一张反的
    const double mx=L.mx,oy=sail.oy,top=L.Y0+88*q,yw=L.sw2*1.13,yh=yw*.066,rail=L.Y0+728*q,w=phone?4.2:5.2,go=oy/w,slack=fin.low>0||sail.sheet<.5?16:3;
    ropeLine(mx-4,oy-yh*.5,mx-3,top,0,w,go);ropeLine(mx+5,oy-yh*.5,mx+4,top,0,w,-go);ropeLine(mx-yw*.47,oy-yh*.35,mx-5,top+6,4,w*.8,0);ropeLine(mx+yw*.47,oy-yh*.35,mx+6,top+6,4,w*.8,0);
    for(int k=0;k<2;k++){float p[3];clAt(&sail,k,1,p);const double x=p[0]+(p[0]-mx)*p[2]/2000,y=p[1]+(p[1]-by)*p[2]/2000;ropeLine(x,y,mx+(k?1:-1)*L.sw2*.60,fmax(rail,p[1]+30),slack,w*.9,0);}
    put(P_YARD,(Put){mx-yw/2,oy-yh*.86,yw,yh});
    const LiveLook l=liveLook();[E setFragmentBytes:&l length:sizeof l atIndex:1];
    lift__=.30*choosing*flagT;sailMat(0,L.sw2/L.sh,tint[0],dress.lay,cut((c.cam.z-1.5)/3),t,fin.needle&&fin.ridge?fin.under:NULL);bind(0,Tpaint);bind(1,Tprev);bind(2,Tsew);bind(5,Tplate);bind(6,Tdab);clothMesh(&sail,sailIdx);
    for(int i=0;i<9;i++){const double x=mx+(i/8.-.5)*L.sw2*.95,gx=x+(x-mx)*2/2000;const P3 p[3]={{gx-1.5,oy+7},{gx-3,oy-yh*.32},{gx+1,oy-yh*(.62+.16*(1-fabs(i/4.-1)))}};ropeOf(p,3,w*.95,0);}
    ropeLine(mx+8,L.Y0+66*q,mx+8,fmax(L.fy0+L.fh+20,flag.oy+L.fh+30),0,w*.62,flag.oy/3);lift__=.30*choosing*(1-flagT);sailMat(1,L.fw/L.fh,tint[1],0,0,t,NULL);bind(0,Tpaint);bind(1,Tprev);clothMesh(&flag,flagIdx);lift__=0;
}
// ---------- 画架 ----------
// 印布：沿中线铺开、翻过去、收起来。返回一条截面，x 是离中线的远近
static void crease(int roll,double t,double W,P3 *p,int n){
    if(roll){const double l=t*W,r0=sqrt((W-l)*2.2)*.95+1.5;for(int i=0;i<=n;i++){const double s=i/(double)n*W;if(s<=l)p[i]=(P3){s,0};else{const double a=(s-l)/r0,r=r0*(1-.02*a/TURN);p[i]=(P3){l+sin(a)*r,r0-cos(a)*r};}}return;}
    const double T=M_PI*(1-t);double x=0,z=0;p[0]=(P3){0,0};for(int i=1;i<=n;i++){const double q=(i-.5)/n,a=tdClamp(T+sin(T)*(q-.35)*1.15*(t<.5?1:-.3+1.3*(1-t)*2),0,M_PI);x+=cos(a)*W/n;z+=sin(a)*W/n;p[i]=(P3){x,fmax(z,0)};}
}
typedef struct{float z;Vert v[6];}Patch;static int lower(const void *a,const void *b){const float d=((Patch*)a)->z-((Patch*)b)->z;return d<0?-1:d>0;}
static int patches(const P3 *p,int n,double cx_,double cy_,double H,int ax,double sg,Vert *to){   // 截面拉成一片布，先画低的
    static Patch b[30*6];enum{M=6};int k=0;for(int i=0;i<n;i++)for(int j=0;j<M;j++){Vert q[4];for(int c=0;c<4;c++){const int u=i+(c&1),e=j+(c>>1);const P3 a=p[MAX(0,u-1)],d=p[MIN(n,u+1)];const double dx=d.x-a.x,dz=d.y-a.y,l=hypot(dx,dz)?:1,nx=-dz/l*sg,nz=dx/l,X=p[u].x*sg,Z=p[u].y+1,U=u/(double)n,V=e/(double)M,t=(V-.5)*H;
            q[c]=ax?(Vert){{cx_+t,cy_+X,Z},{0,nx,nz},{V,U}}:(Vert){{cx_+X,cy_+t,Z},{nx,0,nz},{U,V}};}
        b[k++]=(Patch){(q[0].p[2]+q[1].p[2])/2,{q[0],q[1],q[2],q[1],q[3],q[2]}};}
    qsort(b,k,sizeof *b,lower);for(int i=0;i<k;i++)memcpy(to+i*6,b[i].v,sizeof b[i].v);return k*6;
}
static void frame_(void){
    const double sh=-(fin.on?fin.ui:0)*(L.R+60);if(sh<=-L.R-40||fin.k>=.6)return;flatLook(sh,(fin.on?fin.ui:0)*30);
    with(SHADOW,(Mat){{{0,0,0,.34}}});quad(L.fx+L.F*.02,L.fy+L.F*.04,L.F*1.02,L.F,0,0,0,1,1);float dv[3];for(int i=0;i<3;i++)dv[i]=tint[0][i]/(CREST_BOLT[0][i]/255.f);const simd_float4 D={dv[0],dv[1],dv[2],1};
    Mat m={0};m.a[0].w=1;m.a[1].x=2;m.a[2]=D;with(SPRITE,m);bind(0,Tframe);quad(L.fx,L.fy,L.F,L.F,0,0,0,1,1);
    P3 P[31];m=(Mat){0};m.a[0]=(simd_float4){trans.mix,trans.use,trans.x,trans.y};
    if(sheetFx.on){crease(0,sheetFx.t,L.cs/2,P,30);const double sg=-sheetFx.side;double lo=1e9,hi=-1e9,up=0;for(int i=0;i<=30;i++){lo=fmin(lo,P[i].x*sg);hi=fmax(hi,P[i].x*sg);up=fmax(up,P[i].y);}m.a[1]=(simd_float4){.42*cut(up/30),.5+lo/L.cs,.5+hi/L.cs,.02+.10*cut(up/200)};m.a[2]=(simd_float4){1,sheetFx.side,sheetFx.a,cut(sheetFx.t*30)};}
    const LiveLook l=liveLook();[E setFragmentBytes:&l length:sizeof l atIndex:1];with(FRAME,m);bind(0,Tpaint);bind(1,Tprev);bind(2,Twet);bind(3,Tmask);bind(5,Tplate);bind(6,Tdab);quad(L.cx,L.cy,L.cs,L.cs,0,0,0,1,1);
    if(sheetFx.on){Vert *v=lend(1080);if(v){const int n=patches(P,30,L.cx+L.cs/2,L.cy+L.cs/2,L.cs,sheetFx.a,-sheetFx.side,v);m=(Mat){0};m.a[0].w=1;m.a[1]=sheetFx.a?(simd_float4){0,.5,1,sheetFx.side*.5}:(simd_float4){.5,0,sheetFx.side*.5,1};m.a[2]=D;with(SHEET,m);bind(0,trans.use&&!trans.ready?Tprev:Tpaint);bind(1,Tframe);spend(n);}}
    if(peel.on){const CrestItem *d=peel.d;const double W=PM*2*d->s*L.cs/1024,X=L.cx+d->x*L.cs/1024,Y=L.cy+d->y*L.cs/1024,c=cos(d->r),s=sin(d->r),t=peel.t;crease(1,1-t*.96,W,P,26);Vert *v=lend(1080);if(v){const int n=patches(P,26,X,Y-W/2-t*t*W*.55,W,1,1,v);for(int i=0;i<n;i++){const double a=v[i].p[0]-X,b=v[i].p[1]-Y;v[i].p[0]=X+a*c-b*s;v[i].p[1]=Y+a*s+b*c;v[i].p[2]+=t*30;if(d->f)v[i].t[0]=1-v[i].t[0];}
            m=(Mat){0};m.a[0]=(simd_float4){1,0,0,cut((1-t)*3.2)};with(SHEET,m);bind(1,peel.tex);spend(n);}}
}
// ---------- 布上的东西：粉线、骨刮、漏版 ----------
static void chalkLine(const Pt *p,int n,double a){
    if(n<2)return;P3 q[80];uint32_t r=3;for(int i=0;i<n;i++){const Pt u=onPage(p[i].x+(crest_rnd(&r)-.5)*2.4,p[i].y+(crest_rnd(&r)-.5)*2.4);q[i]=(P3){u.x,u.y};}const double k=phone?1:1.4;
    strand(LINE,q,n,6.5*k,(simd_float4){.925,.94,.933,.16*a},.8,0);strand(LINE,q,n,3.4*k,(simd_float4){.925,.94,.933,.50*a},.5,0);for(int i=0;i+1<n;i++)if(i%5!=3)strand(LINE,q+i,2,1.8*k,(simd_float4){.925,.94,.933,.9*a},.3,0);
}
static void onCloth(void){
    const double sh=-(fin.on?fin.ui:0)*(L.R+60);if(sh<-L.R)return;flatLook(sh,0);
    for(CrestChalk *l in chalks){Pt p[80];if(l->snap){const double v=sin(l->t*34)*(1-l->t)*16;for(int h=0;h<2;h++){P3 q[25];for(int i=0;i<25;i++){const double u=i/24.*1024,o=512+sin(i/24.*M_PI)*v;p[i]=h?(Pt){u,o}:(Pt){o,u};const Pt e=onPage(p[i].x,p[i].y);q[i]=(P3){e.x,e.y};}chalkLine(p,25,l->a*(.35+.65*l->t));if(l->t<1)strand(LINE,q,25,2.2,(simd_float4){.204,.227,.275,.9},.4,0);}continue;}
        CrestDot o[80];const int n=chalkPts(&l->g,l->t,o);for(int i=0;i<n;i++)p[i]=(Pt){o[i].x,o[i].y};chalkLine(p,n,l->a);if(l->t>=1||!n)continue;const Pt e=onPage(p[n-1].x,p[n-1].y);
        if(l->g.kind==3){const Pt c=onPage(l->g.x,l->g.y);strand(LINE,(P3[]){{c.x,c.y},{e.x,e.y}},2,1.8,(simd_float4){.235,.173,.118,.85},.4,0);under(c.x+2,c.y+3,16,12,.6);blob(c.x,c.y,11,11,1,(simd_float3){.725,.545,.247},.8);}
        under(e.x+3,e.y+5,22,14,.5);const double s=sin(-.6),k=cos(-.6);strand(LINE,(P3[]){{e.x,e.y},{e.x-23*s,e.y+23*k}},2,9,(simd_float4){.914,.925,.91,1},.12,0);strand(LINE,(P3[]){{e.x+3*k,e.y+3*s},{e.x+3*k-23*s,e.y+3*s+23*k}},2,3,(simd_float4){.353,.376,.392,.3},.4,0);}
    if(bone.on){const Pt e=onPage(bone.x,bone.y);const double h=phone?70:104,w=wideOf(P_BONE,h),r=bone.r+.42,a=w*.46,b=-h*.43;under(e.x+10,e.y+12,w*.7,h*.5,.45*bone.a);const double X=e.x+a*cos(r)-b*sin(r),Y=e.y+a*sin(r)+b*cos(r);put(P_BONE,(Put){X-w/2,Y-h/2,w,h,r,bone.a});}
    if(!live)return;const double q=L.cs/1024,z=paperZ,W=PM/.98*2*live->s*q*(1+z*.16);
    if(z>.02)under(L.cx+live->x*q+z*10,L.cy+live->y*q+z*26,W*1.25,W*1.25,.30*(1-z*.5));NSString *key=[NSString stringWithFormat:@"漏版%d",live->plate];id<MTLTexture> t=prints[key];if(!t){if(inked){inked=0;return;}for(int i=0;i<CREST_PLATES;i++)[prints removeObjectForKey:[NSString stringWithFormat:@"漏版%d",i]];prints[key]=t=oilPaper(live->plate,768,.50,0,-1);}   // 印样和漏版错开一帧画
    Mat m={0};m.a[0].w=1-z*.75;with(SPRITE,m);bind(0,t);quad(L.cx+live->x*q-W/2,L.cy+live->y*q-W/2-z*60,W,W,live->r-z*.10,live->f,0,!live->f,1);
    if(drag.on==1){for(int h=0;h<2;h++)if(h?drag.gy:drag.gx)for(int i=0;i<32;i++){const double a=i*32,b=a+18;const Pt u=onPage(h?a:512,h?512:a),v=onPage(h?b:512,h?512:b);strand(LINE,(P3[]){{u.x,u.y},{v.x,v.y}},2,2,(simd_float4){.94,.957,.94,.7},.4,0);}}
    if(z<.1){Pt p[4];pinsOf(p);for(int i=0;i<4;i++){const Pt u=onPage(p[i].x,p[i].y);under(u.x+2,u.y+4,34,28,.55);blob(u.x,u.y,26,26,1,(simd_float3){.32,.17,.06},.9);blob(u.x,u.y,23,23,1,(simd_float3){.85,.65,.28},.55);blob(u.x-3.5,u.y-4.5,12,12,.95,(simd_float3){1,.94,.74},0);}}
}
// ---------- 案上 ----------
static const float *dyeF(int c){static float f[8][3];for(int i=0;i<3;i++)f[c][i]=CREST_DYE[c][i]/255.f;return f[c];}
static const float *boltF(int c){static float f[6][3];for(int i=0;i<3;i++)f[c][i]=CREST_BOLT[c][i]/255.f;return f[c];}
static void rowPaint(double ox,double y0,int act){
    const double B=L.B,base=y0+B,lab=base-(phone?13:20),narrow=L.narrow;double x=L.cl+ox;static const int BR[3]={P_B0,P_B1,P_B2};
    if(!live)for(int i=0;i<3;i++){                          // 笔：立在案边，露出笔头；挑中的那支拔高一截，笔头是正蘸着的颜色
        const int sel=tool==i,used=sel&&ptr.show;NSString *id=@[@"b0",@"b1",@"b2"][i];const double hh=(phone?232:330)*narrow,w=wideOf(BR[i],hh),wide=i?L.b0*.96:L.b0,X=x+wide/2+shake(id),Y=y0+(phone?16:22)-((sel?22:0)+lit(id)*5-held(id)*4);
        if(!used){under(X,base-6,w*1.5,34,.5);put(BR[i],(Put){X-w/2+3,Y+5,w,hh,0,.35,0,cut((base+2-Y-5)/hh),NULL,-1,1});put(BR[i],(Put){X-w/2,Y,w,hh,0,1,0,cut((base+2-Y)/hh),dyeF(sel?colour:tip[i]),BR[i]+1});}
        if(act)hit(id,x,y0-8,wide,B+8,^{tool=i;crest_sound(CS_LAY,.2,1.4);});x+=wide;}
    if(!live){const double w=(phone?92:136)*narrow,h=(phone?62:92)*narrow,g=lit(@"rag"),X=x+w/2+shake(@"rag"),Y=y0+B*.40-g*4+held(@"rag")*3-(tool==3?7:0);under(X,Y+h*.44,w*1.05,h*.5,.5);centre(P_RAG,X,Y,h,0,1,NULL,-1);say(@"湿布",X,lab,KAI,rowZ(),hue(tool==3||g>.5),1);if(act)hit(@"rag",x,y0,w,B,^{tool=3;crest_sound(CS_CLOTH2,.2,1.5);});x+=w;}
    else for(int i=0;i<3;i++){NSString *id=@[@"flip",@"toss",@"peel"][i],*name=@[@"翻面",@"拿走",@"揭开"][i];const double tw=(phone?110:160)*narrow,h=phone?64:78,Y=y0+B/2-h/2;tag(name,x+2,Y+held(id)*2,tw-8,h,(phone?33:42)*fmax(narrow,.86),lit(id)>.5||i==2,1);
        if(act)hit(id,x,y0,tw,B,i==0?^{live=live.twin;live->f=!live->f;live->r=-live->r;crest_sound(CS_FOLD,.3,1.4);}:i==1?^{toss();}:^{commit(0);});x+=tw;}
    const double room_=L.cr+ox-x-6,pw=fmin(room_/8,phone?98:150),px=x+6+(room_-pw*8)/2;
    for(int i=0;i<8;i++){static NSString *const ID[8]={@"p0",@"p1",@"p2",@"p3",@"p4",@"p5",@"p6",@"p7"};NSString *id=ID[i];const int cur=(live?live->c:colour)==i;const double g=lit(id),X=px+pw*(i+.5),h=pw*(cur?.96:.86)*(phone?.98:.92),Y=y0+B*.50-(cur?7:0)-g*3+held(id)*3+(dip.c==i?sin(dip.t*M_PI)*4:0);
        under(X,Y+h*.42,pw*1.1,h*.42,.6);if(cur)glowAt(X,Y,h*.82,.62);centre(P_POT,X,Y,h,0,1,dyeF(i),P_POT_M);
        if(dip.c==i&&dip.t<1)for(int k=0;k<2;k++){const double t=cut((dip.t-k*.28)/(1-k*.28));if(t<=0||t>=1)continue;P3 p[25];for(int j=0;j<=24;j++){const double a=j/24.*TURN;p[j]=(P3){X+cos(a)*h*.32*t,Y-h*.275+sin(a)*h*.105*t};}strand(LINE,p,25,1.6,(simd_float4){1,.98,.92,(1-t)*.52},.5,0);}
        if(act)hit(id,px+pw*i,y0,pw,B,^{colour=i;if(tool<3)tip[tool]=i;else if(!live)tool=0;if(live){live=live.twin;live->c=i;}dip.c=i;dip.t=0;once(620,even,^(double u){dip.t=u;});crest_sound(CS_CLOTH2,.12,2.2);});}
}
static void rowPlates(double ox,double y0,int act){       // 最后一张摆在这儿：滑到画具那段时，它正好在左边露出半张
    const double B=L.B,x0=L.il+10+ox,last=fmax(L.il*.52,phone?14:12)+L.span,pw=(last-L.il-10)/(CREST_PLATES-.5),z=fmin(pw*.95,B*(phone?.82:.76));
    for(int i=0;i<CREST_PLATES;i++){NSString *id=[NSString stringWithFormat:@"c%d",i];const double g=lit(id),X=x0+pw*(i+.5),Y=y0+B*(phone?.47:.43)-g*7+held(id)*3;under(X+3,Y+z*.40,z*1.1,z*.40,.6);picTex(Trow[i],X-z/1.96,Y-z/1.96,z/.98,z/.98,sin(i*7.3)*.05*(1-g),1);if(act)hit(id,x0+pw*i,y0,pw,B,^{pick(i);});}
}
static void mini(double x,double y,double w,double h,int fl,int lay,int sel,double g,double t){   // 一小面帆或旗，就是大的那面缩小的样子
    if(sel||g>.05)blob(x+w/2,y+h*.48,w*1.75,h*1.75,sel?.62:g*.45,(simd_float3){1,.86,.58},.42);under(x+w/2+3,y+h+3,w*1.1,h*.4,.55);enum{NX=12,NY=8};Vert *v=lend(NX*NY*6);if(!v)return;int k=0;
    for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){Vert q[4];for(int c=0;c<4;c++){const double u=(i+(c&1))/(double)NX,e=(j+(c>>1))/(double)NY;double X,Y,n;if(fl){X=u*w;Y=e*h+sin(u*TURN)*-h*.06;n=cos(u*TURN+.6)*.5;}else{const double in_=.04*(1-e);X=w*(in_+u*(1-in_*2));Y=e*h-sin(u*M_PI)*h*.14*e*e;n=(u-.5)*-.9;}const double l=sqrt(n*n+1.1);q[c]=(Vert){{x+X,y+Y,0},{-n/l,-.3/l,1/l},{u,e}};}const Vert s[6]={q[0],q[1],q[2],q[1],q[3],q[2]};memcpy(v+k,s,sizeof s);k+=6;}
    sailMat(fl,w/h,tint[fl],lay,0,0,NULL);bind(0,Tpaint);bind(1,Tprev);bind(2,Tsew);bind(5,Tplate);spend(k);
}
static void rowCloth(double ox,double y0,int act){        // 染的是帆还是旗，点右边那面就是选它
    const double B=L.B,gap=phone?12:26,F=L.xr-10-L.cl,ls=phone?1.16:1.25,u=(F-gap*2)/(10+ls*2),lab=y0+B-(phone?13:20),h=fmin(u*.60,B*.46),yy=y0+B*.36;double x=L.cl+ox;static NSString *const BN[6]={@"生麻",@"漂白",@"茜红",@"靛蓝",@"暗绿",@"墨色"};
    for(int i=0;i<6;i++){NSString *id=[NSString stringWithFormat:@"d%d",i];const int cur=(dyeing?dress.flag:dress.base)==i;const double g=lit(id),X=x+u/2;under(X,yy+u*.28,u*1.05,u*.40,.55);if(cur)glowAt(X,yy-6,u*.62,.5);centre(P_BOLT,X,yy-(cur?6:0)-g*4+held(id)*3,fmin(u*.68,B*.56),0,1,boltF(i),-1);say(BN[i],X,lab,KAI,rowZ(),hue(cur||g>.5),1);
        if(act)hit(id,x,y0,u,B,^{int *to=dyeing?&dress.flag:&dress.base;if(*to==i)return;mark();*to=i;recolour(dyeing,CREST_BOLT[i]);keep();crest_sound(CS_CLOTH,.35,1.2);});x+=u;}x+=gap;
    for(int i=0;i<4;i++){const int n=TAPES[i],cur=dress.hem&&dress.edge==n;NSString *id=[NSString stringWithFormat:@"e%d",i],*s=cur?(dress.hem>1?@"两道":@"一道"):i==1&&!dress.hem?@"镶边":nil;const double g=lit(id),X=x+u/2;float f[3];for(int k=0;k<3;k++)f[k]=dyeF(n)[k]*.85+.11;
        under(X,yy+u*.22,u*1.05,u*.36,.55);if(cur)glowAt(X,yy-6,u*.60,.5);centre(P_TAPE,X,yy-(cur?6:0)-g*4+held(id)*3,fmin(u*.60,B*.50),0,1,f,-1);if(s)say(s,X,lab,KAI,rowZ(),hue(cur||g>.5),1);
        if(act)hit(id,x,y0,u,B,^{mark();if(dress.edge==n)dress.hem=(dress.hem+1)%3;else{dress.edge=n;if(!dress.hem)dress.hem=1;}if(dress.hem)recolour(2,CREST_DYE[n]);keep();crest_sound(CS_CLOTH2,.3,1.5);});x+=u;}x+=gap;
    for(int i=0;i<2;i++){NSString *id=i?@"l1":@"l0";const double w=u*ls,q=fmin(w*.78,h*1.5);mini(x+(w-q)/2,yy-h/2,q,h,0,i,dress.lay==i,lit(id),now);say(i?@"满帆小花":@"一枚大的",x+w/2,lab,KAI,rowZ()*.95,hue(dress.lay==i||lit(id)>.5),1);if(act)hit(id,x,y0,w,B,^{if(dress.lay==i)return;mark();dress.lay=i;keep();crest_sound(CS_CLOTH2,.3,1.2);});x+=w;}
}
static void keyed_(int act,double x,double y){const char *k=hand_word(act);if(*k)say(@(k),x,y,KAI,phone?20:22,0xf0cf94,.9);}      // 键盘、手柄上是哪个键；触屏不写
// 案子前沿刻的字，填过金：上沿一道暗，下沿受光。旁边那一段叫什么、往哪边
static void carved(NSString *s,double x,double y,int right,double al,NSString *id,double hx,double hw,int to,int act){
    if(al<.02)return;const double z=phone?25:32,a=z*.34;NSString *k=[NSString stringWithFormat:@"刻%@%d",s,right];__strong typeof(Tbits) t=prints[k];const double w=z*2+a*2.6+12,h=z*1.7;
    if(!t)prints[k]=t=printed(ceil(w*pxl),ceil(h*pxl),0,^(CGContextRef c){CGContextScaleCTM(c,pxl,pxl);const double tx=right?4:a*2.2+6,my=z*.82,mx=right?tx+z*2+a*1.3:4+a*.6;CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);
        for(int i=0;i<3;i++){const double o=i==0?1.5:i==1?-.9:0;const Ink q=i==0?HEX(0xffe2b0,.30):i==1?HEX(0x140701,.92):HEX(0xf0cf94,.96);text(s,tx,z*1.18+o,BRUSH,z,q,L_);ink(q,z*.13);const double d=right?1:-1;CGContextMoveToPoint(c,mx-d*a*.5,my-a+o);CGContextAddLineToPoint(c,mx+d*a*.5,my+o);CGContextAddLineToPoint(c,mx-d*a*.5,my+a+o);CGContextStrokePath(c);}});
    picTex(t,x,y-z*1.18,w,h,0,al*(.92+.08*lit(id)));if(lit(id)>.05)blob(x+w/2,y-z*.4,w*1.3,h*1.5,.30*lit(id)*al,(simd_float3){1,.82,.5},0);keyed_(right?ACT_NEXT:ACT_PREV,x+w/2,y-z*1.5);if(act)hit(id,hx,L.U,hw,L.B,^{goTo(to);});
}
static void wood(double y0,double bh,double cam_,double from,double full){   // 木板跟着案子走，一块接一块正反拼；from、full：只画右边这一截，画面像素
    Mat m={0};m.a[0].w=1;if(full>0){m.a[1].x=5;m.a[2]=(simd_float4){from,full,0,0};}const float *c=CELL[P_BENCH];with(SPRITE,m);bind(0,Tbits);const double W=UW*1.15;
    for(int k=(int)floor(cam_/W);k*W-cam_<UW;k++){const double a=(c[0]+1)/SHEET_W,b=(c[0]+c[2]-1)/SHEET_W;quad(k*W-cam_,y0,W+.5,bh,0,k&1?b:a,(c[1]+.5)/SHEET_H,k&1?a:b,(c[1]+c[3]-.5)/SHEET_H);}
}
static CGRect aimBox;                                      // 挑着的那件上一格在哪儿：垫一团暖光在它底下
static void aimGlow(void){const double x=CGRectGetMidX(aimBox),y=CGRectGetMidY(aimBox),r=fmin(aimBox.size.width*.62,aimBox.size.height*.60);blob(x,y,r*3.2,r*3.2,1,(simd_float3){1,.86,.52},0);glowAt(x,y,r,1);}
static void bench(void){
    const double f=fin.on?fin.ui:0;if(f>=1&&fin.on)return;flatLook(0,0);const double B=L.B,y0=L.U+f*(B+60),bh=UW*1.15*CELL[P_BENCH][3]/CELL[P_BENCH][2]*(phone?.76:.84),s=slab.at+slab.nudge,cam_=s*L.span,lab=y0+B-(phone?12:19);const int act=!busy&&slab.still&&!push.moved&&!hinting;
    for(int i=0;i<4;i++){NSString *k=@[@"案影",@"案光",@"案左",@"案右"][i];if(prints[k])continue;prints[k]=printed(i<2?4:128,i<2?64:4,0,^(CGContextRef c){const CGRect r=CGRectMake(0,0,i<2?4:128,i<2?64:4);if(i==0)ramp(r,HEX(0x120802,0),HEX(0x120802,.42),0);else if(i==1)ramp(r,HEX(0xffe2aa,.10),HEX(0x140800,.34),0);else if(i==2)ramp(r,HEX(0x0c0401,.66),HEX(0x0c0401,0),1);else ramp(r,HEX(0x0c0401,0),HEX(0x0c0401,.62),1);});}
    picTex(prints[@"案影"],0,y0-26,UW,30,0,1);wood(y0,bh,cam_,0,0);picTex(prints[@"案光"],0,y0,UW,B+L.ib+4,0,1);
    if(aimBox.size.width>0&&CGRectGetMidY(aimBox)>L.U&&CGRectGetMidX(aimBox)<L.xr)aimGlow();static void (*const R[3])(double,double,int)={rowPlates,rowPaint,rowCloth};for(int i=0;i<3;i++){const double o=(i-1)*L.span-cam_;if(fabs(o)<UW*1.05){quiet=cut(1.15-fabs(s-(i-1))*2);R[i](o,y0,act&&segment()==i-1);}}quiet=1;
    // 缝上去一直在右下角：东西从它左边滑进暗处
    const double left=cut(s+1),right=cut(1-s),px=pxl,H=B+L.ib+4,dl=L.il+L.zw*.72;wood(y0,bh,cam_,(L.xr-24)*px,(L.xr+4)*px);picTex(prints[@"案左"],0,y0,dl,H,0,left);
    picTex(prints[@"案右"],L.xr-L.zw*.9,y0,L.zw*.9,H,0,.55+.45*right);Mat m={0};m.a[0]=(simd_float4){.047,.016,.004,.62*(.55+.45*right)};m.a[1].x=0;with(SHADE,m);quad(L.xr,y0,UW-L.xr,H,0,0,0,1,1);
    const int seg=segment(),to=(int)round(s);const double calm=cut(1.1-fabs(s-to)*7);if(to>-1)carved(to==1?@"画具":@"花样",L.il+2,lab,0,calm,@"left",0,L.il+L.zw+2,seg-1,act&&seg>-1);
    if(to<1)carved(to==-1?@"画具":@"帆布",L.xr-L.zw-(phone?10:4),lab,1,calm,@"right",L.xr-L.zw-8,L.zw+6,seg+1,act&&seg<1);
    const double nw=L.nw,X=L.xr+nw/2,q=lit(@"needle"),nx=shake(@"needle");under(X,y0+B*.52,nw*.9,B*.5,.4);if(aimBox.size.width>0&&CGRectGetMidX(aimBox)>=L.xr&&CGRectGetMidY(aimBox)>L.U)aimGlow();centre(P_NEEDLE,X+nx,y0+B*.36-q*5+held(@"needle")*3,(phone?70:104)*fmax(L.narrow,.9),0,1,NULL,-1);say(@"缝上去",X+nx,y0+B-(phone?11:18),BRUSH,(phone?33:42)*fmax(L.narrow,.9),q>.5?WARM:0xffeec6,1);keyed_(ACT_MENU,X+nx,y0+(phone?20:28));if(!busy)hit(@"needle",L.xr,y0,nw,B,^{finish();});
    if(nag.say)say(@"布上还是空的，先画点什么",L.cx+L.cs/2,L.cy+L.cs/2,BRUSH,phone?40:56,0xfff3d6,cut(nag.t*3));
}
// ---------- 皮褡子：头尾和皮环按自己的样子画，只有环和环之间的皮面跟着拉长 ----------
static void strapPart(double a,double b,double t,double e,double x,double al,int shade_){const double w=L.sw;put(P_STRAP,(Put){x,t-(e-t)*a/(b-a),w,(e-t)*1300/(b-a),0,al,a/1300,b/1300,NULL,-1,shade_});}
static void strap(void){
    const double sh=-(fin.on?fin.ui:0)*(L.R+60),x=L.sx+sh,w=L.sw,y=L.sy,h=L.shh,bh=L.band;if(x+w<-20)return;flatLook(0,0);static const double LOOP[6]={237,417,603,781,960,1120},SKIN[5][2]={{290,386},{466,572},{652,750},{832,930},{1010,1088}};
    const double step=(h-L.capT-L.capB-bh)/5,y0=y+L.capT+bh/2,iz=fmin(phone?58:80,(step-bh)*1.18);static NSString *const ID[6]={@"smooth",@"fold",@"fold4",@"true",@"centre",@"undo"},*const NAME[6]={@"抹顺",@"对折",@"四折",@"扶正",@"居中",@"退一步"};static const int IC[6]={P_BONE,P_FOLD,P_FOLD4,P_GAUGE,P_CHALK,-1};
    strapPart(0,205,y+8,y0-bh*.3+8,x+4,.3,1);strapPart(1160,1300,y0+step*5+bh*.3+8,y+h+8,x+4,.35,1);strapPart(0,205,y,y0-bh*.3,x,1,0);strapPart(1160,1300,y0+step*5+bh*.3,y+h,x,1,0);for(int i=0;i<5;i++)strapPart(SKIN[i][0],SKIN[i][1],y0+step*i-1,y0+step*(i+1)+1,x,1,0);
    if(aimBox.size.width>0&&CGRectGetMidX(aimBox)<x+w&&CGRectGetMidY(aimBox)<L.U)aimGlow();
    for(int i=0;i<6;i++){NSString *id=ID[i];const double ly=y0+step*i,g=lit(id),dn=held(id),nx=shake(id),cy_=ly-bh*.46-iz*.34+dn*3-g*3;const int can=i<5||past.count||live;const double al=can?1:.45;
        if(IC[i]>=0)centre(IC[i],x+w/2+nx,cy_,i==3?iz*1.0:i==0?iz*.72:iz*.80,i==0?-.25:0,al,NULL,-1);
        else{NSString *k=@"退";__strong typeof(Tbits) t=prints[k];if(!t)prints[k]=t=printed(ceil(iz*pxl),ceil(iz*pxl),0,^(CGContextRef c){CGContextScaleCTM(c,pxl,pxl);CGContextTranslateCTM(c,iz/2,iz/2);CGContextSetLineCap(c,kCGLineCapRound);for(int q=0;q<2;q++){const double o=q?0:1.4;const Ink col=q?HEX(0x301406,.92):HEX(0xffd6a0,.35);ink(col,5);fill(col);CGContextBeginPath(c);CGContextAddArc(c,2,4+o,iz*.24,-2.5,1.5,0);CGContextStrokePath(c);CGContextMoveToPoint(c,-iz*.34,-iz*.05+o);CGContextAddLineToPoint(c,-iz*.08,-iz*.22+o);CGContextAddLineToPoint(c,-iz*.10,iz*.07+o);CGContextFillPath(c);}});picTex(t,x+w/2+nx-iz/2,cy_-iz*.56,iz,iz,0,al);}
        strapPart(LOOP[i]-29,LOOP[i]+43,ly-bh*.5-1,ly-bh*.5-1+bh*1.30,x,1,0);say(NAME[i],x+w/2+nx,ly+(phone?23:28)*.36,KAI,phone?23:28,hue(g>.5),can?.96:.5);if(i==5)keyed_(ACT_SIDE,x+w*.5+nx,ly+(phone?44:52));
        if(!busy)hit(id,x-8,ly-step*.5-bh*.18,w+8,step,^{switch(i){case 0:smoothOut();break;case 1:fold(0);break;case 2:fold(1);break;case 3:trueUp();break;case 4:middle();break;default:undo();}});}
}
// 手里的笔：笔尖就在落笔的地方，杆子朝右下，跟着手走
static void inHand(double dt){
    if(!ptr.show||live||row||book.on||(busy&&!stroke))return;flatLook(0,0);const double e=1-exp(-dt*60),vx=ptr.x-hand.x;hand.x+=vx*e;hand.y+=(ptr.y-hand.y)*e;hand.r+=((-.62+tdClamp(vx*.010,-.35,.35))-hand.r)*(1-exp(-dt*9));hand.l+=((stroke?0:1)-hand.l)*(1-exp(-dt*18));const double x=ptr.x,y=ptr.y;
    if(tool==3){const double h=phone?74:104;under(x+6+hand.l*8,y+h*.30+hand.l*10,h*1.5,h*.7,.40-.15*hand.l);centre(P_RAG,x,y-hand.l*8,h,sin((x+y)*.02)*.12,1,NULL,-1);return;}
    static const int BR[3]={P_B0,P_B1,P_B2};const int k=BR[tool];const double w=fmax(phone?13:18,BRUSHES[tool]*L.cs/1024*1.12),h=w*CELL[k][3]/CELL[k][2],H=fmin(h,phone?250:380);
    for(int i=0;i<2;i++){const double r=hand.r-(i?0:.10),X=x+(i?0:8+hand.l*12),Y=y+(i?-hand.l*7:7+hand.l*13),b=H/2-(i?w*.10:2),c=cos(r),s=sin(r);const double cx_=X-b*s,cy_=Y+b*c;put(k,(Put){cx_-w/2,cy_-H/2,w,H,r,i?1:.30,0,1,i?dyeF(colour):NULL,k+1,!i});}
}
#include "needle.inc"
#include "voyage.inc"
#include "old.inc"
static void settled(void){if(busy)return;crest_sound(CS_THUD,.5,.9);leave();}      // 满意了：收起来，回去
static void homeTagTex(void){                              // 左上：平时是返回，和别的页同一张签；缝好以后是“不满意接着改”，右下是“满意了就这个”（话是作者定的）
    static double hid;if(fin.on&&!fin.end){hid=now;return;}const double a=fin.on?fin.endA:cut((now-hid)/.25),z=L.home[2],k=z*pxl;NSString *s=book.on?doorPick?@"存的纹章":@"从前画的":fin.end?@"不满意接着改":@"画纹章";const double wide_=widthOf(s,BRUSH,46);id<MTLTexture> t=prints[s];
    if(!t)t=prints[s]=printed(ceil((wide_+152)*k),ceil(100*k),0,^(CGContextRef c){CGContextScaleCTM(c,k,k);CGContextTranslateCTM(c,-28,-16);homeArt(s);});
    flatLook(0,0);picTex(t,L.home[0]-12*z,L.home[1]-12*z+held(@"home")*2,(wide_+152)*z,100*z,0,a);if(!busy)hit(@"home",0,0,L.home[0]+(wide_+112)*z+14,L.home[3]-4,^{book.on?shutBook():fin.end?again():leave();});
    if(fin.end){const double h=phone?84:92,f=phone?41:48,W=f*6+76,y=UH-h-(phone?22:48)-L.ib+(1-a)*14,x=UW-W-L.ir-(phone?16:52);tag(@"满意了就这个",x,y+held(@"done")*2,W,h,f,1,a);if(!busy)hit(@"done",x-8,y-8,W+16,h+16,^{settled();});}
}
// ---------- 开、关、每一帧 ----------
static _Atomic int pageOn,pageFull,stocked;static NSData *seed;static double openness,lastAt;static int hinted;static id<MTLTexture> before;
typedef struct{int id,kind;float x,y,force;double t;}Touch;static Touch inbox[512];static unsigned inN,inAt;static os_unfair_lock inLock=OS_UNFAIR_LOCK_INIT;static _Atomic int keyed;
int crest_page_on(void){return atomic_load(&pageOn);}
int crest_page_full(void){return atomic_load(&pageFull);}
void crest_page_key(int k){atomic_store(&keyed,k);}
void crest_page_touch(int id,int kind,float x,float y,float force,double t){
    if(atomic_load(&pageOn)!=1)return;const Touch q={id,kind,x,y,force,t};os_unfair_lock_lock(&inLock);if(inN-inAt<512)inbox[inN++%512]=q;os_unfair_lock_unlock(&inLock);
}
void crest_page_open(NSData *json,void (^k)(NSData*)){
    dispatch_sync(desk(),^{seed=json;saver=[k copy];tracks=[NSMutableArray new];past=[NSMutableArray new];snaps=[NSMutableArray new];chalks=[NSMutableArray new];hits=[NSMutableArray new];glow=[NSMutableDictionary new];prints=[NSMutableDictionary new];mipless=[NSMutableArray new];
        aim=nil;olds=nil;oldRead=nil;oldSpare=nil;doorPick=nil;doorGive=nil;doorBusy=0;mine=bare=nil;book=(typeof(book)){0};busy=row=dyeing=0;coming=0;visit++;memset(&slab,0,sizeof slab);slab.still=1;push=(typeof(push)){0};choosing=flagT=0;hinting=0;hinted=0;tool=0;colour=0;tip[0]=0;tip[1]=6;tip[2]=4;wetFor=openness=leaving=lastAt=0;live=nil;liveWas=nil;stroke=nil;pen=nil;press=nil;rush=1;touching=0;memset(&fin,0,sizeof fin);memset(&voyage,0,sizeof voyage);memset(&trans,0,sizeof trans);memset(&sheetFx,0,sizeof sheetFx);drag=(typeof(drag)){0};memset(&screen_,0,sizeof screen_);bone.on=0;nag.id=nil;nag.say=0;peel=(typeof(peel)){0};ptr.show=0;dip.c=-1;dip.t=1;luck=arc4random();inAt=inN=0;atomic_store(&keyed,0);atomic_store(&pageFull,0);});
    atomic_store(&pageOn,1);
}
// 开页各步几毫秒，亮了写一行：玩家说进画架要等，看这行就知道等在哪
static double stepAt,stepMs[6];static void step_(int k){const double t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6;if(k>=0)stepMs[k]=t-stepAt;stepAt=t;}
static void arrive(void){                                  // 从前那幅：有现成的当场铺上；没有就先空着，后台画，画完换上
    NSData *key=crest_key(items);coming=0;CGContextClearRect(canvas_.c,CGRectMake(0,0,1024,1024));if(!key||crest_made(&canvas_,key)){soilAll();remember(items);return;}
    coming=1;comingKey=key;comingAt=0;const unsigned who=visit;NSArray *a=items;const double t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{__block CrestCloth q=crest_cloth(CREST_SIZE);crest_paint(&q,a,key);dispatch_sync(desk(),^{
        if(coming&&who==visit&&canvas_.c){crest_copy(canvas_.c,q.c);coming=0;comingKey=nil;soilAll();remember(items);NSLog(@"[纹章] 从前那幅显全了：%lu 笔，%.0f 毫秒",(unsigned long)a.count,clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6-t);}});crest_uncloth(&q);}});
}
static BOOL furnish(void){                                 // 头一帧：装图、开画布
    if(Tpaint)return YES;NSString *(^at)(NSString*)=^(NSString *n){return near([NSString stringWithFormat:@"../play/crest/art/%@.pack",n]);};Tscene=pack_texture(gpu,at(@"scene").fileSystemRepresentation);Tframe=pack_texture(gpu,at(@"frame").fileSystemRepresentation);Tbits=pack_texture(gpu,at(@"bits").fileSystemRepresentation);if(!Tscene||!Tframe||!Tbits){NSLog(@"[纹章] 画布页缺图");return NO;}
    canvas_=crest_cloth(CREST_SIZE);damp=CGBitmapContextCreate(NULL,512,512,8,512,CGColorSpaceCreateDeviceGray(),(uint32_t)kCGImageAlphaNone);CGContextTranslateCTM(damp,0,512);CGContextScaleCTM(damp,.5,-.5);CGContextSetGrayFillColor(damp,0,1);CGContextFillRect(damp,CGRectMake(0,0,1024,1024));touched=calloc(1,65536);
    Tpaint=blankTex(1024,1024,MTLPixelFormatRGBA8Unorm,1);Tprev=blankTex(1024,1024,MTLPixelFormatRGBA8Unorm,1);Tplate=blankTex(1024,1024,MTLPixelFormatRGBA8Unorm,1);Twet=blankTex(512,512,MTLPixelFormatR8Unorm,0);Tmask=blankTex(256,256,MTLPixelFormatR8Unorm,0);Tblank=blankTex(1,1,MTLPixelFormatRGBA8Unorm,0);[Tblank replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:(uint8_t[4]){0} bytesPerRow:4];
    [Twet replaceRegion:MTLRegionMake2D(0,0,512,512) mipmapLevel:0 withBytes:CGBitmapContextGetData(damp) bytesPerRow:512];crest_sounds(at(@"sounds").fileSystemRepresentation);Tsky=pack_texture(gpu,at(@"sky").fileSystemRepresentation);Tsoft=pack_texture(gpu,at(@"soft").fileSystemRepresentation);skyHigh=Tsky.height/fmax(1,Tsky.width);step_(1);Tweave=weaveTex();Tdab=printed(512,512,0,^(CGContextRef c){image(crest_pounce(),CGRectMake(0,0,512,512));});for(int i=0;i<2;i++)rooms[i]=[gpu newBufferWithLength:ROOM options:0];for(int i=0;i<CREST_PLATES;i++)Trow[i]=oilPaper(i,256,1,1,-1);step_(2);
    dress=(CrestDress){0,0,0,1,0};items=crest_parse(seed,&dress)?:@[];seq=0;{NSData *w=seed;dispatch_async(shelf(),^{wornNow=w;});}seed=nil;arrive();step_(3);for(int i=0;i<3;i++){tint[0][i]=CREST_BOLT[dress.base][i]/255.f;tint[1][i]=CREST_BOLT[dress.flag][i]/255.f;tint[2][i]=CREST_DYE[dress.edge][i]/255.f;}gather();step_(4);return YES;
}
// 交出去还没画完的那一张。安卓、Windows 上，这一张还在画，处理器就备着下一张（两份顶点轮着用），备好了等它画完再交；换布上的颜料在那边是排在它后头搬的。
// 苹果那边搬颜料是当场写进贴图，显卡正读着会花，所以交了就等
static id<MTLCommandBuffer> flown;static float gpuMs;static double inkMs;      // inkMs：这一阵里喂一回颜料最慢几毫秒
static int torn;
static void landed(void){if(!flown)return;[flown waitUntilCompleted];torn=flown.status!=MTLCommandBufferStatusCompleted;if(torn)NSLog(@"[纹章] 画错 %@",flown.error);gpuMs+=(flown.GPUEndTime-flown.GPUStartTime)*1e3;flown=nil;}
static void clearAway(void){                               // 收场：全放掉
    landed();dispatch_sync(shelf(),^{});const CrestDress d=dress;NSArray *a=items;if(!coming&&!trans.use&&!stroke&&!live&&canvas_.c)crest_bake(&canvas_,crest_key(a));coming=0;comingKey=nil;crest_wear(a,&d);
    Tscene=Tframe=Tbits=Tpaint=Tprev=Twet=Tmask=Tsew=Tplate=Tdab=Tweave=Tface=Tblank=fat=before=nil;for(int i=0;i<3;i++)out[i]=nil;for(int i=0;i<CREST_PLATES;i++)Trow[i]=nil;room=rooms[0]=rooms[1]=sailIdx=flagIdx=nil;crest_uncloth(&canvas_);if(damp)CGContextRelease(damp);if(sewn)CGContextRelease(sewn);damp=sewn=NULL;free(touched);touched=NULL;
    prints=nil;past=nil;snaps=nil;tracks=nil;hits=nil;chalks=nil;glow=nil;items=nil;live=nil;liveWas=nil;stroke=nil;pen=nil;mipless=nil;saver=nil;olds=nil;oldRead=nil;oldSpare=nil;doorPick=nil;doorGive=nil;mine=bare=nil;wornNow=nil;strokeDots=nil;peel=(typeof(peel)){0};crest_hush();crest_tidy();ashore();memset(&voyage,0,sizeof voyage);Tsky=Tsoft=nil;atomic_store(&pageFull,0);atomic_store(&stocked,0);atomic_store(&pageOn,0);
}
// 键盘、手柄挑东西：从现在这件往那边走，最近的一件。亮起来的样子和手指按着时一样
static void aimAt(int k){
    const double dx=k==CREST_AIM_L?-1:k==CREST_AIM_R?1:0,dy=k==CREST_AIM_U?-1:k==CREST_AIM_D?1:0;CrestHit *me=nil,*to=nil;double least=1e18;for(CrestHit *h in hits)if([h->id isEqual:aim])me=h;
    for(CrestHit *h in hits){if(h==me||[h->id isEqual:@"left"]||[h->id isEqual:@"right"])continue;const double x=h->x+h->w/2,y=h->y+h->h/2;double d;      // 换段归 L、R
        if(!me)d=fabs(y-(L.U+L.B/2))*4+x;else{const double X=x-me->x-me->w/2,Y=y-me->y-me->h/2,on=X*dx+Y*dy,off=fabs(X*dy)+fabs(Y*dx);if(on<6)continue;d=on+2.2*off;}
        if(d<least)least=d,to=h;}
    if(to){aim=to->id;crest_sound(CS_LAY,.12,1.6);}
}
static double toward(double v,double to,double dt,double r){const double n=v+(to-v)*(1-exp(-dt*r));return fabs(to-n)<.0008?to:n;}
static void think(double dt){
    Touch q[512];int n=0;os_unfair_lock_lock(&inLock);while(inAt!=inN)q[n++]=inbox[inAt++%512];os_unfair_lock_unlock(&inLock);
    for(int i=0;i<n;i++){const double x=q[i].x*UW,y=q[i].y*UH;switch(q[i].kind){case CREST_DOWN:downAt(q[i].id,x,y,q[i].t);break;case CREST_MOVE:moveTo(q[i].id,x,y,q[i].t,q[i].force);break;case CREST_UP:upAt(q[i].id,x,y,q[i].t,0);break;case CREST_LOST:upAt(q[i].id,x,y,q[i].t,1);break;}}
    if(coming){const unsigned n=crest_peek(&canvas_,comingKey,comingAt);if(n!=comingAt)comingAt=n,soilAll();}if(stroke){const double t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6;moreStroke();inkMs=fmax(inkMs,clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6-t);}const int k=atomic_exchange(&keyed,0);if(k>=CREST_AIM_L&&k<=CREST_AIM_D&&!stroke&&!busy)aimAt(k);else if(k==CREST_PICK&&!stroke&&!busy){CrestHit *at=nil;for(CrestHit *h in hits)if([h->id isEqual:aim])at=h;if(at)at->fn();else if(fin.end)settled();}
    else if(k&&book.on&&!busy){if(k==CREST_BACK)shutBook();else if(k==CREST_LEFT&&book.page>0)book.page--,aim=nil;else if(k==CREST_RIGHT&&book.page<book.pages-1)book.page++,aim=nil;}
    else if(k&&!stroke&&!busy){if(k==CREST_UNDO&&!fin.on)undo();else if(fin.end){if(k==CREST_BACK)again();else if(k==CREST_YES||k==CREST_SEW)settled();}else if(k==CREST_SEW&&!fin.on)finish();else if((k==CREST_LEFT||k==CREST_RIGHT)&&!fin.on)goTo(segment()+(k==CREST_LEFT?-1:1));else if(k==CREST_BACK){if(live)commit(0);else if(row)goTo(0);else leave();}}
    advance(dt*1000*rush);glide(dt);choosing=toward(choosing,row==2&&!fin.on,dt,6);flagT=toward(flagT,dyeing,dt,8);
    NSString *cur=press;for(CrestHit *h in hits)if(!glow[h->id])glow[h->id]=@0;if(touching||hand_now()==HAND_TOUCH)aim=nil;aimBox=CGRectZero;if(aim)for(CrestHit *h in hits)if([h->id isEqual:aim])aimBox=CGRectMake(h->x,h->y,h->w,h->h);for(NSString *g in glow.allKeys){const double v=[g isEqual:cur]||(aim&&[g isEqual:aim]),w=glow[g].doubleValue;if(v!=w)glow[g]=@(fabs(v-w)<.02?v:w+(v-w)*(1-exp(-dt*16)));}
    if(wetFor>0&&now-dryAt>.11){dryAt=now;wetFor-=.11;uint8_t *p=CGBitmapContextGetData(damp);for(int i=0;i<512*512;i++)p[i]=wetFor<=0?0:p[i]*31/32;wetDirty=1;}
}
static void deliver(id<MTLCommandBuffer> cb){              // 这一帧画脏了的送给显卡，顺手做小图
    if(!CGRectIsEmpty(smear)&&!(trans.use&&!trans.ready)){send(Tpaint,canvas_.c,smear);smear=CGRectZero;[mipless addObject:Tpaint];}if(plateDirty){send(Tplate,canvas_.tmp,CGRectMake(0,0,1024,1024));plateDirty=0;[mipless addObject:Tplate];}if(sewDirty&&sewn){send(Tsew,sewn,CGRectMake(0,0,1024,1024));sewDirty=0;[mipless addObject:Tsew];}
    if(wetDirty){[Twet replaceRegion:MTLRegionMake2D(0,0,512,512) mipmapLevel:0 withBytes:CGBitmapContextGetData(damp) bytesPerRow:CGBitmapContextGetBytesPerRow(damp)];wetDirty=0;}if(trans.use)[Tmask replaceRegion:MTLRegionMake2D(0,0,256,256) mipmapLevel:0 withBytes:touched bytesPerRow:256];
    if(!mipless.count)return;id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder];for(id<MTLTexture> t in mipless)[b generateMipmapsForTexture:t];[b endEncoding];[mipless removeAllObjects];
}
static id<MTLTexture> canvasOut(NSUInteger w,NSUInteger h){
    if(fat.width!=w||fat.height!=h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;for(int i=0;i<3;i++)out[i]=[gpu newTextureWithDescriptor:d];d.textureType=MTLTextureType2DMultisample;d.sampleCount=4;d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModeMemoryless;fat=[gpu newTextureWithDescriptor:d];}
    static unsigned turn_;return out[turn_++%3];
}
static id<MTLTexture> frameNow(const Screen *s,double density,double t,id<MTLTexture> under_){
    const double dt=lastAt?tdClamp(t-lastAt,0,.05):1/60.;lastAt=now=t;
    if(memcmp(s,&screen_,sizeof *s)){screen_=*s;arrange();sailIdx=weft(&sail);flagIdx=weft(&flag);[prints removeAllObjects];pxl=K*density;}
    think(dt);openness=leaving?fmax(0,openness-dt/.35):fmin(1,openness+dt/.40);if(leaving&&openness<=0){clearAway();return under_;}atomic_store(&pageFull,openness>=1);if(openness>=1&&!hinted){hinted=1;hint();}
    NSMutableArray *old=hits;hits=[NSMutableArray new];(void)old;static unsigned odd;room=rooms[odd++&1];roomAt=0;using_=-1;id<MTLCommandBuffer> cb=[queue commandBuffer];const double began=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6;
    // 字、纸签头一次用时当场写，写在画之前：先空跑不值当，写好的贴图共享内存，同一帧就能用；小图下一帧补上
    deliver(cb);id<MTLTexture> to=canvasOut(lround(s->w*density),lround(s->h*density));MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];d.colorAttachments[0].texture=fat;d.colorAttachments[0].resolveTexture=to;d.colorAttachments[0].loadAction=MTLLoadActionClear;d.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,1);d.colorAttachments[0].storeAction=MTLStoreActionMultisampleResolve;
    E=[cb renderCommandEncoderWithDescriptor:d];for(int i=0;i<7;i++)bind(i,nil);bind(4,Tweave);
    helmsman(dt);if(voyage.mist<1)scene(t,dt);frame_();onCloth();bench();strap();inHand(dt);needleArt();oldHang();seaView();oldPage(dt);homeTagTex();
    if(openness<1&&under_){flatLook(0,0);picTex(under_,0,0,UW,UH,0,1-io(openness));}
    [E endEncoding];E=nil;landed();[cb commit];flown=cb;
#ifdef __APPLE__
    landed();
#endif
    if(torn)return under_;
    static float cpuMs;static int frames,late;static double was,gap;if(frames&&began-was<2000){gap=fmax(gap,began-was);late+=began-was>34;}was=began;cpuMs+=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6-began;if(++frames==300){NSLog(@"[纹章] 每帧 显卡 %.2f 毫秒，连等在内 %.2f 毫秒，贴图共 %.1f MB；两张之间最长 %.0f 毫秒，过两帧的 %d 回，落笔最慢 %.1f 毫秒，已有 %lu 笔",gpuMs/300,cpuMs/300,gpu.currentAllocatedSize/1e6,gap,late,inkMs,(unsigned long)items.count);frames=late=0;gap=inkMs=0;gpuMs=cpuMs=0;}
    return to;
}
id<MTLTexture> crest_page_draw(id<MTLCommandQueue> q,id<MTLLibrary> (^lib)(void),const Screen *s,float density,double t,id<MTLTexture> under_){
    if(!atomic_load(&pageOn))return under_;__block id<MTLTexture> r=under_;
    if(atomic_load(&stocked)!=2){                          // 装图、备管线要几十到几百毫秒：在后台做，做好之前照旧是底下那一页
        int none=0;if(atomic_compare_exchange_strong(&stocked,&none,1)){const Screen z=*s;dispatch_async(desk(),^{@autoreleasepool{queue=q;gpu=q.device;step_(-1);if(ready(lib)&&(step_(0),furnish())){const NSUInteger n=items.count;frameNow(&z,density,t,nil);step_(5);NSLog(@"[纹章] 开页：备画法 %.0f，装图 %.0f，布纹和花样 %.0f，从前那幅 %lu 笔%@ %.0f，收拾 %.0f，头一张 %.0f 毫秒",stepMs[0],stepMs[1],stepMs[2],(unsigned long)n,coming?@"还在画，先铺空布":@"有现成的",stepMs[3],stepMs[4],stepMs[5]);if(Tpaint){openness=lastAt=0;atomic_store(&stocked,2);}/* 还没亮就按了返回，头一帧里已经收场：贴图都放了，不能说备好了。不然下回一开就拿空贴图画，当场闪退（2026-12-27 内测 某位玩家） */}   // 头一帧也先空画一遍：字和纸签在这儿写好
        else{NSLog(@"[纹章] 画布页开不了");atomic_store(&stocked,0);atomic_store(&pageOn,0);}}});}return under_;}
    dispatch_sync(desk(),^{@autoreleasepool{r=frameNow(s,density,t,under_);}});return r;
}
// 自检用：某件东西此刻在画面的几分之几。还回 nil 是没有
NSString *crest_page_probe(const char *what,double *x,double *y){
    __block NSString *r=nil;dispatch_sync(desk(),^{Pt p={0,0};if(!strcmp(what,"busy")){r=busy||tracks.count?@"忙":nil;return;}double a,b;
        if(sscanf(what,"at:%lf,%lf",&a,&b)==2){p=onPage(a,b);r=@"";}else if(!strcmp(what,"sail")){p=(Pt){L.mx,L.yy+L.sh*.5};r=@"";}else if(!strcmp(what,"flag")){p=(Pt){L.mx+8+L.fw/2,L.fy0+L.fh*.5};r=@"";}else if(sscanf(what,"bench:%lf",&a)==1){p=(Pt){UW*a,L.U+L.B*.55};r=@"";}else for(CrestHit *h in hits)if([h->id isEqual:@(what+4)]){p=(Pt){h->x+h->w/2,h->y+h->h/2};r=h->id;}*x=p.x/UW;*y=p.y/UH;});return r;
}
int crest_hand_at(const char *what,double *x,double *y){return crest_page_probe(what,x,y)!=nil;}
