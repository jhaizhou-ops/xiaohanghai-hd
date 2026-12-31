// ---------- 战报 ----------
// 照十八世纪的海战纪念版画：当中印着两支船队，两旁是双方提督，下面逐船写下场，缴获写在最后，火漆压卷。
// 每一件单独成图，由 hud.inc 依次摆上来。大屏整张居中，坐标按中间那块 1920×1080。
// 手机上字要大六成，原来的排法放不下：纸铺满安全边距以内，图和人像缩成一条，名册、缴获、火漆照旧都在。坐标从纸的左上角量，按设计单位。
static struct{int small;CGFloat u,x,y,w,h,roll;}RP={0,1,0,0,1920,1080,626};   // small 手机排法；u 放大几倍；x、y 纸左上角在画布哪里；roll 名册头一行写在多高
static CGRect SHEET={{150,24},{1620,1032}},PLATE={{474,232},{972,336}};
void sv_reportScreen(double w,double h,double left,double top,double right,double bottom,double ui){      // 画布、安全边距、界面倍数，窗口变了就再叫一次
    RP.small=ui>1.2;if(!RP.small){RP.u=1;SHEET=CGRectMake(150,24,1620,1032);PLATE=CGRectMake(474,232,972,336);return;}
    const CGFloat m=14;RP.u=ui;RP.x=left+m;RP.y=top+m;RP.w=(w-left-right-2*m)/ui;RP.h=(h-top-bottom-2*m)/ui;SHEET=CGRectMake(0,0,RP.w,RP.h);
    const CGFloat ph=MAX(90,MIN(260,MIN(RP.h-468,(RP.w-464)/4.35))),pw=MIN(ph*3.07,RP.w-464-1.6*ph);PLATE=CGRectMake((RP.w-pw)/2,103,pw,ph);RP.roll=103+ph+45;      // 图的高矮跟着屏走：矮屏手机先保名册，折叠屏展开就画大些；两旁各留一百五给提督的名字
}
static CGPoint sealAt(void){return RP.small?CGPointMake(RP.w-248,RP.h-56):CGPointMake(960,908);}
static CGRect onSheet(CGRect r){return RP.small?CGRectMake(RP.x+r.origin.x*RP.u,RP.y+r.origin.y*RP.u,r.size.width*RP.u,r.size.height*RP.u):CGRectOffset(r,ox/2,oy/2);}      // 纸上的位置 → 画布
static CGRect partOf(int k){
    if(RP.small)switch(k){
    case SR_SHEET:return CGRectInset(SHEET,-20,-20);
    case SR_TITLE:return CGRectMake(RP.w/2-420,0,840,96);
    case SR_PLATE:return CGRectInset(PLATE,-16,-16);
    case SR_FACES:return CGRectMake(20,85,RP.w-40,PLATE.size.height+36);
    case SR_MINE:return CGRectMake(30,RP.roll-32,RP.w/2-40,RP.h-RP.roll+32-102);
    case SR_THEIRS:return CGRectMake(RP.w/2+10,RP.roll-32,RP.w/2-40,RP.h-RP.roll+32-102);
    case SR_TAKEN:return CGRectMake(20,RP.h-116,RP.w-330,116);
    default:return CGRectMake(sealAt().x-60,sealAt().y-58,270,116);}
    CGRect r;switch(k){
    case SR_SHEET:r=CGRectInset(SHEET,-50,-50);break;
    case SR_TITLE:r=CGRectMake(500,50,920,170);break;
    case SR_PLATE:r=CGRectInset(PLATE,-16,-16);break;
    case SR_FACES:r=CGRectMake(190,120,1540,470);break;
    case SR_MINE:r=CGRectMake(210,590,730,272);break;
    case SR_THEIRS:r=CGRectMake(980,590,730,272);break;
    case SR_TAKEN:r=CGRectMake(210,844,1500,170);break;
    default:r=CGRectMake(sealAt().x-150,sealAt().y-100,300,246);}
    return r;
}
CGRect sv_reportFrame(int k){return onSheet(partOf(k));}
static void drawSheet(void){                                // 一张压着花角的旧纸，九宫拉开，纸边不变形
    CGImageRef m=art(@"hero/deed.png");if(!m)return;CGFloat W=CGImageGetWidth(m),H=CGImageGetHeight(m),e=200,k=RP.small?.3:.5,x=SHEET.origin.x,y=SHEET.origin.y,x2=CGRectGetMaxX(SHEET),y2=CGRectGetMaxY(SHEET),sx[4]={0,e,W-e,W},sy[4]={0,e,H-e,H},dx[4]={x,x+e*k,x2-e*k,x2},dy[4]={y,y+e*k,y2-e*k,y2};
    CGContextSaveGState(cx);lift(14,40,.7);CGContextBeginTransparencyLayer(cx,NULL);CGContextSetShadowWithColor(cx,CGSizeZero,0,NULL);for(int j=0;j<3;j++)for(int i=0;i<3;i++)part(m,CGRectMake(sx[i],sy[j],sx[i+1]-sx[i],sy[j+1]-sy[j]),CGRectMake(dx[i]-.3,dy[j]-.3,dx[i+1]-dx[i]+.6,dy[j+1]-dy[j]+.6));CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
}
static void mellow(CGImageRef m,CGRect r,CGFloat v){        // 压向棕墨色，像印在纸上再上淡彩
    CGContextBeginTransparencyLayer(cx,NULL);image(m,r);CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill(HEX(0x7a5228,v));CGContextFillRect(cx,CGRectInset(r,-2,-2));CGContextSetBlendMode(cx,kCGBlendModeNormal);CGContextEndTransparencyLayer(cx);
}
static void mark(NSString *s,CGFloat x,CGFloat y,CGFloat z){   // 朱笔在画上批的一个字
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextRotateCTM(cx,-.12);CGContextSetShadowWithColor(cx,CGSizeZero,5,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(.97,.90,.72,1)));for(int k=0;k<3;k++)text(s,0,z*.36,BRUSH,z,HEX(0xa3241a,1),C_);CGContextRestoreGState(cx);
}
static void drawVessel(const SVHand *h,CGFloat x,CGFloat y,CGFloat w){   // x 船身当中，y 水线；敌船朝左，我船朝右
    CGImageRef m=hullFloat(h->hull);if(!m)return;CGFloat t=w*CGImageGetHeight(m)/CGImageGetWidth(m);if(t>w*1.02){w*=w*1.02/t;t=w*CGImageGetHeight(m)/CGImageGetWidth(m);}
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);if(!h->foe)CGContextScaleCTM(cx,-1,1);
    if(h->fate==1){                                         // 沉没：船头先下去，水线以下看不见
        CGContextClipToRect(cx,CGRectMake(-w,-t*1.4,w*2,t*1.4+2));CGContextTranslateCTM(cx,0,t*.30);CGContextRotateCTM(cx,-.36);CGContextSetAlpha(cx,.82);
    }else if(h->fate==3)CGContextSetAlpha(cx,.55);
    mellow(m,CGRectMake(-w/2,-t+2,w,t),h->fate==1?.42:.2);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGFloat q=h->fate==1?w*.42:w*.52;   // 船脚的水
    for(int k=0;k<3;k++){CGFloat e=q*(1-.17*k),d=3.4*k;CGContextBeginPath(cx);CGContextMoveToPoint(cx,-e,d+1);for(int i=1;i<=12;i++)CGContextAddLineToPoint(cx,-e+2*e*i/12,d+1+sin(i*1.9+k*2)*1.5);ink(HEX(k?0x4a3318:0xfbf0d2,k?.42:.85),k?1.1:2.4);CGContextStrokePath(cx);}
    CGContextRestoreGState(cx);
}
static CGImageRef sceneShot;                                // 真实的那一刻，见 trophy.inc
static void drawPlateOf(const SVReport *p){
    CGRect r=PLATE;CGContextSaveGState(cx);CGContextClipToRect(cx,r);
    if(p->fort&&sceneShot){image(sceneShot,r);fill(p->result==2?HEX(0x5a4632,.34):HEX(0xc79a58,.13));CGContextFillRect(cx,r);CGContextRestoreGState(cx);neat(r,13.5);return;}   // 打港口：印的是这一仗自己的样子
    image(innerChart(@"scene/bay.jpg"),CGRectMake(r.origin.x,r.origin.y-r.size.width*.121,r.size.width,r.size.width*9/16));fill(p->result==2?HEX(0x5a4632,.42):HEX(0xc79a58,.24));CGContextFillRect(cx,r);
    static const CGFloat S[5][3]={{338,304,252},{112,318,168},{72,196,98},{176,206,98},{262,184,72}};   // 旗舰在前，僚舰错落在后
    const CGFloat q=r.size.height/336;int seat[2]={1,1};struct{int at;CGFloat x,y,w;}L[10];int n=0;
    for(int i=0;i<p->n;i++){const SVHand *h=&p->ship[i];int k=h->lead?0:MIN(4,seat[h->foe]++);CGFloat x=S[k][0]*q;L[n].at=i;L[n].x=r.origin.x+(h->foe?r.size.width-x:x);L[n].y=r.origin.y+S[k][1]*q;L[n++].w=S[k][2]*q;}
    for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(L[j].y<L[i].y){__typeof__(L[0]) t=L[i];L[i]=L[j];L[j]=t;}   // 远的先画
    for(int i=0;i<n;i++)drawVessel(&p->ship[L[i].at],L[i].x,L[i].y,L[i].w);
    for(int i=0;i<n;i++){int f=p->ship[L[i].at].fate;if(f==1||f==2)mark(f==1?@"沉":@"俘",L[i].x,L[i].y-L[i].w*(f==1?.52:.42),MAX(RP.small?MAX(16,46*q):38,L[i].w*.26));}
    CGFloat e=46*q;Ink a=HEX(0x6b4420,.34),b=HEX(0x6b4420,0);ramp(CGRectMake(r.origin.x,r.origin.y,e,r.size.height),a,b,1);ramp(CGRectMake(CGRectGetMaxX(r)-e,r.origin.y,e,r.size.height),b,a,1);CGContextRestoreGState(cx);neat(r,13.5);
}
static void drawFace(const SVReport *p,int foe){
    CGFloat x=foe?1590:330,y=309,a=104,b=132;if(RP.small){b=PLATE.size.height/2;a=b*.8;y=CGRectGetMidY(PLATE);x=foe?RP.w-44-a:44+a;}CGRect o=CGRectMake(x-a,y-b,a*2,b*2);int lost=foe?p->result==1&&p->how!=3:p->result==2;
    CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddEllipseInRect(cx,o);CGContextClip(cx);ramp(o,HEX(0xd9bd86,1),HEX(0x9a7443,1),0);
    CGImageRef m=p->bust[foe]>=0?art(F(@"bust/%03d.webp",p->bust[foe])):NULL;
    if(foe&&p->fort){CGImageRef f=art(@"hero/battery.webp");CGFloat h=b*2.04,w=h*CGImageGetWidth(f)/CGImageGetHeight(f);if(w<a*2.04)w=a*2.04,h=w*CGImageGetHeight(f)/CGImageGetWidth(f);mellow(f,CGRectMake(x-w/2,y-h/2,w,h),lost?0:.06);}
    if(m){CGFloat w=a*2.34,h=w*CGImageGetHeight(m)/CGImageGetWidth(m);mellow(m,CGRectMake(x-w/2,y-b+14,w,h),lost?0:.10);}
    if(lost){CGContextSetBlendMode(cx,kCGBlendModeSaturation);fill(HEX(0x808080,1));CGContextFillRect(cx,o);CGContextSetBlendMode(cx,kCGBlendModeNormal);fill(HEX(0x0c0a0c,.38));CGContextFillRect(cx,o);}   // 输的一方（我方战败，或大捷时的敌方）：连底带人去色，罩一层半透明的黑，像张黑白相片；敌旗舰走脱的「得胜」不算
    CGContextRestoreGState(cx);
    CGFloat in[4]={0,5,13,17},wd[4]={2.2,1,1,.8};for(int k=0;k<4;k++){CGRect q=CGRectInset(o,-in[k],-in[k]);ink(HEX(0x3b2414,k==0?.95:.7),wd[k]);CGContextStrokeEllipseInRect(cx,q);}
    for(int k=0;k<72;k+=2){CGContextBeginPath(cx);for(int s=0;s<=4;s++){double t=(k+s/4.)*M_PI/36;CGFloat X=x+cos(t)*(a+9),Y=y+sin(t)*(b+9);s?CGContextAddLineToPoint(cx,X,Y):CGContextMoveToPoint(cx,X,Y);}ink(HEX(0x3b2414,.75),4);CGContextStrokePath(cx);}
    if(RP.small){                                           // 名字写在像旁边，朝着当中的图。长的在间隔号后头断行，不把字挤小
        const CGFloat e=foe?x-a-20:x+a+20,room=(foe?e-CGRectGetMaxX(PLATE):PLATE.origin.x-e)-20;const int al=foe?R_:L_;NSArray *part=[@(p->name[foe]) componentsSeparatedByString:@"·"];NSMutableArray *line=nil;CGFloat z=30;
        for(;z>=17;z--){line=[NSMutableArray new];NSString *l=@"";int ok=1;for(NSUInteger i=0;i<part.count;i++){NSString *q=i+1<part.count?[part[i] stringByAppendingString:@"·"]:part[i];if(l.length&&widthOf([l stringByAppendingString:q],BRUSH,z)>room){[line addObject:l];l=@"";}l=[l stringByAppendingString:q];ok&=widthOf(l,BRUSH,z)<=room;}[line addObject:l];if(ok&&line.count*z*1.16+(p->from[foe][0]?25:0)<=PLATE.size.height+8)break;}
        CGFloat q=y-(line.count*z*1.16+(p->from[foe][0]?25:0))/2+z*.86;for(NSString *l in line){text(l,e,q,BRUSH,z,INK,al);q+=z*1.16;}if(p->from[foe][0])fit(@(p->from[foe]),e,q-z*.86+20,KAI,20,SEPIA,al,room);return;}
    fit(@(p->name[foe]),x,y+b+58,BRUSH,33,INK,C_,262);if(p->from[foe][0])fit(@(p->from[foe]),x,y+b+88,KAI,20,SEPIA,C_,270);
}
static void drawTitle(const SVReport *p){
    NSString *t=p->wiped?@"全军覆没":p->fort&&p->result==1?F(@"攻下%@",@(p->name[1])):p->result==1?p->how==3?@"得胜":@"大捷":p->result==2?@"战败":p->result?@"两军脱离":@"脱离战斗";CGFloat z=RP.small?52:t.length>5?88:104,g=RP.small?8:t.length<3?34:12,w=-g,c=RP.small?RP.w/2:960;const CGFloat base=RP.small?56:148;Ink k=p->result==1?HEX(0x8f2015,1):HEX(0x2b2320,1);   // 只有得胜才用朱字
   
    for(NSUInteger i=0;i<t.length;i++)w+=widthOf([t substringWithRange:NSMakeRange(i,1)],BRUSH,z)+g;CGFloat x=c-w/2;for(NSUInteger i=0;i<t.length;i++)x+=text([t substringWithRange:NSMakeRange(i,1)],x,base,BRUSH,z,k,L_)+g;
    for(int s=-1;s<2;s+=2)flourish(c+s*(w/2+(RP.small?90:130)),base-(RP.small?18:32),RP.small?120:180,HEX(0x5b3a1e,.75));
    text(F(@"%@　%@　%@",@(p->place),dateSaid(p->day),geo(p->x*16,p->y*16)),c,RP.small?84:198,KAI,RP.small?20:23,UMBER,C_);
}
static void drawRoll(const SVReport *p,int foe){            // 逐船：什么船、剩多少、下场
    CGFloat x=foe?1010:236,x2=foe?1684:910,y=626,step=36;if(RP.small){x=foe?RP.w/2+20:46;x2=foe?RP.w-46:RP.w/2-20;y=RP.roll;step=33;}text(foe?@"敌方":@"我方",x,y,BRUSH,31,INK,L_);int all=0,left=0,tow=0;for(int i=0;i<p->n;i++)if(p->ship[i].foe==foe){all++;left+=!p->ship[i].fate;tow|=foe&&p->ship[i].tow;}
    const int fort=foe&&p->fort,rows=all+fort+tow+(!foe&&p->allies);      // 对面是一座炮台，也许还有出来守的船队
    if(RP.small)step=MAX(step,MIN(44,(RP.h-122-(y+46))/7));if(rows>1)step=MIN(step,((RP.small?RP.h-116:846)-(y+46))/(rows-1));      // 行多了收一收行距，末一行总落在缴获那条横线上头：敌船满五条、又有拖走的，从前那句话被切掉大半（2026-12-29）
    const CGFloat f=RP.small?MIN(1,step/26):1;              // 矮屏手机上行最多的时候，字跟着收一点，免得上下行咬住
    text(fort?all?F(@"岸防炮台一座，来船 %d 艘",all):@"岸防炮台一座":foe?F(@"来船 %d 艘",all):left==all?F(@"%d 艘都在",all):left?F(@"%d 艘，余 %d 艘",all,left):F(@"%d 艘，一艘不剩",all),x2,y-1,KAI,21,UMBER,R_);rule(x,y+13,x2,y+13,HEX(0x5b3a1e,.6),1.2);y+=46;
    if(fort){
        CGFloat a=x+text(F(@"%@炮台",@(p->name[1])),x,y,KAI,23*f,INK,L_),b=x2;if(p->result==1){b-=text(@"归降",b,y,BRUSH,27*f,RED,R_)+22;}b-=text(F(@"%d/%d",p->arms,p->armsWas),b,y+1,NUM,22*f,INK,R_);b-=text(@"武装 ",b,y,KAI,19*f,SEPIA,R_);leader(a+14,b-12,y-6);y+=step;
    }
    for(int i=0;i<p->n;i++){const SVHand *h=&p->ship[i];if(h->foe!=foe)continue;static NSString *const W[4]={@"",@"沉没",@"被俘",@"走脱"};int gone=h->fate==1||h->fate==2;
        if(h->lead)text(@"旗舰",x,y,BRUSH,24*f,RED,L_);CGFloat a=x+58,b=x2;
        if(h->fate){b-=text(h->tow?@"拖走":W[h->fate],b,y,BRUSH,27*f,gone?RED:UMBER,R_);if(h->fell>0){b-=22;b-=text(F(@"折 %d 人",h->fell),b,y,KAI,19*f,SEPIA,R_);}}
        else{b-=text(F(@"%d/%d",h->hp,h->cap),b,y+1,NUM,22*f,h->hp*2<h->cap?RED:INK,R_);b-=text(@"耐久 ",b,y,KAI,19*f,SEPIA,R_);if(h->fell>0){b-=22;b-=text(F(@"折 %d 人",h->fell),b,y,KAI,19*f,SEPIA,R_);}}
        a+=fit(hullSaid(h->hull),a,y,KAI,23*f,gone?HEX(0x7a5937,.85):INK,L_,b-a-10);
        leader(a+14,b-12,y-6);y+=step;}
    if(tow)fit(p->towSeen?@"拖走的船跟在船队后头，开进有造船厂的城，就停进船坞。":@"拖走的船有人押着，等你开进有造船厂的城，就停进船坞。",x2,y-3,KAI,20*f,SEPIA,R_,x2-x);
    if(!foe&&p->allies){                                    // 友军合写一行
        CGFloat a=x+text(@"同盟",x,y,BRUSH,24*f,HEX(0x2f5a3c,1),L_);a=x+58;const CGFloat e=x2-(!RP.small&&y>826?28:0);a+=text(F(@"%@的船队",@(p->ally)),a,y,KAI,23*f,INK,L_);CGFloat b=e-text(p->allySunk?F(@"%d 艘，余 %d 艘",p->allies,p->allies-p->allySunk):F(@"%d 艘都在",p->allies),e,y,KAI,21*f,p->allySunk?RED:UMBER,R_);leader(a+14,b-12,y-6);
    }
}
static CGFloat tally(NSString *k,NSString *v,NSString *u,CGFloat x,CGFloat y,int bad){text(k,x,y-46,KAI,21,SEPIA,C_);CGFloat w=widthOf(v,NUM,42)+widthOf(u,KAI,21)+8,a=x-w/2;a+=text(v,a,y,NUM,42,bad?RED:INK,L_)+8;text(u,a,y-2,KAI,21,UMBER,L_);return w;}
static NSString *emptyHanded(const SVReport *p){            // 没有缴获时写什么
    NSString *s=p->wiped?@"回到上次出海的时候":p->result==1?p->how==3?@"敌旗舰走脱，没有缴获":@"没有缴获":p->result==2?F(@"%@接任旗舰",hullSaid(p->heir)):@"各自收队，没有缴获";if(p->fort&&p->result!=2&&!p->wiped)s=p->result==1?@"炮台降旗":@"炮台没有攻下";return s;
}
static void drawTaken(const SVReport *p,double count){
    if(RP.small){                                           // 手机：左边缴获，赔偿金写在底下一行；三样数居中；火漆和「继续航行」并排在右下角，跟数字之间留一截空
        NSString *fallen=p->saved?F(@"折损，保下 %d",p->saved):@"我方折损",*const K[3]={@"补进水粮",@"俘虏入伙",fallen},*const V[3]={num(p->casks),F(@"%d",p->joined),F(@"%d",p->fallen)},*const N[3]={@"桶",@"人",@"人"};const int any=p->gold||p->casks||p->joined||p->paid;
        CGFloat e=RP.w-340;const CGFloat y=RP.h-36,gap=RP.w<1050?24:RP.w<1200?40:64;rule(46,RP.h-106,RP.w-330,RP.h-106,HEX(0x5b3a1e,.45),1);      // 从火漆左边往回排，三样数各占各的宽，中间留一样的空
        for(int k=2;k>=(any?0:2);k--){const CGFloat v=widthOf(V[k],NUM,38)+7+widthOf(N[k],KAI,20),w=MAX(v,MIN(112,widthOf(K[k],KAI,21))),c=e-w/2;fit(K[k],c,y-44,KAI,21,SEPIA,C_,112);CGFloat a=c-v/2;a+=text(V[k],a,y,NUM,38,k==2&&p->fallen>0?RED:INK,L_)+7;text(N[k],a,y-2,KAI,20,UMBER,L_);e-=w+gap;}
        const CGFloat room=e+gap-28-46;
        if(any){NSString *v=num((long long)(p->gold*count+.5)),*all=num(p->gold);CGFloat z=46;while(z>24&&widthOf(@"缴获",KAI,21)+widthOf(all,NUM,z)+widthOf(@"金币",BRUSH,26)+18>room)z--;      // 照最后的数定大小，滚着的时候不跳
            NSString *more=p->extra&&p->paid?F(@"珍宝添 %@，赔偿金 %@",num(p->extra),num(p->paid)):p->extra?F(@"珍宝添 %@",num(p->extra)):p->paid?F(@"另有赔偿金 %@",num(p->paid)):nil;const CGFloat y1=more?RP.h-64:RP.h-46;
            CGFloat a=46+text(@"缴获",46,y1-2,KAI,21,SEPIA,L_)+10;a+=text(v,a,y1+2,NUM,z,HEX(0x8f2015,1),L_)+8;text(@"金币",a,y1-1,BRUSH,26,INK,L_);if(more)fit(more,46,RP.h-32,KAI,20,UMBER,L_,room);
        }else fit(emptyHanded(p),46,RP.h-48,BRUSH,34,INK,L_,room);
        return;
    }
    rule(236,858,1684,858,HEX(0x5b3a1e,.45),1);CGFloat y=948;
    if(p->gold||p->casks||p->joined||p->paid){
        CGFloat x=520;text(@"缴获",x,y-46,KAI,21,SEPIA,C_);NSString *v=num((long long)(p->gold*count+.5));CGFloat w=widthOf(v,NUM,66)+widthOf(@"金币",BRUSH,30)+12,a=x-w/2;a+=text(v,a,y+14,NUM,66,HEX(0x8f2015,1),L_)+12;text(@"金币",a,y+10,BRUSH,30,INK,L_);
        NSString *from=p->gold&&p->purse[0]?F(@"取自%@",@(p->purse)):@"";if(p->extra)from=F(from.length?@"%@，另添 %@":@"%@另添 %@",from,num(p->extra));if(p->paid)from=F(from.length?@"%@，另有赔偿金 %@":@"%@另有赔偿金 %@",from,num(p->paid));if(from.length)text(from,x,y+46,KAI,20,SEPIA,C_);
        tally(@"补进水粮",num(p->casks),@"桶",1180,y,0);tally(@"俘虏入伙",F(@"%d",p->joined),@"人",1390,y,0);tally(@"我方折损",F(@"%d",p->fallen),@"人",1590,y,p->fallen>0);if(p->saved)text(F(@"保下 %d 人",p->saved),1590,y+46,KAI,20,SEPIA,C_);
    }else{
        fit(emptyHanded(p),500,y,BRUSH,38,INK,C_,520);
        tally(@"我方折损",F(@"%d",p->fallen),@"人",1420,y,p->fallen>0);if(p->saved)text(F(@"保下 %d 人",p->saved),1420,y+46,KAI,20,SEPIA,C_);
    }
}
static void drawSeal(const SVReport *p){
    CGPoint c=sealAt();CGImageRef m=art(@"hero/seal.png");CGFloat h=RP.small?92:156,w=h*410/520;CGRect r=CGRectMake(c.x-w/2,c.y-h/2,w,h);CGContextSaveGState(cx);lift(6,14,.55);CGContextBeginTransparencyLayer(cx,NULL);CGContextSetShadowWithColor(cx,CGSizeZero,0,NULL);image(m,r);
    if(p->result==2){CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill(HEX(0x0c0a0c,.80));CGContextFillRect(cx,r);}   // 报丧的信用黑火漆
    CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
    NSString *t=p->wiped?@"重新出海":@"继续航行";CGFloat k=widthOf(t,BRUSH,29)+44;CGRect g=RP.small?CGRectMake(c.x+50,c.y-22,k,44):CGRectMake(c.x-k/2,c.y+86,k,44);groove(g,hot(36));SVHit t_=press(onSheet(CGRectUnion(r,CGRectInset(g,-10,-6))),36,"\r");publish(&reportHit,&nReport,&t_,1);text(t,CGRectGetMidX(g),CGRectGetMidY(g)+10,BRUSH,29,RED,C_);
}
static void drawReport(const SVReport *p,int k,double count){switch(k){case SR_SHEET:drawSheet();break;case SR_TITLE:drawTitle(p);break;case SR_PLATE:drawPlateOf(p);break;case SR_FACES:drawFace(p,0);drawFace(p,1);break;case SR_MINE:case SR_THEIRS:drawRoll(p,k==SR_THEIRS);break;case SR_TAKEN:drawTaken(p,count);break;default:drawSeal(p);}}
CGImageRef sv_report(const SVReport *p,int k,double count,double scale){
    return paint(partOf(k),scale*RP.u,^{drawReport(p,k,count);});
}
// ---------- 升级的小纸签 ----------
// 圆头像、名字、升到几级，底下一行写真涨了什么；没涨的不写。more 不是 0 的那张不带人，写“还有几位也升级了”。何时出、摆哪儿在 risen.inc
#include "../../../ui/logbook/bustface.h"
static NSString *risenSaid(const CoreRisen *r){NSMutableString *s=[NSMutableString new];for(int i=0;i<6&&r->what[i][0];i++)[s appendFormat:@"%@%@ +%d",i?@"　":@"",@(r->what[i]),r->gain[i]];return s;}
static CGFloat risenWide(const CoreRisen *r){const CGFloat a=widthOf(@(r->name),KAI,25)+22+widthOf(F(@"升到 %d 级",r->level),KAI,25),b=widthOf(risenSaid(r),KAI,19);return 74+MAX(a,b)+22;}
double sv_risenWide(const CoreRisen *r){return risenWide(r);}
CGImageRef sv_risen(const CoreRisen *r,int more,double wide,double k,CGSize *size){
    const CGFloat h=66,face=52,x=74;NSString *name=more?F(@"还有 %d 位也升级了",more):@(r->name),*up=more?@"":F(@"升到 %d 级",r->level),*got=more?@"":risenSaid(r);const int one=!got.length;
    const CGFloat gap=widthOf(name,KAI,25)+(more?0:22),w=more?widthOf(name,KAI,23)+44:wide,tall=more?46:h,m=20;*size=CGSizeMake(w+2*m,tall+2*m);
    return paint(CGRectMake(-m,-m,w+2*m,tall+2*m),k,^{
        slip(CGRectMake(0,0,w,tall),1);
        if(more){text(name,w/2,31,KAI,23,INK,C_);return;}
        const CGRect o=CGRectMake(11,7,face,face);CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddEllipseInRect(cx,o);CGContextClip(cx);ramp(o,HEX(0xd9bd86,1),HEX(0x9a7443,1),0);
        const int b=r->bust;CGImageRef a=b>=0&&b<BUST_FACES?art(F(@"bust/%03d.webp",b)):NULL;
        if(a){const CGFloat W=CGImageGetWidth(a),H=CGImageGetHeight(a),s=BUSTFACE[b][2]*W/1000*1.85,q=face/s;image(a,CGRectMake(CGRectGetMidX(o)-BUSTFACE[b][0]*W/1000*q,o.origin.y+(s*.55-BUSTFACE[b][1]*H/1000)*q,W*q,H*q));}
        CGContextRestoreGState(cx);ink(HEX(0xb08242,1),2.2);CGContextStrokeEllipseInRect(cx,o);
        const CGFloat y=one?42:32;text(name,x,y,KAI,25,WINE,L_);text(up,x+gap,y,KAI,25,INK,L_);if(!one)text(got,x,56,KAI,19,LEAF,L_);
    });
}
// 一句话的小纸签，式样同上头“还有几位”那张：城里没存上时挂着，见 risen.inc 的 unsavedShow
CGImageRef sv_saidSlip(NSString *s,double k,CGSize *size){const CGFloat w=widthOf(s,KAI,23)+44,h=46,m=20;*size=CGSizeMake(w+2*m,h+2*m);return paint(CGRectMake(-m,-m,w+2*m,h+2*m),k,^{slip(CGRectMake(0,0,w,h),1);text(s,w/2,31,KAI,23,INK,C_);});}
