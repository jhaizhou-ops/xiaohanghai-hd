// 构件：全部界面共用的一套「航海手记」——
//   leaf   羊皮纸牌（城镇底条按钮的同一算法，任意大小现算，带缓存）
//   bed    台面：深棕皮＋上下铜轨＋两端绿松石饰      band  鸢尾花条：标题、按键条、提示
//   plaque 绿松石匾额                                 sheet 羊皮纸页：铜框，大页四角有花饰
//   knob   键帽：铜圈、青绿珐琅、米字，放在皮上纸上都看得清
#include "../../play/shells/keel.h"
static void cast(NSString *n,CGRect r){image(art([@"kit/" stringByAppendingString:n]),r);}
static void turned(NSString *n,CGRect r,int fx,int fy){CGContextSaveGState(cx);CGContextTranslateCTM(cx,CGRectGetMidX(r),CGRectGetMidY(r));CGContextScaleCTM(cx,fx?-1:1,fy?-1:1);cast(n,CGRectMake(-r.size.width/2,-r.size.height/2,r.size.width,r.size.height));CGContextRestoreGState(cx);}
static Ink inkOn(int st){return st==1?HEX(0x832318,1):st==2?HEX(0x41291c,.40):HEX(0x3a2318,1);}   // 牌上的字：平时墨色，选中朱红，不能用时变淡
static const uint8_t *vellum(void){                         // 羊皮纸海图的像素，供牌面取色
    static uint8_t *p;if(!p){p=calloc(1920*1080,4);CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(p,1920,1080,8,1920*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGImageRef m=paper();if(m)CGContextDrawImage(c,CGRectMake(0,0,1920,1080),m);CGContextRelease(c);CGColorSpaceRelease(s);}return p;
}
static float leafEdge(float u,float v,float a,float b,float k){float t=fabsf(v),x=a-fabsf(u)-3.45f*k*fmaxf(0,1-t*t/(b*b*.968f)),y=b-t;return fminf(fminf(x,y),.7071f*(x+y-4.1f*k))/k;}
enum{LEAF_PAD=12};
static CGImageRef leafImage(int w,int h,int st,int kind){    // 尺寸含下沿厚度，四周另留 12 像素放影子
    static NSCache *all;if(!all){all=larder();all.countLimit=240;}NSNumber *id_=@((long long)w<<32|h<<8|st<<4|kind);id v=[all objectForKey:id_];if(v)return lent(v);
    int W=w+2*LEAF_PAD,H=h+2*LEAF_PAD;uint8_t *o=malloc(W*H*4);const uint8_t *paper=vellum();float k=h<34?.6f:h<48?.78f:1,b=(h-5*k)/2,a=w/2.f;int sx=(kind*263+w*3)%700+60,sy=(kind*157+h*5)%500+80;   // k：小牌的铜边按比例收细
    float depth=(st==1?6:4)*k,lift_=st==1?-1.5f*k:0;
    dispatch_apply(H,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t j){for(int i=0;i<W;i++){
        float s[4]={0};
        for(int q=0;q<9;q++){
            float u=i+(q%3+.5f)/3-LEAF_PAD-a,y=j+(q/3+.5f)/3-LEAF_PAD-b-lift_,d=leafEdge(u,y,a,b,k),e=leafEdge(u,y-depth,a,b,k),g=leafEdge(u-1.3f,y-depth-2,a,b,k);
            float c[4]={0,0,0,0};if(g>-7)c[3]=.62f*fminf(1,fmaxf(0,1+g/7));
            unsigned hx=0;int solid=0;if(e>=-.9f){solid=1;hx=e>=2.4f?0x60341d:e>=1.4f?0xae7742:e>=.4f?0x77462a:0x22150e;}
            if(d>=-.66f){solid=1;int light=y<0;
                if(d<3.44f){hx=d>3.1f?0x472513:d>2?0x774821:d>1?(light?0xfae0a3:0xe4b875):d>.2f?0xac7740:0x392111;float m=.95f+.08f*cosf(.027f*u)+.04f*sinf(.1f*u)+.16f*(fabsf(u)>a-8?-u/a:-y/b)+(st==1?.19f:0);for(int n=0;n<3;n++)c[n]=(hx>>(16-8*n)&255)/255.f*m;}
                else{int X=(int)(sx+(u+a)*1.15f)%1900,Y=(int)(sy+(y+b)*1.25f)%1060;const uint8_t *z=paper+(Y*1920+X)*4;static const float T[3]={.93f,.91f,.885f};float stain=expf(-(d-3.4f)*k*.12f),m=1.01f-.04f*y/b-.10f*stain;if(d<4.5f)m*=light?1.1f:.87f;
                    for(int n=0;n<3;n++){{static const float M[3]={.93f,.83f,.65f};c[n]=(z[n]/255.f*.55f+M[n]*.45f)*T[n]*m;}if(st==1)c[n]=c[n]*1.05f+(n==0?.035f:n==1?.022f:0);if(st==2)c[n]=c[n]*.61f+.045f;}}
                hx=0;}
            if(solid){if(hx)for(int n=0;n<3;n++)c[n]=(hx>>(16-8*n)&255)/255.f*(st==2?.85f:1);c[3]=1;}
            for(int n=0;n<4;n++)s[n]+=fminf(1,fmaxf(0,c[n]));
        }
        for(int n=0;n<4;n++)o[(j*W+i)*4+n]=(uint8_t)(s[n]/9*255+.5f);
    }});
    CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(o,W,H,8,W*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGImageRef m=CGBitmapContextCreateImage(c);CGContextRelease(c);CGColorSpaceRelease(s);free(o);v=CFBridgingRelease(m);if(v)[all setObject:v forKey:id_];return lent(v);
}
static void plate(CGRect r,int st){int x=(int)lround(r.origin.x),y=(int)lround(r.origin.y),w=(int)lround(r.size.width),h=(int)lround(r.size.height);if(w<12||h<12)return;image(leafImage(w,h,st,(x/61+y/43)%8),CGRectMake(x-LEAF_PAD,y-LEAF_PAD,w+2*LEAF_PAD,h+2*LEAF_PAD));}   // st：0 平时 1 选中 2 不能用
static void seal(CGFloat x,CGFloat y,CGFloat d){CGContextSaveGState(cx);path(CGRectMake(x-d*.46,y-d*.46,d*.92,d*.92),d*.46);CGContextClip(cx);part(art(@"bar.png"),CGRectMake(981,163,28,28),CGRectMake(x-d/2,y-d/2,d,d));CGContextRestoreGState(cx);}
static CGFloat spaced(NSString *s,CGFloat x,CGFloat y,CGFloat size,CGFloat gap,Ink c){   // 行书、居中、带字距，字下垫一道亮边，像印在纸上
    CGFloat w=-gap;for(NSUInteger i=0;i<s.length;i++)w+=widthOf([s substringWithRange:NSMakeRange(i,1)],BRUSH,size)+gap;CGFloat at=x-w/2;
    for(NSUInteger i=0;i<s.length;i++){NSString *q=[s substringWithRange:NSMakeRange(i,1)];text(q,at+.8,y+1.1,BRUSH,size,HEX(0xffefa8,.35*c.a),L_);at+=text(q,at,y,BRUSH,size,c,L_)+gap;}return w;
}
static void leaf(CGRect r,int st,NSString *s,CGFloat size){ // 带字的牌：选中时朱红字、火漆章、字下一道朱线，与城镇底条一致
    plate(r,st);CGFloat gap=s.length<3?size*.21:s.length<4?size*.11:size*.05,m=CGRectGetMidX(r),y=r.origin.y+(r.size.height-5)/2,lim=r.size.width-24;while(size>12&&s.length*(size+gap)>lim){size-=.5;gap*=.9;}
    CGFloat w=s.length*(size+gap);int wax=st==1&&r.size.height>=44&&r.size.width-w>70;if(wax)m-=11;
    spaced(s,m,y+size*.36,size,gap,inkOn(st));if(st==1){CGFloat b=y+size*.56;for(int k=0;k<2;k++)rule(m-w/2,b+k*.8,m+w/2,b+k*.5,HEX(0x9a321f,.55),1);}
    if(wax)seal(MIN(CGRectGetMaxX(r)-24,m+w/2+28),y+1,26);
}
static void stud(CGFloat x,CGFloat y,CGFloat r){CGRect o=CGRectMake(x-r,y-r,r*2,r*2);box(CGRectInset(o,-1,-1),r+1,HEX(0x2a180c,.85));CGContextSaveGState(cx);path(o,r);CGContextClip(cx);part(art(@"kit/rivet.png"),CGRectMake(1.5,1.5,11,11),o);CGContextRestoreGState(cx);}
static void bed(CGRect r,int ends){                         // 台面。两端各一枚绿松石饰，圆心压在边线上；ends：1 左 2 右
    CGFloat x=r.origin.x,y=r.origin.y,w=r.size.width,h=r.size.height;CGContextSaveGState(cx);lift(4,12,.6);box(r,3,HEX(0x24140b,1));CGContextRestoreGState(cx);
    CGImageRef m=art(@"kit/bed.png");CGContextSaveGState(cx);CGContextClipToRect(cx,r);for(CGFloat a=floor(x/150)*150;a<x+w;a+=150){part(m,CGRectMake(0,0,150,9),CGRectMake(a,y,150.5,9));part(m,CGRectMake(0,9,150,69),CGRectMake(a,y+9,150.5,h-19));part(m,CGRectMake(0,78,150,10),CGRectMake(a,y+h-10,150.5,10));}CGContextRestoreGState(cx);
    for(int k=0;k<2;k++)if(ends>>k&1){CGFloat a=k?x+w:x,c=y+h/2;for(int s=0;s<2;s++){CGFloat b=s?y+h-4:y+4;rule(a,b,a,c,HEX(0x5d3a1a,1),4.7);rule(a-.6,b,a-.6,c,HEX(0xe7c18a,1),1.6);stud(a,b,6.4);}
        cast(k?@"bossR.png":@"bossL.png",CGRectMake(k?a-17:a-20,c-29,37,58));}
}
static void post(CGFloat x,CGFloat y,CGFloat h){rule(x,y-h/2,x,y+h/2,HEX(0x180d09,1),1.6);rule(x+1.2,y-h/2+1,x+1.2,y+h/2-1,HEX(0xa67b47,.5),1);stud(x,y,4.4);}
static void boss(CGFloat x,CGFloat y,CGFloat d){CGRect o=CGRectMake(x-d/2,y-d/2,d,d);CGContextSaveGState(cx);lift(2,5,.7);box(o,d/2,HEX(0x2a180c,1));CGContextRestoreGState(cx);CGContextSaveGState(cx);path(o,d/2);CGContextClip(cx);part(art(@"kit/gemL.png"),CGRectMake(30,44,41,41),o);CGContextRestoreGState(cx);}
static void band(CGRect r){                                 // 花条：两端鸢尾探出框外
    CGFloat k=r.size.height/38,x=r.origin.x,y=r.origin.y,w=r.size.width,h=44*k,t=y-3*k,e=36*k;CGContextSaveGState(cx);lift(3,9,.55);box(CGRectInset(r,4,2),3,HEX(0x24140b,1));CGContextRestoreGState(cx);
    CGFloat a=x+e-16*k,b=x+w-e+16*k;CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(a-1,t,b-a+2,h));for(CGFloat q=a-1;q<b+1;q+=440*k)cast(@"fleurM.png",CGRectMake(q,t,440*k+.6,h));CGContextRestoreGState(cx);
    cast(@"fleurL.png",CGRectMake(x-16*k,t,e,h));cast(@"fleurR.png",CGRectMake(x+w-e+16*k,t,e,h));
}
static void plaque(CGRect r,int crest){                     // 匾额：绿松石圆心压在 r 的左右边线上
    CGFloat k=r.size.height/80,x=r.origin.x,y=r.origin.y-26*k,w=r.size.width,h=130*k,l=132*k,a=x-50*k,b=x+w+50*k-l;CGContextSaveGState(cx);lift(4,12,.55);box(CGRectInset(r,6,3),3,HEX(0x24140b,1));CGContextRestoreGState(cx);
    CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(a+l-1,y,b-a-l+2,h));int odd=0;for(CGFloat q=a+l-1;q<b+1;q+=52*k,odd^=1)turned(@"gemM.png",CGRectMake(q,y,52*k+.6,h),odd,0);CGContextRestoreGState(cx);
    cast(@"gemL.png",CGRectMake(a,y,l,h));cast(@"gemR.png",CGRectMake(b,y,l,h));if(crest)cast(@"crest.png",CGRectMake(x+w/2-70*k,y,140*k,28*k));
}
static void frame(CGRect r,CGFloat k,int corners){          // 铜框骑在 r 的边线上；corners：1 上两角 2 下两角
    CGFloat x=r.origin.x,y=r.origin.y,w=r.size.width,h=r.size.height,o=20*k,z=30*k;CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(x-o,y-o,w+2*o,h+2*o));
    cast(@"railL.png",CGRectMake(x-o,y-3*k,z,h+6*k));cast(@"railR.png",CGRectMake(x+w-z+o,y-3*k,z,h+6*k));cast(@"railT.png",CGRectMake(x-6*k,y-22*k,w+12*k,z));cast(@"railB.png",CGRectMake(x-6*k,y+h-9*k,w+12*k,z));CGContextRestoreGState(cx);
    CGFloat c=100*k,p=21*k,q=23*k;for(int n=0;n<4;n++)if(corners>>(n/2)&1)turned(@"corner.png",CGRectMake(n&1?x+w-c+p:x-p,n/2?y+h-c+q:y-q,c,c),n&1,n/2);
}
static void leafy(CGRect r){                                // 羊皮纸面
    CGContextSaveGState(cx);CGContextClipToRect(cx,r);CGFloat k=MAX(.94,MAX(r.size.width/1920,r.size.height/1080));image(paper(),CGRectMake(CGRectGetMaxX(r)-1920*k,r.origin.y,1920*k,1080*k));fill(HEX(0xecd7a6,.66));CGContextFillRect(cx,r);
    CGFloat e=MIN(56,r.size.height*.3);ramp(CGRectMake(r.origin.x,r.origin.y,e,r.size.height),HEX(0x8f6231,.42),HEX(0x8f6231,0),1);ramp(CGRectMake(CGRectGetMaxX(r)-e,r.origin.y,e,r.size.height),HEX(0x8f6231,0),HEX(0x8f6231,.42),1);
    ramp(CGRectMake(r.origin.x,r.origin.y,r.size.width,e*.7),HEX(0x8f6231,.34),HEX(0x8f6231,0),0);ramp(CGRectMake(r.origin.x,CGRectGetMaxY(r)-e,r.size.width,e),HEX(0x8f6231,0),HEX(0x8f6231,.42),0);CGContextRestoreGState(cx);
}
static CGFloat girth(CGRect r){return MAX(.36,MIN(.62,MIN(r.size.width,r.size.height)/760));}
static void page_(CGRect r,int corners){r=YR(r);const CGFloat was=tightK;tightK=1;CGContextSaveGState(cx);lift(8,26,.6);box(r,3,HEX(0xd9bf8a,1));CGContextRestoreGState(cx);leafy(r);frame(r,girth(r),corners);tightK=was;}
static void sheet(CGRect r){page_(r,r.size.width>=300&&r.size.height>=190?3:0);}
static void hung(CGRect r){page_(r,2);}                     // 挂在匾额下面的牌：上沿被匾额卷草压着，只留下两角
static void hide(CGRect r,CGFloat q){                       // 皮面：q>=5 且够大时用整套铜框，小的只描双线
    CGContextSaveGState(cx);path(r,q);CGContextClip(cx);image(art(@"hide.jpg"),CGRectMake(r.origin.x-60,r.origin.y-30,MAX(1100,r.size.width+80),MAX(MAX(1100,r.size.width+80)*.5625,r.size.height+60)));fill(HEX(0x2c180d,.42));CGContextFillRect(cx,r);
    ramp(r,HEX(0xffffff,.05),HEX(0x0c0502,.30),0);CGContextRestoreGState(cx);
    if(r.size.width>=300&&r.size.height>=190)frame(r,girth(r),3);else{rim(CGRectInset(r,-1,-1),q,HEX(0x24140b,1),3.4);rim(r,q,HEX(0xac7740,1),2.4);rim(CGRectInset(r,.6,.6),q,HEX(0xf0d398,1),1);rim(CGRectInset(r,3,3),q,HEX(0x4a2813,1),1);}
}
static void leather(CGRect r,CGFloat q){if(r.size.width>=150&&r.size.height<=74){band(r);return;}CGContextSaveGState(cx);lift(3,9,.6);box(r,q,HULL);CGContextRestoreGState(cx);hide(r,q);}
static void cap(NSString *k,CGFloat x,CGFloat y,CGFloat z,CGFloat h){  // 键帽：单字母圆形，字多就加宽
    y=YY(y);CGFloat was=tightK;tightK=1;
    CGFloat w=capWide(k,z,h);CGRect r=CGRectMake(x-w/2,y-h/2,w,h);CGContextSaveGState(cx);lift(2,5,.6);box(r,h/2,HEX(0x2a180c,1));CGContextRestoreGState(cx);
    CGContextSaveGState(cx);path(CGRectInset(r,1,1),h/2-1);CGContextClip(cx);ramp(r,HEX(0xfae0a3,1),HEX(0x8f5f2c,1),0);CGContextRestoreGState(cx);CGRect o=CGRectInset(r,3.6,3.6);box(CGRectInset(o,-.8,-.8),h/2-2.8,HEX(0x3a210f,1));CGContextSaveGState(cx);path(o,h/2-3.6);CGContextClip(cx);ramp(o,HEX(0x2f7d78,1),HEX(0x0f3c3d,1),0);CGContextRestoreGState(cx);
    text(k,x,y+z*.356,KAI,z,HEX(0xfff1cf,1),C_);tightK=was;
}
static NSString *U(const char*);
// 键名都问输入层（app/input.h）：页面照旧用手柄上的字母点名，画出来是手柄钮、键盘键，还是什么都没有，看此刻在用什么。
// 触屏时左右翻的画箭头，别的不画，旁边的话本身就能点。lead 是键名占的那点地方
static int fingers(void),byTouch(void);                     // layout.h
int hand_act(const char*);const char *hand_word(int);        // app/input.h
static NSString *named(NSString *k){const int a=hand_act(k.UTF8String);return a<0?k:U(hand_word(a));}
static NSString *by(NSString *k,NSString *what){return byTouch()?what:F(@"按 ⟦%@⟧ %@",named(k),what);}      // 句子里提到键：触屏只说做什么
static CGFloat lead(CGFloat w){return byTouch()?0:w;}
static void knob(NSString *k,CGFloat x,CGFloat y){
    if(!byTouch()){k=named(k);cap(k,x,y,k.length>2?13:k.length>1?15:18,30);return;}
    const int s=[k isEqualToString:@"L"]?-1:[k isEqualToString:@"R"]?1:0;if(!s)return;
    cap(@"",x,y,18,38);const CGFloat q=YY(y);CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextMoveToPoint(cx,x-s*3.5,q-8);CGContextAddLineToPoint(cx,x+s*4.5,q);CGContextAddLineToPoint(cx,x-s*3.5,q+8);
    CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextSetLineWidth(cx,3);ink(HEX(0xfff1cf,1),3);CGContextStrokePath(cx);CGContextRestoreGState(cx);
}
static CGFloat key(NSString *k,NSString *what,CGFloat x,CGFloat y){          // 按键提示，右对齐，返回新的右端
    if(byTouch()){const CGFloat h=42,w=MAX(h,widthOf(what,KAI,23)+h*.6);cap(what,x-w/2,y-7,23,h);return x-w-28;}      // 手指：话就写在钮里
    CGFloat w=widthOf(what,KAI,21);text(what,x,y,KAI,21,CREAM,R_);x-=w+10;CGFloat kw=MAX(30,widthOf(named(k),KAI,18)+18);knob(k,x-kw/2,y-7);return x-kw-28;
}
static void head(NSString *s,CGFloat x,CGFloat y,CGFloat x2){CGFloat w=text(s,x,y,KAI,22,HEX(0x5b3a1e,1),L_);rule(x+w+14,y-7,x2-6,y-7,HEX(0x8a6030,.5),1);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x2-4,YY(y-7));CGContextRotateCTM(cx,M_PI_4);RIGID(box(CGRectMake(-3,-3,6,6),0,HEX(0x8a6030,.7));)CGContextRestoreGState(cx);}
static void pair(NSString *k,NSString *v,CGFloat x,CGFloat x2,CGFloat y,Ink c){text(k,x,y,KAI,21,SEPIA,L_);fit(v,x2,y+1,KAI,23,c,R_,x2-x-100);rule(x,y+14,x2,y+14,HEX(0x8a6030,.22),1);}
static NSString *shipArt(int type){return type>100&&type<100+KEEL_ALL?F(@"legend/%s.webp",SHELL[type-100].mesh):F(@"ship/%02d.png",type);}      // 100 往后是船厂卖的新船（play/shells/shells.h）
static NSString *bust(int i){return F(@"bust/%03d.webp",i>=0xd3&&i!=221?0xaa:i);}            // 221：衙门里那位（BUST_YAMEN）
static void faceOf(int b,CGRect r){r=YS(r);const CGFloat was=tightK;tightK=1;box(r,3,HEX(0x6b4a2c,1));ramp(r,HEX(0x9a7446,1),HEX(0x3a2413,1),0);part(art(bust(b)),CGRectMake(174,80,420,420),r);rim(r,3,HEX(0xc89b56,.8),1.2);tightK=was;}
static void rack(int from,int n,int at,int off){           // 底部菜单条：城镇那条原样拿来用，海图上没有「航线图」就从第二格取起
    CGImageRef m=art(@"bar.png");CGFloat x=85,y=964;part(m,CGRectMake(0,0,27,112),CGRectMake(x,y,27,112));
    for(int k=0;k<n;k++){CGRect d=CGRectMake(x+27+201*k,y,k==n-1?189:201,112);part(m,CGRectMake(27+201*(from+k),at==k+1?112:0,k==n-1?189:201,112),d);if(off>>k&1){CGContextSaveGState(cx);path(CGRectMake(d.origin.x+13,y+37,173,57),4);CGContextClip(cx);fill(HEX(0x6d5738,.55));CGContextFillRect(cx,d);CGContextRestoreGState(cx);}}
    image(art(@"plus.png"),CGRectMake(x-3,y+47,37,37));
}
static CGRect rackAt(int k){return CGRectMake(121+201*k,993,182,74);}
static void coin(CGFloat x,CGFloat y,CGFloat r){y=YY(y);CGFloat was=tightK;tightK=1;CGRect o=CGRectMake(x-r,y-r,r*2,r*2);CGContextSaveGState(cx);path(o,r);CGContextClip(cx);ramp(o,HEX(0xffe39a,1),HEX(0xb5762a,1),0);CGContextRestoreGState(cx);rim(o,r,HEX(0x5a3517,1),1);rim(CGRectInset(o,2.5,2.5),r-2.5,HEX(0x7a4c1c,.8),1.2);tightK=was;}
static CGFloat rounded(NSString *s,CGFloat x,CGFloat y,CGFloat h){CGFloat z=h*.62,w=widthOf(s,KAI,z)+h*.9;CGRect r=CGRectMake(x-w/2,y-h/2,w,h);box(r,h/2,WINE);rim(r,h/2,HEX(0xe3bd7c,.8),1.2);text(s,x,y+z*.36,KAI,z,HEX(0xfff3d6,1),C_);return w;}
static void slip(CGRect r,int on){                         // 小纸签：价签、说明
    CGContextSaveGState(cx);lift(3,9,.55);box(r,3,on?HEX(0xfbecc4,1):HEX(0xecd8aa,1));CGContextRestoreGState(cx);CGContextSaveGState(cx);path(r,3);CGContextClip(cx);ramp(r,HEX(0xffffff,.14),HEX(0x8a5a22,.2),0);CGContextRestoreGState(cx);rim(CGRectInset(r,4,4),2,on?HEX(0x9a2a1e,.7):HEX(0x8a6030,.4),on?1.8:1);
}
static void chevron(CGRect r,Ink c);                       // canvas.h：返回的那个尖
static CGFloat homeLeaf=66;                                 // 返回那张小签多宽，手机上按手指放宽
static CGRect homeArt(NSString *s){                        // 返回和页名：左上角同一处，画在 (40,28)。一张小签画着箭头，旁边一张写页名，和 backLeaf、titled 一个样，只是两侧窄一点：用它的几页左边地方小
    const CGRect b=CGRectMake(40,28,homeLeaf,66),r=CGRectMake(CGRectGetMaxX(b)+12,28,widthOf(s,BRUSH,46)+34,66);slip(b,0);chevron(b,WINE);slip(r,0);text(s,r.origin.x+17,76,BRUSH,46,INK,L_);return CGRectUnion(b,r);
}
