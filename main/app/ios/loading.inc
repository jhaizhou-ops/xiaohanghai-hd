// 头一次打开的准备页：一张世界海图，小船从里斯本绕好望角走到长崎，走到哪就是备到哪（pipesDone，真的进度）。
// 只有装好、更新后头一次打开、而且六成秒里备不完才出来。尺寸都按海图原图（2720×1560）的点说。
#include "../carry_do.h"
@interface Loading:UIView{UILabel *cry;CALayer *sheet,*ship,*spray,*rose;CAShapeLayer *ahead,*gone;NSMutableArray<UILabel*> *names;NSMutableArray<CAShapeLayer*> *dots;UILabel *say;CADisplayLink *beat;std::vector<CGPoint> way;std::vector<double> run;double at,went,turned;CGFloat k;CGPoint from;BOOL over,asking;NSMutableArray<UIView*> *row;void(^pick)(int);CGSize laid;NSString *asked;NSArray<NSString*> *choices;}
-(void)finish:(void(^)(void))then;
@property(nonatomic,copy) NSString *what;@property(nonatomic) std::atomic<float> *meter;      // 正在做什么；进度看哪个数，平常是备船的 pipesDone
-(void)ask:(NSString*)words picks:(NSArray<NSString*>*)names then:(void(^)(int))go;                 // 停下来问一句，底下一排可点的；names 空着就只说话
@end
static const struct{const char *name;CGPoint dot,label;double when;}loadingPorts[]={{"里斯本",{994,665},{956,652},0},{"好望角",{1131,1021},{1152,986},0},{"卡利卡特",{1400,790},{1354,764},0},{"马六甲",{1529,839},{1462,806},0},{"长崎",{1662,692},{1692,712},0}};
static const CGPoint loadingWay[]={{988,668},{968,690},{943,738},{944,800},{904,862},{890,932},{916,1004},{985,1036},{1068,1046},{1131,1038},{1206,1020},{1266,1000},{1316,966},{1346,900},{1352,846},{1366,806},{1392,792},{1400,816},{1428,836},{1470,834},{1504,818},{1524,836},{1541,853},{1556,838},{1566,814},{1592,780},{1621,753},{1641,737},{1649,716},{1655,699}};
static UIFont *loadingFont(CGFloat s){static CGFontRef f;static dispatch_once_t once;dispatch_once(&once,^{CGDataProviderRef p=CGDataProviderCreateWithFilename("../../app/first.ttf");f=p?CGFontCreateWithDataProvider(p):NULL;if(p)CGDataProviderRelease(p);});return f?CFBridgingRelease(CTFontCreateWithGraphicsFont(f,s,NULL,NULL)):[UIFont systemFontOfSize:s];}
@implementation Loading
-(CGPoint)put:(CGPoint)p{return CGPointMake((p.x-from.x)*k,(p.y-from.y)*k);}
-(UILabel*)write:(NSString*)s size:(CGFloat)z{UILabel *l=[UILabel new];l.text=s;l.font=loadingFont(z);l.textColor=[UIColor colorWithRed:.21 green:.12 blue:.06 alpha:1];l.textAlignment=NSTextAlignmentCenter;l.layer.shadowColor=[UIColor colorWithRed:.97 green:.90 blue:.70 alpha:1].CGColor;l.layer.shadowOpacity=.55;l.layer.shadowRadius=4;l.layer.shadowOffset=CGSizeZero;[self addSubview:l];return l;}
-(CAShapeLayer*)line:(UIColor*)c width:(CGFloat)w{CAShapeLayer *l=[CAShapeLayer layer];l.fillColor=nil;l.strokeColor=c.CGColor;l.lineWidth=w;l.lineCap=kCALineCapRound;l.lineJoin=kCALineJoinRound;[self.layer addSublayer:l];return l;}
-(instancetype)initWithFrame:(CGRect)f{
    self=[super initWithFrame:f];self.backgroundColor=[UIColor colorWithRed:.93 green:.86 blue:.67 alpha:1];self.clipsToBounds=YES;self.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    _what=[NSUserDefaults.standardUserDefaults stringForKey:@"warmPipes"]?@"更新好了，正在备船":@"头一次开船，正在备船";      // 换了着色器的更新也要重备一回
    turned=-1;[self lay];beat=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];[beat addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];return self;
}
// 屏幕换了大小（折叠屏折上、展开）：照新的大小重摆一遍，走到哪、正问着什么都接着
-(void)layoutSubviews{[super layoutSubviews];if(CGSizeEqualToSize(self.bounds.size,laid)||self.bounds.size.width<2)return;const BOOL was=asking;[self lay];if(was)[self ask:asked picks:choices then:pick];}
-(void)lay{
    for(UIView *v in self.subviews.copy)[v removeFromSuperview];for(CALayer *l in self.layer.sublayers.copy)[l removeFromSuperlayer];way.clear();run.clear();row=nil;laid=self.bounds.size;const CGFloat W=laid.width,H=laid.height;
    // 横着总是一千点宽，竖着有多高看多高：手机看得见欧洲到南极边，平板上下多露一截羊皮
    k=W/1000;from=CGPointMake(806,MIN(MAX(836-H/k/2,0),1560-H/k));
    sheet=[CALayer layer];sheet.contents=(__bridge id)[UIImage imageWithContentsOfFile:@"../../ui/logbook/art/chart/7.jpg"].CGImage;sheet.frame=CGRectMake(-from.x*k,-from.y*k,2720*k,1560*k);[self.layer addSublayer:sheet];
    // 海图上印着的罗盘单揭一圈出来慢慢摆，边上化开，看不出是揭的
    const CGFloat R=104;UIGraphicsImageRenderer *cut=[[UIGraphicsImageRenderer alloc]initWithSize:CGSizeMake(2*R*k,2*R*k)];const CGFloat z=k;
    UIImage *card=[cut imageWithActions:^(UIGraphicsImageRendererContext *c){[[UIImage imageWithContentsOfFile:@"../../ui/logbook/art/chart/7.jpg"] drawInRect:CGRectMake((R-988)*z,(R-930)*z,2720*z,1560*z)];
        CGContextSetBlendMode(c.CGContext,kCGBlendModeDestinationIn);CGColorSpaceRef g=CGColorSpaceCreateDeviceRGB();const CGFloat v[8]={0,0,0,1,0,0,0,0},at[2]={.80,1};CGGradientRef q=CGGradientCreateWithColorComponents(g,v,at,2);CGContextDrawRadialGradient(c.CGContext,q,CGPointMake(R*z,R*z),0,CGPointMake(R*z,R*z),R*z,kCGGradientDrawsBeforeStartLocation);CGGradientRelease(q);CGColorSpaceRelease(g);
        CGContextSetBlendMode(c.CGContext,kCGBlendModeClear);for(int e=0;e<2;e++)CGContextFillRect(c.CGContext,CGRectMake(e?(R+9)*z:0,0,(R-9)*z,18*z)),CGContextFillRect(c.CGContext,CGRectMake((R+77)*z,e?(R+9)*z:0,30*z,(R-9)*z));}];      // 上边、右边碰着非洲海岸，只留针尖，其余不揭
    rose=[CALayer layer];rose.contents=(__bridge id)card.CGImage;rose.bounds=CGRectMake(0,0,2*R*k,2*R*k);rose.position=[self put:CGPointMake(988,930)];[self.layer addSublayer:rose];
    CAGradientLayer *edge=[CAGradientLayer layer];edge.type=kCAGradientLayerRadial;edge.frame=self.bounds;edge.startPoint=CGPointMake(.5,.5);edge.endPoint=CGPointMake(1.12,1.12);edge.colors=@[(id)UIColor.clearColor.CGColor,(id)UIColor.clearColor.CGColor,(id)[UIColor colorWithRed:.16 green:.08 blue:.02 alpha:.62].CGColor];edge.locations=@[@0,@.5,@1];[self.layer addSublayer:edge];
    // 折点连成顺滑的航线，再按路程量好，走起来快慢才匀
    const int n=sizeof loadingWay/sizeof *loadingWay;auto P=[&](int i){return loadingWay[MIN(MAX(i,0),n-1)];};
    for(int i=0;i+1<n;i++)for(int j=0;j<(i+2==n?17:16);j++){const double t=j/16.,a=t*t,b=a*t;auto c=[&](double p,double q,double r,double s){return .5*(2*q+(r-p)*t+(2*p-5*q+4*r-s)*a+(3*q-p-3*r+s)*b);};way.push_back(CGPointMake(c(P(i-1).x,P(i).x,P(i+1).x,P(i+2).x),c(P(i-1).y,P(i).y,P(i+1).y,P(i+2).y)));}
    run.push_back(0);for(size_t i=1;i<way.size();i++)run.push_back(run.back()+hypot(way[i].x-way[i-1].x,way[i].y-way[i-1].y));for(auto &r:run)r/=run.back();
    UIBezierPath *path=[UIBezierPath bezierPath];for(size_t i=0;i<way.size();i++)i?[path addLineToPoint:[self put:way[i]]]:[path moveToPoint:[self put:way[i]]];
    ahead=[self line:[UIColor colorWithRed:.24 green:.13 blue:.06 alpha:.55] width:1.6*k];ahead.lineDashPattern=@[@(1*k),@(7*k)];ahead.path=path.CGPath;
    gone=[self line:[UIColor colorWithRed:.55 green:.13 blue:.07 alpha:.95] width:2.6*k];gone.path=path.CGPath;gone.strokeEnd=0;
    names=[NSMutableArray new];dots=[NSMutableArray new];
    for(auto &q:loadingPorts){CAShapeLayer *d=[self line:[UIColor colorWithRed:.27 green:.14 blue:.06 alpha:1] width:1.4*k];d.fillColor=[UIColor colorWithRed:.95 green:.88 blue:.70 alpha:1].CGColor;d.path=[UIBezierPath bezierPathWithOvalInRect:CGRectMake(-3.4*k,-3.4*k,6.8*k,6.8*k)].CGPath;d.position=[self put:q.dot];[dots addObject:d];
        UILabel *l=[self write:@(q.name) size:15*k];[l sizeToFit];l.center=[self put:q.label];l.alpha=.45;[names addObject:l];}
    spray=[CALayer layer];[self.layer addSublayer:spray];
    for(int i=0;i<3;i++){CAShapeLayer *w=[CAShapeLayer layer];UIBezierPath *b=[UIBezierPath bezierPath];const CGFloat s=(15-3.5*i)*k;[b moveToPoint:CGPointMake(-2*s,0)];for(int j=0;j<2;j++)[b addQuadCurveToPoint:CGPointMake((j*2)*s,0) controlPoint:CGPointMake((j*2-1)*s,3.2*k)];w.path=b.CGPath;w.fillColor=nil;w.strokeColor=[UIColor colorWithRed:.98 green:.94 blue:.82 alpha:.85-.22*i].CGColor;w.lineWidth=(1.8-.35*i)*k;w.lineCap=kCALineCapRound;w.position=CGPointMake((-6-15*i)*k,(3+4*i)*k);[spray addSublayer:w];}
    UIImage *art=[UIImage imageWithContentsOfFile:@"../../ui/logbook/art/ship/04.png"];ship=[CALayer layer];ship.contents=(__bridge id)art.CGImage;const CGFloat w=78*k;ship.bounds=CGRectMake(0,0,w,w*art.size.height/art.size.width);ship.anchorPoint=CGPointMake(.5,.9);ship.shadowOpacity=.35;ship.shadowRadius=3*k;ship.shadowOffset=CGSizeMake(2*k,3*k);[self.layer addSublayer:ship];
    UIImage *mark=[UIImage imageWithContentsOfFile:@"../../ui/logbook/art/scene/logo.png"];CALayer *logo=[CALayer layer];logo.contents=(__bridge id)mark.CGImage;const CGFloat lw=250*k,lh=lw*mark.size.height/mark.size.width;logo.bounds=CGRectMake(0,0,lw,lh);
    logo.position=CGPointMake((1318-from.x)*k,MAX((664-from.y)*k,lh/2+8*k));logo.shadowOpacity=.35;logo.shadowRadius=4*k;logo.shadowOffset=CGSizeMake(0,2*k);[self.layer insertSublayer:logo below:spray];
    say=[self write:@"" size:22*k];say.frame=CGRectMake((1244-from.x)*k,(1010-from.y)*k,390*k,30*k);
    // 卡在这一页的人最要发日志。放在角上，不跟正事抢
    cry=[self write:@"发日志" size:15*k];cry.backgroundColor=[UIColor colorWithRed:.94 green:.87 blue:.69 alpha:.9];cry.layer.borderColor=[UIColor colorWithRed:.45 green:.30 blue:.16 alpha:.8].CGColor;cry.layer.borderWidth=k;cry.frame=CGRectMake(W-(92+24)*k,20*k,92*k,34*k);cry.userInteractionEnabled=YES;[cry addGestureRecognizer:[[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(cried)]];
    [self sail];
}
-(void)sail{
    size_t i=std::lower_bound(run.begin(),run.end(),at)-run.begin();i=MIN(MAX(i,size_t(1)),run.size()-1);const double f=(at-run[i-1])/MAX(1e-9,run[i]-run[i-1]);
    const CGPoint a=way[i-1],b=way[i],p=[self put:CGPointMake(a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f)];const size_t j=MIN(i+10,way.size()-1),h=i>10?i-10:0;const double dx=way[j].x-way[h].x;
    // 画上的船都朝左；往东走就掉过来，掉头那一下慢慢转
    const double want=dx>6?-1:dx<-6?1:turned>0?1:-1;turned+=(want-turned)*.07;const double side=fabs(turned)<.12?copysign(.12,turned?turned:want):turned;
    ship.position=CGPointMake(p.x,p.y+1.6*k*sin(went*2.1));ship.transform=CATransform3DScale(CATransform3DMakeRotation(.045*sin(went*1.55)+.02*sin(went*2.7),0,0,1),side,1,1);
    spray.position=CGPointMake(p.x,p.y);spray.transform=CATransform3DMakeScale(turned<0?1:-1,1,1);int c=0;for(CALayer *w in spray.sublayers){w.transform=CATransform3DMakeTranslation(2.5*k*sin(went*2.4+c*1.3),.8*k*cos(went*2+c),0);c++;}
    gone.strokeEnd=at;if(!asking)say.text=[NSString stringWithFormat:@"%@　%d%%",_what,int(at*100+.5)];rose.transform=CATransform3DMakeRotation(.07*sin(went*.9)+.025*sin(went*2.3),0,0,1);
    int m=0;for(auto &q:loadingPorts){double near=1e9,when=0;for(size_t i=0;i<way.size();i++){const double d=hypot(way[i].x-q.dot.x,way[i].y-q.dot.y);if(d<near)near=d,when=run[i];}
        if(at>=when-.004&&names[m].alpha<.9){UILabel *l=names[m];CAShapeLayer *d=dots[m];d.fillColor=[UIColor colorWithRed:.62 green:.13 blue:.07 alpha:1].CGColor;l.transform=CGAffineTransformMakeScale(1.25,1.25);[UIView animateWithDuration:.5 animations:^{l.alpha=1;l.transform=CGAffineTransformIdentity;}];}m++;}
}
-(void)tick:(CADisplayLink*)l{
    const double dt=MIN(.05,l.targetTimestamp-l.timestamp);went+=dt;const double to=MIN(1.f,(_meter?_meter:&pipesDone)->load());
    // 船追着真的进度走，不倒退；备完了紧走几步靠岸
    at=MIN(to,at+MAX(over?.9*dt:0,(to-at)*(1-exp(-dt*(over?5:1.6)))));[CATransaction begin];[CATransaction setDisableActions:YES];[self sail];[CATransaction commit];
}
-(void)finish:(void(^)(void))then{over=YES;if(at<.999){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,30*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self finish:then];});return;}then();}
-(void)ask:(NSString*)words picks:(NSArray<NSString*>*)names then:(void(^)(int))go{
    for(UIView *v in row)[v removeFromSuperview];row=[NSMutableArray new];asking=words!=nil;asked=words;choices=names;pick=go;const CGPoint o=CGPointMake([self put:CGPointMake(1439,0)].x,self.bounds.size.height-52*k);say.numberOfLines=0;
    if(!asking){say.font=loadingFont(22*k);say.frame=CGRectMake((1244-from.x)*k,(1010-from.y)*k,390*k,30*k);return;}
    say.font=loadingFont(18*k);say.text=words;const CGFloat w=MIN(460*k,[say sizeThatFits:CGSizeMake(1e4,1e4)].width+2),h=[say sizeThatFits:CGSizeMake(w,1e4)].height;say.frame=CGRectMake(o.x-w/2,o.y-(names.count?30*k:0)-h,w,h);pick=go;CGFloat all=-14*k,x;
    {UIView *c=[UIView new];c.frame=CGRectInset(CGRectMake(say.frame.origin.x,say.frame.origin.y,w,h+(names.count?53*k:0)),-20*k,-12*k);c.backgroundColor=[UIColor colorWithRed:.94 green:.87 blue:.69 alpha:.95];c.layer.borderColor=[UIColor colorWithRed:.45 green:.30 blue:.16 alpha:.8].CGColor;c.layer.borderWidth=k;c.layer.shadowOpacity=.3;c.layer.shadowRadius=5*k;c.layer.shadowOffset=CGSizeMake(0,2*k);[self insertSubview:c belowSubview:say];[row addObject:c];}      // 字底下垫一张纸，不和航路、海岸搅在一起
    for(NSString *n in names){UILabel *b=[self write:n size:20*k];b.textColor=[UIColor colorWithRed:.96 green:.89 blue:.72 alpha:1];b.layer.shadowOpacity=0;[b sizeToFit];b.bounds=CGRectMake(0,0,b.bounds.size.width+44*k,38*k);b.backgroundColor=[UIColor colorWithRed:.45 green:.12 blue:.07 alpha:1];
        b.layer.borderColor=[UIColor colorWithRed:.70 green:.52 blue:.26 alpha:1].CGColor;b.layer.borderWidth=1.2*k;b.tag=row.count-1;b.userInteractionEnabled=YES;[b addGestureRecognizer:[[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(picked:)]];[row addObject:b];all+=b.bounds.size.width+14*k;}
    x=o.x-all/2;for(UIView *b in row){if(b==row[0])continue;b.center=CGPointMake(x+b.bounds.size.width/2,o.y+4*k);x+=b.bounds.size.width+14*k;}
}
-(void)picked:(UITapGestureRecognizer*)g{void(^go)(int)=pick;const int i=int(g.view.tag);if(go)go(i);}
-(void)cried{__weak UILabel *l=cry;carry_do(CARRY_LOGS,^(NSString *w){if(w)l.text=w.length>8?@"没发成":w;});}
-(void)removeFromSuperview{[beat invalidate];beat=nil;[super removeFromSuperview];}
@end
