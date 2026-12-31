// 见 kit.h。三条线程：主线程（窗口消息、界面、主队列、定时器），合成线程（按节拍催各层画、叠成一张、上屏），画面自己的线程（等合成线程催）。
// 图层的改动攒到主线程这一轮做完（或最外层 CATransaction 提交）才放出去，合成线程不会撞见改了一半的样子：改的时候一直拿着 pen。
#include "kit.h"
#include "stage.h"
#include <simd/simd.h>
#include <functional>
#include "kit_mtl.h"
// 平台各自的那一份：窗口、屏幕、光标、键鼠、剪贴板、开别的程序。电脑在 kit_win.inc，手机在 port/android/kit_and.inc
#ifdef _WIN32
#define KIT_SYS "kit_win.inc"
#else
#define KIT_SYS "../android/kit_and.inc"
#endif
#define KIT_PART 1
#include KIT_SYS
#undef KIT_PART
#include <algorithm>
#include <atomic>
#include <cmath>
#include <deque>
#include <map>
#include <mutex>
#include <condition_variable>
#include <string>
#include <thread>
#include <vector>
#include <objc/message.h>
using std::vector;using std::string;
static double now_(){return CACurrentMediaTime();}
double stage_now(void){return now_();}
#define KIT_PART 2
#include KIT_SYS
#undef KIT_PART
// ---------- 改图层的笔 ----------
static std::recursive_mutex pen;static bool held;static int depth_;static std::atomic<bool> dirty{true};
static void touch(){dirty=true;if(onMain()&&!held){pen.lock();held=true;}}      // 主线程头一次改图层就拿住，直到这一轮做完
static void lift(){if(onMain()&&held){held=false;pen.unlock();}}
struct Ink{bool own;Ink():own(!onMain()){if(own)pen.lock();touch();}~Ink(){if(own)pen.unlock();}};
// ---------- 动画 ----------
@implementation CAMediaTimingFunction
+(instancetype)functionWithControlPoints:(float)a :(float)b :(float)c_ :(float)d{CAMediaTimingFunction *f=[self new];f->c[0]=a;f->c[1]=b;f->c[2]=c_;f->c[3]=d;return f;}
+(instancetype)functionWithName:(NSString*)n{const char *s=n.UTF8String;return !strcmp(s,"linear")?[self functionWithControlPoints:0 :0 :1 :1]:!strcmp(s,"easeIn")?[self functionWithControlPoints:.42 :0 :1 :1]:!strcmp(s,"easeOut")?[self functionWithControlPoints:0 :0 :.58 :1]:!strcmp(s,"easeInEaseOut")?[self functionWithControlPoints:.42 :0 :.58 :1]:[self functionWithControlPoints:.25 :.1 :.25 :1];}
@end
static double bend(CAMediaTimingFunction *f,double x){if(!f||(f->c[0]==f->c[1]&&f->c[2]==f->c[3]))return x;auto at=[](double t,double a,double b){return ((1+3*a-3*b)*t+(3*b-6*a))*t*t+3*a*t;};double lo=0,hi=1;for(int i=0;i<22;i++){const double m=.5*(lo+hi);(at(m,f->c[0],f->c[2])<x?lo:hi)=m;}return at(.5*(lo+hi),f->c[1],f->c[3]);}
@implementation CAAnimation @synthesize beginTime,duration,timeOffset,repeatCount,speed,autoreverses,removedOnCompletion,fillMode,timingFunction,delegate;-(instancetype)init{removedOnCompletion=YES;speed=1;return self;}+(instancetype)animation{return [self new];}@end
@implementation CAPropertyAnimation @synthesize keyPath,additive;+(instancetype)animationWithKeyPath:(NSString*)k{CAPropertyAnimation *a=[self new];a.keyPath=k;return a;}@end
@implementation CABasicAnimation @synthesize fromValue,toValue,byValue;@end
// 一条线摊平了：走到几成在哪
void cg_path_flat(CGPathRef,vector<CGPoint>&);
struct Flat{CGPathRef from=NULL;vector<CGPoint> p;vector<double> s;double all=0;~Flat(){if(from)CGPathRelease(from);}
 void take(CGPathRef q){CGPathRef c=q?CGPathCreateCopy(q):NULL;if(from)CGPathRelease(from);from=c;cg_path_flat(c,p);s.assign(p.size(),0);for(size_t i=1;i<p.size();i++)s[i]=s[i-1]+hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y);all=s.size()?s.back():0;}
 CGPoint at(double d)const{if(p.empty())return {0,0};const size_t i=std::clamp<size_t>(std::upper_bound(s.begin(),s.end(),d)-s.begin(),1,std::max<size_t>(1,p.size()-1));if(p.size()<2)return p[0];const double l=s[i]-s[i-1],k=l>0?std::clamp((d-s[i-1])/l,0.,1.):1;return {p[i-1].x+(p[i].x-p[i-1].x)*k,p[i-1].y+(p[i].y-p[i-1].y)*k};}};
@interface CAKeyframeAnimation(){@public Flat way;}@end
@implementation CAKeyframeAnimation @synthesize values,keyTimes,timingFunctions,calculationMode;-(CGPathRef)path{return way.from;}-(void)setPath:(CGPathRef)p{way.take(p);}@end
@implementation CATransition @synthesize type,subtype;@end
@implementation CAAnimationGroup @synthesize animations;@end
// 走到几成：-1 还没到（或过了），不作数
static double along(CAAnimation *a,double t,bool *done){
 const double d=a.duration>0?a.duration:.25,b=a->born;double u=(t-b)*(a.speed?a.speed:1);NSString *f=a.fillMode;const bool back=f&&([f isEqualToString:@"backwards"]||[f isEqualToString:@"both"]),fore=f&&([f isEqualToString:@"forwards"]||[f isEqualToString:@"both"]);
 if(u<0)return back?0:-1;const double all=d*std::max(1.f,a.repeatCount)*(a.autoreverses?2:1);if(u>=all){*done=true;return fore&&!a.removedOnCompletion?(a.autoreverses?0:1):-1;}
 double n=u/d,k=n-floor(n);if(a.autoreverses&&int(floor(n))&1)k=1-k;return k;
}
// ---------- 事务 ----------
struct Deal{bool still=false;double secs=-1;CAMediaTimingFunction *how=nil;void(^over)(void)=nil;double last=0;};static thread_local vector<Deal> *deals;
static vector<Deal>& deal(){if(!deals)deals=new vector<Deal>;return *deals;}
struct Late{double at;void(^b)(void);};static vector<Late> *lates;static std::mutex lateGate;
static void after(double secs,void(^b)(void)){if(!b)return;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(std::max(0.,secs)*1e9)),dispatch_get_main_queue(),b);}
@implementation CATransaction
+(void)begin{Deal d;if(deal().size()){d=deal().back();d.over=nil;d.last=0;}deal().push_back(d);if(onMain())touch();else pen.lock();}
+(void)commit{if(!deal().size())return;Deal d=deal().back();deal().pop_back();dirty=true;if(d.over)after(d.last>0?d.last-now_():0,d.over);if(!onMain())pen.unlock();else if(!deal().size())lift();}
+(void)flush{lift();}+(void)setDisableActions:(BOOL)b{if(deal().size())deal().back().still=b;}+(BOOL)disableActions{return deal().size()&&deal().back().still;}+(void)setAnimationDuration:(CFTimeInterval)d{if(deal().size())deal().back().secs=d;}+(void)setAnimationTimingFunction:(CAMediaTimingFunction*)f{if(deal().size())deal().back().how=f;}+(void)setCompletionBlock:(void(^)(void))b{if(deal().size())deal().back().over=[b copy];}
@end
// ---------- 变换 ----------
CATransform3D CATransform3DMakeTranslation(CGFloat x,CGFloat y,CGFloat z){CATransform3D t=CATransform3DIdentity;t.m41=x;t.m42=y;t.m43=z;return t;}CATransform3D CATransform3DMakeScale(CGFloat x,CGFloat y,CGFloat z){CATransform3D t=CATransform3DIdentity;t.m11=x;t.m22=y;t.m33=z;return t;}
CATransform3D CATransform3DMakeRotation(CGFloat a,CGFloat x,CGFloat y,CGFloat z){const double n=sqrt(x*x+y*y+z*z);if(n<=0)return CATransform3DIdentity;x/=n;y/=n;z/=n;const double c=cos(a),s=sin(a),k=1-c;CATransform3D t=CATransform3DIdentity;t.m11=c+x*x*k;t.m12=x*y*k+z*s;t.m13=x*z*k-y*s;t.m21=x*y*k-z*s;t.m22=c+y*y*k;t.m23=y*z*k+x*s;t.m31=x*z*k+y*s;t.m32=y*z*k-x*s;t.m33=c+z*z*k;return t;}
CATransform3D CATransform3DConcat(CATransform3D a,CATransform3D b){CATransform3D o;const double *p=&a.m11,*q=&b.m11;double *r=&o.m11;for(int i=0;i<4;i++)for(int j=0;j<4;j++){double v=0;for(int k=0;k<4;k++)v+=p[i*4+k]*q[k*4+j];r[i*4+j]=v;}return o;}
CATransform3D CATransform3DScale(CATransform3D t,CGFloat x,CGFloat y,CGFloat z){return CATransform3DConcat(CATransform3DMakeScale(x,y,z),t);}CATransform3D CATransform3DRotate(CATransform3D t,CGFloat a,CGFloat x,CGFloat y,CGFloat z){return CATransform3DConcat(CATransform3DMakeRotation(a,x,y,z),t);}CATransform3D CATransform3DTranslate(CATransform3D t,CGFloat x,CGFloat y,CGFloat z){return CATransform3DConcat(CATransform3DMakeTranslation(x,y,z),t);}
CATransform3D CATransform3DMakeAffineTransform(CGAffineTransform m){CATransform3D t=CATransform3DIdentity;t.m11=m.a;t.m12=m.b;t.m21=m.c;t.m22=m.d;t.m41=m.tx;t.m42=m.ty;return t;}
struct Aff{double a=1,b=0,c=0,d=1,x=0,y=0;CGPoint on(double u,double v)const{return {a*u+c*v+x,b*u+d*v+y};}Aff then(const Aff &o)const{return {a*o.a+b*o.c,a*o.b+b*o.d,c*o.a+d*o.c,c*o.b+d*o.d,x*o.a+y*o.c+o.x,x*o.b+y*o.d+o.y};}};      // 先自己、再 o
// ---------- 图层 ----------
struct Item{int kind;Aff m;CGRect box;double alpha;CGRect clip;bool clipped;id pic,old;double mixed;float fill[4],rim[4],glow[4];double radius,edge,blur;bool solid;__strong CAMetalLayer *live;CGRect part={{0,0},{1,1}};};      // 一条画图活；part：图里取哪一块
@interface CALayer(){@public vector<CALayer*> kids;__weak CALayer *up;std::map<string,CAAnimation*> moves;__weak NSView *view;bool shown;vector<Item> *ghost;double seenA;CGRect b_;CGPoint p_,o_;CATransform3D t_;float al_;id pic_;BOOL hid_;float sp;double off,beg;}-(double)here:(double)t;@end
static thread_local double clockNow;                         // 合成时统一用这一刻
static double num(id v,double d){return [v respondsToSelector:@selector(doubleValue)]?[(NSNumber*)v doubleValue]:d;}
extern "C" void root_who(const void*);
static bool about(CAAnimation *a,const char *key){if(![a isKindOfClass:CAPropertyAnimation.class])return false;NSString *p=((CAPropertyAnimation*)a).keyPath;if(!p){static int told;if(!told++)fprintf(stderr,"[图层] %s 没有 keyPath，时长 %g 从 %s 到 %s\n",class_getName(object_getClass(a)),a.duration,[a respondsToSelector:@selector(fromValue)]?[[(id)a fromValue] description].UTF8String:"",[a respondsToSelector:@selector(toValue)]?[[(id)a toValue] description].UTF8String:""),root_who((__bridge void*)a);return false;}return !strcmp(p.UTF8String,key);}
static double shownOf(CALayer *l,const char *key,double v){const double t=clockNow;for(auto &e:l->moves)if(about(e.second,key)){
  bool done=false;const double u=along(e.second,t,&done);if(u<0)continue;if([e.second isKindOfClass:CABasicAnimation.class]){CABasicAnimation *a=(CABasicAnimation*)e.second;const double f=num(a.fromValue,v),g=a.toValue?num(a.toValue,v):a.byValue?f+num(a.byValue,0):v;v=f+(g-f)*bend(a.timingFunction,u);}
  else if([e.second isKindOfClass:CAKeyframeAnimation.class]){CAKeyframeAnimation *a=(CAKeyframeAnimation*)e.second;const NSInteger n=a.values.count;if(n<1)continue;const double x=bend(a.timingFunction,u);if(n==1){v=num(a.values[0],v);continue;}double lo=0,hi=1;NSInteger i=0;if(a.keyTimes.count==a.values.count){while(i+2<n&&num(a.keyTimes[i+1],1)<=x)i++;lo=num(a.keyTimes[i],0);hi=num(a.keyTimes[i+1],1);}else{i=std::min<NSInteger>(n-2,NSInteger(x*(n-1)));lo=double(i)/(n-1);hi=double(i+1)/(n-1);}const double k=hi>lo?std::clamp((x-lo)/(hi-lo),0.,1.):1,f=num(a.values[i],v),g=num(a.values[i+1],v);v=[a.calculationMode isEqualToString:@"discrete"]?(k<1?f:g):f+(g-f)*k;}}return v;}
static CABasicAnimation *slide(NSString *key,double from,double to){CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:key];a.fromValue=@(from);a.toValue=@(to);return a;}
bool sliding;                                                // 手机上 +[UIView animateWithDuration:]：这会儿改视图的位置、浓淡要自己滑过去
@implementation CALayer @synthesize zPosition,shadowOpacity,masksToBounds,opaque,geometryFlipped,doubleSided,allowsEdgeAntialiasing,needsDisplayOnBoundsChange,allowsGroupOpacity,drawsAsynchronously,cornerRadius,borderWidth,shadowRadius,contentsScale,shadowOffset,compositingFilter,contentsGravity,magnificationFilter,minificationFilter,name,contentsRect,mask,delegate,actions;
@synthesize backgroundColor=bg_,borderColor=bc_,shadowColor=sc_,shadowPath=sp_;
+(instancetype)layer{return [self new];}
-(instancetype)init{o_={.5,.5};t_=CATransform3DIdentity;al_=1;sp=1;contentsRect=CGRectMake(0,0,1,1);contentsScale=1;return self;}
-(void)dealloc{delete ghost;if(bg_)CGColorRelease(bg_);if(bc_)CGColorRelease(bc_);if(sc_)CGColorRelease(sc_);}
#define KEEP(S,G,F) -(void)S:(CGColorRef)c{Ink k;if(c)CGColorRetain(c);if(F)CGColorRelease(F);F=c;}-(CGColorRef)G{return F;}
KEEP(setBackgroundColor,backgroundColor,bg_)KEEP(setBorderColor,borderColor,bc_)KEEP(setShadowColor,shadowColor,sc_)
// 改了数，要不要自己滑过去：视图自带的层不滑，事务里关了也不滑，从没上过屏的不滑
-(void)glide:(NSString*)key from:(double)f to:(double)g{if(f==g)return;if((view&&!sliding)||!shown||[CATransaction disableActions])return;Deal *d=deal().size()?&deal().back():nullptr;CABasicAnimation *a=slide(key,f,g);a.duration=d&&d->secs>=0?d->secs:.25;if(a.duration<=0)return;a.timingFunction=d&&d->how?d->how:[CAMediaTimingFunction functionWithName:@"default"];[self addAnimation:a forKey:key];}
-(double)seen:(const char*)k or:(double)v{const double was=clockNow;clockNow=[self here:now_()];v=shownOf(self,k,v);clockNow=was;return v;}
-(CGRect)bounds{return b_;}-(void)setBounds:(CGRect)r{if(r.origin.x==b_.origin.x&&r.origin.y==b_.origin.y&&r.size.width==b_.size.width&&r.size.height==b_.size.height)return;Ink k;const CGSize z=b_.size;const double w=[self seen:"bounds.size.width" or:z.width],h=[self seen:"bounds.size.height" or:z.height];b_=r;[self glide:@"bounds.size.width" from:w to:r.size.width];[self glide:@"bounds.size.height" from:h to:r.size.height];}
-(CGPoint)position{return p_;}-(void)setPosition:(CGPoint)p{if(p.x==p_.x&&p.y==p_.y)return;Ink k;const double x=[self seen:"position.x" or:p_.x],y=[self seen:"position.y" or:p_.y];p_=p;[self glide:@"position.x" from:x to:p.x];[self glide:@"position.y" from:y to:p.y];}
-(CGPoint)anchorPoint{return o_;}-(void)setAnchorPoint:(CGPoint)p{Ink k;o_=p;}
-(CGRect)frame{return CGRectMake(p_.x-o_.x*b_.size.width,p_.y-o_.y*b_.size.height,b_.size.width,b_.size.height);}-(void)setFrame:(CGRect)r{Ink k;self.bounds=CGRectMake(b_.origin.x,b_.origin.y,r.size.width,r.size.height);self.position=CGPointMake(r.origin.x+o_.x*r.size.width,r.origin.y+o_.y*r.size.height);}
-(CATransform3D)transform{return t_;}
-(void)setTransform:(CATransform3D)t{if(!memcmp(&t,&t_,sizeof t))return;Ink k;static const char *const N[]={"transform.rotation.z","transform.scale.x","transform.scale.y","transform.translation.x","transform.translation.y"};double was[5],to[5];[self parts:was of:t_];for(int i=0;i<5;i++)was[i]=[self seen:N[i] or:was[i]];t_=t;[self parts:to of:t];if(to[0]-was[0]>M_PI)was[0]+=2*M_PI;if(was[0]-to[0]>M_PI)was[0]-=2*M_PI;for(int i=0;i<5;i++)[self glide:@(N[i]) from:was[i] to:to[i]];}
-(void)parts:(double*)o of:(CATransform3D)t{o[0]=atan2(t.m12,t.m11);o[1]=hypot(t.m11,t.m12);o[2]=hypot(t.m21,t.m22);if(t.m11*t.m22-t.m12*t.m21<0)o[2]=-o[2];o[3]=t.m41;o[4]=t.m42;}
-(void)setAffineTransform:(CGAffineTransform)m{self.transform=CATransform3DMakeAffineTransform(m);}-(CGAffineTransform)affineTransform{return CGAffineTransformMake(t_.m11,t_.m12,t_.m21,t_.m22,t_.m41,t_.m42);}
-(float)opacity{return al_;}-(void)setOpacity:(float)v{if(v==al_)return;Ink k;const double was=[self seen:"opacity" or:al_];al_=v;[self glide:@"opacity" from:was to:v];}
-(BOOL)hidden{return hid_;}-(BOOL)hiddenNow{return hid_;}-(void)setHidden:(BOOL)h{if(h==hid_)return;Ink k;hid_=h;}
-(id)contents{return pic_;}-(void)setContents:(id)c{if(c==pic_)return;Ink k;id was=pic_;pic_=c;if(!view&&shown&&was&&c&&![CATransaction disableActions]){Deal *d=deal().size()?&deal().back():nullptr;CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"contents"];a.fromValue=was;a.toValue=c;a.duration=d&&d->secs>=0?d->secs:.25;if(a.duration>0)[self addAnimation:a forKey:@"contents"];}}
-(CALayer*)superlayer{return up;}-(NSArray*)sublayers{std::lock_guard<std::recursive_mutex> g(pen);if(kids.empty())return nil;NSMutableArray *a=[NSMutableArray array];for(CALayer *l:kids)[a addObject:l];return a;}
-(void)setSublayers:(NSArray*)a{Ink k;for(CALayer *l:kids)l->up=nil;kids.clear();for(CALayer *l in a)[self addSublayer:l];}
-(void)removeFromSuperlayer{CALayer *u=up;if(!u)return;Ink k;CALayer *me=self;auto &v=u->kids;v.erase(std::remove_if(v.begin(),v.end(),[&](CALayer *x){return x==me;}),v.end());up=nil;}
-(void)insertSublayer:(CALayer*)l atIndex:(unsigned)i{Ink k;[l removeFromSuperlayer];kids.insert(kids.begin()+std::min<size_t>(i,kids.size()),l);l->up=self;}
-(void)addSublayer:(CALayer*)l{[self insertSublayer:l atIndex:unsigned(~0u>>1)];}
-(void)insertSublayer:(CALayer*)l below:(CALayer*)o{Ink k;[l removeFromSuperlayer];size_t i=0;while(i<kids.size()&&kids[i]!=o)i++;[self insertSublayer:l atIndex:unsigned(i==kids.size()?0:i)];}
-(void)insertSublayer:(CALayer*)l above:(CALayer*)o{Ink k;[l removeFromSuperlayer];size_t i=0;while(i<kids.size()&&kids[i]!=o)i++;[self insertSublayer:l atIndex:unsigned(std::min(kids.size(),i+1))];}
-(void)addAnimation:(CAAnimation*)a forKey:(NSString*)key{Ink k;const double n=[self here:now_()];a->born=a.beginTime>0?a.beginTime:n;for(auto &d:deal())d.last=std::max(d.last,a->born+a.duration*std::max(1.f,std::min(a.repeatCount,1e4f)));
 if([a isKindOfClass:CATransition.class]){void ghostOf(CALayer*);ghostOf(self);}moves[key?key.UTF8String:std::to_string((uintptr_t)(__bridge void*)a)]=a;}
-(void)removeAnimationForKey:(NSString*)k{Ink i;moves.erase(k.UTF8String);}-(void)removeAllAnimations{Ink i;moves.clear();}
-(CAAnimation*)animationForKey:(NSString*)k{std::lock_guard<std::recursive_mutex> g(pen);auto i=moves.find(k.UTF8String);if(i==moves.end())return nil;bool done=false;const double u=along(i->second,[self here:now_()],&done);return done&&u<0?nil:i->second;}
-(NSArray*)animationKeys{std::lock_guard<std::recursive_mutex> g(pen);NSMutableArray *a=[NSMutableArray array];for(auto &e:moves)[a addObject:@(e.first.c_str())];return a.count?a:nil;}
-(double)here:(double)t{CALayer *u=up;if(u)t=[u here:t];return sp==1&&!off&&!beg?t:(t-beg)*sp+off;}-(double)out:(double)t{if(sp)t=(t-off)/sp+beg;CALayer *u=up;return u?[u out:t]:t;}-(CFTimeInterval)convertTime:(CFTimeInterval)t fromLayer:(CALayer*)l{return [self here:l?[l out:t]:t];}-(CFTimeInterval)convertTime:(CFTimeInterval)t toLayer:(CALayer*)l{t=[self out:t];return l?[l here:t]:t;}-(float)speed{return sp;}-(void)setSpeed:(float)v{Ink k;sp=v;}-(CFTimeInterval)timeOffset{return off;}-(void)setTimeOffset:(CFTimeInterval)v{Ink k;off=v;}-(CFTimeInterval)beginTime{return beg;}-(void)setBeginTime:(CFTimeInterval)v{Ink k;beg=v;}-(void)renderInContext:(CGContextRef)c{}-(instancetype)presentationLayer{CALayer *l=[CALayer new];l->b_=b_;l->t_=t_;l->al_=[self seen:"opacity" or:al_];l->p_={[self seen:"position.x" or:p_.x],[self seen:"position.y" or:p_.y]};return l;}
-(CGPoint)convertPoint:(CGPoint)p fromLayer:(CALayer*)l{return p;}
-(void)setNeedsDisplay{NSView *v=view;if(v)v.needsDisplay=YES;}-(void)setNeedsLayout{}-(void)displayIfNeeded{}-(void)display{}-(void)layoutIfNeeded{}
@end
@implementation CAGradientLayer @synthesize colors,locations,startPoint,endPoint,type;@end
@implementation CATextLayer @end
// 画一条线的图层。虚线按段交显卡画，一段一个小条，才好让它一截一截长出来（strokeEnd）；实线和填色的画成一张小图，不会长
@interface CAShapeLayer(){@public Flat way;CGColorRef ink,wash;id made;CGRect spot;}@end
@implementation CAShapeLayer @synthesize lineWidth,strokeEnd,lineDashPattern;
-(instancetype)init{self=[super init];lineWidth=strokeEnd=1;wash=CGColorCreateSRGB(0,0,0,1);return self;}-(void)dealloc{if(ink)CGColorRelease(ink);if(wash)CGColorRelease(wash);}
-(CGPathRef)path{return way.from;}-(void)setPath:(CGPathRef)p{Ink k;way.take(p);made=nil;}KEEP(setStrokeColor,strokeColor,ink)KEEP(setFillColor,fillColor,wash)
-(id)drawn{if(made||way.p.empty())return made;const CGRect r=CGRectInset(CGPathGetPathBoundingBox(way.from),-lineWidth-1,-lineWidth-1);const double z=2;const size_t w=size_t(ceil(r.size.width*z)),h=size_t(ceil(r.size.height*z));if(!w||!h||w>4096||h>4096)return nil;
 CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,0,s,CGBitmapInfo(kCGImageAlphaPremultipliedFirst)|kCGBitmapByteOrder32Little);CGColorSpaceRelease(s);CGContextScaleCTM(c,z,z);CGContextTranslateCTM(c,-r.origin.x,-r.origin.y);
 if(wash){CGContextSetFillColorWithColor(c,wash);CGContextAddPath(c,way.from);CGContextFillPath(c);}if(ink){CGContextSetStrokeColorWithColor(c,ink);CGContextSetLineWidth(c,lineWidth);CGContextAddPath(c,way.from);CGContextStrokePath(c);}CGImageRef m=CGBitmapContextCreateImage(c);CGContextRelease(c);made=CFBridgingRelease(m);spot=CGRectMake(r.origin.x,r.origin.y,w/z,h/z);return made;}
@end
// ---------- 金属层：几张画布轮着用 ----------
@interface KitCanvas:NSObject{@public id<MTLTexture> t;std::atomic<int> state;std::atomic<uint64_t> free;}@end @implementation KitCanvas @end      // state 0 闲 1 在画 2 摆着；free：合成用到它的那批活
@implementation KitDrawable -(id<MTLTexture>)texture{return canvas->t;}-(CALayer*)layer{return home;}-(void)present{}-(NSUInteger)drawableID{return no;}-(CFTimeInterval)presentedTime{return at;}-(void)addPresentedHandler:(void(^)(id<MTLDrawable>))b{seen.push_back([b copy]);}-(void)dealloc{int one=1;canvas->state.compare_exchange_strong(one,0);}@end
@implementation CAMetalLayer{@public std::mutex g;vector<KitCanvas*> pool;KitDrawable *front,*next;CGSize z;MTLPixelFormat pf;NSUInteger most;uint64_t turn;} @synthesize device,framebufferOnly,presentsWithTransaction,displaySyncEnabled,allowsNextDrawableTimeout,wantsExtendedDynamicRangeContent,colorspace;
-(instancetype)init{self=[super init];pf=MTLPixelFormatBGRA8Unorm;most=3;self.opaque=YES;return self;}
-(CGSize)drawableSize{return z;}-(void)setDrawableSize:(CGSize)s{std::lock_guard<std::mutex> l(g);z=s;}-(MTLPixelFormat)pixelFormat{return pf;}-(void)setPixelFormat:(MTLPixelFormat)f{pf=f;}-(NSUInteger)maximumDrawableCount{return most;}-(void)setMaximumDrawableCount:(NSUInteger)n{most=n;}
-(id<CAMetalDrawable>)take{                                  // 没有闲的就给空
 std::lock_guard<std::mutex> l(g);const NSUInteger w=MAX(1,NSUInteger(llround(z.width))),h=MAX(1,NSUInteger(llround(z.height)));pool.erase(std::remove_if(pool.begin(),pool.end(),[&](KitCanvas *c){return !c->state&&kit_done(c->free)&&(c->t.width!=w||c->t.height!=h||c->t.pixelFormat!=pf);}),pool.end());
 KitCanvas *c=nil;for(KitCanvas *k:pool)if(!k->state&&k->t.width==w&&k->t.height==h&&kit_done(k->free)){c=k;break;}
 if(!c){size_t same=0;for(KitCanvas *k:pool)same+=k->t.width==w&&k->t.height==h;if(same>most)return nil;MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pf width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead|(framebufferOnly?0:MTLTextureUsageShaderWrite);d.storageMode=MTLStorageModePrivate;c=[KitCanvas new];c->t=[(device?:MTLCreateSystemDefaultDevice()) newTextureWithDescriptor:d];pool.push_back(c);}
 c->state=1;KitDrawable *k=[KitDrawable new];k->canvas=c;k->home=self;k->no=++turn;return k;
}
-(id<CAMetalDrawable>)nextDrawable{for(int i=0;i<1000;i++){if(id<CAMetalDrawable> d=[self take])return d;stage_until(now_()+.001);}return nil;}
-(void)hang:(KitDrawable*)d{std::lock_guard<std::mutex> l(g);if(front){front->canvas->state=0;}d->canvas->state=2;front=d;dirty=true;}
-(KitDrawable*)facing{std::lock_guard<std::mutex> l(g);return front;}
@end
static std::mutex beat;static std::condition_variable drum;static uint64_t hung;
void kit_hang(KitDrawable *d){CAMetalLayer *l=(CAMetalLayer*)d->home;[l hang:d];{std::lock_guard<std::mutex> g(beat);hung++;}drum.notify_all();}
// ---------- 快照：把图层树摊成一串画图活 ----------
static bool rgba(CGColorRef c,float *o){if(!c){o[0]=o[1]=o[2]=o[3]=0;return false;}const size_t n=CGColorGetNumberOfComponents(c);const CGFloat *v=CGColorGetComponents(c);const float a=v[n-1];for(int i=0;i<3;i++)o[i]=float(n>=4?v[i]:v[0])*a;o[3]=a;return a>0;}
static CGRect cross(CGRect a,CGRect b){const double x=std::max(a.origin.x,b.origin.x),y=std::max(a.origin.y,b.origin.y),X=std::min(a.origin.x+a.size.width,b.origin.x+b.size.width),Y=std::min(a.origin.y+a.size.height,b.origin.y+b.size.height);return CGRectMake(x,y,std::max(0.,X-x),std::max(0.,Y-y));}
static bool moving;                                          // 这一张里有东西在动：下一拍还得画
static void lay(CALayer *l,const Aff &base,double alpha,CGRect clip,bool clipped,vector<Item> &out,bool top=false){
 struct Clock{double was;~Clock(){clockNow=was;}}clock{clockNow};if(l->sp!=1||l->off||l->beg)clockNow=(clockNow-l->beg)*l->sp+l->off;const double t=clockNow;for(auto i=l->moves.begin();i!=l->moves.end();){bool done=false;const double u=along(i->second,t,&done);if(done&&(u<0||i->second.removedOnCompletion)){if([i->second isKindOfClass:CATransition.class]){delete l->ghost;l->ghost=nullptr;}i=l->moves.erase(i);dirty=true;continue;}moving|=!done&&l->sp!=0;++i;}
 l->shown=true;if(l->hid_)return;const double a=alpha*shownOf(l,"opacity",l->al_);if(a<=.001)return;
 const double w=shownOf(l,"bounds.size.width",l->b_.size.width),h=shownOf(l,"bounds.size.height",l->b_.size.height);double x=shownOf(l,"position.x",l->p_.x),y=shownOf(l,"position.y",l->p_.y);for(auto &e:l->moves)if([e.second isKindOfClass:CAKeyframeAnimation.class]&&((CAKeyframeAnimation*)e.second)->way.all>0&&about(e.second,"position")){bool done=false;const double u=along(e.second,t,&done);if(u<0)continue;const Flat &f=((CAKeyframeAnimation*)e.second)->way;const CGPoint p=f.at(f.all*bend(e.second.timingFunction,u));x=p.x;y=p.y;}double q[5];[l parts:q of:l->t_];static const char *const N[]={"transform.rotation.z","transform.scale.x","transform.scale.y","transform.translation.x","transform.translation.y"};for(int i=0;i<5;i++)q[i]=shownOf(l,N[i],q[i]);const double sc=shownOf(l,"transform.scale",1);q[0]=shownOf(l,"transform.rotation",q[0]);
 Aff m;m.x=-l->o_.x*w-l->b_.origin.x;m.y=-l->o_.y*h-l->b_.origin.y;const double c=cos(q[0]),s=sin(q[0]);m=m.then({q[1]*sc*c,q[1]*sc*s,-q[2]*sc*s,q[2]*sc*c,q[3]+x,q[4]+y}).then(base);const CGRect box=l->b_;const CGRect r=CGRectMake(box.origin.x,box.origin.y,w,h);
 Item k{};k.m=m;k.box=r;k.alpha=a;k.clip=clip;k.clipped=clipped;k.radius=l.cornerRadius;const double grow=hypot(m.a,m.b);
 double through=1;for(auto &e:l->moves)if([e.second isKindOfClass:CATransition.class]&&l->ghost){bool done=false;const double u=along(e.second,t,&done);if(u>=0){through=bend(e.second.timingFunction?:[CAMediaTimingFunction functionWithName:@"default"],u);for(Item g:*l->ghost){g.alpha*=1-through;out.push_back(g);}}}
 const size_t first=out.size();
 if(l.shadowOpacity>0){Item g=k;g.kind=2;rgba(l.shadowColor,g.glow);if(!l.shadowColor)g.glow[3]=1;for(float &v:g.glow)v*=l.shadowOpacity;g.blur=l.shadowRadius*grow;out.push_back(g);}
 if(rgba(l.backgroundColor,k.fill)|(l.borderWidth>0&&rgba(l.borderColor,k.rim))){Item g=k;g.kind=1;g.edge=0;std::copy(k.fill,k.fill+4,g.fill);out.push_back(g);}
 if([l isKindOfClass:CAGradientLayer.class]){NSArray *cs=((CAGradientLayer*)l).colors;if(cs.count>1){Item g=k;g.kind=3;rgba((__bridge CGColorRef)cs.firstObject,g.fill);rgba((__bridge CGColorRef)cs.lastObject,g.rim);out.push_back(g);}}
 if([l isKindOfClass:CAMetalLayer.class]){Item g=k;g.kind=0;g.live=(CAMetalLayer*)l;g.solid=l.opaque;out.push_back(g);}
 id pic=l->pic_,old=nil;double mixed=1;for(auto &e:l->moves)if(about(e.second,"contents")){bool done=false;const double u=along(e.second,t,&done);if(u<0)continue;if([e.second isKindOfClass:CAKeyframeAnimation.class]){NSArray *v=((CAKeyframeAnimation*)e.second).values;pic=v[std::min<NSInteger>(v.count-1,NSInteger(u*v.count))];}else{old=((CABasicAnimation*)e.second).fromValue;mixed=bend(e.second.timingFunction,u);}}
 if(pic){Item g=k;g.kind=old?4:0;g.pic=pic;g.part=l.contentsRect;g.old=old;g.mixed=mixed;out.push_back(g);}
 if([l isKindOfClass:CAShapeLayer.class]){CAShapeLayer *v=(CAShapeLayer*)l;NSArray *d=v.lineDashPattern;Item g=k;g.radius=0;
  if(d.count>1&&rgba(v->ink,g.fill)){g.kind=1;g.edge=0;const double end=v->way.all*std::clamp(shownOf(l,"strokeEnd",v.strokeEnd),0.,1.),on=num(d[0],0),step=on+num(d[1],0);if(step>0)for(double s=0;s<end;s+=step){const CGPoint p=v->way.at(s),e=v->way.at(std::min(end,s+on));const double n=hypot(e.x-p.x,e.y-p.y);if(n<=0)continue;const double c=(e.x-p.x)/n,b=(e.y-p.y)/n;g.m=Aff{c,b,-b,c,p.x,p.y}.then(m);g.box=CGRectMake(0,-v.lineWidth/2,n,v.lineWidth);out.push_back(g);}}
  else if(id pic=[v drawn]){g.kind=0;g.pic=pic;g.box=v->spot;out.push_back(g);}}
 CGRect inside=clip;bool cut=clipped;if(l.masksToBounds){const CGPoint p=m.on(r.origin.x,r.origin.y),e=m.on(r.origin.x+w,r.origin.y+h);const CGRect f=CGRectMake(std::min(p.x,e.x),std::min(p.y,e.y),fabs(e.x-p.x),fabs(e.y-p.y));inside=clipped?cross(clip,f):f;cut=true;}
 vector<CALayer*> kids=l->kids;bool z=false;for(CALayer *n:kids)z|=n.zPosition!=0;if(z)std::stable_sort(kids.begin(),kids.end(),[](CALayer *p,CALayer *e){return p.zPosition<e.zPosition;});for(CALayer *n:kids)lay(n,m,a,inside,cut,out);
 if(l.borderWidth>0&&l.borderColor){Item g=k;g.kind=1;rgba(l.borderColor,g.rim);std::fill(g.fill,g.fill+4,0.f);g.edge=l.borderWidth*grow;out.push_back(g);}
 if(through<1)for(size_t i=first;i<out.size();i++)out[i].alpha*=through;
}
static Aff rootOf(CALayer *l){Aff b;vector<CALayer*> up;for(CALayer *p=l->up;p;p=p->up)up.push_back(p);for(size_t i=up.size();i--;){CALayer *p=up[i];Aff m;m.x=p->p_.x-p->o_.x*p->b_.size.width-p->b_.origin.x;m.y=p->p_.y-p->o_.y*p->b_.size.height-p->b_.origin.y;b=m.then(b);}return b;}
void ghostOf(CALayer *l){auto *g=new vector<Item>;clockNow=now_();if(l->shown)lay(l,rootOf(l),1,{},false,*g);delete l->ghost;l->ghost=nullptr;l->ghost=g;}
// ---------- 合成 ----------
struct Quad{simd_float4 at[2],uv,fill,rim,glow,box,kind;};
static NSWindow *stageWin;static HWND hwnd;static std::atomic<int> W{0},H{0};static std::atomic<bool> away{false};static std::atomic<double> hz{60},scale{1};static std::atomic<bool> closing{false};
struct Pic{id<MTLTexture> t;uint64_t used;__weak id from;};static std::map<uint64_t,Pic> *pics;
static id<MTLTexture> skin(id<MTLDevice> dev,id m,uint64_t turn){                 // 面板的图传到显卡，留着。原图没了当场扔（仪表一秒重画十来次，每次一张整屏新图；以前攒十秒才扔，四十多张近 500 MB），原图还在、一阵子没用的也扔
 CGImageRef im=(__bridge CGImageRef)m;const uint64_t k=cg_image_stamp(im);auto i=pics->find(k);if(i!=pics->end()){i->second.used=turn;return i->second.t;}int w=0,h=0;size_t row=0;const void *p=cg_image_bgra(im,&w,&h,&row);if(!p||w<1||h<1)return nil;
 MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead;id<MTLTexture> t=[dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:p bytesPerRow:row];(*pics)[k]={t,turn,m};return t;
}
static struct{std::mutex g;vector<CAMetalDisplayLink*> links;vector<CADisplayLink*> plain;}*bells;
struct Paint{id<MTLDevice> dev;id<MTLCommandQueue> q;id<MTLRenderPipelineState> ps;id<MTLTexture> none;uint64_t turn=0;vector<Item> list;vector<vector<KitDrawable*>> shown;};
bool remote_want(std::string &);bool remote_asked();void remote_open(HWND);extern std::atomic<int> remote_frames;      // remote.mm
static void keepShot(id<MTLCommandBuffer> c,id<CAMetalDrawable> to){std::string f;remote_frames++;if(!remote_want(f))return;const int w=to.texture.width,h=to.texture.height;id<MTLBuffer> b=[to.texture.device newBufferWithLength:size_t(w)*h*4 options:MTLResourceStorageModeShared];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];[e copyFromTexture:to.texture sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:b destinationOffset:0 destinationBytesPerRow:w*4 destinationBytesPerImage:size_t(w)*h*4];[e endEncoding];
 [c addCompletedHandler:^(id<MTLCommandBuffer>){if(FILE *o=fopen(f.c_str(),"wb")){const int z[2]={w,h};fwrite(z,4,2,o);fwrite(b.contents,1,size_t(w)*h*4,o);fclose(o);}}];}
static void paint(Paint &p,id<CAMetalDrawable> to,double t){
 const double w=to.texture.width,h=to.texture.height,k=scale;p.turn++;id<MTLCommandBuffer> c=[p.q commandBuffer];MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];d.colorAttachments[0].texture=to.texture;d.colorAttachments[0].loadAction=MTLLoadActionClear;d.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,1);d.colorAttachments[0].storeAction=MTLStoreActionStore;
 vector<KitDrawable*> used;struct Draw{Quad q;id<MTLTexture> a,b;MTLScissorRect r;};vector<Draw> all;
 for(const Item &g:p.list){Draw o{};o.a=o.b=p.none;if(g.live){KitDrawable *f=[g.live facing];if(!f)continue;used.push_back(f);o.a=f->canvas->t;}else if(g.pic){o.a=skin(p.dev,g.pic,p.turn);if(!o.a)continue;if(g.old)o.b=skin(p.dev,g.old,p.turn)?:p.none;}
  if(g.clipped){const double x=floor(g.clip.origin.x*k+.01),y=floor(h-(g.clip.origin.y+g.clip.size.height)*k+.01),X=ceil((g.clip.origin.x+g.clip.size.width)*k-.01),Y=ceil(h-g.clip.origin.y*k-.01);const double a=std::clamp(x,0.,w),b=std::clamp(y,0.,h),e=std::clamp(X,0.,w),f=std::clamp(Y,0.,h);if(e<=a||f<=b)continue;o.r={NSUInteger(a),NSUInteger(b),NSUInteger(e-a),NSUInteger(f-b)};}else o.r={0,0,NSUInteger(w),NSUInteger(h)};
  const double grow=g.kind==2?g.blur*3/std::max(1e-6,hypot(g.m.a,g.m.b)):0;const CGRect r=CGRectMake(g.box.origin.x-grow,g.box.origin.y-grow,g.box.size.width+2*grow,g.box.size.height+2*grow);if(r.size.width<=0||r.size.height<=0)continue;
  auto put=[&](double x,double y){const CGPoint s=g.m.on(x,y);double px=s.x*k,py=s.y*k;return simd_float2{float(px/w*2-1),float(py/h*2-1)};};const bool square=fabs(g.m.b)<1e-9&&fabs(g.m.c)<1e-9;double x0=r.origin.x,y0=r.origin.y,x1=x0+r.size.width,y1=y0+r.size.height;
  if(square&&g.kind!=2&&g.pic){auto snap=[&](double &v,double m,double b){v=(round((v*m+b)*k)/k-b)/m;};snap(x0,g.m.a,g.m.x);snap(x1,g.m.a,g.m.x);snap(y0,g.m.d,g.m.y);snap(y1,g.m.d,g.m.y);if(x1==x0||y1==y0)continue;}      // 面板的图落在整像素上，字才不糊
  const auto a=put(x0,y1),b=put(x1,y1),e=put(x0,y0),f=put(x1,y0);o.q.at[0]={a.x,a.y,b.x,b.y};o.q.at[1]={e.x,e.y,f.x,f.y};o.q.uv={float(g.part.origin.x),float(g.part.origin.y),float(g.part.size.width),float(g.part.size.height)};memcpy(&o.q.fill,g.fill,16);memcpy(&o.q.rim,g.rim,16);memcpy(&o.q.glow,g.glow,16);if(g.kind==4)o.q.fill={float(g.mixed),0,0,0};
  const double sx=hypot(g.m.a,g.m.b)*k,sy=hypot(g.m.c,g.m.d)*k;o.q.box={float(g.box.size.width*sx),float(g.box.size.height*sy),float(std::min({g.radius*sx,g.box.size.width*sx*.5,g.box.size.height*sy*.5})),float(g.edge*k)};o.q.kind={float(g.kind),float(g.alpha),float(g.kind==2?g.blur*k:0),g.solid?1.f:0.f};all.push_back(o);}
 // 全不透明又铺满的那层底下的，不用画
 size_t from=0;for(size_t i=0;i<all.size();i++){const Quad &q=all[i].q;if(q.kind.x==0&&q.kind.w>0&&q.kind.y>.999&&q.at[1].x<=-.9999&&q.at[1].y<=-.9999&&q.at[0].z>=.9999&&q.at[0].w>=.9999)from=i;}
 id<MTLRenderCommandEncoder> e=[c renderCommandEncoderWithDescriptor:d];[e setRenderPipelineState:p.ps];for(size_t i=from;i<all.size();i++){auto &o=all[i];[e setScissorRect:o.r];[e setVertexBytes:&o.q length:sizeof(Quad) atIndex:0];[e setFragmentBytes:&o.q length:sizeof(Quad) atIndex:0];[e setFragmentTexture:o.a atIndex:0];[e setFragmentTexture:o.b atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}[e endEncoding];
 keepShot(c,to);[c presentDrawable:to];[c commit];const uint64_t n=kit_batch(c);for(KitDrawable *f:used)f->canvas->free=n;p.shown.push_back(used);for(auto i=pics->begin();i!=pics->end();)i=i->second.used<p.turn&&(!i->second.from||i->second.used+600<p.turn)?pics->erase(i):std::next(i);
}
static NSThread *smith;static std::mutex paneGate;             // 正往窗口上画：手机的窗口随时会被系统收走，收之前要等它画完
static void hear(double due,double show);                     // 催画的
#if !SYS_PHONE
// 让显卡歇一歇（2026-12-28 内测 某位玩家 挂机三个多小时，一直每秒 60 张）：窗口不在最前头，或者船没在走、三分钟没人碰，就每秒 30 张；一碰马上回 60。画面一样，只是张数少
// 走查开着遥控，窗口多半不在前头：不歇，要歇写 LAZY=1；LAZY_AFTER=秒 改那三分钟；LAZY=0 从来不歇
std::atomic<bool> kit_front{true};std::atomic<double> kit_touch{0};static std::atomic<double> sailed{0};extern "C" void stage_underway(void){sailed=now_();}
static bool lazy(){static const char *const e=getenv("LAZY");static const bool on=e?atoi(e)!=0:!getenv("REMOTE");static const double after=getenv("LAZY_AFTER")?atof(getenv("LAZY_AFTER")):180;const double t=now_();return on&&(!kit_front||(t-kit_touch>after&&t-sailed>after));}
#endif
std::atomic<bool> kit_awake{false};void kit_await(id<MTLRenderPipelineState>);      // 合成自己的画法编好了，准备页画得出来了
extern "C" int display_hz(void);
static void forge(){                                        // 合成线程。节拍和 stage.mm 那份一样：开工时刻等距、交活时刻固定，慢慢对齐屏幕刷新
 pics=new std::map<uint64_t,Pic>;Paint p;p.dev=MTLCreateSystemDefaultDevice();p.q=[p.dev newCommandQueue];NSError *er=nil;id<MTLLibrary> lib=[p.dev newLibraryWithURL:[NSURL fileURLWithPath:@(getenv("KIT_LIB")?:"bin/kit.metallib")] error:&er];if(!lib){fprintf(stderr,"[合成] 着色器没找到\n");abort();}
 MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@"quadV"];d.fragmentFunction=[lib newFunctionWithName:@"quadF"];auto a=d.colorAttachments[0];a.pixelFormat=stage_format();a.blendingEnabled=YES;a.sourceRGBBlendFactor=a.sourceAlphaBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=a.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;p.ps=[p.dev newRenderPipelineStateWithDescriptor:d error:&er];kit_await(p.ps);kit_awake=true;
 MTLTextureDescriptor *n=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:1 height:1 mipmapped:NO];n.usage=MTLTextureUsageShaderRead;p.none=[p.dev newTextureWithDescriptor:n];
 double due=now_(),hold=.004;std::deque<double> work;uint64_t beats=0;
#if !SYS_PHONE
 // 显卡一张要忙大半格时，“等上一张上了屏才画下一张”就赶不上下一次刷新，一掉就是整整 30 张；30 张里显卡又闲着，它不提频，就锁在那儿（2026-12-28 内测 某位玩家）。忙就叠一张，闲下来再收回去
 extern std::atomic<double> gpu_busy;static const bool old=getenv("PACE_OLD")!=nullptr;double busyAt=0,from=now_();int seen=0,back=1;static bool told0=false;
#else
 const int back=1;
#endif
 while(!closing)@autoreleasepool{
  if(away||W<2||H<2){stage_until(now_()+.05);due=now_();continue;}
  double tick=1/hz.load();double span0=tick*std::max(1,int(lround(hz.load()/60)));
#if !SYS_PHONE
  {static const char *const fps=getenv("FPS");static bool was=false;const bool now=lazy();if(fps)span0=tick*std::max(1,int(lround(hz.load()/atof(fps))));/* 走查：放开张数把显卡喂满，或者压到几张 */else if(now||display_hz()==30)span0*=2;if(now!=was){was=now;static int n=0;if(++n<=20)fprintf(stderr,now?"[歇着] 每秒 30 张\n":"[歇着] 有人碰了，回到 60 张\n");}}
#endif
  const double said=stage_wait(back),up=said?said:now_();double told=said;
#if !SYS_PHONE
  if(!said&&!old){told=beatOf(tick);if(told&&!told0){told0=true;fprintf(stderr,"[上屏] 照系统合成器的刷新对拍子，%.3f 赫兹\n",1/tick);}}
  if(++seen==20){const double ms=(gpu_busy-busyAt)/seen;busyAt=gpu_busy;seen=0;static int calm=0;calm=ms<span0*.38?calm+1:0;const int b=old?1:ms>span0*.5?2:back==2&&calm>=6?1:back;if(b!=back){back=b;static int n=0;if(++n<=6)fprintf(stderr,"[上屏] 显卡一张忙 %.1f 毫秒，%s\n",ms*1e3,b==2?"叠一张画":"不用叠了");}}
#endif
  const double span=tick*std::max(1,int(lround(span0/tick)));
  while(p.shown.size()>=size_t(back)&&p.shown.size()){auto was=std::move(p.shown.front());p.shown.erase(p.shown.begin());for(KitDrawable *f:was)if(f->seen.size()){f->at=up;auto v=std::move(f->seen);f->seen.clear();for(auto &b:v)b(f);}}
  if(told){double e=fmod(due+span+hold+.0008-told,tick)/tick-.35;e-=round(e);due-=std::clamp(e*tick*.1,-2e-4,2e-4);}due+=span;if(now_()>due+tick*.5)due=now_();stage_until(due);
  uint64_t before;{std::lock_guard<std::mutex> g(beat);before=hung;}hear(due,due+span);
  // 等催过的画面交活：最多等一拍半，等不到就拿旧的叠
  bool any=false;{std::lock_guard<std::mutex> g(bells->g);for(auto l:bells->links)any|=!l.paused;}
  if(any){std::unique_lock<std::mutex> g(beat);drum.wait_for(g,std::chrono::duration<double>(span*1.5),[&]{return hung!=before;});}
  work.push_back(now_()-due);if(work.size()>240)work.pop_front();if(++beats%30==0){vector<double> v(work.begin(),work.end());std::sort(v.begin(),v.end());hold+=(std::clamp(v[size_t(v.size()*.97)]+.0003,.001,span*.6)-hold)*.5;}
  bool fresh=dirty.exchange(false);                        // 先认下这一格有没有变动再去叠，叠的当口来的算下一格
  if(pen.try_lock()){moving=false;p.list.clear();clockNow=due+span;if(CALayer *r=stageWin.contentView.layer)lay(r,{},1,{},false,p.list);if(moving)dirty=true;pen.unlock();}
  else dirty=true;                                          // 主线程正改到一半：照上一份叠
  static bool was=true;fresh|=dirty.load();const bool live=fresh||any||was||remote_asked();was=fresh;if(!live&&beats>30){continue;}
  {std::lock_guard<std::mutex> g(paneGate);if(away)continue;id<CAMetalDrawable> to=stage_drawable(hwnd,W,H);if(!to){stage_until(now_()+.005);continue;}stage_hold=due+hold;paint(p,to,due+span);}
  if(p.shown.size()>3)p.shown.erase(p.shown.begin());
 }
}
// ---------- 主循环 ----------
extern "C" bool dispatch_main_drain(void);static void sys_pump(double secs);      // 等系统的消息，来一件办一件
struct Loop{std::mutex g;std::condition_variable c;std::deque<void(^)(void)> q;bool over=false;};
@interface NSRunLoop(){@public Loop *loop;bool main;vector<NSTimer*> timers;}@end
static NSRunLoop *mainLoop;static thread_local void *mine;
@implementation NSRunLoop
+(NSRunLoop*)mainRunLoop{static dispatch_once_t o;dispatch_once(&o,^{mainLoop=[NSRunLoop new];mainLoop->loop=new Loop;mainLoop->main=true;});return mainLoop;}
+(NSRunLoop*)currentRunLoop{if(onMain())return self.mainRunLoop;if(!mine){NSRunLoop *l=[NSRunLoop new];l->loop=new Loop;mine=(__bridge_retained void*)l;void homeIs(NSRunLoop*);homeIs(l);}return (__bridge NSRunLoop*)mine;}
-(void)performBlock:(void(^)(void))b{if(main){dispatch_async(dispatch_get_main_queue(),b);return;}{std::lock_guard<std::mutex> l(loop->g);loop->q.push_back([b copy]);}loop->c.notify_all();}
-(void)addTimer:(NSTimer*)t forMode:(NSString*)m{[t start];}
-(void)run{if(main){[NSApp run];return;}CFRunLoopRun();}
-(BOOL)runMode:(NSString*)m beforeDate:(NSDate*)d{return [self spin:.01];}-(void)runUntilDate:(NSDate*)d{const double end=now_()+d.timeIntervalSinceNow;do{[self spin:std::max(0.,std::min(.01,end-now_()))];}while(now_()<end);}
-(BOOL)spin:(double)secs{@autoreleasepool{if(main){sys_pump(secs);dispatch_main_drain();void showAll();showAll();lift();return YES;}
 std::unique_lock<std::mutex> l(loop->g);loop->c.wait_for(l,std::chrono::duration<double>(secs),[&]{return !loop->q.empty()||loop->over;});while(!loop->q.empty()){auto b=loop->q.front();loop->q.pop_front();l.unlock();b();l.lock();}return YES;}}
@end
static std::map<void*,NSRunLoop*> *homes;static std::mutex homeGate;      // 哪条线程的循环
void kit_onThread(id t,void(^b)(void),bool wait){NSRunLoop *l=nil;if(((NSThread*)t)==NSThread.mainThread)l=NSRunLoop.mainRunLoop;else{std::lock_guard<std::mutex> g(homeGate);if(homes){auto i=homes->find((__bridge void*)t);if(i!=homes->end())l=i->second;}}if(!l)return;if(!wait){[l performBlock:b];return;}dispatch_semaphore_t s=dispatch_semaphore_create(0);[l performBlock:^{b();dispatch_semaphore_signal(s);}];dispatch_semaphore_wait(s,DISPATCH_TIME_FOREVER);}
extern "C" void CFRunLoopRun(void){NSRunLoop *l=NSRunLoop.currentRunLoop;while(!l->loop->over)[l spin:1];}
@implementation NSTimer{void(^b)(NSTimer*);double every;BOOL again;std::atomic<bool> dead;__weak id who;SEL what;}
@synthesize tolerance,userInfo;
+(NSTimer*)timerWithTimeInterval:(NSTimeInterval)s repeats:(BOOL)r block:(void(^)(NSTimer*))f{NSTimer *t=[self new];t->b=[f copy];t->every=std::max(s,.0005);t->again=r;return t;}
+(NSTimer*)scheduledTimerWithTimeInterval:(NSTimeInterval)s repeats:(BOOL)r block:(void(^)(NSTimer*))f{NSTimer *t=[self timerWithTimeInterval:s repeats:r block:f];[t start];return t;}
+(NSTimer*)scheduledTimerWithTimeInterval:(NSTimeInterval)s target:(id)o selector:(SEL)f userInfo:(id)u repeats:(BOOL)r{__weak id w=o;return [self scheduledTimerWithTimeInterval:s repeats:r block:^(NSTimer *t){id x=w;if(x)((void(*)(id,SEL,id))objc_msg_lookup(x,f))(x,f,t);}];}
-(void)start{[self next:now_()+every];}
-(void)next:(double)at{NSTimer *me=self;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(std::max(0.,at-now_())*1e9)),dispatch_get_main_queue(),^{if(me->dead)return;me->b(me);if(!me->again)me->dead=true;else if(!me->dead)[me next:std::max(at+me->every,now_()-me->every)];});}      // 照原定的钟点排，不越走越慢；欠多了不补
-(void)invalidate{dead=true;}-(BOOL)isValid{return !dead;}-(void)fire{if(!dead)b(self);}
@end
void homeIs(NSRunLoop *l){std::lock_guard<std::mutex> g(homeGate);if(!homes)homes=new std::map<void*,NSRunLoop*>;(*homes)[(__bridge void*)NSThread.currentThread]=l;}
// ---------- 催画 ----------
@implementation CAMetalDisplayLinkUpdate{@public id<CAMetalDrawable> d;double a,b;} -(id<CAMetalDrawable>)drawable{return d;}-(CFTimeInterval)targetTimestamp{return a;}-(CFTimeInterval)targetPresentationTimestamp{return b;}@end
@implementation CAMetalDisplayLink{@public CAMetalLayer *on;NSRunLoop *where;std::atomic<bool> busy,dead;} @synthesize delegate,preferredFrameRateRange,preferredFrameLatency,paused;
-(instancetype)initWithMetalLayer:(CAMetalLayer*)l{on=l;return self;}
-(void)addToRunLoop:(NSRunLoop*)r forMode:(NSString*)m{where=r;std::lock_guard<std::mutex> g(bells->g);bells->links.push_back(self);}
-(void)removeFromRunLoop:(NSRunLoop*)r forMode:(NSString*)m{std::lock_guard<std::mutex> g(bells->g);auto &v=bells->links;CAMetalDisplayLink *me=self;v.erase(std::remove_if(v.begin(),v.end(),[&](CAMetalDisplayLink *x){return x==me;}),v.end());}
-(void)invalidate{dead=true;[self removeFromRunLoop:nil forMode:nil];if(where&&!where->main){NSRunLoop *w=where;[w performBlock:^{w->loop->over=true;}];}}
-(void)ring:(double)due show:(double)show{if(paused||dead||busy.exchange(true))return;CAMetalDisplayLink *me=self;[where performBlock:^{if(!me->dead&&!me.paused){id<CAMetalDrawable> d=[me->on take];if(d){CAMetalDisplayLinkUpdate *u=[CAMetalDisplayLinkUpdate new];u->d=d;u->a=due;u->b=show;const double t=now_();[(id<CAMetalDisplayLinkDelegate>)me.delegate metalDisplayLink:me needsUpdate:u];toil(now_()-t);}}me->busy=false;}];}
@end
@implementation CADisplayLink{@public __weak id who;SEL what;NSRunLoop *where;std::atomic<bool> busy,dead;double a,b;} @synthesize preferredFrameRateRange,paused;
+(instancetype)displayLinkWithTarget:(id)t selector:(SEL)s{CADisplayLink *l=[self new];l->who=t;l->what=s;return l;}-(CFTimeInterval)timestamp{return a;}-(CFTimeInterval)targetTimestamp{return b;}-(CFTimeInterval)duration{return b-a;}
-(void)addToRunLoop:(NSRunLoop*)r forMode:(NSString*)m{where=r;std::lock_guard<std::mutex> g(bells->g);bells->plain.push_back(self);}-(void)invalidate{dead=true;std::lock_guard<std::mutex> g(bells->g);auto &v=bells->plain;CADisplayLink *me=self;v.erase(std::remove_if(v.begin(),v.end(),[&](CADisplayLink *x){return x==me;}),v.end());}
-(void)ring:(double)due show:(double)show{if(paused||dead||busy.exchange(true))return;CADisplayLink *me=self;[where performBlock:^{id x=me->who;if(x&&!me->dead){me->a=due;me->b=show;((void(*)(id,SEL,id))objc_msg_lookup(x,me->what))(x,me->what,me);}me->busy=false;}];}
@end
static void hear(double due,double show){vector<CAMetalDisplayLink*> a;vector<CADisplayLink*> b;{std::lock_guard<std::mutex> g(bells->g);a=bells->links;b=bells->plain;}for(auto l:a)[l ring:due show:show];for(auto l:b)[l ring:due show:show];}
// ---------- 颜色、屏幕、光标、事件 ----------
@implementation NSColor{CGFloat v[4];CGColorRef c;}
+(NSColor*)colorWithSRGBRed:(CGFloat)r green:(CGFloat)g blue:(CGFloat)b alpha:(CGFloat)a{NSColor *o=[self new];o->v[0]=r;o->v[1]=g;o->v[2]=b;o->v[3]=a;o->c=CGColorCreateSRGB(r,g,b,a);return o;}+(NSColor*)colorWithWhite:(CGFloat)w alpha:(CGFloat)a{return [self colorWithSRGBRed:w green:w blue:w alpha:a];}+(NSColor*)blackColor{return [self colorWithWhite:0 alpha:1];}+(NSColor*)whiteColor{return [self colorWithWhite:1 alpha:1];}+(NSColor*)clearColor{return [self colorWithWhite:0 alpha:0];}
-(NSColor*)colorWithAlphaComponent:(CGFloat)a{return [NSColor colorWithSRGBRed:v[0] green:v[1] blue:v[2] alpha:a];}-(CGColorRef)CGColor{return (CGColorRef)CFAutorelease(CGColorRetain(c));}-(CGFloat)redComponent{return v[0];}-(CGFloat)greenComponent{return v[1];}-(CGFloat)blueComponent{return v[2];}-(CGFloat)alphaComponent{return v[3];}-(void)dealloc{CGColorRelease(c);}
@end
#define KIT_PART 3
#include KIT_SYS
#undef KIT_PART
static struct{NSEventMask m;NSEvent*(^b)(NSEvent*);}ears[8];static int nEar;static NSEventModifierFlags mods(){return sys_mods();}      // Ctrl 顶苹果的 Command
#if !TARGET_OS_IPHONE                                      // 手机上事件那个类在 main/app/ios/view.m
struct KitWheel{int d;};CGEventRef CGEventCreateScrollWheelEvent(void *s,int unit,int n,int d,...){auto *w=(KitWheel*)calloc(1,64);w->d=d;return w;}
@implementation NSEvent @synthesize type,locationInWindow,keyCode,characters,charactersIgnoringModifiers,modifierFlags,ARepeat,phase,momentumPhase,scrollingDeltaX,scrollingDeltaY,deltaY,magnification,hasPreciseScrollingDeltas,clickCount,windowNumber,buttonNumber,timestamp,pressure,window;
+(NSEvent*)keyEventWithType:(NSEventType)t location:(NSPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c characters:(NSString*)a charactersIgnoringModifiers:(NSString*)b isARepeat:(BOOL)r keyCode:(unsigned short)k{NSEvent *e=[self new];e.type=t;e.locationInWindow=p;e.modifierFlags=m;e.timestamp=s;e.windowNumber=n;e.characters=a;e.charactersIgnoringModifiers=b;e.ARepeat=r;e.keyCode=k;return e;}
+(NSEvent*)mouseEventWithType:(NSEventType)t location:(NSPoint)p modifierFlags:(NSEventModifierFlags)m timestamp:(NSTimeInterval)s windowNumber:(NSInteger)n context:(id)c eventNumber:(NSInteger)x clickCount:(NSInteger)k pressure:(float)f{NSEvent *e=[self new];e.type=t;e.locationInWindow=p;e.modifierFlags=m;e.timestamp=s;e.windowNumber=n;e.clickCount=k;e.pressure=f;return e;}
+(NSEvent*)eventWithCGEvent:(void*)c{NSEvent *e=[self new];e.type=NSEventTypeScrollWheel;e.scrollingDeltaY=((KitWheel*)c)->d;e.hasPreciseScrollingDeltas=YES;return e;}+(id)addLocalMonitorForEventsMatchingMask:(NSEventMask)m handler:(NSEvent*(^)(NSEvent*))b{if(nEar<8){ears[nEar].m=m;ears[nEar++].b=[b copy];}return @(nEar);}+(NSEventModifierFlags)modifierFlags{return mods();}+(NSPoint)mouseLocation{POINT p;GetCursorPos(&p);return NSMakePoint(p.x/scale,-p.y/scale);}
@end
#endif
// ---------- 视图 ----------
@implementation NSResponder @synthesize nextResponder;-(BOOL)acceptsFirstResponder{return NO;}-(BOOL)becomeFirstResponder{return YES;}-(BOOL)resignFirstResponder{return YES;}
#define PASS(S) -(void)S:(NSEvent*)e{[self.nextResponder S:e];}
PASS(keyDown)PASS(keyUp)PASS(flagsChanged)PASS(mouseDown)PASS(mouseUp)PASS(mouseDragged)PASS(mouseMoved)PASS(rightMouseDown)PASS(rightMouseUp)PASS(scrollWheel)PASS(magnifyWithEvent)PASS(pressureChangeWithEvent)
-(void)cancelOperation:(id)s{}-(void)selectAll:(id)s{}-(void)insertNewline:(id)s{}-(void)insertTab:(id)s{}-(void)insertBacktab:(id)s{}
@end
@interface NSView(){@public NSRect f_;CALayer *l_;NSMutableArray<NSView*> *subs;__weak NSView *up_;__weak NSWindow *w_;BOOL hid,need;CGFloat al;bool sizing;}@end
@interface KitMover:NSObject{@public NSView *v;}@end
@implementation KitMover -(void)setAlphaValue:(CGFloat)a{CALayer *l=v.layer;Ink k;const double was=[l seen:"opacity" or:l.opacity];v->al=a;[l removeAnimationForKey:@"opacity"];l.opacity=a;Deal d=deal().size()?deal().back():Deal{};const double secs=NSAnimationContext.currentContext.duration;(void)d;CABasicAnimation *m=slide(@"opacity",was,a);m.duration=secs;m.timingFunction=NSAnimationContext.currentContext.timingFunction?:[CAMediaTimingFunction functionWithName:@"default"];if(secs>0&&was!=a)[l addAnimation:m forKey:@"opacity"];}-(void)setFrame:(NSRect)r{v.frame=r;}-(void)setHidden:(BOOL)h{v.hidden=h;}@end
static vector<__weak NSView*> *wants;
@implementation NSView @synthesize wantsLayer,needsLayout,postsFrameChangedNotifications,translatesAutoresizingMaskIntoConstraints,autoresizingMask,identifier,toolTip;
-(instancetype)initWithFrame:(NSRect)r{self=[super init];f_=r;al=1;subs=[NSMutableArray array];return self;}-(instancetype)init{return [self initWithFrame:NSZeroRect];}
#if TARGET_OS_IPHONE                                       // 手机的视图：层的种类问 layerClass，尺寸变了、上了窗口叫一声 layoutSubviews
+(Class)layerClass{return CALayer.class;}-(CALayer*)makeBackingLayer{return [[[self class] layerClass] layer];}-(void)layoutSubviews{}
#define LAID(v) [(v) layoutSubviews]
#else
-(CALayer*)makeBackingLayer{return [CALayer layer];}
#define LAID(v)
#endif
-(CALayer*)layer{if(!l_){l_=[self makeBackingLayer];l_->view=self;l_.delegate=self;l_.anchorPoint=CGPointZero;l_.bounds=CGRectMake(0,0,f_.size.width,f_.size.height);l_.position=f_.origin;l_.hidden=hid;l_.opacity=al;}return l_;}-(void)setLayer:(CALayer*)l{l_=l;l->view=self;l.anchorPoint=CGPointZero;l.bounds=CGRectMake(0,0,f_.size.width,f_.size.height);l.position=f_.origin;}
-(NSRect)frame{return f_;}-(NSRect)bounds{return NSMakeRect(0,0,f_.size.width,f_.size.height);}-(void)setBounds:(NSRect)r{}-(void)setFrame:(NSRect)r{[self setFrameOrigin:r.origin];[self setFrameSize:r.size];}-(void)setFrameOrigin:(NSPoint)p{f_.origin=p;self.layer.position=p;}
-(void)setFrameSize:(NSSize)z{const NSSize was=f_.size;f_.size=z;self.layer.bounds=CGRectMake(0,0,z.width,z.height);if(was.width==z.width&&was.height==z.height)return;for(NSView *v in subs.copy){NSRect r=v->f_;const NSUInteger m=v.autoresizingMask;if(m&NSViewWidthSizable)r.size.width+=z.width-was.width;if(m&NSViewHeightSizable)r.size.height+=z.height-was.height;if(m)v.frame=r;}self.needsDisplay=YES;if(postsFrameChangedNotifications)[NSNotificationCenter.defaultCenter postNotificationName:NSViewFrameDidChangeNotification object:self];LAID(self);}
-(NSView*)superview{return up_;}-(NSArray*)subviews{return subs.copy;}-(NSWindow*)window{return w_;}
-(void)into:(NSWindow*)w{if(w==w_)return;[self viewWillMoveToWindow:w];w_=w;[self viewDidMoveToWindow];if(w){[self viewDidChangeBackingProperties];self.needsDisplay=YES;LAID(self);}for(NSView *v in subs.copy)[v into:w];}
-(void)addSubview:(NSView*)v positioned:(NSWindowOrderingMode)m relativeTo:(NSView*)o{if(!v)return;Ink k;NSWindow *had=v->w_;if(v->up_){[v->up_->subs removeObject:v];[v.layer removeFromSuperlayer];}NSUInteger i=o?[subs indexOfObject:o]:NSNotFound;if(i==NSNotFound)i=m==NSWindowBelow?0:subs.count;else if(m!=NSWindowBelow)i++;[subs insertObject:v atIndex:i];
 // 视图自带的层排在自己加的层底下，次序照视图
 CALayer *me=self.layer;size_t at=0;if(i>0){CALayer *b=[subs[i-1] layer];while(at<me->kids.size()&&me->kids[at]!=b)at++;at=std::min(me->kids.size(),at+1);}[me insertSublayer:v.layer atIndex:unsigned(at)];v->up_=self;v.nextResponder=self;[v viewDidMoveToSuperview];if(had!=w_||w_)[v into:w_];}
-(void)addSubview:(NSView*)v{[self addSubview:v positioned:NSWindowAbove relativeTo:nil];}
-(void)removeFromSuperview{NSView *u=up_;if(!u)return;Ink k;NSWindow *w=w_;NSView *keep=self;[self.layer removeFromSuperlayer];[u->subs removeObject:self];up_=nil;self.nextResponder=nil;NSResponder *r=w.firstResponder;if([r isKindOfClass:NSView.class]&&[(NSView*)r isDescendantOf:self])[w makeFirstResponder:nil];[self into:nil];(void)keep;}
-(BOOL)isDescendantOf:(NSView*)o{for(NSView *v=self;v;v=v->up_)if(v==o)return YES;return NO;}
-(BOOL)isHidden{return hid;}-(BOOL)isHiddenOrHasHiddenAncestor{for(NSView *v=self;v;v=v->up_)if(v->hid)return YES;return NO;}-(void)setHidden:(BOOL)h{if(h==hid)return;hid=h;self.layer.hidden=h;h?[self viewDidHide]:[self viewDidUnhide];}
-(CGFloat)alphaValue{return al;}-(void)setAlphaValue:(CGFloat)a{al=a;[self.layer removeAnimationForKey:@"opacity"];self.layer.opacity=a;}
-(BOOL)needsDisplay{return need;}-(void)setNeedsDisplay:(BOOL)b{if(b&&!need){need=YES;void(^go)(void)=^{if(!wants)wants=new vector<__weak NSView*>;wants->push_back(self);};if(onMain())go();else dispatch_async(dispatch_get_main_queue(),go);}else if(!b)need=NO;}
-(void)displayIfNeeded{if(!need||!w_)return;need=NO;if(self.wantsUpdateLayer)[self updateLayer];}-(void)display{need=YES;[self displayIfNeeded];}

#if TARGET_OS_IPHONE                                       // 铺满窗口的那些层才问，和窗口的一样；小块的不问
-(UIEdgeInsets)safeAreaInsets{NSWindow *w=self.window;return w&&CGSizeEqualToSize(self.bounds.size,w.contentView.bounds.size)?w.safeAreaInsets:UIEdgeInsets{};}
#else
-(NSEdgeInsets)safeAreaInsets{return {};}
#endif
-(BOOL)inLiveResize{return sizing;}-(BOOL)wantsUpdateLayer{return NO;}-(BOOL)isFlipped{return NO;}-(NSArray*)trackingAreas{return @[];}-(void)updateLayer{}-(void)drawRect:(NSRect)r{}-(void)layout{}-(void)layoutSubtreeIfNeeded{}-(void)viewDidMoveToWindow{}-(void)viewWillMoveToWindow:(NSWindow*)w{}-(void)viewDidMoveToSuperview{}-(void)viewDidChangeBackingProperties{}-(void)viewDidHide{}-(void)viewDidUnhide{}-(void)viewDidEndLiveResize{}-(void)viewWillStartLiveResize{}
-(NSPoint)root:(NSPoint)p{for(NSView *v=self;v;v=v->up_){p.x+=v->f_.origin.x;p.y+=v->f_.origin.y;}return p;}
-(NSPoint)convertPoint:(NSPoint)p fromView:(NSView*)v{if(v)p=[v root:p];const NSPoint o=[self root:NSZeroPoint];return NSMakePoint(p.x-o.x,p.y-o.y);}-(NSPoint)convertPoint:(NSPoint)p toView:(NSView*)v{p=[self root:p];if(!v)return p;const NSPoint o=[v root:NSZeroPoint];return NSMakePoint(p.x-o.x,p.y-o.y);}
-(NSRect)convertRect:(NSRect)r toView:(NSView*)v{const NSPoint p=[self convertPoint:r.origin toView:v];return NSMakeRect(p.x,p.y,r.size.width,r.size.height);}-(NSRect)convertRect:(NSRect)r fromView:(NSView*)v{const NSPoint p=[self convertPoint:r.origin fromView:v];return NSMakeRect(p.x,p.y,r.size.width,r.size.height);}
-(NSView*)hitTest:(NSPoint)p{if(hid||!NSPointInRect(p,f_))return nil;const NSPoint q=NSMakePoint(p.x-f_.origin.x,p.y-f_.origin.y);for(NSView *v in [(NSArray*)subs.copy reverseObjectEnumerator])if(NSView *h=[v hitTest:q])return h;return self;}      // p 是上一层的坐标
-(void)updateTrackingAreas{}-(void)addTrackingArea:(NSTrackingArea*)a{}-(void)removeTrackingArea:(NSTrackingArea*)a{}-(instancetype)animator{KitMover *m=[KitMover new];m->v=self;return (id)m;}-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}-(BOOL)mouseDownCanMoveWindow{return NO;}-(void)resetCursorRects{}-(void)addCursorRect:(NSRect)r cursor:(NSCursor*)c{}-(NSView*)viewWithTag:(NSInteger)t{return nil;}
-(CADisplayLink*)displayLinkWithTarget:(id)t selector:(SEL)s{return [CADisplayLink displayLinkWithTarget:t selector:s];}
@end
void showAll(){if(!wants)return;for(int i=0;i<4&&wants->size();i++){auto v=std::move(*wants);wants->clear();for(auto &w:v){NSView *x=w;[x displayIfNeeded];}}}
@implementation NSTrackingArea{__weak id o_;} -(instancetype)initWithRect:(NSRect)r options:(NSUInteger)o owner:(id)w userInfo:(NSDictionary*)u{o_=w;return self;}-(id)owner{return o_;}@end
@implementation MTKView{CGSize big;      // 自己记着的画布大小：外头把图层单独收成 8×8（进城时），这个数不跟着变，和苹果一样
 CADisplayLink *tick;id<CAMetalDrawable> cur;BOOL still;} @synthesize delegate,device,depthStencilPixelFormat,clearColor,sampleCount,preferredFramesPerSecond,enableSetNeedsDisplay,autoResizeDrawable;
-(CALayer*)makeBackingLayer{CAMetalLayer *l=[CAMetalLayer layer];l.framebufferOnly=YES;return l;}
-(instancetype)initWithFrame:(CGRect)r device:(id<MTLDevice>)d{self=[super initWithFrame:r];device=d;autoResizeDrawable=YES;preferredFramesPerSecond=60;((CAMetalLayer*)self.layer).device=d;[self fit];return self;}-(instancetype)initWithFrame:(NSRect)r{return [self initWithFrame:r device:MTLCreateSystemDefaultDevice()];}
-(void)fit{if(!autoResizeDrawable)return;const double k=scale;const CGSize z=CGSizeMake(round(self.bounds.size.width*k),round(self.bounds.size.height*k)),was=self.drawableSize;if(z.width==was.width&&z.height==was.height)return;self.drawableSize=z;if([delegate respondsToSelector:@selector(mtkView:drawableSizeWillChange:)])[(id<MTKViewDelegate>)delegate mtkView:self drawableSizeWillChange:z];}
-(void)setFrameSize:(NSSize)z{[super setFrameSize:z];[self fit];}-(void)viewDidChangeBackingProperties{[super viewDidChangeBackingProperties];[self fit];}
-(MTLPixelFormat)colorPixelFormat{return ((CAMetalLayer*)self.layer).pixelFormat;}-(void)setColorPixelFormat:(MTLPixelFormat)f{((CAMetalLayer*)self.layer).pixelFormat=f;}-(CGSize)drawableSize{return big;}-(void)setDrawableSize:(CGSize)z{big=z;((CAMetalLayer*)self.layer).drawableSize=z;}-(BOOL)framebufferOnly{return ((CAMetalLayer*)self.layer).framebufferOnly;}-(void)setFramebufferOnly:(BOOL)b{((CAMetalLayer*)self.layer).framebufferOnly=b;}
-(BOOL)paused{return still;}-(void)setPaused:(BOOL)p{still=p;if(!p&&!tick){tick=[CADisplayLink displayLinkWithTarget:self selector:@selector(kitTick:)];[tick addToRunLoop:NSRunLoop.mainRunLoop forMode:@""];}tick.paused=p;}
-(void)kitTick:(id)s{if(self.window&&!self.hidden)[self draw];}-(void)draw{if(delegate)[(id<MTKViewDelegate>)delegate drawInMTKView:self];else [self drawRect:self.bounds];cur=nil;}
-(id<CAMetalDrawable>)currentDrawable{if(!cur)cur=[(CAMetalLayer*)self.layer nextDrawable];return cur;}-(MTLRenderPassDescriptor*)currentRenderPassDescriptor{id<CAMetalDrawable> d=self.currentDrawable;if(!d)return nil;MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor renderPassDescriptor];p.colorAttachments[0].texture=d.texture;p.colorAttachments[0].loadAction=MTLLoadActionClear;p.colorAttachments[0].clearColor=clearColor;p.colorAttachments[0].storeAction=MTLStoreActionStore;return p;}
@end
// ---------- 渐变一组 ----------
static thread_local void *ctx_;static NSAnimationContext *ctxGet(){return (__bridge NSAnimationContext*)ctx_;}static void ctxSet(NSAnimationContext *c){void *was=ctx_;ctx_=(__bridge_retained void*)c;if(was)CFRelease(was);}
@implementation NSAnimationContext @synthesize duration,allowsImplicitAnimation,timingFunction;-(instancetype)init{duration=.25;return self;}+(NSAnimationContext*)currentContext{if(!ctx_)ctxSet([self new]);return ctxGet();}+(void)beginGrouping{}+(void)endGrouping{}
+(void)runAnimationGroup:(void(^)(NSAnimationContext*))b completionHandler:(void(^)(void))c{NSAnimationContext *was=ctxGet();ctxSet([self new]);b(ctxGet());const double d=ctxGet().duration;ctxSet(was);if(c)after(d,c);}@end
// ---------- 菜单 ----------
@implementation NSMenuItem @synthesize title,keyEquivalent,action,target,submenu,state,tag,enabled,hidden,keyEquivalentModifierMask,representedObject;-(instancetype)initWithTitle:(NSString*)t action:(SEL)a keyEquivalent:(NSString*)k{title=t;action=a;keyEquivalent=k;enabled=YES;return self;}+(instancetype)separatorItem{return [[self alloc]initWithTitle:@"" action:nil keyEquivalent:@""];}@end
@implementation NSMenu{NSMutableArray *all;} @synthesize title,autoenablesItems;-(instancetype)initWithTitle:(NSString*)t{title=t;all=[NSMutableArray array];return self;}-(instancetype)init{return [self initWithTitle:@""];}-(NSArray*)itemArray{return all.copy;}-(void)addItem:(NSMenuItem*)i{[all addObject:i];}-(NSMenuItem*)addItemWithTitle:(NSString*)t action:(SEL)a keyEquivalent:(NSString*)k{NSMenuItem *i=[[NSMenuItem alloc]initWithTitle:t action:a keyEquivalent:k];[all addObject:i];return i;}-(NSMenuItem*)itemWithTag:(NSInteger)t{for(NSMenuItem *i in all)if(i.tag==t)return i;return nil;}-(void)removeAllItems{[all removeAllObjects];}@end
@implementation NSWorkspace +(NSWorkspace*)sharedWorkspace{static NSWorkspace *w;if(!w)w=[self new];return w;}-(BOOL)openURL:(NSURL*)u{return sys_open(u.path);}@end
@implementation NSHapticFeedbackManager +(id)defaultPerformer{static id m;if(!m)m=[self new];return m;}-(void)performFeedbackPattern:(NSInteger)p performanceTime:(NSUInteger)t{}@end
#define KIT_PART 4
#include KIT_SYS
#undef KIT_PART
// ---------- 输入框 ----------
@implementation NSFont @end @implementation NSTextFieldCell @synthesize scrollable,wraps;@end
@implementation NSTextInputContext -(void)discardMarkedText{sys_unmark();}@end
@implementation NSControl @end
@interface NSTextField(){@public NSString *say_;NSTextView *ed;NSTextFieldCell *ce;}-(void)redraw;-(void)told;@end
static NSUInteger glyphs(NSString *s,NSUInteger i,int by){if(by>0&&i<s.length)return NSMaxRange([s rangeOfComposedCharacterSequenceAtIndex:i]);if(by<0&&i>0)return [s rangeOfComposedCharacterSequenceAtIndex:i-1].location;return i;}
@implementation NSTextView @synthesize insertionPointColor,markedTextAttributes;
-(NSRange)selectedRange{return pick;}-(void)setSelectedRange:(NSRange)r{const NSUInteger n=box.stringValue.length;r.location=MIN(r.location,n);r.length=MIN(r.length,n-r.location);pick=r;[box redraw];}-(BOOL)hasMarkedText{return mark.length>0;}-(NSRange)markedRange{return mark.length?NSMakeRange(pick.location,mark.length):NSMakeRange(NSNotFound,0);}-(NSString*)string{return box.stringValue;}-(void)setString:(NSString*)s{box.stringValue=s;}-(NSTextInputContext*)inputContext{static NSTextInputContext *c;if(!c)c=[NSTextInputContext new];return c;}
-(BOOL)acceptsFirstResponder{return YES;}-(BOOL)resignFirstResponder{mark=nil;caretOn=false;[box redraw];return YES;}-(BOOL)becomeFirstResponder{caretOn=true;__weak NSTextView *me=self;[NSTimer scheduledTimerWithTimeInterval:.53 repeats:YES block:^(NSTimer *t){NSTextView *s=me;if(!s||stageWin.firstResponder!=s){[t invalidate];return;}s->caretOn=!s->caretOn;[s->box redraw];}];[box redraw];return YES;}
-(void)unmarkText{mark=nil;[box redraw];}
-(void)insertText:(id)s replacementRange:(NSRange)r{mark=nil;if(r.location!=NSNotFound&&r.location<=box.stringValue.length)pick=r;[self kitChar:s];}-(void)selectAll:(id)s{pick=NSMakeRange(0,box.stringValue.length);[box redraw];}
-(void)kitChar:(NSString*)s{NSString *v=box->say_;pick.length=MIN(pick.length,v.length-MIN(v.length,pick.location));box->say_=[v stringByReplacingCharactersInRange:pick withString:s];pick=NSMakeRange(pick.location+s.length,0);caretOn=true;[box told];}
-(void)kitMark:(NSString*)s{mark=s.length?[s copy]:nil;[box redraw];}
-(NSPoint)kitCaret{return [box convertPoint:NSMakePoint(box.bounds.size.width*.1,0) toView:nil];}
-(void)selector:(SEL)s else:(void(^)(void))b{id d=box.delegate;SEL q=@selector(control:textView:doCommandBySelector:);if([d respondsToSelector:q]&&((BOOL(*)(id,SEL,id,id,SEL))objc_msg_lookup(d,q))(d,q,box,self,s))return;if(b)b();}
-(BOOL)kitKey:(NSEvent*)e{
 NSString *v=box.stringValue;const bool cmd=mods()&NSEventModifierFlagCommand,shift=mods()&NSEventModifierFlagShift;switch(e.keyCode){
  case 36:case 76:[self selector:@selector(insertNewline:) else:nil];return YES;case 53:[self selector:@selector(cancelOperation:) else:nil];return YES;case 48:[self selector:shift?@selector(insertBacktab:):@selector(insertTab:) else:nil];return YES;
  case 51:case 117:if(!pick.length){const NSUInteger t=glyphs(v,pick.location,e.keyCode==51?-1:1);pick=t<pick.location?NSMakeRange(t,pick.location-t):NSMakeRange(pick.location,t-pick.location);}if(pick.length)[self kitChar:@""];return YES;
  case 123:pick=NSMakeRange(pick.length?pick.location:glyphs(v,pick.location,-1),0);break;case 124:pick=NSMakeRange(pick.length?NSMaxRange(pick):glyphs(v,pick.location,1),0);break;case 115:pick=NSMakeRange(0,0);break;case 119:pick=NSMakeRange(v.length,0);break;
  default:if(!cmd)return NO;if(e.keyCode==0){[self selectAll:nil];return YES;}
   if((e.keyCode==8||e.keyCode==7)&&pick.length){sys_copy([v substringWithRange:pick]);if(e.keyCode==7)[self kitChar:@""];}
   if(e.keyCode==9)if(NSString *t=sys_paste())[self kitChar:t];return YES;}
 caretOn=true;[box redraw];return YES;
}
@end
@implementation NSTextField @synthesize font,textColor,alignment,bordered,bezeled,drawsBackground,usesSingleLineMode,focusRingType,delegate,placeholderAttributedString;
+(instancetype)textFieldWithString:(NSString*)s{NSTextField *f=[[self alloc]initWithFrame:NSZeroRect];f->say_=[s copy];f->ed=[NSTextView new];f->ed->box=f;f->ce=[NSTextFieldCell new];f.nextResponder=nil;return f;}
-(NSString*)stringValue{return say_;}-(void)setStringValue:(NSString*)s{say_=[s copy];if(NSMaxRange(ed->pick)>s.length)ed->pick=NSMakeRange(s.length,0);[self redraw];}-(NSTextFieldCell*)cell{return ce;}-(NSTextView*)currentEditor{return ed;}-(BOOL)acceptsFirstResponder{return YES;}-(void)setFrame:(NSRect)r{[super setFrame:r];[self redraw];}
-(CGFloat)rise{return CTFontGetAscent((__bridge CTFontRef)font);}-(CGFloat)firstBaselineOffsetFromTop{return ceil([self rise])+1;}-(NSSize)intrinsicContentSize{return NSMakeSize(-1,ceil([self rise])+ceil(CTFontGetDescent((__bridge CTFontRef)font))+3);}
-(void)told{[self redraw];id d=self.delegate;if([d respondsToSelector:@selector(controlTextDidChange:)])((void(*)(id,SEL,id))objc_msg_lookup(d,@selector(controlTextDidChange:)))(d,@selector(controlTextDidChange:),[NSNotification notificationWithName:@"NSControlTextDidChange" object:self userInfo:nil]);}
-(void)mouseDown:(NSEvent*)e{[self.window makeFirstResponder:self];ed.selectedRange=NSMakeRange(say_.length,0);}
-(void)redraw{                                              // 字、没选定的拼音、光标，自己画成一张图
 const double k=scale,w=self.bounds.size.width,h=self.bounds.size.height;if(w<1||h<1||!font||!self.window)return;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,size_t(ceil(w*k)),size_t(ceil(h*k)),8,0,s,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGColorSpaceRelease(s);CGContextScaleCTM(c,k,k);
 auto line=[&](NSString *t,CGColorRef ink){NSDictionary *a=@{(__bridge id)kCTFontAttributeName:font,(__bridge id)kCTForegroundColorAttributeName:(__bridge id)ink};return CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)[[NSAttributedString alloc]initWithString:t attributes:a]);};
 NSString *m=ed->mark?:@"",*all=[say_ stringByReplacingCharactersInRange:NSMakeRange(MIN(ed->pick.location,say_.length),0) withString:m];const bool on=stageWin.firstResponder==ed;CTLineRef l=all.length||!placeholderAttributedString?line(all,textColor.CGColor):CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)placeholderAttributedString);
 const double wide=all.length?CTLineGetTypographicBounds(l,NULL,NULL,NULL):0,y=h-self.firstBaselineOffsetFromTop;const NSUInteger at=ed->pick.location;const double caret=all.length?CTLineGetOffsetForStringIndex(l,at+m.length,NULL):0;double x=alignment==NSTextAlignmentCenter?(w-(all.length?wide:CTLineGetTypographicBounds(l,NULL,NULL,NULL)))/2:2;if(all.length&&x+caret>w-2)x=w-2-caret;
 CGContextSetTextPosition(c,x,y);if(ed->pick.length&&on){const double a=CTLineGetOffsetForStringIndex(l,at,NULL),b=CTLineGetOffsetForStringIndex(l,at+ed->pick.length,NULL);CGContextSaveGState(c);CGContextSetAlpha(c,.25);CGContextSetFillColorWithColor(c,textColor.CGColor);CGContextFillRect(c,CGRectMake(x+a,0,b-a,h));CGContextRestoreGState(c);}CTLineDraw(l,c);CGContextSetFillColorWithColor(c,(ed.insertionPointColor?:textColor).CGColor);
 if(m.length){const double a=CTLineGetOffsetForStringIndex(l,at,NULL);CGContextFillRect(c,CGRectMake(x+a,y-3,caret-a,1));}if(on&&ed->caretOn&&!ed->pick.length)CGContextFillRect(c,CGRectMake((all.length?x+caret:alignment==NSTextAlignmentCenter?w/2:2),1,1.5,h-2));
 CGImageRef im=CGBitmapContextCreateImage(c);[CATransaction begin];[CATransaction setDisableActions:YES];self.layer.contents=(__bridge id)im;[CATransaction commit];CGImageRelease(im);CGContextRelease(c);CFRelease(l);
}
@end
