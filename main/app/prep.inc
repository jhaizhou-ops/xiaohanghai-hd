// 电脑、安卓头一次打开的准备页，照手机上那一页（ios/loading.inc）：世界海图上一条船从里斯本绕好望角走到长崎，走到哪就是备到哪。船位、航线、港名都是那边的数，按海图原图（2720×1560）的点说
#include <CoreText/CoreText.h>
#include <ImageIO/ImageIO.h>
double prepDone();                                           // 真备到几成，各家外壳自己说：苹果电脑看 pipesDone，别家看手上还有多少活
static const struct{const char *name;CGPoint dot,label;}prepPorts[]={{"里斯本",{994,665},{956,652}},{"好望角",{1131,1021},{1152,986}},{"卡利卡特",{1400,790},{1354,764}},{"马六甲",{1529,839},{1462,806}},{"长崎",{1662,692},{1692,712}}};
static const CGPoint prepWay[]={{988,668},{968,690},{943,738},{944,800},{904,862},{890,932},{916,1004},{985,1036},{1068,1046},{1131,1038},{1206,1020},{1266,1000},{1316,966},{1346,900},{1352,846},{1366,806},{1392,792},{1400,816},{1428,836},{1470,834},{1504,818},{1524,836},{1541,853},{1556,838},{1566,814},{1592,780},{1621,753},{1641,737},{1649,716},{1655,699}};
static id prepPicture(NSString *p){CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:p],NULL);if(!s)return nil;id m=CFBridgingRelease(CGImageSourceCreateImageAtIndex(s,0,NULL));CFRelease(s);return m;}
@interface Prep:NSView{CALayer *ship,*route,*say;std::vector<CGPoint> way;std::vector<double> run;double at,went,turned,k,px,last;CGPoint from;int shown,told;CADisplayLink *beat;BOOL over,asking;NSMutableArray<CALayer*> *row;std::vector<CGRect> spots;void(^pick)(int);CGRect nook;void(^cry)(void);}
@property BOOL second;      // 问的时候第二颗按钮是条备用的路：画成小的、纸色的，不跟头一颗并排抢眼
@property(copy) NSString *what;@property std::atomic<float> *meter;      // 正在做什么；进度看哪个数，平常是备船的
-(void)ask:(NSString*)words picks:(NSArray<NSString*>*)names then:(void(^)(int))go;-(BOOL)tapped:(CGPoint)p;      // 停下来问一句，底下一排可点的，样子照手机那页；words 空着就接着报进度
-(void)corner:(NSString*)name then:(void(^)(void))go;      // 右上角一颗小的，不跟正事抢
@end
@implementation Prep
-(CGPoint)put:(CGPoint)p{return CGPointMake((p.x-from.x)*k,self.bounds.size.height-(p.y-from.y)*k);}
-(CGContextRef)sheet:(CGSize)z CF_RETURNS_RETAINED{CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(NULL,size_t(z.width*px),size_t(z.height*px),8,0,s,CGBitmapInfo(kCGImageAlphaPremultipliedFirst)|kCGBitmapByteOrder32Little);CGColorSpaceRelease(s);CGContextScaleCTM(c,px,px);return c;}
-(void)write:(NSString*)s size:(double)z on:(CALayer*)l alpha:(double)a{[self write:s size:z on:l alpha:a light:NO];}
-(void)write:(NSString*)s size:(double)z on:(CALayer*)l alpha:(double)a light:(BOOL)light{
 static CGFontRef f;if(!f){CGDataProviderRef p=CGDataProviderCreateWithFilename(access("../../app/first.ttf",R_OK)?"../../towns/navigation/fonts/LXGWWenKaiScreen.ttf":"../../app/first.ttf");f=p?CGFontCreateWithDataProvider(p):NULL;if(p)CGDataProviderRelease(p);}if(!f)return;
 CTFontRef t=CTFontCreateWithGraphicsFont(f,z,NULL,NULL);CGColorRef ink=light?CGColorCreateSRGB(.96,.89,.72,a):CGColorCreateSRGB(.21,.12,.06,a);NSAttributedString *o=[[NSAttributedString alloc]initWithString:s attributes:@{(__bridge id)kCTFontAttributeName:(__bridge id)t,(__bridge id)kCTForegroundColorAttributeName:(__bridge id)ink}];CTLineRef n=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)o);
 const double w=ceil(CTLineGetTypographicBounds(n,NULL,NULL,NULL))+12,h=ceil(z*1.5);CGContextRef c=[self sheet:CGSizeMake(w,h)];CGColorRef glow=CGColorCreateSRGB(.97,.90,.70,.8);if(!light)CGContextSetShadowWithColor(c,CGSizeZero,4*px,glow);CGContextSetTextPosition(c,6,h*.3);CTLineDraw(n,c);CGImageRef m=CGBitmapContextCreateImage(c);l.contents=(__bridge id)m;l.bounds=CGRectMake(0,0,w,h);
 CGImageRelease(m);CGContextRelease(c);CGColorRelease(ink);CGColorRelease(glow);CFRelease(n);CFRelease(t);
}
-(double)reached{return at;}-(void)start:(double)a{at=a;shown=told=-1;[self sail];}-(void)away{[beat invalidate];beat=nil;[self removeFromSuperview];}
-(void)setWhat:(NSString*)w{_what=[w copy];told=-1;}           // 换了话，下一拍就重写，不等百分比动
-(instancetype)initWithFrame:(NSRect)f{
 self=[super initWithFrame:f];self.wantsLayer=YES;const double W=f.size.width,H=f.size.height;px=NSScreen.mainScreen.backingScaleFactor;k=W/1000;from=CGPointMake(806,MIN(MAX(836-H/k/2,0),1560-H/k));self.layer.backgroundColor=CGColorCreateSRGB(.93,.86,.67,1);
 CALayer *map=[CALayer layer];map.contents=prepPicture(@"../../ui/logbook/art/chart/7.jpg");map.frame=CGRectMake(-from.x*k,H-(1560-from.y)*k,2720*k,1560*k);[self.layer addSublayer:map];
 // 四角压暗
 {CGContextRef c=[self sheet:CGSizeMake(W/4,H/4)];CGColorSpaceRef g=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);const CGFloat v[8]={.16,.08,.02,0,.16,.08,.02,.62},a[2]={.5,1};CGGradientRef q=CGGradientCreateWithColorComponents(g,v,a,2);CGContextScaleCTM(c,W/4,H/4);CGContextDrawRadialGradient(c,q,CGPointMake(.5,.5),0,CGPointMake(.5,.5),.88,kCGGradientDrawsAfterEndLocation);CGImageRef m=CGBitmapContextCreateImage(c);CALayer *e=[CALayer layer];e.frame=self.bounds;e.contents=(__bridge id)m;[self.layer addSublayer:e];CGImageRelease(m);CGGradientRelease(q);CGColorSpaceRelease(g);CGContextRelease(c);}
 const int n=sizeof prepWay/sizeof *prepWay;auto P=[&](int i){return prepWay[MIN(MAX(i,0),n-1)];};
 for(int i=0;i+1<n;i++)for(int j=0;j<(i+2==n?17:16);j++){const double t=j/16.,a=t*t,b=a*t;auto c=[&](double p,double q,double r,double s){return .5*(2*q+(r-p)*t+(2*p-5*q+4*r-s)*a+(3*q-p-3*r+s)*b);};way.push_back(CGPointMake(c(P(i-1).x,P(i).x,P(i+1).x,P(i+2).x),c(P(i-1).y,P(i).y,P(i+1).y,P(i+2).y)));}
 run.push_back(0);for(size_t i=1;i<way.size();i++)run.push_back(run.back()+hypot(way[i].x-way[i-1].x,way[i].y-way[i-1].y));for(auto &r:run)r/=run.back();
 route=[CALayer layer];route.frame=self.bounds;[self.layer addSublayer:route];shown=-1;
 for(auto &q:prepPorts){CALayer *l=[CALayer layer];[self write:@(q.name) size:15*k on:l alpha:.8];l.position=[self put:q.label];[self.layer addSublayer:l];}
 id art=prepPicture(@"../../ui/logbook/art/ship/04.png");ship=[CALayer layer];ship.contents=art;const double w=78*k;ship.bounds=CGRectMake(0,0,w,w*CGImageGetHeight((__bridge CGImageRef)art)/CGImageGetWidth((__bridge CGImageRef)art));ship.anchorPoint=CGPointMake(.5,.1);[self.layer addSublayer:ship];
 id mark=prepPicture(@"../../ui/logbook/art/scene/logo.png");CALayer *logo=[CALayer layer];logo.contents=mark;const double lw=250*k,lh=lw*CGImageGetHeight((__bridge CGImageRef)mark)/CGImageGetWidth((__bridge CGImageRef)mark);logo.bounds=CGRectMake(0,0,lw,lh);logo.position=CGPointMake((1318-from.x)*k,H-MAX((664-from.y)*k,lh/2+8*k));[self.layer insertSublayer:logo below:ship];
 _what=[NSUserDefaults.standardUserDefaults stringForKey:@"warmPipes"]?@"更新好了，正在备船":@"头一次开船，正在备船";say=[CALayer layer];say.position=[self put:CGPointMake(1439,1025)];[self.layer addSublayer:say];told=-1;turned=-1;
 [self sail];beat=[self displayLinkWithTarget:self selector:@selector(tick:)];[beat addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];return self;
}
-(void)lines{                                               // 虚线是全程，红线是走过的
 CGContextRef c=[self sheet:self.bounds.size];auto go=[&](double to){CGContextBeginPath(c);for(size_t i=0;i<way.size()&&run[i]<=to;i++){const CGPoint p=[self put:way[i]];i?CGContextAddLineToPoint(c,p.x,p.y):CGContextMoveToPoint(c,p.x,p.y);}};CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);
 const CGFloat d[2]={CGFloat(1*k),CGFloat(7*k)};CGContextSetLineDash(c,0,d,2);CGContextSetRGBStrokeColor(c,.24,.13,.06,.55);CGContextSetLineWidth(c,1.6*k);go(1);CGContextStrokePath(c);CGContextSetLineDash(c,0,NULL,0);CGContextSetRGBStrokeColor(c,.55,.13,.07,.95);CGContextSetLineWidth(c,2.6*k);go(at);CGContextStrokePath(c);
 for(auto &q:prepPorts){double near=1e9,when=0;for(size_t i=0;i<way.size();i++){const double e=hypot(way[i].x-q.dot.x,way[i].y-q.dot.y);if(e<near)near=e,when=run[i];}const CGPoint p=[self put:q.dot];const CGRect r=CGRectMake(p.x-3.4*k,p.y-3.4*k,6.8*k,6.8*k);at>=when-.004?CGContextSetRGBFillColor(c,.62,.13,.07,1):CGContextSetRGBFillColor(c,.95,.88,.70,1);CGContextFillEllipseInRect(c,r);CGContextSetRGBStrokeColor(c,.27,.14,.06,1);CGContextSetLineWidth(c,1.4*k);CGContextStrokeEllipseInRect(c,r);}
 CGImageRef m=CGBitmapContextCreateImage(c);route.contents=(__bridge id)m;CGImageRelease(m);CGContextRelease(c);
}
-(void)sail{
 size_t i=std::lower_bound(run.begin(),run.end(),at)-run.begin();i=MIN(MAX(i,size_t(1)),run.size()-1);const double f=(at-run[i-1])/MAX(1e-9,run[i]-run[i-1]);const CGPoint a=way[i-1],b=way[i],p=[self put:CGPointMake(a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f)];const size_t j=MIN(i+10,way.size()-1),h=i>10?i-10:0;const double dx=way[j].x-way[h].x,want=dx>6?-1:dx<-6?1:turned>0?1:-1;
 turned+=(want-turned)*.07;const double side=fabs(turned)<.12?copysign(.12,turned?turned:want):turned;ship.position=CGPointMake(p.x,p.y-1.6*k*sin(went*2.1));ship.transform=CATransform3DScale(CATransform3DMakeRotation(-.045*sin(went*1.55)-.02*sin(went*2.7),0,0,1),side,1,1);
 if(int(at*200)!=shown){shown=int(at*200);[self lines];}if(!asking&&int(at*100+.5)!=told){told=int(at*100+.5);[self write:[NSString stringWithFormat:@"%@　%d%%",_what,told] size:22*k on:say alpha:1];}
}
-(void)tick:(CADisplayLink*)l{      // 进度按真过去的时间追：编得正忙时一秒只画得出一两张，按张算会落后一大截
 const double dt=MIN(.05,MAX(0,l.targetTimestamp-l.timestamp)),t=CACurrentMediaTime(),gone=last?MIN(1,MAX(0,t-last)):dt;last=t;went+=dt;
const double to=over?1:_meter?double(_meter->load()):MIN(.985,prepDone());at=MIN(to,at+MAX(over?.9*gone:0,(to-at)*(1-exp(-gone*(over?5:1.6)))));[CATransaction begin];[CATransaction setDisableActions:YES];[self sail];[CATransaction commit];
}
-(void)ask:(NSString*)words picks:(NSArray<NSString*>*)names then:(void(^)(int))go{
 for(CALayer *l in row)[l removeFromSuperlayer];row=[NSMutableArray new];spots.clear();asking=words!=nil;say.hidden=asking;pick=go;told=-1;if(!words)return;
 // 太长的自己折行：一行不过二十六个字（英文数字算半个），尽量断在标点后面
 NSMutableArray *L=[NSMutableArray new];for(NSString *s in [words componentsSeparatedByString:@"\n"]){NSString *t=s;for(;;){NSUInteger q=0;double n=0;while(q<t.length&&(n+=[t characterAtIndex:q]<0x2e80?.55:1)<=26)q++;if(q>=t.length)break;for(NSUInteger i=q;i>8;i--)if([@"，。！？" rangeOfString:[t substringWithRange:NSMakeRange(i-1,1)]].length){q=i;break;}[L addObject:[t substringToIndex:q]];t=[t substringFromIndex:q];}if(t.length)[L addObject:t];}
 double w=0;for(NSString *s in L){CALayer *l=[CALayer layer];[self write:s size:18*k on:l alpha:1];w=MAX(w,l.bounds.size.width);[row addObject:l];}
 double all=-14*k;NSMutableArray<CALayer*> *B=[NSMutableArray new];for(NSString *n in names){CALayer *b=[CALayer layer],*t=[CALayer layer];const BOOL small=_second&&B.count;[self write:n size:(small?15:20)*k on:t alpha:small?.9:1 light:!small];b.bounds=CGRectMake(0,0,t.bounds.size.width+(small?22:44)*k,(small?30:40)*k);b.backgroundColor=small?CGColorCreateSRGB(.94,.87,.69,.9):CGColorCreateSRGB(.45,.12,.07,1);b.borderColor=small?CGColorCreateSRGB(.45,.30,.16,.6):CGColorCreateSRGB(.70,.52,.26,1);b.borderWidth=(small?.8:1.2)*k;t.position=CGPointMake(b.bounds.size.width/2,b.bounds.size.height/2);[b addSublayer:t];[B addObject:b];all+=b.bounds.size.width+14*k;}w=MAX(w,all);      // 按钮比字宽，纸跟着按钮
 const double line=25*k,h=line*L.count,foot=names.count?56*k:0,cx=[self put:CGPointMake(1439,0)].x,y0=30*k;CALayer *paper=[CALayer layer];paper.frame=CGRectMake(cx-w/2-20*k,y0-12*k,w+40*k,h+foot+24*k);paper.backgroundColor=CGColorCreateSRGB(.94,.87,.69,.95);paper.borderColor=CGColorCreateSRGB(.45,.30,.16,.8);paper.borderWidth=k;[self.layer addSublayer:paper];      // 字底下垫一张纸，不和航路、海岸搅在一起
 for(NSUInteger i=0;i<L.count;i++){row[i].position=CGPointMake(cx,y0+foot+h-line*(i+.5));[self.layer addSublayer:row[i]];}
 double x=cx-all/2;for(CALayer *b in B){const double bw=b.bounds.size.width;b.position=CGPointMake(x+bw/2,y0+20*k);spots.push_back(CGRectInset(CGRectMake(x,y0,bw,40*k),-5*k,-8*k));x+=bw+14*k;[self.layer addSublayer:b];[row addObject:b];}[row addObject:paper];
}
-(void)corner:(NSString*)name then:(void(^)(void))go{
 CALayer *b=[CALayer layer],*t=[CALayer layer];[self write:name size:15*k on:t alpha:.9];nook=CGRectMake(self.bounds.size.width-116*k,self.bounds.size.height-54*k,92*k,34*k);b.frame=nook;b.backgroundColor=CGColorCreateSRGB(.94,.87,.69,.9);b.borderColor=CGColorCreateSRGB(.45,.30,.16,.8);b.borderWidth=k;t.position=CGPointMake(46*k,17*k);[b addSublayer:t];[self.layer addSublayer:b];cry=go;
}
-(BOOL)tapped:(CGPoint)p{if(cry&&CGRectContainsPoint(CGRectInset(nook,-10*k,-10*k),p)){cry();return YES;}for(size_t i=0;i<spots.size();i++)if(CGRectContainsPoint(spots[i],p)){void(^go)(int)=pick;if(go)go(int(i));return YES;}return NO;}
-(void)finish:(void(^)(void))then{over=YES;if(at<.999){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,30*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self finish:then];});return;}[beat invalidate];beat=nil;then();}
@end
