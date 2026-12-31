// 海域地图、藏宝图：以宝物为中心的一小片海岸，刻在各自的底子上（纸、布、石、叶、钱币、竹、刀刃、羊皮）。每局地点不同，所以现刻。
// 底子 art/hunt/plate/{号}.webp、可刻处 {号}m.webp、离岸远近 art/hunt/shore.webp（每像素 5 单位，128 是岸线，一级 1 单位），都由 界面/寻宝/海域地图/装.py 烘出。
enum{PL_W=512,PL_H=640,PL_PAD=64,PL_FW=PL_W+2*PL_PAD,PL_FH=PL_H+2*PL_PAD};
static const struct{int id;float u,line[3],land[3],tint,cut;}PLATE[8]={      // 每像素多少单位；刻线颜色；陆地染什么色、多重；凹凸多深
    {155,2.2,{.23,.12,.05},{.50,.30,.12},.24,.10},{156,2.2,{.30,.10,.07},{.48,.30,.16},.26,.14},{157,2.2,{.10,.09,.08},{.78,.74,.66},.26,.55},{158,2.4,{.12,.09,.02},{.20,.17,.03},.36,.22},
    {159,3.4,{.20,.10,.02},{.98,.80,.38},.26,.60},{160,2.2,{.16,.07,.02},{.34,.17,.05},.30,.22},{161,2.8,{.07,.07,.08},{.90,.80,.58},.28,.45},{191,2.2,{.23,.12,.05},{.50,.30,.12},.24,.08}};
static NSCache *plKept;static CGImageRef plArt(NSString *n){return lent([plKept objectForKey:n]);}
static CGImageRef htArt(NSString *n){return [n hasPrefix:@"plate"]?plArt(n):art(n);}
static uint8_t *plRead(CGImageRef m,CGRect r,int w,int h){    // 解到内存，不做颜色换算
    uint8_t *b=calloc(w*h,4);CGColorSpaceRef s=CGImageGetColorSpace(m);int own=!s||CGColorSpaceGetModel(s)!=kCGColorSpaceModelRGB;if(own)s=CGColorSpaceCreateDeviceRGB();
    CGContextRef c=CGBitmapContextCreate(b,w,h,8,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextSetInterpolationQuality(c,kCGInterpolationNone);CGContextDrawImage(c,r,m);CGContextRelease(c);if(own)CGColorSpaceRelease(s);return b;
}
static CGImageRef plWrap(uint8_t *b){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(b,PL_FW,PL_FH,8,PL_FW*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGImageRef m=CGBitmapContextCreateImage(c);CGContextRelease(c);CGColorSpaceRelease(s);return m;}
static float plMix(float a,float b,float t){return a+(b-a)*t;}
static NSString *plateMake(int id,double x,double y,float *unit){   // 刻三张：名字本身是半透明的（对海岸用），+s 是实的，+g 是岸线的光
    int k=0;while(k<7&&PLATE[k].id!=id)k++;__typeof__(PLATE[0]) *p=&PLATE[k];*unit=p->u;NSString *n=F(@"plate%d %.0f %.0f",id,x,y);if(!plKept){plKept=larder();plKept.countLimit=9;}if(plArt(n)&&plArt([n stringByAppendingString:@"s"])&&plArt([n stringByAppendingString:@"g"]))return n;
    CGImageRef base=art(F(@"hunt/plate/%d.webp",p->id)),mask=art(F(@"hunt/plate/%dm.webp",p->id)),sea=art(@"hunt/shore.webp");if(!base||!mask||!sea)return nil;
    double ux=x-PL_W/2*p->u,uy=y-PL_H/2*p->u;int cx0=(int)floor((ux-HT_X0)/5)-3,cy0=(int)floor((uy-HT_Y0)/5)-3,cw=(int)(PL_W*p->u/5)+8,ch=(int)(PL_H*p->u/5)+8,sw=(int)CGImageGetWidth(sea),sh=(int)CGImageGetHeight(sea);
    CGRect in=CGRectMake(PL_PAD,PL_PAD,PL_W,PL_H);uint8_t *P=plRead(base,in,PL_FW,PL_FH),*M=plRead(mask,in,PL_FW,PL_FH),*D=plRead(sea,CGRectMake(-cx0,cy0+ch-sh,sw,sh),cw,ch),*G=calloc(PL_FW*PL_FH,4),*T=calloc(PL_FW*PL_FH,4);float *d=malloc(PL_FW*PL_FH*4),*e=malloc(PL_FW*PL_FH*4),u=p->u;
    for(int j=0;j<PL_FH;j++)for(int i=0;i<PL_FW;i++){               // 图外没有数据的地方算远海
        double fx=(ux+(i-PL_PAD+.5)*u-HT_X0)/5-.5-cx0,fy=(uy+(j-PL_PAD+.5)*u-HT_Y0)/5-.5-cy0;int a=fx,b=fy;float v=128+99;if(a>=0&&b>=0&&a<cw-1&&b<ch-1&&a+cx0>=0&&b+cy0>=0&&a+cx0+1<sw&&b+cy0+1<sh){float s=fx-a,t=fy-b;
            #define Q(o,q) D[((b+q)*cw+a+o)*4]
            v=plMix(plMix(Q(0,0),Q(1,0),s),plMix(Q(0,1),Q(1,1),s),t);
            #undef Q
        }d[j*PL_FW+i]=v=(v-128)/u;float g=v/1.7f,l=MAX(0,MIN(1,.5f-v/7));e[j*PL_FW+i]=.55f*l*l*(3-2*l)-exp(-g*g);}
    for(int j=1;j<PL_FH-1;j++)for(int i=1;i<PL_FW-1;i++){
        int o=j*PL_FW+i;float a=P[o*4+3]/255.f;if(a<.004)continue;float m=M[o*4]/255.f,v=d[o],line=exp(-v*v/3.2f)*m,land=v<0?m:0,rip=v>0?m*(.34f*exp(-(v-8)*(v-8)/1.6f)+.17f*exp(-(v-16)*(v-16)/1.6f)):0,lit=(e[o+PL_FW+1]-e[o-PL_FW-1])*p->cut*m;
        float A=plMix(plMix(.96f,.46f,m),.62f,land);A=MAX(A,line*.97f);A=MAX(A,m*MIN(1,fabsf(lit)*2.2f)*.8f);A=MAX(A,rip*.9f);
        for(int c=0;c<3;c++){float q=P[o*4+c]/255.f/a;q=plMix(q,p->land[c],p->tint*land);q=plMix(q,p->line[c],MIN(1,line*.95f+rip));q=MAX(0,MIN(1,q+lit*.62f));P[o*4+c]=q*a*255;T[o*4+c]=q*a*A*255;}T[o*4+3]=a*A*255;
        float g=MIN(1,(exp(-v*v/9)*.95f+exp(-fabsf(v)/9)*.42f)*m*a);G[o*4]=g*255;G[o*4+1]=g*(206+30*g);G[o*4+2]=g*(120+70*g);G[o*4+3]=g*255;}
    CGImageRef r[3]={plWrap(T),plWrap(P),plWrap(G)};static NSString *const tail[3]={@"",@"s",@"g"};free(P);free(M);free(D);free(T);free(G);free(d);free(e);
    for(int i=0;i<3;i++){if(i<2){CGContextRef was=cx;cx=freshPad(PL_FW,PL_FH);if(!cx){cx=was;NSObject *v=CFBridgingRelease(r[i]);if(v)[plKept setObject:v forKey:[n stringByAppendingString:tail[i]]];continue;}CGContextDrawImage(cx,CGRectMake(0,0,PL_FW,PL_FH),r[i]);CGContextTranslateCTM(cx,0,PL_FH);CGContextScaleCTM(cx,1,-1);
            image(art(@"hunt/cross.webp"),CGRectMake(PL_FW/2-21,PL_FH/2-21,42,42));CGImageRelease(r[i]);r[i]=CGBitmapContextCreateImage(cx);CGContextRelease(cx);cx=was;}
        NSObject *v=CFBridgingRelease(r[i]);if(v)[plKept setObject:v forKey:[n stringByAppendingString:tail[i]]];}
    return n;
}
