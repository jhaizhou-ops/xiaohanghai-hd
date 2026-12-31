// 海战界面的摆放和手势。每一件是一个图层，内容变了才在后台重画一次，不占战场的帧；画法在 coasts/sailing/source/fray.inc。
// 玩家自己只掌舵旗舰，和航行同一套（作者 2026-12-24 定）：左下角按住推舵轮，往哪边推船就往哪边走；也能点海面。帆自动找最好的角度，一直张满。没有罗经：射界画在自己船边的海面上（marks111.inc），画面外的敌船贴在屏幕边上指方向，风向在顶条当中。
// 炮由船自己打，舷侧对着谁就打谁；贴上敌船就是接舷；驶出战场就是脱离。
// 僚舰（作者 2026-12-23 定）：开战停住，点船定一次打法，点「开战」；战中一暂停，点僚舰再点海面是去那里、点敌船是打它。
// 除此之外不要再加开火、一键脱离这类操作（「不要擅自加功能点带来新的界面交互设计」）。
#include <sstream>
#include "coasts/sailing/source/instruments.h"
#include "app/screen.h"
#include "app/input.h"
#include "coasts/sailing/source/hudcost.h"
#include "model/stocktab.h"
#include "prism.h"      // 敌方旗舰头上的红棱锥
extern "C" void sv_frayRoll(double half);extern "C" void sv_frayRoom(int tight,int finger,double w,double h);   // 图解用：手机排法、是不是用手指、画布多大，按设计单位
typedef struct{int won,bust[2],fell[2];char name[2][64],say[128];}SVVerdict;      // 单挑收场那一页，画法在 coasts/sailing/source/verdict.inc
enum{VD_MINE,VD_THEIRS,VD_MINE_END,VD_THEIRS_END,VD_SHADE,VD_SLASH,VD_WIN,VD_LOSE,VD_NAME_MINE,VD_NAME_THEIRS,VD_SAY_MINE,VD_SAY_THEIRS,VD_TOLL_MINE,VD_TOLL_THEIRS,VD_PARTS};
extern "C" void sv_verdictRoom(double w,double h,double left,double top,double right,double bottom,double ui);
extern "C" CGRect sv_verdictFrame(const SVVerdict*,int part);extern "C" CGPoint sv_verdictHeart(int who);
extern "C" CGImageRef sv_verdict(const SVVerdict*,int part,double scale) CF_RETURNS_RETAINED;
static void (^tuned111)(bool over,bool mute)=nil;            // 单独打一场时的海战曲，sounds56.inc 接上
static struct FrayNames{int bust[2]={-1,-1};char who[2][48]={},fort[48]={};} frayNames;       // 航行开战时告诉这边两位提督是谁
template<int N> static void fraySet(char (&to)[N],NSString *s){strlcpy(to,(s?:@"").UTF8String,N);}
static HandPad padStick;static std::mutex padGate;           // 手柄两根杆此刻在哪儿，sea_battle.mm 的 padFight 写
enum{FR_CUE=SF_PARTS,FR_MATE1,FR_MATE2,FR_MATE3,FR_CLASH2,FR_PARTS};      // 同时有两处在拼刀就两枚章：SF_CLASH、FR_CLASH2
//   // 四张僚舰小签：SF_MATE、FR_MATE1–3
struct FraySlot{CALayer *layer;std::string key;bool busy=false,again=false;};
typedef CGImageRef (^FrayPaint)(const void*,double);
static constexpr double Nudge129=3;                       // “先开战，船才动”挂几秒
@interface FrayHUD:NSView{
@public
    Sea *sea;BOOL *halt,*mute,home;        // halt：停着；home：从航行里开的战，打完回去
    void (^press)(NSString*,unsigned short);
    float gust;                            // 顶条上的风向箭头转到了几度
    float goal;                            // 推舵轮、点海面定下的航向，转到就清掉
    BOOL menu,plate,wasHalted,plateHeld,sticking,passing,atOnce;double tickAt;      // atOnce：不等后台，当场画完，出图自检用
    FraySlot slot[FR_PARTS];CALayer *spot[seats97],*halo,*sabre[2][2];int clashOf[2];BOOL sabreAsked;   // 桅顶的小菱形：绿是我方旗舰，朱是敌船；炮口对着的那条大一号，外面套一圈
    CALayer *pane;double fit;Screen board;Stage105 *ring;CALayer *shade;   // board：画布（见 交接/满屏.md），贴边、点船、点海面、把船换算到画面上，都只认它；ring：正在单挑；shade：设置和图解后头压暗的一层
    CALayer *veil,*last[VD_PARTS],*blade;SVVerdict verdict;std::string lastKey;      // 单挑收场：压暗的一层、立绘和字、朱笔划到哪儿露到哪儿
    SVMate mate[4];int mateOf[4];SVSheet sheet;int sheetOf;CGPoint sheetAt;CGRect clashRect[2];BOOL ownSheet,ownOpen,ownFix;double ownUntil;CGPoint ownHook;   // 小签各是哪条船；展开的签挂在哪条船上。ownSheet：这张签是给自己这条定打法的；停着时开着没有、打着时挂到几时；打着时钉在画面上哪儿（船在动，跟着她跑手点不着）
    BOOL moored;                           // 这一仗停过船
    CALayer *anchor;double anchorSeen;      // 停泊钮，最后露着是几时
    CALayer *crown,*hoop;prism::Move crownAt;double crownPx;int crownHow;      // 敌方旗舰头上的红棱锥、瞄着她时底下那圈金边，见 prism.h
    CALayer *wheel;std::vector<CGRect> kept;CGPoint thumb;CGPoint grip116;int helmWay,keyWay;float keyFrom;float leanWas;BOOL held,wheelAsked;size_t heard;float talkAt;SVTalk talking;                      // 左手舵轮：拇指落在哪里、正推着
    SVCue cue;CGPoint cueAt;double cueEnd,readAt,nudgeAt,itchAt;int itches;int hot,grip;NSPoint from;double dusk;
}
-(void)tick;
-(void)say:(NSString*)s at:(CGPoint)c mark:(float)v of:(int)n;
@end
// 桅顶的小菱形每格都要挪，大小和描边难得变：变了才设。光晕的影子给出轮廓，显卡就不用另开一趟去猜
static void size97(CALayer *l,double a,double edge){if(l.bounds.size.width==a&&l.borderWidth==edge)return;l.bounds=CGRectMake(0,0,a,a);l.borderWidth=edge;
    if(l.shadowOpacity>0){CGPathRef p=CGPathCreateWithRect(CGRectInset(l.bounds,edge/2,edge/2),NULL),q=CGPathCreateCopyByStrokingPath(p,NULL,edge,kCGLineCapButt,kCGLineJoinMiter,10);l.shadowPath=q;CGPathRelease(p);CGPathRelease(q);}}
static void show97(CALayer *l,float v){if(l.opacity!=v)l.opacity=v;}
@implementation FrayHUD
-(instancetype)initWithFrame:(NSRect)r{
    if((self=[super initWithFrame:r])){goal=NAN;sheetOf=-1;for(int &k:mateOf)k=-1;self.wantsLayer=YES;self.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
#if TARGET_OS_IPHONE
        self.multipleTouchEnabled=YES;
#endif
        pane=[CALayer layer];[self.layer addSublayer:pane];
        shade=[CALayer layer];shade.backgroundColor=CGColorCreateSRGB(.071,.039,.02,.42);shade.opacity=0;
        static const int order[]={SF_TAG,SF_MATE,FR_MATE1,FR_MATE2,FR_MATE3,SF_CLASH,FR_CLASH2,SF_SHEET,SF_ROLL,SF_RANGE,SF_GUST,SF_TOOLS,SF_DECK,SF_BAND,SF_YARD,SF_HOLD,SF_NOTE,SF_SAY,SF_NEWS,FR_CUE,SF_PLATE,SF_MENU};
        for(int i:order){if(i==SF_PLATE)[pane addSublayer:shade];CALayer *l=slot[i].layer=[CALayer layer];l.opacity=0;[pane addSublayer:l];}
        veil=[CALayer layer];veil.backgroundColor=CGColorCreateSRGB(.047,.027,.016,1);veil.opacity=0;[pane addSublayer:veil];blade=[CALayer layer];blade.masksToBounds=YES;
        // 揭晓后的那层垫在原来那张底下：胜者底下只多一团光，败者原来那张退掉，露出底下黑白的
        static const int stack[]={VD_MINE_END,VD_MINE,VD_THEIRS_END,VD_THEIRS};
        for(int n=0;n<VD_PARTS;n++){const int i=n<4?stack[n]:n;last[i]=[CALayer layer];last[i].opacity=0;if(i==VD_SLASH){[pane addSublayer:blade];[blade addSublayer:last[i]];}else [pane addSublayer:last[i]];}
        halo=[CALayer layer];halo.opacity=0;halo.borderColor=CGColorCreateSRGB(1,.914,.77,1);halo.shadowOpacity=.7;halo.shadowRadius=2;halo.shadowOffset=CGSizeZero;halo.transform=CATransform3DMakeRotation(M_PI_4,0,0,1);[pane insertSublayer:halo atIndex:0];
        for(int i=0;i<2;i++){clashOf[i]=-1;for(int j=0;j<2;j++){CALayer *l=sabre[i][j]=[CALayer layer];l.anchorPoint=CGPointMake(.5,1-60./96);[slot[i?FR_CLASH2:SF_CLASH].layer addSublayer:l];}}
        for(auto &l:spot){l=[CALayer layer];l.opacity=0;l.backgroundColor=&l==spot?CGColorCreateSRGB(.137,.42,.36,1):CGColorCreateSRGB(.71,.176,.125,1);l.borderColor=CGColorCreateSRGB(1,.914,.77,.9);l.transform=CATransform3DMakeRotation(M_PI_4,0,0,1);[pane insertSublayer:l atIndex:0];}
        for(CALayer *__strong *l:{&hoop,&crown}){*l=[CALayer layer];(*l).opacity=0;[pane insertSublayer:*l below:shade];}      // 压在纸条、说话框上头，只让图解和菜单盖crown.anchorPoint=CGPointMake(.5,1-prism::Tip);crown.minificationFilter=kCAFilterTrilinear;crownHow=-1;
    }return self;
}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return NO;}
#if !TARGET_OS_IPHONE
-(NSView*)hitTest:(NSPoint)p{return sea&&NSPointInRect(p,self.frame)?self:nil;}
#endif
-(Screen)screenNow{static const char *const as=getenv("FRAY_SCREEN");if(as)return screen_named(as);const NSSize z=self.bounds.size;const NSEdgeInsets e=self.safeAreaInsets;const float k=self.window?self.window.backingScaleFactor:2;return screen_make(int(z.width*k),int(z.height*k),max(1.,z.width),max(1.,z.height),e.left,e.top,e.right,e.bottom,STAGE_FINGER);}      // 只在这一处。架构线的 shell_screen() 出来就换成它
-(void)measure{board=self.screenNow;fit=self.bounds.size.width/board.w;}
-(CGPoint)seat:(CGPoint)c{return CGPointMake(c.x*fit,self.bounds.size.height-c.y*fit);}
-(CGPoint)canvas:(NSEvent*)e{NSPoint u=[self convertPoint:e.locationInWindow fromView:nil];return CGPointMake(u.x/fit,(self.bounds.size.height-u.y)/fit);}
// ---------- 贴边 ----------
// 每一件画的时候只认中间那块 1920×1080 里的位置。这里照它原来离哪条边多远，挪到真的边上，手机上连纸带字一起放大。
-(BOOL)tight{return board.ui>1.2f;}                        // 手机：放大以后原来的排法摆不下，换竖排的工具、两列的纸条
// 顶条放哪儿、往两边最多伸多远（设计单位）。平常比正中偏左一点，让开右上那排工具；偏方的小屏（iPhone Duo 合着、iPhone SE）那样排不下，就占满左沿到工具条当中这一段
-(double)rollAt:(double*)half{
    const double u=board.ui,least=530;float reach;const double lo=(screen_nook(&board,&reach)&EDGE_TOP?reach:screen_clear(&board,EDGE_TOP).left)+8*u,hi=[self place:CGRectMake(1768,36,108,1) of:SF_TOOLS].origin.x-8*u,mid=board.w/2-62*u,side=min(mid-lo,hi-mid)/u;
    *half=side>=least?1e4:(hi-lo)/2/u;return side>=least?mid:(lo+hi)/2;
}
-(ScreenBox)seatOf:(int)i{
    const CGRect r=[self frameOf:i];int edge=0;const float in=self.tight?26:0,low=self.tight?44:0;                          // 手机的安全边距已经留了空，纸边不用再离那么远
    if(i==SF_PLATE)return {0,0,board.w,board.h};
    if(i==SF_RANGE||i==SF_GUST){const CGRect q=[self place:sv_frayFrame(i) of:SF_ROLL];return {float(q.origin.x),float(q.origin.y),float(q.size.width),float(q.size.height)};}      // 嵌在顶条当中，跟着它走
    if(i==SF_ROLL&&self.tight){double half;const double c=[self rollAt:&half];ScreenBox b=screen_pin(&board,EDGE_TOP,0,r.origin.y-.6f*in,r.size.width,r.size.height);b.x=float(c-b.w/2);return b;}
    if(i==SF_SAY){                                          // 矮屏（折叠机合上）上话条的纸会压到左边的铁锚：往右让开。纸在这一格里占 24,212,585,120
        ScreenBox to=screen_pin(&board,EDGE_LEFT|EDGE_TOP,r.origin.x,r.origin.y-.6f*in,r.size.width,r.size.height);const CGRect f=sv_frayFrame(SF_SAY),knob=sv_moorBox(&board);const double k=to.w/r.size.width;
        const double left=to.x+(24-r.origin.x)*k,low=to.y+(f.origin.y+192-r.origin.y)*k;if(low>knob.origin.y&&left<CGRectGetMaxX(knob))to.x+=CGRectGetMaxX(knob)-left;return to;}
    if(i==SF_ROLL||i==SF_NEWS)edge=EDGE_TOP;else if(i==SF_TOOLS)edge=EDGE_TOP|EDGE_RIGHT;else if(i>=SF_DECK&&i<=SF_HOLD)edge=EDGE_BOTTOM|EDGE_RIGHT;else if(i==SF_NOTE)edge=EDGE_BOTTOM;
    const float x=edge&EDGE_RIGHT?MIDDLE_W-CGRectGetMaxX(r)-in:CGRectGetMidX(r)-MIDDLE_W/2,y=edge&EDGE_TOP?r.origin.y-.6f*in:edge&EDGE_BOTTOM?MIDDLE_H-CGRectGetMaxY(r)-low:CGRectGetMidY(r)-MIDDLE_H/2;
    return screen_pin(&board,edge,x,y,r.size.width,r.size.height);
}
-(CGRect)place:(CGRect)q of:(int)i{const CGRect r=[self frameOf:i];const auto b=[self seatOf:i];const float u=board.ui;return CGRectMake(b.x+(q.origin.x-r.origin.x)*u,b.y+(q.origin.y-r.origin.y)*u,q.size.width*u,q.size.height*u);}
-(CGRect)hung:(CGRect)q by:(CGPoint)h at:(CGPoint)c{const float u=board.ui;return CGRectMake(c.x+(q.origin.x-h.x)*u,c.y+(q.origin.y-h.y)*u,q.size.width*u,q.size.height*u);}      // 牵着线的签：线头 h 挂在 c
-(CGRect)finger:(CGRect)r{return CGRectInset(r,min(0.,(r.size.width-board.tap)/2),min(0.,(r.size.height-board.tap)/2));}      // 手指够得着的范围

-(double)now{return CACurrentMediaTime();}

// ---------- 战场与画面 ----------
// 与 draw50.inc 的投影同一条式子，正着是 project，反着是 sight：画布上一点看出去，每往前一，横着走多少、升多少
-(double)lens{return MIDDLE_H*1.015;}
-(double)skyline{return (board.h-MIDDLE_H)/2+MIDDLE_H*sea->p.horizon;}      // 取景照中间 1080 高的那一块定，屏幕更高就上下多看出去，同 ocean.metal 的 skyline
-(BOOL)project:(simd_float2)at up:(float)h to:(CGPoint*)c unit:(float*)k{
    auto &p=sea->p;const simd_float2 q=p.focus+(at-sea->track)*p.scale;if(q.y<11)return NO;const double z=self.lens;
    *c=CGPointMake(board.w/2+z*q.x/q.y,self.skyline-z*(h*p.scale-p.eye)/q.y);if(k)*k=z*p.scale/q.y;return YES;
}
-(simd_float2)sight:(CGPoint)u{const double z=self.lens;return simd_make_float2(float((u.x-board.w/2)/z),float((self.skyline-u.y)/z));}
-(simd_float2)seaAt:(CGPoint)u{auto &p=sea->p;const auto d=[self sight:u];const float z=p.eye/max(.004f,-d.y);return sea->track+(simd_make_float2(d.x*z,z)-p.focus)/p.scale;}
-(double)view{
#ifdef VOYAGE97
    return sea->nav.view;                  // 航行里画面跟着看的方向转，罗经仍旧上北
#else
    return 0;
#endif
}
-(float)dial:(float)a{return float(remainder(self.view-a+M_PI_2,2*M_PI));}          // 船头朝向 → 上北的顺时针角
-(BOOL)asea:(CGPoint)u{return u.y>self.skyline+14;}
-(BOOL)beyond:(int)k to:(CGPoint*)c{                       // 船心出了画面左右两边或下边：贴着边的哪一点。背后的算下边
    auto &p=sea->p;const simd_float2 q=p.focus+(sea->fight->b[k].at-sea->track)*p.scale;CGPoint o;const double m=34*board.ui,l=board.left+m,r=board.w-board.right-m,b=board.h-board.bottom-m;
    if([self project:sea->fight->b[k].at up:6 to:&o unit:nullptr]){if(o.x>0&&o.x<board.w&&o.y<board.h)return NO;}
    else o=CGPointMake(board.w/2+(q.x<0?-1:1)*board.w*min(1.,fabs(q.x)/max(1.,fabs(q.x)+fabs(double(q.y)))),board.h+1);
    const double top=CGRectGetMaxY([self place:CGRectMake(1768,36,108,380) of:SF_TOOLS])+m;*c=CGPointMake(clamp(double(o.x),l,r),clamp(double(o.y),o.x>board.w?top:board.top+170*board.ui,b));return YES;
}
static CGPoint hub116;                                     // 舵轮真摆在哪：给铁锚让过位的
// 贴边的记号躲开手要按、眼要看的几处：铁锚、舵轮、右下的帆、右上那排钮，还有这一格先放好的别的记号。沿着它贴的那条边挪到最近的空处；边上全占着就还回 NAN
-(CGPoint)dodge:(CGPoint)c half:(double)h aside:(BOOL)aside{
    CGRect no[5];int n=0;if(self.moorShown)no[n++]=sv_moorBox(&board);if(self.trimming)no[n++]=[self place:CGRectMake(1676,836,200,200) of:SF_DECK];no[n++]=[self place:self.tight?CGRectMake(1768,36,108,380):CGRectMake(1526,36,350,108) of:SF_TOOLS];
    if(wheel&&held){const double w=wheel.bounds.size.width/fit;no[n++]=CGRectMake(hub116.x-w/2,hub116.y-w/2,w,w);}
    const double u=board.ui,low=board.top+110*u,lo=aside?board.left+h:low+h,hi=aside?board.w-board.right-h:board.h-board.bottom-h;
    for(size_t tight:{size_t(9),size_t(1)})for(double d=0;d<board.w;d+=6*u)for(int s:{-1,1}){      // 头一遍谁也不叠谁；摆不下就小的叠小的，只让开钮和棱锥
        const CGPoint q=aside?CGPointMake(c.x+s*d,c.y):CGPointMake(c.x,c.y+s*d);const double at=aside?q.x:q.y;if(d&&(at<lo||at>hi))continue;
        const CGRect me=CGRectMake(q.x-h,q.y-h,2*h,2*h);bool free=true;for(int i=0;i<n&&free;i++)free=!CGRectIntersectsRect(CGRectInset(no[i],-6*u,-6*u),me);for(size_t i=0;i<min(kept.size(),tight);i++)free&=!CGRectIntersectsRect(kept[i],me);if(free){kept.push_back(me);return q;}}
    return CGPointMake(NAN,NAN);
}
-(BOOL)onSide:(CGPoint)c{const double m=36*board.ui;return c.x<board.left+m||c.x>board.w-board.right-m;}
-(BOOL)fighting{return sea&&!ring&&!sea->fight->result&&!*halt;}

// ---------- 僚舰 ----------
-(CGRect)hullBox:(int)k{                                   // 一条船连帆占画面哪一块
    auto &b=sea->fight->b[k];CGPoint c,t;float z;if(![self project:b.at up:0 to:&c unit:&z]||![self project:b.at up:22*b.scale to:&t unit:nullptr])return CGRectNull;
    const double w=z*b.scale*(18*fabs(cos(b.yaw))+6)*2;return CGRectMake(c.x-w/2,t.y,w,c.y-t.y+z*b.scale*2.5);
}
-(CGPoint)sheetHook{if(ownSheet&&ownFix)return ownHook;auto &b=sea->fight->b[sheetOf];CGPoint c=CGPointMake(-999,0);[self project:b.at up:sheet.over?25*b.scale:0 to:&c unit:nullptr];return c;}      // 展开的签挂在哪儿
-(float)truck:(int)k{auto &g=*sea->fight;return g.walled(k)?15:g.finned(k)?7:21*g.b[k].scale;}      // 标记挂多高：桅顶、怪背、炮台
-(void)sheetRoom:(double*)top low:(double*)low{*top=CGRectGetMaxY([self place:CGRectMake(0,36,1,108) of:SF_ROLL])+14;*low=[self place:CGRectMake(0,964,1,58) of:SF_NOTE].origin.y-14;}      // 顶条和底下纸条当中，签摆得下的地方
-(CGRect)roomOf:(Sea::Room130)r{const double h=board.h;return CGRectMake(r.x0*h,r.y0*h,(r.x1-r.x0)*h,(r.y1-r.y0)*h);}
-(double)crowd{                                            // 这张签摆在这一角，压住多少船和纸面
    auto &g=*sea->fight;const CGRect r=[self hung:sv_sheetBox(&sheet) by:sv_sheetAt(&sheet) at:self.sheetHook];auto lap=[&](CGRect a){a=CGRectIntersection(a,r);return CGRectIsNull(a)?0.:a.size.width*a.size.height;};
    double bad=0;for(int k=0;k<g.n;k++)if(!g.lost[k])bad+=lap([self hullBox:k])*(k==sheetOf?3:1);for(int i=0;i<4;i++)if(CGPoint c;mateOf[i]>=0&&mateOf[i]!=sheetOf&&mate[i].picked&&[self project:g.b[mateOf[i]].at up:25*g.b[mateOf[i]].scale to:&c unit:nullptr])bad+=20*lap([self hung:sv_mateBox(&mate[i]) by:sv_mateAt(&mate[i]) at:c]);      // 选中那条的小签不许盖住
    bad+=20*lap([self place:self.tight?CGRectMake(1768,36,108,380):CGRectMake(1526,36,350,108) of:SF_TOOLS]);
    if(ownSheet){bad+=20*lap(sv_moorBox(&board));for(int i=0;i<sea->tolds130;i++)bad+=20*lap([self roomOf:sea->told130[i]]);for(int i=0;i<2;i++)if(clashOf[i]>=0)bad+=20*lap(clashRect[i]);}      // 正跳着的数、拼刀章上两边剩多少人，都不压
    double top,low;[self sheetRoom:&top low:&low];const double all=r.size.width*r.size.height,in=lap(CGRectMake(board.left+24,top,board.w-board.left-board.right-48,low-top));return bad+20*(all-in);
}
-(int)riseOf:(SVMate)m ship:(int)k after:(int)n{           // 和前面几张签挤在一起就抬高一格
    auto &g=*sea->fight;auto at=[&](int k,const SVMate &m){CGPoint c=CGPointMake(-9999,0);[self project:g.b[k].at up:25*g.b[k].scale to:&c unit:nullptr];return [self hung:sv_mateBox(&m) by:sv_mateAt(&m) at:c];};
    // 抬到不挤为止，不许钻到顶条底下；怎么都挤，就挑压得最少的一格
    const double top=CGRectGetMaxY([self place:CGRectMake(0,36,1,108) of:SF_ROLL]);double least=1e9;int best=0;
    for(m.rise=0;m.rise<4;m.rise++){
        const CGRect r=CGRectInset(at(k,m),-4,-4);if(m.rise&&r.origin.y<top)break;double bad=0;
        for(int i=0;i<n;i++){const CGRect q=CGRectIntersection(r,at(mateOf[i],mate[i]));if(!CGRectIsNull(q))bad+=q.size.width*q.size.height;}
        if(bad<least)least=bad,best=m.rise;if(!bad)break;
    }
    return best;
}
-(BOOL)commanding{return sea&&(sea->held111||sea->survey111>=1)&&!menu&&!plate&&!sea->fight->result&&sea->commands111();}      // 停着，而且还有僚舰可指挥
// 点中敌船，她旁边挂一张签：炮击还是接舷，和僚舰同一张。停着时一直挂着，打着时挂几秒自己收
static constexpr double Own130=5;
-(BOOL)stayed{return sea&&sea->held111&&!menu&&!plate&&!ring&&!sea->fight->result;}      // 停着：布阵、暂停
-(int)ownPrey{auto &g=*sea->fight;const int k=g.prey129;return k<0||g.lost[k]||g.shipless(k)||g.result||menu||plate||ring||!sea->battleHUD||sea->chosen111>1||!(sea->held111?ownOpen:self.now<ownUntil)?-1:k;}
-(void)own:(BOOL)board{
    auto &g=*sea->fight;const int k=g.prey129;if(k<0||g.shipless(k))return;const bool was=g.close130;g.close130=board;ownUntil=self.now+2;readAt=0;
    if(was!=board&&g.log)fprintf(stderr,"CLOSE130 %.2f %d %d\n",g.clock,k,int(board));
}
-(void)readMates{
    auto &g=*sea->fight;int n=0;const BOOL on=self.commanding;
    for(int k=2;k<g.n&&n<4&&on;k++)if(g.mine111(k)&&!g.lost[k]){
        auto &o=g.order111[k];SVMate m;memset(&m,0,sizeof m);m.kind=g.shaken102[k]?4:o.what;m.way=g.plan111[k].way;m.prey=g.plan111[k].prey;m.picked=k==sea->chosen111;mateOf[n]=k;m.rise=[self riseOf:m ship:k after:n];mate[n]=m;
        [self part:n?FR_MATE1+n-1:SF_MATE of:&mate[n] size:sizeof m paint:^(const void *p,double k){return sv_mate((const SVMate*)p,k);}];n++;
    }
    for(;n<4;n++)mateOf[n]=-1;
    if(sea->held111)ownFix=NO;else ownOpen=NO;ownSheet=NO;const SVSheet had=sheet;const int c=sea->chosen111;auto &o=g.order111[c>1?c:0];const int to=c>1&&!sea->deploy111?o.foe:c;sheetOf=on&&c>1&&!g.lost[c]&&(sea->deploy111||o.what>=2)?to:-1;if(const int k=sheetOf<0?self.ownPrey:-1;k>=0)sheetOf=k,ownSheet=YES;if(sheetOf<0)return;
    memset(&sheet,0,sizeof sheet);fraySet(sheet.name,[self crewOf:sheetOf]);sheet.hp=g.points102(sheetOf);sheet.men=g.finned(sheetOf)?-1:g.men[sheetOf];sheet.pick=ownSheet?sea->held111?2:3:!sea->deploy111;
    sheet.way=ownSheet?g.close130:sheet.pick?o.what-2:g.plan111[c].way;sheet.prey=ownSheet?0:g.plan111[c].prey;
    if(!ownSheet){int all=0,same=0;for(int k=2;k<g.n;k++)if(g.mine111(k)&&!g.lost[k]&&!g.shaken102[k])all++,same+=sheet.pick?g.order111[k].what==o.what&&g.order111[k].foe==o.foe:g.plan111[k].way==sheet.way&&(sheet.way<0||g.plan111[k].prey==sheet.prey);sheet.fleet=all<2?0:same==all?2:1;}
    // 四个角里挑压得最少的；伸到顶条底下或纸条上的，先挪进空处再比。挪动按 8 一档，船轻晃时不用张张重画
    double least=1e9,top,low;[self sheetRoom:&top low:&low];SVSheet pick=sheet;if(ownSheet&&ownFix)pick.flip=had.flip,pick.over=had.over,pick.fall=had.fall;
    else for(int i=0;i<4;i++){
        sheet.flip=i&1;sheet.over=i>>1;sheet.fall=0;const CGRect r=[self hung:sv_sheetBox(&sheet) by:sv_sheetAt(&sheet) at:self.sheetHook];const double down=top-CGRectGetMinY(r),up=CGRectGetMaxY(r)-low;
        sheet.fall=int(down>0?8*ceil(down/board.ui/8):up>0?-8*ceil(up/board.ui/8):0);const double bad=[self crowd]+i+.5*abs(sheet.fall);if(bad<least)least=bad,pick=sheet;
    }sheet=pick;if(ownSheet&&!ownFix&&!sea->held111)ownHook=self.sheetHook,ownFix=YES;
    [self part:SF_SHEET of:&sheet size:sizeof sheet paint:^(const void *p,double k){return sv_sheet((const SVSheet*)p,k);}];
}
// 贴上拼刀的，两船当中挂一枚章；判一次，两把刀磕一下
-(void)clash:(BOOL)war{
    auto &g=*sea->fight;const double now=g.clock;int live[2]={-1,-1},n=0;
    // 弯刀只画一次；画布是全程序共用的，必须排在 sv_desk 那条队列上
    if(!sabre[0][0].contents&&!sabreAsked&&fit){sabreAsked=YES;const double k=fit*board.ui*(self.window?self.window.backingScaleFactor:2);
        void (^lay)(CGImageRef)=^(CGImageRef m){for(auto &p:self->sabre)for(CALayer *q:p)q.contents=(__bridge id)m;CGImageRelease(m);};
        if(atOnce)lay(sv_sabre(k));else dispatch_async(sv_desk(),^{CGImageRef m=sv_sabre(k);dispatch_async(dispatch_get_main_queue(),^{lay(m);});});}
    for(int k=0;k<g.n&&n<2;k++)if(!g.side[k]&&g.clash114[k]&&(now-g.clashAt114[k]<.45||g.grappled102(k)))live[n++]=k;      // 一分开就收
    for(int i=0;i<2;i++)for(int j=0;j<2;j++)if(live[j]>=0&&clashOf[i]==live[j]&&i!=j)swap(live[i],live[j]);
    for(int i=0;i<2;i++){
        const int part=i?FR_CLASH2:SF_CLASH;CALayer *l=slot[part].layer;const int k=live[i];CGPoint c;
        if(!war||k<0){clashOf[i]=-1;l.opacity=max(0.f,l.opacity-.10f);continue;}
        clashOf[i]=k;const int j=g.held102[k];SVClash v={g.men[k],g.men[j],{0,0}};[self part:part of:&v size:sizeof v paint:^(const void *p,double q){return sv_clash((const SVClash*)p,q);}];
        if(![self project:(g.b[k].at+g.b[j].at)*.5f up:max([self truck:k],[self truck:j]) to:&c unit:nullptr]||c.x<-80||c.x>board.w+80){l.opacity=0;continue;}
        const double u=board.ui,f=fit*u;const auto size=sv_frayFrame(SF_CLASH).size;c.x=clamp(double(c.x),board.left+130*u,board.w-board.right-130*u);c.y-=78*u;c.y=clamp(double(c.y),board.top+230*u,board.h-board.bottom-190*u);
        {const double w=170*u,h=150*u;CGRect r=CGRectMake(c.x-w/2,c.y-h/2,w,h);      // 展开的签挂着：章往旁边让，哪边近往哪边
        if(const CGRect s=[self roomOf:sea->keep130];slot[SF_SHEET].layer.opacity>0&&CGRectIntersectsRect(r,CGRectInset(s,-6,-6))){const double left=CGRectGetMinX(s)-8-w/2,right=CGRectGetMaxX(s)+8+w/2;const bool room=left>board.left+100*u;c.x=room&&(c.x-left<right-c.x||right>board.w-board.right-100*u)?left:right;r.origin.x=c.x-w/2;}clashRect[i]=r;}
       
        l.position=[self seat:c];l.opacity=1;const float since=float(now-g.clashAt114[k]),kick=expf(-since*14.f)*cosf(since*26.f),pop=1+.10f*expf(-since*10.f);l.transform=CATransform3DMakeScale(pop,pop,1);
        for(int s=0;s<2;s++){CALayer *q=sabre[i][s];
            q.bounds=CGRectMake(0,0,60*f*.86,96*f*.86);q.position=CGPointMake(120*f,(size.height-42)*f);const float a=(.70f-.34f*kick)*(s?-1:1);q.transform=CATransform3DConcat(s?CATransform3DIdentity:CATransform3DMakeScale(-1,1,1),CATransform3DMakeRotation(a,0,0,1));}
    }
}
-(void)hang:(BOOL)war{                                     // 签跟着船走；展开的那张盖着的小签先收起
    auto &g=*sea->fight;const BOOL on=self.commanding&&sea->battleHUD;const auto size=sv_frayFrame(SF_MATE).size,wide=sv_frayFrame(SF_SHEET).size;CGPoint c;CGRect big=CGRectNull;CALayer *s=slot[SF_SHEET].layer;
    auto mid=[](CGRect r){return CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r));};
    if(sheetOf>=0&&(on||(war&&self.ownPrey==sheetOf))){sheetAt=self.sheetHook;const CGPoint q=sv_sheetAt(&sheet);
        if(static const bool tell=getenv("STICK_LOG");tell&&sheet.fleet==1){SVHit h[8];sv_sheetHits(&sheet,h);const CGRect r=[self hung:h[0].r by:q at:sheetAt];const CGPoint c=[self seat:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r))];static CGPoint was;if(hypot(c.x-was.x,c.y-was.y)>2)was=c,fprintf(stderr,"FLEET111 %.4f %.4f\n",c.x/self.bounds.size.width,1-c.y/self.bounds.size.height);}      // 走查照这个去点，横竖几成，竖的从上往下
        if(static const bool tell=getenv("STICK_LOG");tell&&ownSheet){SVHit h[8];sv_sheetHits(&sheet,h);CGPoint c[2];for(int i=0;i<2;i++){const CGRect r=[self hung:h[i].r by:q at:sheetAt];c[i]=[self seat:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r))];}static double said;if(self.now-said>.2)said=self.now,fprintf(stderr,"OWN130 %d %.4f %.4f %.4f %.4f\n",sheetOf,c[0].x/self.bounds.size.width,1-c[0].y/self.bounds.size.height,c[1].x/self.bounds.size.width,1-c[1].y/self.bounds.size.height);}
        s.position=[self seat:mid([self hung:CGRectMake(0,0,wide.width,wide.height) by:q at:sheetAt])];s.opacity=1;big=[self hung:sv_sheetBox(&sheet) by:q at:sheetAt];const float h=board.h;sea->keep130={float(CGRectGetMinX(big))/h,float(CGRectGetMaxX(big))/h,float(CGRectGetMinY(big))/h,float(CGRectGetMaxY(big))/h};sea->kept130=g.clock;}else s.opacity=0;
    for(int i=0;i<4;i++){
        CALayer *l=slot[i?FR_MATE1+i-1:SF_MATE].layer;const int k=mateOf[i];float a=0;
        if(on&&k>=0&&k!=sheetOf&&[self project:g.b[k].at up:25*g.b[k].scale to:&c unit:nullptr]&&c.x>-60&&c.x<board.w+60){const CGPoint q=sv_mateAt(&mate[i]);l.position=[self seat:mid([self hung:CGRectMake(0,0,size.width,size.height) by:q at:c])];a=1;if(CGRectIntersectsRect(big,[self hung:sv_mateBox(&mate[i]) by:q at:c]))a=0;}
        l.opacity=a;
    }
}
-(float)struck:(CGPoint)u ship:(int)k{                     // 从镜头看过去，这一点先碰到她的船身或帆在多远；没碰到是 -1
    auto &p=sea->p;auto &b=sea->fight->b[k];const float z=b.scale*p.scale;const auto f=b.f(),r=simd_make_float2(-f.y,f.x),q=p.focus+(b.at-sea->track)*p.scale,go=[self sight:u],d=simd_make_float2(go.x,1);
    const simd_float3 from={-simd_dot(q,f),-simd_dot(q,r),p.eye},way={simd_dot(d,f),simd_dot(d,r),go.y};float best=-1;
    const float wide=5.1f+sea->fight->flare102[k];const simd_float3 box[2][2]={{{-17.8f,-wide,-1},{17.8f,wide,6}},{{-15,-5,6},{20,5,26}}};      // 船身、帆桅，一倍大的船
    for(auto &e:box){const auto g=(e[0]*z-from)/way,h=(e[1]*z-from)/way;const float in=simd_reduce_max(simd_min(g,h)),out=simd_reduce_min(simd_max(g,h));if(in<out&&in>0&&(best<0||in<best))best=in;}
    return best;
}
-(int)shipAt:(CGPoint)u{                                   // 手指底下是哪条船：先看小签，再看点在谁身上（前头的挡着后头的），都没碰到才认最近的
    auto &g=*sea->fight;CGPoint c;float z;int best=-1;double least=1e9;const BOOL any=sea->chosen111>1&&!sea->deploy111;      // 还没选中僚舰时，点敌船没有用处，只认自己的
    for(int i=0;i<4;i++)if(const int k=mateOf[i];k>=0&&slot[i?FR_MATE1+i-1:SF_MATE].layer.opacity>0&&[self project:g.b[k].at up:25*g.b[k].scale to:&c unit:nullptr])if(CGRectContainsPoint([self finger:CGRectInset([self hung:sv_mateBox(&mate[i]) by:sv_mateAt(&mate[i]) at:c],-6,-6)],u))return k;
    for(int k=0;k<g.n;k++)if(!g.lost[k]&&(any||g.mine111(k)))if(const float d=[self struck:u ship:k];d>0&&d<least)least=d,best=k;
    if(best<0)for(int k=0;k<g.n;k++)if(!g.lost[k]&&(any||g.mine111(k))&&[self project:g.b[k].at up:6*g.b[k].scale to:&c unit:&z]){const double near=max(44.,.6*board.tap),r=max(near,double(z)*17*g.b[k].scale),d=hypot((u.x-c.x)/r,(u.y-c.y)/max(near,double(z)*13*g.b[k].scale));if(d<1&&d<least)least=d,best=k;}
    return best;
}
// ---------- 点敌船，自己追着打（chase129.inc） ----------
-(int)foeAt:(CGPoint)u{                                    // 手指底下是哪条敌船：正压着谁的标记（菱形、棱锥，画在最上头，贴在屏幕边上的也算）就是谁；再看点在谁身上；都没有，认最近的
    auto &g=*sea->fight;CGPoint c;float z;int best=-1;double least=.5;const double near=max(44.,.6*board.tap);const CGPoint s=[self seat:u];
    auto off=[&](int k){CALayer *l=k==sea->banner127()?crown:spot[k];return l.opacity>.3f?hypot(s.x-l.position.x,s.y-l.position.y)/(near*fit):1e9;};
    for(int k=0;k<g.n;k++)if(g.side[k]&&!g.lost[k])if(const double d=off(k);d<least)least=d,best=k;if(best>=0)return best;
    least=1e9;for(int k=0;k<g.n;k++)if(g.side[k]&&!g.lost[k])if(const float d=[self struck:u ship:k];d>0&&d<least)least=d,best=k;if(best>=0)return best;
    for(int k=0;k<g.n;k++)if(g.side[k]&&!g.lost[k]){
        if([self project:g.b[k].at up:6*g.b[k].scale to:&c unit:&z]){const double r=max(near,double(z)*17*g.b[k].scale),d=hypot((u.x-c.x)/r,(u.y-c.y)/max(near,double(z)*13*g.b[k].scale));if(d<1&&d<least)least=d,best=k;}
        if(const double d=off(k);d<1&&d<least)least=d,best=k;}
    return best;
}
-(void)chase:(int)k at:(CGPoint)u{
    auto &g=*sea->fight;if(k<0||g.result)return;const bool same=g.prey129==k;g.prey129=k;if(!same)g.close130=false;ownOpen=YES;ownFix=NO;ownUntil=self.now+Own130;goal=NAN;helmWay=keyWay=0;g.moor127=false;sea->throttle=1;readAt=0;if(!same&&(sea->held111||g.shipless(k)))[self say:!sea->held111?@"追上去，打她":sea->deploy111?@"一开战就追上去打她":@"一继续就追上去打她" at:CGPointMake(u.x,u.y-56) mark:0 of:0];
    if(!getenv("WORLD_TEST"))option_set(OPTION_CHASE_DONE,true);if(g.log)fprintf(stderr,"HUNT129 %.2f %d\n",g.clock,k);
}
-(void)takeHelm{auto &g=*sea->fight;if(g.prey129<0)return;g.prey129=-1;g.close130=ownOpen=NO;ownUntil=0;readAt=0;if(g.log)fprintf(stderr,"HELM129 %.2f\n",g.clock);}      // 玩家一碰舵就撒手
-(BOOL)nextFoe{                                            // 手柄 RB、键盘 Tab：头一下是炮口对着的那条，再按换下一条
    if(!self.fighting&&!self.stayed)return NO;auto &g=*sea->fight;const bool close=g.close130;sea->chosen111=-1;int k=g.prey129;if(k<0)k=g.foe[0]-1;for(int i=0;i<g.n;i++){k=(k+1)%g.n;if(g.side[k]&&!g.lost[k]){CGPoint c=CGPointMake(board.w/2,board.h/2);[self project:g.b[k].at up:6*g.b[k].scale to:&c unit:nullptr];[self chase:k at:c];g.close130=close&&!g.shipless(k);return YES;}}return NO;      // 换一条，打法照旧，和僚舰一样
}
-(void)command:(CGPoint)u{
    auto &g=*sea->fight;const int k=[self shipAt:u],c=sea->chosen111;const BOOL held=c>1&&!g.lost[c];readAt=0;
    if(k>=0&&g.mine111(k)){if(g.shaken102[k]){[self say:@"它想逃，不听令" at:CGPointMake(u.x,u.y-60) mark:0 of:0];return;}sea->chosen111=k==c?-1:k;ownOpen=NO;return;}
    if(!held||sea->deploy111){sea->chosen111=-1;const int foe=[self foeAt:u];if(foe>=0)[self chase:foe at:u];else ownOpen=NO;return;}      // 没选着僚舰，点敌船就是给自己这条定的
    if(k==0){g.order111[c]={};[self say:@"照开战时的打法" at:CGPointMake(u.x,u.y-60) mark:0 of:0];return;}
    if(k>0){g.command111(c,Duel::Fight::Fire111,k,{});return;}
    if([self asea:u])g.command111(c,Duel::Fight::Move111,-1,[self seaAt:u]);
}
-(BOOL)pickSheet:(CGPoint)u{                               // 展开的签：点一样换一样
    const int c=sea->chosen111;auto &g=*sea->fight;
    if(ownSheet){if(const int v=[self onSheet:u]){[self own:v==0x131];return YES;}return self.ownPrey>=0&&CGRectContainsPoint([self hung:sv_sheetBox(&sheet) by:sv_sheetAt(&sheet) at:sheetAt],u);}
    if(const int v=[self onSheet:u]){if(v==0x140)return [self fleet111];if(v>=0x130)g.command111(c,v==0x130?Duel::Fight::Fire111:Duel::Fight::Board111,sheetOf,{});else if(v>=0x120)g.plan111[c].prey=v-0x120;else g.plan111[c].way=v-0x111;readAt=0;return YES;}
    return self.commanding&&sheetOf>=0&&CGRectContainsPoint([self hung:sv_sheetBox(&sheet) by:sv_sheetAt(&sheet) at:sheetAt],u);
}
-(int)onSheet:(CGPoint)u{
    if(!(ownSheet?self.ownPrey>=0:self.commanding)||sheetOf<0)return 0;SVHit h[8];const int n=sv_sheetHits(&sheet,h);
    for(int i=0;i<n;i++)if(CGRectContainsPoint([self hung:h[i].r by:sv_sheetAt(&sheet) at:sheetAt],u))return h[i].code;return 0;
}

// ---------- 键盘和手柄下令 ----------
// 左右轮着选僚舰；上下：开战前换打法，暂停时换打哪条敌船（转到头是照开战时的打法）；另一样（先打谁、炮击还是接舷）归 swap。去海面上哪一点要用指的，这里没有
-(BOOL)rove:(int)dx by:(int)dy{
    if(!self.commanding||!sea->battleHUD)return NO;auto &g=*sea->fight;int &c=sea->chosen111;const BOOL held=c>1&&!g.lost[c]&&g.mine111(c);
    if(dx){int k=held?c:dx>0?1:g.n;for(int i=0;i<g.n;i++){k=(k+dx+g.n)%g.n;if(g.mine111(k)&&!g.lost[k]&&!g.shaken102[k]){c=k;readAt=0;return YES;}}return NO;}
    if(!held)return NO;
    if(sea->deploy111){static const int W[4]={-1,0,1,3};int &way=g.plan111[c].way,at=0;for(int i=0;i<4;i++)if(W[i]==way)at=i;way=W[(at+dy+4)%4];readAt=0;return YES;}
    std::vector<int> foe{-1};for(int k=0;k<g.n;k++)if(g.side[k]!=g.side[c]&&!g.lost[k])foe.push_back(k);auto &o=g.order111[c];int at=0;for(size_t i=1;i<foe.size();i++)if(o.what>=Duel::Fight::Fire111&&o.foe==foe[i])at=int(i);
    const int to=foe[(at+dy+foe.size())%foe.size()];CGPoint u=CGPointMake(board.w/2,board.h/2);[self project:g.b[c].at up:25*g.b[c].scale to:&u unit:nullptr];
    if(to<0){o={};[self say:@"照开战时的打法" at:CGPointMake(u.x,u.y-60) mark:0 of:0];}else g.command111(c,o.what==Duel::Fight::Board111?Duel::Fight::Board111:Duel::Fight::Fire111,to,{});readAt=0;return YES;
}
// 布阵时船是停着的，头一回打仗的人看不出这一屏在等他（内测 某位玩家：左右、升降帆都按不动，鼠标点得动）。看得出是在开船，就让底下“开战”那颗亮几下，写明先开战；只提醒，不替人开
-(void)nudge:(const char*)why{
    if(!sea||!sea->deploy111||!self.canHelm)return;const double now=self.now;if(now-nudgeAt<Nudge129)return;nudgeAt=now;readAt=0;static const bool tell=getenv("STICK_LOG");if(tell)fprintf(stderr,"NUDGE129 %s\n",why);
}
// 方向键：没有随行船可选、没选着船就按上下，是在开船；按住不放也是；两秒半里左右按得比随行船多出两下还没停，也是
-(void)itch:(int)c again:(BOOL)again{
    if(!sea->deploy111)return;auto &g=*sea->fight;const BOOL side=c==123||c==124;int mates=0;for(int k=2;k<g.n;k++)mates+=g.mine111(k)&&!g.lost[k];
    if(side?!mates:sea->chosen111<2)[self nudge:"没有可选的"];else if(again)[self nudge:"按住不放"];
    if(side&&!again){const double now=self.now;if(now-itchAt>2.5)itchAt=now,itches=0;if(++itches>mates+2)[self nudge:"连着按"];}
}
-(BOOL)pick111:(int)code{                                  // 展开的签上的一项，编号同 onSheet
    if(!self.commanding||!sea->battleHUD||sheetOf<0)return NO;auto &g=*sea->fight;const int c=sea->chosen111;if(c<2)return NO;
    if(sea->deploy111){if(code>=0x120&&code<0x123){if(g.plan111[c].way<0)return NO;g.plan111[c].prey=code-0x120;}else if(code>=0x110&&code<0x120)g.plan111[c].way=code-0x111;else return NO;}
    else if(code==0x130||code==0x131)g.command111(c,code==0x130?Duel::Fight::Fire111:Duel::Fight::Board111,sheetOf,{});else return NO;readAt=0;return YES;
}
// 全队照此：签上这条船的打法抄给别的僚舰。一条一条走单条定打法的那个口子，单条定不了的这里也定不了：起了逃意的不听，炮台接不了舷
-(BOOL)fleet111{
    if(!self.commanding||!sea->battleHUD||sheetOf<0||sheet.fleet!=1)return NO;auto &g=*sea->fight;const int c=sea->chosen111;if(c<2)return NO;const auto o=g.order111[c];
    for(int k=2;k<g.n;k++)if(k!=c&&g.heeds111(k)){if(sea->deploy111)g.plan111[k]=g.plan111[c];else g.command111(k,o.what,o.foe,{});}
    [self say:@"全队都照这样打" at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];readAt=0;return YES;
}
-(BOOL)swap111{
    const int c=sea->chosen111;if(sea&&sea->battleHUD&&self.ownPrey>=0){[self own:!sea->fight->close130];return YES;}if(!self.commanding||c<2)return NO;auto &g=*sea->fight;
    return sea->deploy111?[self pick111:0x120+(g.plan111[c].prey+1)%3]:[self pick111:g.order111[c].what==Duel::Fight::Board111?0x130:0x131];
}
-(BOOL)number111:(int)n{if((n==1||n==2)&&sea&&self.ownPrey>=0){[self own:n==2];return YES;}static const int W[7]={0x110,0x111,0x112,0x114,0x120,0x121,0x122};return n==8?[self fleet111]:n<1||n>7?NO:sea->deploy111?[self pick111:W[n-1]]:n<3?[self pick111:0x12f+n]:NO;}
// 手柄的钮：和航行一样的摆法。A 往下走（开战、继续、看战报），LB 暂停，按下左杆赏景、右杆换视角，菜单钮设置，另一只图解；十字键和 X 下令
-(void)padHit:(uint64_t)b{
    if(!sea||!fit||ring)return;auto &g=*sea->fight;const bool ok=b&PAD_A,back=b&PAD_B;const int dx=b&PAD_LEFT?-1:b&PAD_RIGHT?1:0,dy=b&PAD_UP?-1:b&PAD_DOWN?1:0;
    if(menu){
        if(back||b&PAD_PLUS){[self open:NO];return;}static const int K[8]={18,19,27,20,21,23,22,26};const int from=display_here()?0:3,n=(home?7:8)-from;int at=-1;for(int i=0;i<n;i++)if(hot==K[from+i]+1)at=i;      // 次序同 fray.inc 的 drawFrayMenu
        if(ok&&at>=0){SVHit h{};h.key[0]="12-34567"[from+at];h.pick=-1;[self act:h];}else if(dy||at<0){hot=K[from+(at<0?0:(at+dy+n)%n)]+1;readAt=0;}return;}
    if(plate){if(ok||back||b&PAD_MINUS)[self shutPlate];return;}
    if(!sea->battleHUD){if(ok||back||b&PAD_LS){sea->battleHUD=true;cueEnd=0;readAt=0;}return;}
    if(b&PAD_PLUS){[self open:YES];return;}
    if(g.result){if(ok&&g.finish>2)press(home?@"\r":@"r",home?36:15);return;}
    if(b&PAD_MINUS){[self showPlate];return;}if(b&PAD_RS){press(@"c",8);return;}if(b&PAD_LS){press(@"h",4);[self say:@"按一下　面板回来" at:CGPointMake(board.w/2,board.top+172*board.ui) mark:0 of:0];return;}
    if(b&PAD_L||(ok&&sea->held111)){press(@"p",35);return;}
    if(ok&&g.beast&&!g.fish.roused){g.bold=true;return;}
    if(dy>0&&sea->chosen111<2&&self.canDeck){[self openDeck];return;}      // 没选着僚舰时十字键下是甲板，同航行
    if(dx||dy){if(![self rove:dx by:dx?0:dy])[self nudge:"十字键没有可选的"];}else if(b&PAD_R)[self nextFoe];else if(b&PAD_X)[self swap111];else if(b&PAD_Y)[self fleet111];else if(back&&ownOpen&&sea->held111&&sea->chosen111<2){ownOpen=NO;readAt=0;}else if(back&&sea->chosen111>1){sea->chosen111=-1;readAt=0;}
}
-(void)sticks:(double)dt{                                  // 每格：左杆往画面哪边推，船头就转向哪边，松手保持；右杆转头、推拉
    HandPad p;{std::lock_guard<std::mutex> l(padGate);p=padStick;}const float l=hypotf(p.lx,p.ly),r=hypotf(p.rx,p.ry);auto &g=*sea->fight;
    static float bDown;const float was=bDown;bDown=p.down&PAD_B?bDown+float(dt):0;if(was<.45f&&bDown>=.45f)[self moorFlip];      // 按住 B，同航行
    static int way;static helm120::Stick stick;const bool on=stick.steady(l,float(dt));const float to=std::isnan(goal)?sea->yaw:goal;auto ease=[&]{const float more=helm120::settle(sea->turnRate*helm120::brisk());if(way&&way*remainderf(sea->heading-to,6.2831853f)>more)goal=sea->heading-way*more;way=0;};      // to：眼下定的朝向，定下一拍就交给舵了
    const bool free=sea->roam116()||sea->held111;if(l>(free?stick.Touch:stick.Light)&&self.canHelm){[self takeHelm];                               // 规矩同航行，在 helm120.h 的 Stick。停着的时候船和镜头都不动，照画面指方向
        if(on){if(!g.moor127)sea->throttle=1;
            const float a=atan2f(p.ly,p.lx);if(sea->held111){if(!sticking)[self nudge:"推左杆"];if(!sticking||fabsf(remainderf(a-to,6.2831853f))>stick.Shake)goal=a;way=0;}
            else if(const float by=free?stick.point(remainderf(sea->heading-a,6.2831853f),l,self.reins):helm120::lead(helm120::rudder(p.lx),self.reins);by!=0)goal=sea->heading-by,way=by>0?1:-1;else ease();}
        sticking=YES;}
    else if(sticking){sticking=NO;if(!sea->held111)ease();else if(!std::isnan(goal))[self steer:goal say:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui)];}
    if(keyWay){if(!self.canHelm||sea->held111)keyWay=0;else if(const float held=g.clock-keyFrom;held>=.2f)goal=sea->heading-keyWay*helm120::Key::ahead(held,self.reins);}      // 键盘左右按着不放
    double far=0;
#ifdef VOYAGE97
    far=passage::FollowCamera::reach;
#endif
    static const bool tell=getenv("STICK_LOG");if(tell)fprintf(stderr,"STICK %.3f %.4f %d %.4f 远 %.3f 航向 %.3f 去向 %.3f 定 %.3f 转 %.3f 推 %.2f 停 %d 不动 %d 掌得 %d 快 %.2f 帆 %.2f 锚 %d 顺 %.2f 调 %d\n",CACurrentMediaTime(),double(sea->heading-sea->lean116),int(l>.35f||held),remainder(sea->heading-M_PI_2,2*M_PI),far,sea->heading,sea->yaw,goal,sea->turnRate,p.lx,int(sea->held111),int(g.idle102(0)),int(self.canHelm),sea->velocity,sea->throttle,int(g.moor127),g.way112(0,sea->heading),int(g.hand112));
    static bool pull,pulled;const bool lt=p.down&PAD_ZL;if(lt&&!pull)pulled=false;if(pull&&!lt&&!pulled&&self.canHelm)[self trimFlip];pull=lt;      // 左扳机同航行：点一下换自动、手动，按着推右摇杆是转帆
    if(lt&&self.trimming){if(fabsf(p.rx)>.2f)pulled=true,[self trimBy:float(-p.rx*fabsf(p.rx)*50*dt)];return;}
    if(r>.2f&&self.fighting){sea->drag116-=p.rx*fabsf(p.rx)*1.5*dt;[self lensBy:-double(p.ry*fabsf(p.ry))*.6*dt];}
}

// ---------- 下令 ----------
-(void)steer:(float)to say:(CGPoint)at{[self takeHelm];goal=to;[self say:!sea->held111?@"往那边走":sea->deploy111?@"一开战就往那边转":@"一继续就往那边转" at:at mark:0 of:0];}      // 没有罗经，不报东南西北
-(void)open:(BOOL)on{if(on==menu)return;menu=on;hot=0;if(on){wasHalted=sea->held111;if(!wasHalted)press(@"p",35);}else if(!wasHalted&&sea->held111)press(@"p",35);readAt=0;}
-(void)showPlate{if(plate)return;plate=YES;plateHeld=!sea->held111&&!sea->fight->result;if(plateHeld)press(@"p",35);readAt=0;}      // 摊开图解也停住，合上接着打
-(void)shutPlate{if(!plate)return;plate=NO;if(plateHeld&&sea->held111)press(@"p",35);plateHeld=NO;readAt=0;}
// 停着（布阵、暂停）时进甲板换人，换了当场算数。原版打着打着随时能进，仗停住等着；我们放在暂停里，一样不花时间
-(BOOL)canDeck{
#ifdef VOYAGE97
    return sea&&sea->held111&&!menu&&!plate&&!ring&&home&&battle97Deck&&!sea->fight->result&&!sea->fight->solo105.all.hands.empty();
#else
    return NO;
#endif
}
-(void)openDeck{
#ifdef VOYAGE97
    if(self.canDeck)battle97Deck();
#endif
}
-(void)act:(const SVHit&)h{
    NSString *s=@(h.key);if(!h.key[0])return;
    if(menu){
        if([s isEqualToString:@"1"]){[self open:NO];press(@"f",3);}
        else if([s isEqualToString:@"2"])display_fine_set(-1);
        else if([s isEqualToString:@"3"])press(@"m",46);
        else if([s isEqualToString:@"5"])steadySet(!steadyView),readAt=0;else if([s isEqualToString:@"-"]){if(display_here())display_drag_flip();readAt=0;}else if([s isEqualToString:@"4"])[self trimFlip];else if([s isEqualToString:@"6"]){[self open:NO];[self showPlate];}else if([s isEqualToString:@"7"]&&!home){[self open:NO];press(@"r",15);}
    }else if(h.code==0x101)[self open:YES];else if(h.code==0x102)sea->fight->bold=true;else if(h.code==0x103)[self openDeck];else press(s,h.code);
    if(sea&&!sea->battleHUD)[self say:@"点一下　面板回来" at:CGPointMake(board.w/2,board.top+172*board.ui) mark:0 of:0];
    readAt=0;
}
-(int)page{return menu?1:plate?3:!sea->battleHUD?2:0;}
-(const SVHit*)hit:(CGPoint)u{const SVHit *h;int n=sv_frayHits(self.page,&h);for(int i=0;i<n;i++)if(CGRectContainsPoint(h[i].key[0]?[self finger:[self place:h[i].r of:h[i].pick]]:[self place:h[i].r of:h[i].pick],u))return h+i;return nullptr;}
-(void)mouseDown:(NSEvent*)e{if(sea&&fit)[self touch:[self canvas:e]];}
-(void)touch:(CGPoint)u{
    grip=0;if(ring){ring->tap(u.x,u.y);return;}
    if(auto h=[self hit:u]){const SVHit one=*h;[self act:one];return;}
    if(menu){[self open:NO];return;}if(plate){[self shutPlate];return;}if(!sea->battleHUD){sea->battleHUD=true;cueEnd=0;readAt=0;return;}
    if(self.trimming&&hypot(u.x-self.sailAt.x,u.y-self.sailAt.y)<118*board.ui){grip=9;from=u;return;}
    if(ownSheet&&self.ownPrey>=0&&[self pickSheet:u])return;
    if(self.commanding||self.stayed){if(![self pickSheet:u])[self command:u];return;}
    if([self moorAt:u]){[self moorFlip];return;}
    if(!self.fighting)return;
    from=u;grip=1;if([self wheelRoom:u])grip=5,thumb=u;
}
-(void)mouseDragged:(NSEvent*)e{if(sea)[self drag:[self canvas:e]];}
-(void)drag:(CGPoint)u{
    if(grip==9){[self trimFrom:from to:u];from=u;return;}
    if(grip==5&&self.fighting)[self push:u];
    else if((grip==1||grip==6||grip==7)&&self.fighting){      // 海面上左右拖：转头看；上下拖：推远、拉近。横竖一开头就认定
        const double dx=u.x-from.x,dy=u.y-from.y;if(grip==1){if(hypot(dx,dy)<14*board.ui)return;grip=fabs(dx)>fabs(dy)?6:7;from=u;return;}
        from=u;if(grip==6)sea->drag116-=dx*1.43*display_drag()/board.w;else [self lensBy:-dy/(560*board.h/1080)];}
}
// 推拉远近，和航行同一个数（compass.hpp）
-(void)lensBy:(double)by{
#ifdef VOYAGE97
    if(sea&&!ring&&!menu&&!plate&&!sea->fight->result)reachBy(by);
#endif
}
-(void)open116:(double)by{                                   // 两指张开几倍，东西就大几倍
#ifdef VOYAGE97
    [self lensBy:-log(max(.2,by))/log(passage::FollowCamera::Far)];
#endif
}
// 按住右键拖，和航行一个规矩（gesture.inc 的 stageTurn）
-(void)turn:(NSPoint)by first:(BOOL)on{
    static int way;if(on)way=fabs(by.x)>fabs(by.y)?1:2;if(!sea||!fit||!self.fighting)return;if(way==1)sea->drag116-=by.x/fit*1.43*display_drag()/board.w;else [self lensBy:-by.y/(fit*560*board.h/1080)];
}
-(void)scrollWheel:(NSEvent*)e{[self lensBy:-e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?.0022:.06)];}
-(void)magnifyWithEvent:(NSEvent*)e{[self open116:1+e.magnification];}
// ---------- 左手舵轮（触屏才有） ----------
// 和航行同一只（goto.inc）：拇指落在左下哪里，舵轮就出现在哪里，不碰不显示；往哪边推，船头就转向画面上的那一边，松手保持航向。一推舵，帆就张满。
-(BOOL)wheelRoom:(CGPoint)u{return board.tap>0&&u.x<board.w*.40&&u.y>board.h*.40;}
-(void)push:(CGPoint)u{
    const double ax=u.x-thumb.x,ay=thumb.y-u.y,z=board.ui,size=300*z;if(!held&&hypot(ax,ay)<9)return;if(!held)[self nudge:"推舵轮"];held=YES;[self takeHelm];grip116=u;auto &g=*sea->fight;
    if(hypot(ax,ay)>16*z){if(!g.moor127)sea->throttle=1;const float px=ax/(size*.42),py=ay/(size*.42),a=atan2f(py,px);      // 规矩同航行，在 helm120.h：推到轮子边上就是满舵。这里的角度往左为正
        if(sea->held111)goal=a,helmWay=0;else if(const float by=sea->roam116()?helm120::Stick::point(remainderf(sea->heading-a,6.2831853f),hypotf(px,py),self.reins):helm120::lead(helm120::rudder(px),self.reins);by!=0)goal=sea->heading-by,helmWay=by>0?1:-1;else [self helmDrop];}
    else [self helmDrop];
    if(!wheel){wheel=[CALayer layer];wheel.opacity=0;[pane insertSublayer:wheel below:slot[SF_ROLL].layer];}
    if(!wheelAsked){wheelAsked=YES;CALayer *l=wheel;void (^lay)(CGImageRef)=^(CGImageRef m){[CATransaction begin];[CATransaction setDisableActions:YES];l.contents=(__bridge id)m;[CATransaction commit];if(m)CGImageRelease(m);};
        if(atOnce)lay(sv_wheel());else dispatch_async(sv_desk(),^{CGImageRef m=sv_wheel();dispatch_async(dispatch_get_main_queue(),^{lay(m);});});}
    const double turn=sea->roam116()||sea->held111?std::isnan(goal)?0:clamp(-remainder(goal-sea->heading,2*M_PI)*1.3,-2.2,2.2):clamp(ax/(size*.42),-1.,1.)*2.2;      // 轮子跟着手转，推到边上正好打满
    [CATransaction begin];[CATransaction setDisableActions:YES];wheel.bounds=CGRectMake(0,0,size*fit,size*fit);hub116=CGPointMake(clamp(double(thumb.x),size*.55,board.w-size),clamp(double(thumb.y),size,board.h-size*.55));if(self.moorShown)hub116=sv_moorPart(&board,hub116,size/2,board.top+24*z,board.h-size*.55);wheel.position=[self seat:hub116];[CATransaction commit];
    [CATransaction begin];[CATransaction setAnimationDuration:atOnce?0:.10];wheel.transform=CATransform3DMakeRotation(-turn,0,0,1);wheel.opacity=.80;[CATransaction commit];
}
-(BOOL)canHelm{return sea&&!ring&&!menu&&!plate&&sea->battleHUD&&!sea->fight->result;}      // 仗没打完随时能推：布阵、暂停、镜头正降下来时先推好，世界一走就转过去
-(void)helmDrop{if(helmWay&&sea){const float to=std::isnan(goal)?sea->yaw:goal,off=remainderf(sea->heading-to,6.2831853f),more=helm120::settle(sea->turnRate*helm120::brisk());if(fabsf(off)>more)goal=sea->heading-(off>0?more:-more);}helmWay=0;}      // 松手回正
-(float)reins{return helm120::reins(sea->fight->swing112(0));}
-(void)turnUp:(int)way{if(!keyWay||(way&&way!=keyWay))return;if(sea){const float to=std::isnan(goal)?sea->yaw:goal,more=helm120::Key::drop(sea->fight->clock-keyFrom,sea->turnRate*helm120::brisk());if(keyWay*remainderf(sea->heading-to,6.2831853f)>more)goal=sea->heading-keyWay*more;}keyWay=0;}      // 键盘左右抬手。way 0：不管哪边都算松开
-(void)letGo{if(!held)return;[self helmDrop];held=NO;sv_moorDown();grip116=CGPointZero;if(sea&&sea->held111&&!std::isnan(goal))[self steer:goal say:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui)];[CATransaction begin];[CATransaction setAnimationDuration:atOnce?0:.45];wheel.opacity=0;wheel.transform=CATransform3DIdentity;[CATransaction commit];}
#if TARGET_OS_IPHONE
// 左手推着舵，右手照样点暂停、点海面：推舵那根手指单独记，别的手指照鼠标走
static __weak UITouch *helm116,*other116,*third116;static CGFloat span116;      // third：和 other 凑成一对，捏合推拉
-(CGPoint)spotOf:(UITouch*)t{const CGPoint l=[t locationInView:nil];return CGPointMake(l.x/fit,l.y/fit);}      // 照窗口量，上边是 0；照这一层自己量是反的（图层上下翻过）
-(void)touchesBegan:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{
    hand_used(HAND_TOUCH);if(!sea||!fit)return;
    for(UITouch *t in s){const CGPoint u=[self spotOf:t];if([self moorAt:u]){[self moorFlip];continue;}if(!helm116&&self.canHelm&&[self wheelRoom:u]&&![self hit:u]){helm116=t;thumb=u;}else if(!other116){other116=t;[self touch:u];if(grip==5)grip=1;}
        else if(!third116&&(grip==1||grip==6||grip==7||(!grip&&!ring&&!menu&&!plate))){third116=t;grip=8;const CGPoint a=[self spotOf:other116];span116=hypot(a.x-u.x,a.y-u.y);}}
}
-(void)touchesMoved:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{if(!sea||!fit)return;for(UITouch *t in s)if(t==helm116&&self.canHelm)[self push:[self spotOf:t]];else if(t==other116&&grip!=5&&grip!=8)[self drag:[self spotOf:t]];
    if(grip==8&&other116&&third116){const CGPoint a=[self spotOf:other116],b=[self spotOf:third116];const CGFloat d=hypot(a.x-b.x,a.y-b.y);if(span116>1&&d>1)[self open116:d/span116];span116=d;}}
-(void)touchesEnded:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{
    for(UITouch *t in s){if(t==helm116){helm116=nil;if(held)[self letGo];else if(sea&&grip==0){[self touch:thumb];[self lift];}}      // 没推就抬手：当作点了一下
        else if(grip==8&&(t==other116||t==third116))grip=0,other116=third116=nil;
        else if(t==third116)third116=nil;else if(t==other116){other116=nil;[self lift];}}
}
-(void)touchesCancelled:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{for(UITouch *t in s){if(t==helm116){helm116=nil;[self letGo];}else if(t==other116||t==third116){other116=third116=nil;grip=0;}}}
-(void)pressesBegan:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e{stage_press(self,p,1);}
-(void)pressesEnded:(NSSet<UIPress*>*)p withEvent:(UIPressesEvent*)e{stage_press(self,p,0);}
-(BOOL)canBecomeFirstResponder{return YES;}
#endif
-(void)sayView{readAt=0;[self say:sea->roam116()?@"自由视角　拖动转头，点海面走船":@"跟随视角　镜头跟在船后" at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];}
// ---------- 自己调帆 ----------
// 和航行同一个开关、同一套规矩、同一件东西（trim120.inc、haul.inc），只是没有罗盘：右下角一圈，绕着它转，手转几度帆就转几度，绿的一段吃得满风。
// 切成自己调帆才有；自动时画面上什么都不多。布阵、暂停时也能先摆好。左手推舵、右手转帆，两根手指各管各的。全帆半帆归系统。
-(BOOL)trimming{return self.canHelm&&sea->fight->hand112;}
-(CGPoint)sailAt{const auto b=[self seatOf:SF_YARD];return CGPointMake(b.x+b.w/2,b.y+b.h/2);}
-(void)sayTrim{static NSString *const N[]={@"零",@"一",@"二",@"三",@"四",@"五",@"六",@"七",@"八",@"九"};const int part=int(lroundf(sea->fight->reach112().share*10));const CGPoint o=self.sailAt;
    [self say:part>9?@"吃满风":[NSString stringWithFormat:@"吃风%@成",N[max(0,part)]] at:o mark:0 of:0];cueAt=CGPointMake(o.x,o.y-112*board.ui);}
-(void)trimFlip{
    if(!sea)return;auto &g=*sea->fight;const bool on=!g.hand112;g.take112(on);handTrim(on);readAt=0;NSString *key=@(hand_word(ACT_HAUL));
    [self say:!on?@"水手调帆　总在最好的角度":*hand_word(ACT_HAUL)?[NSString stringWithFormat:hand_now()==HAND_PAD?@"自己调帆　绕着右下的帆转，或%@":@"自己调帆　绕着右下的帆转，或用 %@",key]:@"自己调帆　绕着右下的帆转" at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];cueEnd+=1;
}
-(void)trimBy:(float)by{                                    // 原版的单位，一圈 256
    auto &g=*sea->fight;if(!g.hand112){[self say:[NSString stringWithFormat:@"帆归水手管　按 %s 自己调",hand_word(ACT_TRIM)] at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];return;}
    if(!self.trimming)return;const bool was=g.reach112().share>=.95f;g.haul112(by);if(!was&&g.reach112().share>=.95f)notch();[self sayTrim];
}
-(void)trimFrom:(CGPoint)a to:(CGPoint)b{                   // 太靠圆心时角度不作准，不算
    const CGPoint o=self.sailAt;const double near=20*board.ui;if(hypot(a.x-o.x,a.y-o.y)<near||hypot(b.x-o.x,b.y-o.y)<near)return;
    [self trimBy:-float(remainder(atan2(b.y-o.y,b.x-o.x)-atan2(a.y-o.y,a.x-o.x),2*M_PI)*128/M_PI)];
}
// 每格：三层转到位。船头照画面上的朝向
-(void)turnTrim{
    const float on=self.trimming;auto &g=*sea->fight;for(int i:{int(SF_DECK),int(SF_BAND),int(SF_YARD),int(SF_HOLD)})if(const float to=i==SF_HOLD?on&&hand_now()==HAND_PAD:on;slot[i].layer.opacity!=to){[CATransaction begin];[CATransaction setAnimationDuration:atOnce?0:.25];slot[i].layer.opacity=to;[CATransaction commit];}
    if(!on)return;const double up=M_PI_2-sea->heading,to[3]={up,up-g.trim112()*M_PI/128,up-double(g.yard112)*M_PI/128};static double was[3]={1e9,1e9,1e9};
    [CATransaction begin];[CATransaction setDisableActions:YES];for(int i=0;i<3;i++)if(fabs(remainder(to[i]-was[i],2*M_PI))>.004||atOnce)was[i]=to[i],slot[SF_DECK+i].layer.transform=CATransform3DMakeRotation(-to[i],0,0,1);[CATransaction commit];
}
-(void)readTrim{                                            // 样子变了才重画：换船、绿的一段宽窄、吃到几成
    auto &g=*sea->fight;if(!self.trimming)return;const auto q=g.reach112();const int hull=g.face102(0);struct Cloth{SVTrim t;float set;};Cloth c;memset(&c,0,sizeof c);c.t.hand=1;c.t.share=int(lroundf(q.share*20));c.set=round(sea->throttle*20)/20;SVTrim band;memset(&band,0,sizeof band);band.hand=1;band.low=q.low;band.high=q.high;
    [self part:SF_DECK of:&hull size:sizeof hull paint:^(const void *p,double k){return sv_frayTrim(SF_DECK,NULL,*(const int*)p,1,k);}];
    [self part:SF_BAND of:&band size:sizeof band paint:^(const void *p,double k){return sv_frayTrim(SF_BAND,(const SVTrim*)p,0,1,k);}];
    [self part:SF_YARD of:&c size:sizeof c paint:^(const void *p,double k){auto &c=*(const Cloth*)p;return sv_frayTrim(SF_YARD,&c.t,0,c.set,k);}];
    if(hand_now()==HAND_PAD){const char *w=hand_word(ACT_TRIM);[self part:SF_HOLD of:&w size:sizeof w paint:^(const void*,double k){return sv_frayTrim(SF_HOLD,NULL,0,1,k);}];}
}
// 停船、开船：和航行同一只钮、同一个位置、同一套规矩（goto.inc 的 moorFlip）。布阵、暂停时也能先按好；再开一仗从全帆开始
-(void)moorFlip{
    if(!self.canHelm)return;[self takeHelm];auto &g=*sea->fight;g.moor127=!g.moor127;if(!g.moor127)sea->throttle=1;else{goal=NAN;helmWay=keyWay=0;const float off=remainderf(sea->yaw-sea->heading,6.2831853f),more=helm120::settle(sea->turnRate*helm120::brisk());if(fabsf(off)>more)sea->yaw=sea->heading+(off>0?more:-more);}
    readAt=0;moored=YES;[self say:!g.moor127?@"开船":hand_now()==HAND_KEYS?@"停船　⟦← →⟧ 原地掉头":@"停船　推舵原地掉头" at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];
}
-(BOOL)moorShown{return self.canHelm;}      // 三种手都露：键鼠从前不露，满屏没有一样东西告诉人船停得下来（内测 某位玩家）
// 这一仗还没停过船，又快冲出战场了：铁锚自己镶上金圈
-(BOOL)moorCall{auto &g=*sea->fight;return !moored&&!g.moor127&&self.fighting&&g.field111>0&&g.wide116(g.b[g.hub120()?g.hub120():1].at-g.b[0].at)>.6f*g.field111;}
-(BOOL)moorAt:(CGPoint)u{if(!self.canHelm||(!self.moorShown&&CACurrentMediaTime()-anchorSeen>.3))return NO;return CGRectContainsPoint(CGRectInset(sv_moorBox(&board),-8,-8),u);}
-(void)moorTick{                                            // 每格：该不该露面、换没换样子
    if(sea->fight->clock<=0)moored=NO;static int was=-1;static const char *word;static double px;const BOOL on=self.moorShown;if(on)anchorSeen=CACurrentMediaTime();if(!anchor){if(!on)return;anchor=[CALayer layer];anchor.opacity=0;[pane insertSublayer:anchor below:slot[SF_ROLL].layer];was=-1;}
    if(on){const CGRect b=sv_moorBox(&board);const double k=fit*(self.window?self.window.backingScaleFactor:2);const int as=sea->fight->moor127?1:self.moorCall?2:0;const char *w=hand_word(ACT_MOOR);
        if(as!=was||k!=px||w!=word){word=w;was=as;px=k;CALayer *l=anchor;const Screen s=board;void (^lay)(CGImageRef)=^(CGImageRef m){[CATransaction begin];[CATransaction setDisableActions:YES];l.contents=(__bridge id)m;[CATransaction commit];CGImageRelease(m);};      // 图只在那条画图的队上画
            if(atOnce)lay(sv_moor(&s,as,k));else dispatch_async(sv_desk(),^{CGImageRef m=sv_moor(&s,as,k);dispatch_async(dispatch_get_main_queue(),^{lay(m);});});}
        const CGRect at=CGRectMake(0,0,b.size.width*fit,b.size.height*fit);const CGPoint to=[self seat:CGPointMake(CGRectGetMidX(b),CGRectGetMidY(b))];if(!CGRectEqualToRect(anchor.bounds,at)||anchor.opacity<1)anchor.bounds=at,anchor.position=to;else if(!CGPointEqualToPoint(anchor.position,to)){[CATransaction begin];[CATransaction setAnimationDuration:atOnce?0:to.y>anchor.position.y?.12:.35];anchor.position=to;if(CALayer *l=slot[SF_SAY].layer;l.contents){const auto q=[self seatOf:SF_SAY];l.position=[self seat:CGPointMake(q.x+q.w/2,q.y+q.h/2)];}[CATransaction commit];}}      // 给舵轮让位、落回来；话条跟着让开铁锚
    if(anchor.opacity!=on)fprintf(stderr,"[铁锚] 海战%s\n",on?"露":"收");show97(anchor,on);
}
-(void)saySail{[self say:sea->throttle>.75f?@"全帆":sea->throttle>.1f?@"半帆":@"收帆" at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];}
-(void)mouseUp:(NSEvent*)e{[self lift];}
-(void)lift{
    if(grip==5){if(held)[self letGo];else grip=1;}
    if(const int k=sea&&grip==1&&self.fighting?[self foeAt:from]:-1;k>=0)[self chase:k at:from];
    else if(sea&&grip==1&&self.fighting&&[self asea:from]){       // 点海面：从旗舰到那一点的方位
        const auto d=[self seaAt:from]-sea->track;
        [self steer:atan2f(d.y,d.x) say:CGPointMake(from.x,from.y-56)];
    }grip=0;
}
#if !TARGET_OS_IPHONE
-(void)updateTrackingAreas{[super updateTrackingAreas];for(NSTrackingArea *a in self.trackingAreas.copy)[self removeTrackingArea:a];[self addTrackingArea:[[NSTrackingArea alloc]initWithRect:NSZeroRect options:NSTrackingMouseMoved|NSTrackingActiveInKeyWindow|NSTrackingInVisibleRect owner:self userInfo:nil]];}
#endif
-(void)mouseMoved:(NSEvent*)e{
    if(!sea||!fit)return;CGPoint u=[self canvas:e];auto h=[self hit:u];int now=h&&h->key[0]?h->code+1:0;if(now!=hot){hot=now;readAt=0;}
    if(const int over=!h&&ownSheet?[self onSheet:u]:0){hot=over+1;readAt=0;[NSCursor.pointingHandCursor set];return;}
    if(!h&&(self.commanding||self.stayed)&&sea->battleHUD){[([self onSheet:u]||[self shipAt:u]>=0||((sea->chosen111<2||sea->deploy111)&&[self foeAt:u]>=0)||(sea->chosen111>1&&!sea->deploy111&&[self asea:u])?NSCursor.pointingHandCursor:NSCursor.arrowCursor) set];const int over=[self onSheet:u];if(over+(over>0)!=hot){hot=over?over+1:0;readAt=0;}return;}
    BOOL live=self.fighting&&!menu&&!plate&&sea->battleHUD;
    [h?(h->key[0]?NSCursor.pointingHandCursor:NSCursor.arrowCursor):!live?NSCursor.arrowCursor:[self asea:u]?NSCursor.pointingHandCursor:NSCursor.arrowCursor set];
}

// ---------- 摆进图层 ----------
-(void)say:(NSString*)s at:(CGPoint)c mark:(float)v of:(int)n{memset(&cue,0,sizeof cue);fraySet(cue.text,s);cue.at=round(v*240)/240;cue.marks=n;const double u=board.ui;cueAt=CGPointMake(clamp(double(c.x),board.left+240*u,board.w-board.right-240*u),clamp(double(c.y),board.top+200*u,board.h-board.bottom-80*u));cueEnd=self.now+1.1;readAt=0;}
-(CGRect)frameOf:(int)i{sv_canvas(MIDDLE_W,MIDDLE_H);return i==SF_PLATE?CGRectMake(0,0,board.w/board.ui,board.h/board.ui):i==FR_CLASH2?sv_frayFrame(SF_CLASH):i>=FR_MATE1?sv_frayFrame(SF_MATE):i<SF_PARTS?sv_frayFrame(i):sv_frame(SV_CUE);}
-(void)part:(int)i of:(const void*)p size:(size_t)n paint:(FrayPaint)draw{
    if(!fit)return;const double u=board.ui;double k=fit*u*(self.window?self.window.backingScaleFactor:2);if(!atOnce&&getenv("HUD_COST")&&getenv("FRAY_SCREEN"))k=u*board.pxW/board.w;auto &s=slot[i];NSData *data=[NSData dataWithBytes:p length:n];
    std::string key((const char*)p,n);double dim=i==SF_PLATE||i==SF_MENU||i==SF_NEWS||i==FR_CUE?0:dusk;int at=i==SF_ROLL||i==SF_TOOLS||i==SF_NOTE||i==SF_MENU||i==SF_SHEET?hot:0;key+="|"+to_string(k)+"|"+to_string(dim)+"|"+to_string(at)+"|"+to_string(hand_turns());
    if(key==s.key)return;if(s.busy){s.again=true;return;}s.key=key;s.busy=true;double f=fit*u;CGRect r=[self frameOf:i];const auto b=[self seatOf:i];const int narrow=self.tight,finger=board.tap>0;const Screen q=board;double half=1e4;if(i==SF_ROLL&&self.tight)[self rollAt:&half];
    CGImageRef (^work)(void)=^{sv_canvas(MIDDLE_W,MIDDLE_H);sv_frayRoom(narrow,finger,q.w/q.ui,q.h/q.ui);sv_frayRoll(half);sv_dusk(dim);sv_hot(at);char name[12];snprintf(name,sizeof name,"战%02d",i);return hudDraw(name,[&]{return draw(data.bytes,k);});};
    void (^lay)(CGImageRef,id)=^(CGImageRef m,id put){
        auto &s=self->slot[i];[CATransaction begin];[CATransaction setDisableActions:YES];s.layer.contents=put;s.layer.bounds=CGRectMake(0,0,r.size.width*f,r.size.height*f);
        if(i!=SF_TAG&&i!=FR_CUE&&i!=SF_MATE&&i!=SF_CLASH&&i!=SF_SHEET&&i<FR_MATE1)s.layer.position=[self seat:CGPointMake(b.x+b.w/2,b.y+b.h/2)];
        if(i==SF_RANGE||i==SF_GUST){const double px=self.window?self.window.backingScaleFactor:2;const CGSize z=CGSizeMake(CGImageGetWidth(m)/px,CGImageGetHeight(m)/px);if(fabs(z.width-r.size.width*f)<1){CGPoint o=[self seat:CGPointMake(b.x,b.y)];s.layer.bounds=CGRectMake(0,0,z.width,z.height);s.layer.position=CGPointMake(round(o.x*px)/px+z.width/2,round(o.y*px)/px-z.height/2);}}      // 小层对齐屏幕像素，字才不虚
        [CATransaction commit];CGImageRelease(m);s.busy=false;if(s.again){s.again=false;self->readAt=0;}
    };
    if(atOnce){CGImageRef m=work();lay(m,(__bridge id)m);}else dispatch_async(sv_desk(),^{CGImageRef m=work();const id put=hudShare(m);dispatch_async(dispatch_get_main_queue(),^{lay(m,put);});});
}
-(void)resize{                                            // 窗口变了：全部重摆重画
    const Screen was=board;[self measure];if(!memcmp(&was,&board,sizeof was))return;for(auto &s:slot)s.key.clear();readAt=0;pane.frame=self.bounds;[CATransaction begin];[CATransaction setDisableActions:YES];shade.frame=self.bounds;[CATransaction commit];
    if(sea){sea->unit115=board.ui/board.h;sea->rim111=(self.tight?.03f:.06f)+max(board.left,board.right)/MIDDLE_H;const double spare=(board.h-MIDDLE_H)/2;sea->roof111=(CGRectGetMaxY([self place:CGRectMake(0,36,1,108) of:SF_ROLL])-spare)/MIDDLE_H;sea->floor111=([self place:CGRectMake(0,964,1,58) of:SF_NOTE].origin.y-spare)/MIDDLE_H;}
}
-(NSString*)crewOf:(int)k{return sea->fight->walled(k)?[@(frayNames.fort) stringByAppendingString:@"炮台"]:sea->fight->finned(k)?sea->beastName():@(sv_hullName(sea->fight->face102(k)));}
-(void)read{
    HudStep cost("战·读数");sea->slack129();
    auto &g=*sea->fight;auto &p=sea->p;const int aim=g.aim129();const bool hunt=g.prey129>=0;float light=p.skyTime.y*(1-.35f*p.climate.y);dusk=round((1-clamp(light,0.f,1.f))*10)/10;
    if(menu){SVFight v;memset(&v,0,sizeof v);v.full=display_full();v.steady=steadyView;v.loud=!*mute;v.home=home;v.trim=g.hand112;v.drag=display_drag();display_fine_say(v.look,sizeof v.look);
        [self part:SF_MENU of:&v size:sizeof v paint:^(const void *p,double k){return sv_frayMenu((const SVFight*)p,k);}];}
    if(plate){SVPlan v;memset(&v,0,sizeof v);CGPoint c;const double u=board.ui,w=board.w/u,h=board.h/u;v.at[0]=CGPointMake(w*.36,h*.59);v.at[1]=CGPointMake(w*.6,h*.44);for(int i=0;i<2;i++)if([self project:g.b[i?aim:0].at up:9 to:&c unit:nullptr])v.at[i]=CGPointMake(clamp(round(c.x/u/8)*8,w*.24,w*.74),clamp(round(c.y/u/8)*8,h*.42,h*.74));[self part:SF_PLATE of:&v size:sizeof v paint:^(const void *p,double k){return sv_frayPlate((const SVPlan*)p,k);}];}
    // 顶条
    SVFray f;memset(&f,0,sizeof f);f.n=g.n;f.aim=aim;f.beast=g.walled(1)?2:g.beast;auto &a=g.sight[0];const float gap=aim==g.foe[0]?g.dist:simd_length(g.b[aim].at-g.b[0].at);const SVRange far={int(gap*p.stow.z+.5f),(aim==g.foe[0]?a.inRange:g.ranged102(0,gap))||g.result?0:gap<g.closest102()?2:1};
    for(int i=0;i<2;i++){f.bust[i]=frayNames.bust[i];memcpy(f.who[i],frayNames.who[i],48);}if(g.beast){f.bust[1]=-1;fraySet(f.who[1],sea->beastName());}if(g.walled(1)){f.bust[1]=-1;fraySet(f.who[1],[self crewOf:1]);}
    for(int k=0;k<g.n;k++){
        auto &v=f.ship[k];v.hull=g.face102(k);v.foe=g.side[k];v.lead=k<2;v.hp=g.points102(k);v.cap=g.stout101(k);v.hurt=!g.lost[k]&&g.hp[k].hit>.27f;v.fate=!g.lost[k]?0:g.fate102[k]==4?2:g.fate102[k]==6?3:1;
        if(v.lead&&!g.shipless(k)){v.men=g.men[k];v.need=sea->books[k][sea->view97(k).hull].crew.required;v.fell=g.clock-g.mourned[k]<1.8f?g.toll[k]:0;}
    }
    [self part:SF_RANGE of:&far size:sizeof far paint:^(const void *p,double k){return sv_range((const SVRange*)p,k);}];[self part:SF_GUST of:"gust" size:4 paint:^(const void*,double k){return sv_gust(k);}];
    if(const float turn=roundf(float(remainder(M_PI_2-sea->wind-self.view,2*M_PI))/.05f)*.05f;turn!=gust){gust=turn;[CATransaction begin];[CATransaction setDisableActions:YES];slot[SF_GUST].layer.transform=CATransform3DMakeRotation(-turn,0,0,1);[CATransaction commit];}
    [self part:SF_ROLL of:&f size:sizeof f paint:^(const void *p,double k){return sv_fray((const SVFray*)p,k);}];
    SVTools t={1,0,sea->held111&&!(menu&&!wasHalted),sea->roam116(),self.canDeck};[self part:SF_TOOLS of:&t size:sizeof t paint:^(const void *p,double k){return sv_frayTools((const SVTools*)p,k);}];
    // 一句话
    auto facing=[](int s){return s==-1?0:s==1?1:s==2?2:3;};
    static NSString *const S[4]={@"右舷",@"左舷",@"艏炮",@"艉炮"};SVOrder o;memset(&o,0,sizeof o);
    const BOOL mine=self.commanding&&sea->chosen111>1;const int hand=hand_now();
    if(sea->deploy111){fraySet(o.text,self.commanding?hand==HAND_PAD?mine?[NSString stringWithFormat:@"⟦↑ ↓⟧ 换打法　　⟦%@⟧ 换先打谁",@(hand_word(ACT_MAIN))]:@"⟦← →⟧ 选僚舰，定它的打法":hand==HAND_KEYS?mine?@"⟦↑ ↓⟧ 换打法　　⟦X⟧ 换先打谁":@"点僚舰，或按 ⟦← →⟧ 选，定它的打法":@"点僚舰定它的打法，点敌船定自己打谁":g.walled(1)?@"炮台就在前面，看好风向再开战":@"敌队就在前面，看好风向再开战");fraySet(o.act,@"开战");strcpy(o.key,"p");o.code=35;if(const double on=self.now-nudgeAt;on<Nudge129)fraySet(o.text,@"先开战，船才动"),o.lit=on>1.5||int(on/.25)%2==0;}
    else if(sea->held111){fraySet(o.text,!self.commanding?@"暂停中":mine?hand==HAND_PAD?[NSString stringWithFormat:@"⟦↑ ↓⟧ 选敌船　　⟦%@⟧ 炮击或接舷",@(hand_word(ACT_MAIN))]:hand==HAND_KEYS?@"点海面去那里，点敌船打它　　⟦↑ ↓⟧ 选敌船":@"点海面，去那里　　点敌船，打它":hand==HAND_PAD?@"⟦← →⟧ 选僚舰，给它下令":hand==HAND_KEYS?@"点一条僚舰，或按 ⟦← →⟧ 选":@"点一条僚舰，给它下令");fraySet(o.act,@"继续");strcpy(o.key,"p");o.code=35;}
    else if(*halt);                                        // 镜头正降回去，马上接着打
    else if(g.result){if(g.finish>2){fraySet(o.act,home?@"看战报":@"再战");strcpy(o.key,home?"\r":"r");o.code=home?36:15;}}
    else if(g.beast&&!g.fish.roused&&!g.bold){fraySet(o.act,@"开始战斗");strcpy(o.key,"\r");o.code=0x102;}      // 原版：白鲸不先动手，要玩家开战
    else if(hunt&&g.close130)fraySet(o.text,g.beside102(0,aim)?@"贴住了，正在接舷":@"正在贴上去");
    else if(hunt&&!g.ranged102(0,gap))fraySet(o.text,gap<g.closest102()?@"贴得太近，正在拉开":@"正在追上去");
    else if(hunt&&!a.bearing)fraySet(o.text,@"正把船舷转过去");
    else if(!a.inRange){fraySet(o.text,a.range<g.closest102()?@"贴得太近":@"超出射程");o.bad=1;}
    else if(!a.bearing)fraySet(o.text,g.walled(g.foe[0])?@"转舵，把船舷对着炮台":@"转舵，把船舷对着敌船");
    else fraySet(o.text,[S[facing(a.side)] stringByAppendingString:a.wait>0?@"　装填中":@"　开炮"]);
    [self part:SF_NOTE of:&o size:sizeof o paint:^(const void *p,double k){return sv_order((const SVOrder*)p,k);}];
    const SVTalk talk=[self talkNow];if(talk.who[0])[self part:SF_SAY of:&talk size:sizeof talk paint:^(const void *p,double k){return sv_talk((const SVTalk*)p,k);}];slot[SF_SAY].layer.opacity=talk.who[0]&&!plate&&!menu&&!ring&&sea->battleHUD;
    SVNews w=[self newsNow];if(w.text[0])[self part:SF_NEWS of:&w size:sizeof w paint:^(const void *p,double k){return sv_news((const SVNews*)p,k);}];
    [self readMates];[self readTrim];
    SVTag tag=[self tagNow];[self part:SF_TAG of:&tag size:sizeof tag paint:^(const void *p,double k){return sv_tag((const SVTag*)p,k);}];
    if(cue.text[0])[self part:FR_CUE of:&cue size:sizeof cue paint:^(const void *p,double k){return sv_cue((const SVCue*)p,k);}];
    [CATransaction begin];[CATransaction setAnimationDuration:atOnce?0:.3];const float full=sea->battleHUD||plate?1:0;
    for(int i:{int(SF_ROLL),int(SF_RANGE),int(SF_GUST),int(SF_TOOLS)})if(slot[i].layer.opacity!=full)slot[i].layer.opacity=full;
    slot[SF_NOTE].layer.opacity=!menu&&!plate&&(o.text[0]||o.act[0])&&(sea->battleHUD||*halt||g.result);slot[SF_NEWS].layer.opacity=w.text[0]&&!plate&&!menu&&(sea->battleHUD||w.big);slot[SF_MENU].layer.opacity=menu;slot[SF_PLATE].layer.opacity=plate;shade.opacity=menu||plate;[CATransaction commit];
}
// 谁在说话。一句留三秒二，后面还有话等着就缩到一秒七；积得太久的旧话不补说
-(SVTalk)talkNow{
    auto &g=*sea->fight;auto &all=g.said119;if(heard>all.size()||g.clock<talkAt)heard=0,talkAt=-99;
    for(size_t i=heard;i<all.size();i++)if(all[i].line==Duel::Ram119){std::rotate(all.begin()+heard,all.begin()+i,all.begin()+i+1);talkAt=-99;break;}      // 撞角撞实了，马上喊，不排在别的话后头
    while(heard<all.size()&&all[heard].who<0)heard++;      // 作罢的话
    if(heard<all.size()&&g.clock-talkAt>=1.7f){
        while(heard+1<all.size()&&g.clock-all[heard].at>4.5f)heard++;
        const auto s=all[heard++];memset(&talking,0,sizeof talking);talkAt=g.clock;const int id=clamp(s.who,0,People105-1);auto it=g.solo105.all.faces.find(s.who);const bool known=it!=g.solo105.all.faces.end();
        talking.bust=known?it->second.bust:face105[id].bust;fraySet(talking.who,@(known?it->second.name.c_str():face105[id].name));const auto &crew=g.solo105.all;const bool alone=s.line>=Duel::Turn119&&!crew.hands.empty()&&s.who==crew.hands[crew.me].id;if(alone)talking.bust=-1,fraySet(talking.who,@"水手");      // 我们自己加的这几句是跟提督说的：旗舰上没有别人，主角不对着自己喊，由水手来说（没有半身像）。原版的话照原版，没人就主角自己说
        NSString *of=@"";if(s.line==Duel::Point119)of=hand_now()==HAND_PAD?@"按 ⟦RB⟧ 挑一条敌船":hand_now()==HAND_KEYS?@"点敌船或者按 ⟦Tab⟧":@"点敌船";else if(s.about==-2)of=@(g.carved.c_str());else if(s.line==Duel::Aid119&&s.about>=0)of=@(face105[clamp(g.captain[s.about].who,0,People105-1)].name);else if(s.about>=0)of=!g.shipless(s.about)&&g.names119[s.about].text[0]?@(g.names119[s.about].text):[self crewOf:s.about];
        fraySet(talking.text,[@(Duel::lines119[s.line][alone?3:min(8,int(tone105[id]))]) stringByReplacingOccurrencesOfString:@"%s" withString:of]);
    }
    if(g.clock-talkAt>3.2f)memset(&talking,0,sizeof talking);return talking;
}
-(SVTag)tagNow{auto &g=*sea->fight;const int k=g.aim129();SVTag t;memset(&t,0,sizeof t);fraySet(t.name,[self crewOf:k]);t.hp=g.points102(k);t.men=g.walled(k)?-2:g.finned(k)?-1:g.men[k];t.hurt=g.hp[k].hit>.27f;CGPoint c;t.flip=[self project:g.b[k].at up:0 to:&c unit:nullptr]&&c.x>(g.walled(k)?.22:.68)*board.w;t.crowned=k==sea->banner127();return t;}
-(SVNews)newsNow{                                         // 一次只说一件；战果、海怪的话照原来的文字
    auto &g=*sea->fight;SVNews w;memset(&w,0,sizeof w);auto tell=[&](NSString *s){fraySet(w.text,s);};
    if(g.result||g.departed){
        if(g.finish>g.told120()){w.big=1;NSString *s,*t;const BOOL far=sea->met97;
            if(g.result==1){if(g.walled(g.down120()))s=[@"攻下" stringByAppendingString:@(frayNames.fort)],t=@"炮台降旗，我方得胜";else if(g.fate102[1]==6)s=@"击退敌军",t=@"敌旗舰逃走，我方得胜";else if(g.fate102[1])s=@"俘获敌旗舰",t=@"敌旗舰水手尽失，归我方所有";else if(g.beast)s=[NSString stringWithFormat:@"打败%@！",sea->beastName()],t=!sea->adriftMet?@"守卫已除，可登岸寻宝":g.kin==0xcd?@"得到白鲸像":@"航路已清";else s=@"击沉敌舰",t=far?@"敌旗舰沉没，余船溃散":@"敌舰沉没，航路已清";}
            else if(g.result==2){if(g.fate102[0])s=@"旗舰被俘",t=@"水手尽失，送回上个港口";else s=far?@"旗舰沉没":@"战斗失利",t=far?@"船员获救，送回上个港口":@"我舰沉没";}
            else if(g.departed)s=@"白鲸逃跑了",t=@"它藏身的地方在发光";else s=@"脱离交战",t=g.beast?@"把它甩掉了":@"双方结束交战";
            tell(s);fraySet(w.sub,t);}
        if(g.result)return w;
    }
    if(g.beast){
        const bool white=g.kin==0xcd;float since=g.clock;NSString *s=white?@STOCK_WHALE_SEEN:@"哇！妖，妖怪！！";
        // 一直不去惹它，每 26 秒就有人催；它走了，大家又各有想法
        if(white&&!g.fish.roused&&g.clock>20){const float calm=g.fish.calm;if(g.fish.leaving){static NSString *const L[3]={@STOCK_WHALE_GONE,@STOCK_WHALE_KIND,@STOCK_WHALE_PITY};since=calm-132+g.fish.age;const int turn=min(2,max(0,int(since/4.4f)));s=L[turn];since-=4.4f*turn;}else{since=fmodf(calm,26.4f);s=@STOCK_WHALE_IDLE;}}
        if(since<4.f){tell(s);return w;}w.bad=0;
    }
    static NSString *const W[3]={@"",@"降旗投降",@"逃离战场"};const int k=g.wordShip102;
    if(g.word102==Duel::Fight::Brawl102&&g.clock-g.wordAt102<6.f){auto &q=g.solo105.leave;const bool won=q.duel&&q.hurt[0].hp>0;tell([NSString stringWithFormat:@"全员对决　胜 %d 对　负 %d 对%@",q.wins[0],q.wins[1],!q.duel?@"":won?@"　又与敌提督单挑得胜":@"　又与敌提督单挑落败"]);w.bad=q.wins[0]<q.wins[1]||(q.duel&&!won);return w;}
    if(g.word102>=Duel::Fight::Rammed102&&g.clock-g.wordAt102<3.5f){NSString *who=[self crewOf:k];w.bad=g.word102!=Duel::Fight::Rammed102;w.paper=1;
        tell(!w.bad?[NSString stringWithFormat:@"撞角撞实　%@　耐久 −%d",who,g.ramBite102]:g.word102==Duel::Fight::Slid102?@"撞角滑开　没有撞实":@"迎头相碰　撞角使不上");return w;}
    if(g.word102&&g.word102<=Duel::Fight::Away102&&g.clock-g.wordAt102<4.f){tell([NSString stringWithFormat:@"%@　%@　%@",g.side[k]?@"敌方":@"我方",[self crewOf:k],W[g.word102]]);return w;}
    const auto off=g.b[g.hub120()?g.hub120():1].at-g.b[0].at;if(g.field111>0&&g.wide116(off)>.82f*g.field111){tell(@"正在脱离战场");w.bad=1;return w;}
    return w;
}
-(void)tick{                                               // 每画一帧叫一次：跟着船走的挪位置，数字十分之一秒读一回
    HudCost::it().beat();HudStep cost("战·每格");
    if(held&&!self.canHelm)[self letGo];      // 推着舵仗打完了：舵轮收起来
    if(tuned111&&sea)tuned111(sea->fight->result!=0,*mute);
    if(!sea)return;[self resize];if(!fit)return;auto &g=*sea->fight;
    if(const float by=sea->lean116-leanWas;by!=0){if(!std::isnan(goal))goal+=by;leanWas=sea->lean116;}      // 镜头转了，定下的航向在海上不动；拇指还按着，就照画面上推的那边重算
    if(held&&grip116.x+grip116.y!=0)[self push:grip116];
    {const double t=self.now;[self sticks:clamp(t-tickAt,0.,.05)];tickAt=t;}
    if(!std::isnan(sea->bound120)){goal=sea->bound120;sea->bound120=NAN;}
    if(!std::isnan(goal)){if(g.result)goal=NAN;else if(!*halt){sea->hand116=0;float d=remainderf(goal-sea->heading,6.2831853f);sea->yaw=sea->heading+clamp(d,-1.32f,1.32f);if(fabsf(d)<1.32f)goal=NAN;}}
    const double now=self.now;const BOOL fresh=now-readAt>.1;if(fresh){[self read];readAt=now;}
    const BOOL say97=now<cueEnd+.5;const BOOL war=sea->battleHUD&&!g.result&&!plate&&!menu;[CATransaction begin];[CATransaction setDisableActions:YES];
    CGPoint c;float z;const int aim=g.aim129();SVTag t=[self tagNow];CALayer *tag=slot[SF_TAG].layer;auto size=sv_frayFrame(SF_TAG).size;
    if(static const bool tell=getenv("STICK_LOG");tell&&war){static double said;if(now-said>.2){said=now;for(int k=1;k<g.n;k++)if(CGPoint c;g.side[k]&&!g.lost[k]&&!g.shipless(k)&&[self project:g.b[k].at up:4*g.b[k].scale to:&c unit:nullptr]&&c.x>board.w*.12&&c.x<board.w*.88&&c.y>board.h*.22&&c.y<board.h*.86&&[self foeAt:c]==k&&(!sea->held111||[self shipAt:c]<0)&&![self hit:c]&&![self onSheet:c]){fprintf(stderr,"FOE130 %d %.4f %.4f\n",k,c.x/board.w,c.y/board.h);break;}}}
    [self hang:war];[self clash:war];[self turnTrim];[self moorTick];
    CGPoint edge;if(war&&!self.commanding&&!(ownSheet&&sheetOf==aim&&slot[SF_SHEET].layer.opacity>0)&&![self beyond:aim to:&edge]&&[self project:g.b[aim].at up:[self truck:aim] to:&c unit:nullptr]&&c.x>-60&&c.x<board.w+60&&(!g.walled(aim)||c.y>90)){const double u=board.ui;const CGRect news=[self place:CGRectMake(430,160,1090,200) of:SF_NEWS];c.y=max(double(c.y),board.top+278*u);c.x=clamp(double(c.x),board.left+40*u,board.w-board.right-40*u);{const CGRect k=[self place:self.tight?CGRectMake(1768,36,108,380):CGRectMake(1526,36,350,108) of:SF_TOOLS];if(c.y-120*u<CGRectGetMaxY(k))c.x=min(double(c.x),k.origin.x+20*u);}CGRect r=[self hung:CGRectMake(0,0,size.width,size.height) by:sv_tagAt(&t) at:c];tag.position=[self seat:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r))];tag.opacity=slot[SF_NEWS].layer.opacity<.5f||!CGRectContainsPoint(news,c);}      // 屏幕上方正报着字：名牌让一让
else show97(tag,0);
    BOOL ring_=NO;const BOOL told=tag.opacity>.5;
    const double low=CGRectGetMaxY([self place:CGRectMake(0,36,1,108) of:SF_ROLL])+8;
    kept.clear();for(int i=0;i<2;i++)if(clashOf[i]>=0)kept.push_back(clashRect[i]);const BOOL crested=[self crest:war low:low dt:clamp(now-crownAt.t,0.,.1)];      // 拼刀章上写着双方剩多少人，都让着它；再放棱锥，小菱形让着它
    for(int k=0;k<g.n;k++){
        if(k==sea->banner127()){show97(spot[k],0);continue;}      // 敌方旗舰另有棱锥
        if(war&&g.side[k]&&!g.lost[k]&&[self beyond:k to:&c]){      // 不在画面里：贴在屏幕边上，指着她在的那一边
            const double u=fit*board.ui,a=(k==aim?22:16)*u;show97(spot[k],.92f);c=[self dodge:c half:a*.72/fit aside:![self onSide:c]];if(std::isnan(c.x)){show97(spot[k],0);continue;}size97(spot[k],a,2*u);spot[k].position=[self seat:c];continue;}
        const BOOL lead=k==aim,on=war&&(g.side[k]||!k)&&!g.lost[k]&&!(lead&&told)&&[self project:g.b[k].at up:[self truck:k] to:&c unit:&z]&&c.y>low;const float far=lead?1:clamp(1.6f-float(z*g.b[k].scale)/float(4.2*board.ui),0.f,1.f);show97(spot[k],on?far:0);if(!on||far<=0)continue;      // 近了旗子自己够认，菱形退掉
        const double u=fit*board.ui,a=(lead?18:k?11:14)*u;size97(spot[k],a,(lead?2:1.3)*u);spot[k].position=[self seat:c];if(lead){ring_=YES;size97(halo,32*u,2.6*u);halo.position=spot[k].position;}
    }
    if(crested&&aim==sea->banner127())ring_=NO;
    show97(halo,ring_);if(say97){      // 喊话撞上跳的数，往上让，让过就不回来
        const double u=board.ui,half=.5*17*2.2*max(4.,double(strlen(cue.text))/3)*u;for(int again=0;again<3;again++)for(int i=0;i<sea->tolds130;i++){const CGRect r=[self roomOf:sea->told130[i]];if(fabs(CGRectGetMidX(r)-cueAt.x)<half+r.size.width/2&&fabs(CGRectGetMidY(r)-cueAt.y)<r.size.height/2+30*u)cueAt.y=max(board.top+200*u,CGRectGetMinY(r)-34*u);}
        slot[FR_CUE].layer.position=[self seat:cueAt];}[CATransaction commit];
    const float say=cue.text[0]&&now<cueEnd&&!menu&&!plate;if(slot[FR_CUE].layer.opacity!=say){[CATransaction begin];[CATransaction setAnimationDuration:.3];slot[FR_CUE].layer.opacity=say;[CATransaction commit];}
}
// 红棱锥：悬在敌方旗舰的桅顶上，尖朝下指着她；她在画面外就贴着边，尖指向她在的那一边。大小按屏幕算，再远也不小于底数，近了只大一点点
-(BOOL)crest:(BOOL)war low:(double)low dt:(double)dt{
    auto &g=*sea->fight;auto &m=crownAt;m.t=self.now;const int k=sea->banner127();CGPoint c,t;float z=0;
    static const int gilt=getenv("PRISM")?atoi(getenv("PRISM")):1,aimAs=getenv("PRISM_AIM")?atoi(getenv("PRISM_AIM")):0;
    if(k<0||!war||g.lost[k]){show97(crown,0);show97(hoop,0);m.on=false;return k>=0;}
    const double u=board.ui;const bool out=[self beyond:k to:&c],aimed=g.aim129()==k;double a=44*u,turn=0;CGPoint off={};
    if(out){turn=atan2(c.x-board.w/2,c.y-self.skyline);const CGRect note=[self place:CGRectMake(0,964,1,58) of:SF_NOTE];if(fabs(c.x-board.w/2)<330*u&&c.y>note.origin.y-a*.4)c.y=note.origin.y-a*.4;const CGPoint mid={c.x-sin(turn)*a*.55,c.y-cos(turn)*a*.55},to=[self dodge:mid half:a*.72 aside:![self onSide:c]];if(!std::isnan(to.x))off={to.x-mid.x,to.y-mid.y};}      // 底下当中有纸条，坐到它上头；别的钮沿着边让开
    else{const auto top=sea->truck127(k);const float size=g.b[k].scale;[self project:g.b[k].at+Sea::bearing(g.b[k].yaw)*top.x*size up:(top.y+2.4f)*size to:&t unit:&z];a=clamp(9.*z*g.b[k].scale,44*u,60*u);c=CGPointMake(clamp(double(t.x),board.left+a*.6,board.w-board.right-a*.6),max(double(t.y),low+a*1.05));const CGRect tool=[self place:self.tight?CGRectMake(1768,36,108,380):CGRectMake(1526,36,350,108) of:SF_TOOLS];if(c.y-a*1.3<CGRectGetMaxY(tool)&&c.x+a*.6>tool.origin.x)c.x=tool.origin.x-a*.6;      // 躲开右上角那排钮
        const CGRect say=[self place:CGRectMake(24,212,585,120) of:SF_SAY];if(slot[SF_SAY].layer.opacity>.5f&&c.x+a*.5>say.origin.x&&c.x-a*.5<CGRectGetMaxX(say)&&c.y>say.origin.y&&c.y-a<CGRectGetMaxY(say))c.y=max(say.origin.y+a*.12,low+a*1.05);const CGPoint mid={c.x,c.y-a*.5},to=[self dodge:mid half:a*.6 aside:YES];if(!std::isnan(to.x))off.x=to.x-mid.x;}      // 不压着说的话：抬到框的上沿
    c.x+=off.x;c.y+=off.y;if(m.on&&(m.out!=out||hypot(off.x-m.tx,off.y-m.ty)>a*.5))m.dx=m.x-c.x,m.dy=m.y-c.y,m.da=remainder(m.a-turn,2*M_PI);m.tx=off.x;m.ty=off.y;      // 出画面、进画面都滑过去
    const double fade=exp(-dt*6);m.dx*=fade;m.dy*=fade;m.da*=fade;m.on=true;m.out=out;m.x=c.x+m.dx;m.y=c.y+m.dy;m.a=turn+m.da;
    const double px=ceil(60*u*fit*(self.window?self.window.backingScaleFactor:2)),bob=out?0:sin(m.t*1.9)*2.6*u;const int how=(gilt?prism::Gilt:0)|(aimed&&aimAs?prism::Lit:0);
    if(px!=crownPx||how!=crownHow){crownPx=px;crownHow=how;
        void (^work)(void)=^{static NSMutableDictionary *kept;NSNumber *key=@(px*8+how);CGImageRef im;@synchronized(FrayHUD.class){if(!kept)kept=[NSMutableDictionary new];id old=kept[key];if(!old){CGImageRef made=prism::strip(px,how);kept[key]=old=(__bridge_transfer id)made;}im=(__bridge CGImageRef)old;}
            id keep=(__bridge id)im;void (^lay)(void)=^{if(self->crownPx==px&&self->crownHow==how){[CATransaction begin];[CATransaction setDisableActions:YES];self->crown.contents=keep;[CATransaction commit];}};if(self->atOnce)lay();else dispatch_async(dispatch_get_main_queue(),lay);};
        if(atOnce)work();else dispatch_async(sv_desk(),work);
        if(!hoop.contents){CGImageRef r=prism::hoop(px);hoop.contents=(__bridge id)r;CGImageRelease(r);}}
    const int f=int(fmod(m.t/8*4,1)*prism::Turn);const CGRect cut=CGRectMake(double(f)/prism::Turn,0,1./prism::Turn,1);if(!CGRectEqualToRect(crown.contentsRect,cut))crown.contentsRect=cut;
    const CGRect box=CGRectMake(0,0,a*fit*prism::Wide,a*fit*prism::Tall);if(!CGRectEqualToRect(crown.bounds,box))crown.bounds=box;
    crown.position=[self seat:CGPointMake(m.x,m.y+bob)];m.thin+=((out?1:0)-m.thin)*(1-fade);if(!dt)m.thin=out;crown.transform=fabs(m.a)>.002||m.thin>.002?CATransform3DScale(CATransform3DMakeRotation(m.a,0,0,1),1-.20*m.thin,1+.30*m.thin,1):CATransform3DIdentity;show97(crown,1);      // 贴边指方向时拉长，尖才认得出
    const bool ring=aimed&&!aimAs&&!out;show97(hoop,ring);if(ring){hoop.bounds=CGRectMake(0,0,a*fit*1.30,a*fit*.52);hoop.position=[self seat:CGPointMake(m.x,m.y-a*.02)];}
    return YES;
}
// 单挑收场。胜负一定就在后台把这一页的图画好；演到哪儿只看 Stage105 的钟：压暗 → 两幅立绘从两边进来 → 胜者亮起、落「胜」字 → 败者褪成黑白 → 朱笔划过、落「败」字 → 退场词和折损
-(void)farewell:(Stage105*)s{
    const BOOL on=s&&(s->phase==Stage105::Show||s->phase==Stage105::Close);
    if(s&&s->end.serial&&(on||s->phase==Stage105::Play)){
        auto &e=s->end;const double back=self.window?self.window.backingScaleFactor:2,k=fit*back;const std::string key=to_string(e.serial)+"|"+to_string(board.w)+"|"+to_string(board.h)+"|"+to_string(k);
        if(key!=lastKey){
            lastKey=key;memset(&verdict,0,sizeof verdict);verdict.won=e.won;for(int i=0;i<2;i++){verdict.bust[i]=e.bust[i];verdict.fell[i]=e.fell[i];strlcpy(verdict.name[i],e.name[i].c_str(),64);}strlcpy(verdict.say,e.say.c_str(),128);
            const SVVerdict v=verdict;const Screen b=board;for(auto l:last)l.contents=nil;
            for(int i=0;i<VD_PARTS;i++){
                CGImageRef (^work)(void)=^{sv_verdictRoom(b.w,b.h,b.left,b.top,b.right,b.bottom,b.ui);sv_dusk(0);return sv_verdict(&v,i,k);};
                void (^lay)(CGImageRef)=^(CGImageRef m){if(self->lastKey==key){[CATransaction begin];[CATransaction setDisableActions:YES];self->last[i].contents=(__bridge id)m;[CATransaction commit];}CGImageRelease(m);};
                if(atOnce)lay(work());else dispatch_async(sv_desk(),^{CGImageRef m=work();dispatch_async(dispatch_get_main_queue(),^{lay(m);});});
            }
            if(!atOnce)sv_tidy();                             // 立绘画进图层就用不着解开的原图了
        }
    }else if(!on&&!lastKey.empty()){lastKey.clear();for(auto l:last)l.contents=nil;}
    [CATransaction begin];[CATransaction setDisableActions:YES];
    const double t=on?s->phase==Stage105::Close?Stage105::Rest:s->age:0,out=on&&s->phase==Stage105::Close?1-min(1.,s->age/Stage105::Fade):on;
    auto ease=[&](double a,double b){const double x=clamp((t-a)/(b-a),0.,1.);return x*x*(3-2*x);};auto land=[&](double a,double b){const double x=1-clamp((t-a)/(b-a),0.,1.);return 1-x*x*x;};
    veil.frame=self.bounds;veil.opacity=.8*ease(0,.6)*out;
    if(on){
        sv_verdictRoom(board.w,board.h,board.left,board.top,board.right,board.bottom,board.ui);const int won=verdict.won,lost=!won;
        for(int i=0;i<VD_PARTS;i++){
            const CGRect r=sv_verdictFrame(&verdict,i);double a=0,dx=0,z=1;const int who=i&1;
            if(i<=VD_THEIRS_END){                          // 立绘：两边各滑进来，揭晓后换成各自那一幅；败者再往后退半步
                const double turn=who==won?ease(1.35,1.95):ease(1.95,2.6),far=board.h*.085*(1-land(.35,1.35));dx=(who?1:-1)*(far+(who==lost?board.h*.012*ease(1.95,2.8):0));z=who==won?1+.02*ease(1.35,2.2):1-.02*ease(1.95,2.8);
                a=i>=VD_MINE_END?(who==won?turn:turn>0?1:0):who==won?ease(.35,1.05):min(ease(.35,1.05),1-turn);
                if(i<=VD_THEIRS&&who==lost&&turn>=1&&last[i].contents)last[i].contents=nil;      // 退完了，不再挂着
            }else if(i==VD_SHADE)a=ease(.35,1);else if(i==VD_SLASH)a=1;
            else if(i==VD_WIN){a=ease(1.4,1.62);z=1+.45*(1-land(1.4,1.75));}else if(i==VD_LOSE){a=ease(2.9,3.1);z=1+.35*(1-land(2.9,3.2));}
            else if(i<=VD_NAME_THEIRS)a=ease(.8,1.3)*(who==lost?1-.28*ease(1.95,2.6):1);else if(i<=VD_SAY_THEIRS)a=ease(3.1,3.45);else{a=ease(3.45,3.62);z=1+.5*(1-land(3.45,3.8));}
            CALayer *l=last[i];const double w=r.size.width*fit,h=r.size.height*fit;CGPoint o={CGRectGetMidX(r),CGRectGetMidY(r)};if(i<=VD_THEIRS_END){const CGPoint q=sv_verdictHeart(who);o.x=q.x+(o.x-q.x)*z;o.y=q.y+(o.y-q.y)*z;}const CGPoint c=[self seat:CGPointMake(o.x+dx,o.y)];
            l.bounds=CGRectMake(0,0,w,h);l.opacity=a*out;l.transform=CATransform3DMakeScale(z,z,1);
            if(i==VD_SLASH){const double run=clamp((t-2.6)/.26,0.,1.),cut=h*run*run*(3-2*run);blade.frame=CGRectMake(c.x-w/2,c.y+h/2-cut,w,cut);l.position=CGPointMake(w/2,cut-h/2);}else l.position=c;
        }
    }else for(auto l:last)l.opacity=0;
    [CATransaction commit];
}
// 单挑时海战的界面都收起来：顶条、开关、铜环由 melee/board.mm 画在画面里，点在哪递给它；收场页由这一层演
-(void)bout:(Stage105*)s{
    if(!s){if(ring){[self farewell:nullptr];ring=nullptr;readAt=0;hot=0;}return;}
    s->screen=self.screenNow;if(!sea)return;[self resize];if(!fit)return;
#if TARGET_OS_IPHONE
    if(!ring)helm116=other116=third116=nil;                // 推着舵贴上去的：那根手指抬起来不算点了单挑
#endif
    if(!ring){sv_tidy();ring=s;grip=0;[self letGo];goal=NAN;menu=plate=NO;dusk=0;[self moorTick];[CATransaction begin];[CATransaction setAnimationDuration:atOnce?0:.2];for(CALayer *l in pane.sublayers)if(l!=blade)l.opacity=0;[CATransaction commit];}      // 这一层上挂着的全收，不点名：铁锚、红棱锥后来加的，点名就漏过。blade 是收场那一笔的框，自己不画东西
    [self farewell:s];
    const bool slow=s->tardy();if(slow){if(slot[FR_CUE].layer.opacity<1)[self say:@"正在上甲板，稍等片刻" at:CGPointMake(board.w/2,board.h/2) mark:0 of:0];[self part:FR_CUE of:&cue size:sizeof cue paint:^(const void *p,double k){return sv_cue((const SVCue*)p,k);}];}
    if(slow||cueEnd>0){[CATransaction begin];[CATransaction setDisableActions:YES];slot[FR_CUE].layer.position=[self seat:cueAt];slot[FR_CUE].layer.opacity=slow;[CATransaction commit];if(!slow)cueEnd=0;}
}
-(void)tell:(NSString*)s{if(sea&&fit){[self say:s at:CGPointMake(board.w/2,board.h-board.bottom-190*board.ui) mark:0 of:0];cueEnd+=1.2;}}
-(void)retire{                                             // 淡掉，淡完把各件的图都还了：战报正要用这块地方
    sea=nullptr;[CATransaction begin];[CATransaction setAnimationDuration:.4];[CATransaction setCompletionBlock:^{
        void (^__block bare)(CALayer*)=^(CALayer *l){l.contents=nil;for(CALayer *k in l.sublayers)bare(k);};bare(self->pane);bare=nil;
    }];pane.opacity=0;[CATransaction commit];
}
-(BOOL)key:(NSEvent*)e{                                    // 设置页、图解开着时先归这一层
    if(!sea||passing)return NO;const BOOL esc=e.keyCode==53;      // passing：这一下是界面自己按的（暂停、静音），别又拦回来
    if(plate){[self shutPlate];return YES;}      // 合上图解的这一下不往底下传
    if(!menu){
        if(e.keyCode==36&&sea->held111){if(!e.isARepeat)press(@"p",35);return YES;}
        if(e.keyCode==32&&sea->held111){if(!e.isARepeat)[self openDeck];return YES;}      // U：甲板，同航行
        if(e.keyCode==33||e.keyCode==30){if(self.fighting)sea->drag116+=e.keyCode==33?.09f:-.09f;return YES;}if(e.keyCode==27||e.keyCode==24){[self lensBy:e.keyCode==27?.06:-.06];return YES;}      // [ ] 转头，- = 推远拉近
        const int c=e.keyCode;NSString *const s=e.charactersIgnoringModifiers.lowercaseString;
        if(c>=123&&c<=126)[self itch:c again:e.isARepeat];
        if(c==123||c==124){if([self rove:c==123?-1:1 by:0])return YES;}else if(c==125||c==126){if([self rove:0 by:c==126?-1:1])return YES;}
        else if(s.length&&!e.isARepeat&&([s isEqualToString:@"x"]?[self swap111]:[self number111:s.intValue]))return YES;
        if((e.keyCode==123||e.keyCode==124)&&!*halt&&!sea->fight->result){const int way=e.keyCode==123?-1:1;[self takeHelm];if(keyWay!=way&&!e.isARepeat)keyWay=way,keyFrom=sea->fight->clock,goal=sea->heading-way*helm120::Key::Tap;return YES;}if(e.keyCode==48&&!e.isARepeat&&[self nextFoe])return YES;      // 停着时方向键不转舵，定好的航向也别丢
        auto &g=*sea->fight;if(e.keyCode==36&&g.beast&&!g.fish.roused&&!g.result){g.bold=true;return YES;}
        if(!esc)return NO;if(g.result&&home){if(g.finish>2)press(@"\r",36);}else if(!e.isARepeat)[self open:YES];return YES;}
    if(e.isARepeat)return YES;NSString *s=e.charactersIgnoringModifiers;if(esc)[self open:NO];else if(s.length&&[@"1234567-" containsString:s]){SVHit h{};strlcpy(h.key,s.UTF8String,4);h.pick=-1;[self act:h];}return YES;
}
// 出片用的右手：FRAY_TRIM=auto，按住右下那圈追着绿段转，手有快慢；走的就是手指那条路
-(void)handTrimAuto{
    static const char *const plan=getenv("FRAY_TRIM");static CALayer *dot;static double a=0,rest=0;static BOOL down=NO;if(!plan)return;
    const double t=sea->fight->clock,z=board.ui;if(!dot){dot=[CALayer layer];dot.bounds=CGRectMake(0,0,64*z*fit,64*z*fit);dot.cornerRadius=32*z*fit;dot.backgroundColor=CGColorCreateSRGB(1,1,1,.30);dot.borderColor=CGColorCreateSRGB(1,1,1,.75);dot.borderWidth=3*z*fit;[pane addSublayer:dot];}
    const double off=self.trimming&&t>1?Duel::Fight::wrap112(sea->fight->trim112()-sea->fight->yard112):0;const CGPoint o=self.sailAt;auto at=[&](double a){return CGPointMake(o.x+cos(a)*72*z,o.y+sin(a)*72*z);};
    if(!down&&fabs(off)>9&&t>rest)down=YES,a=M_PI_2-sea->heading-sea->fight->yard112*M_PI/128,a+=M_PI*(cos(a)<0);
    if(down){const double by=clamp(-off*M_PI/128*.10,-.05,.05);const CGPoint u=at(a);a+=by;[self trimFrom:u to:at(a)];if(fabs(off)<2)down=NO,rest=t+.5;}
    [CATransaction begin];[CATransaction setDisableActions:YES];dot.opacity=down;dot.position=[self seat:at(a)];[CATransaction commit];
}
// 走查点敌船用的手，真窗口和离屏都认：FRAY_TAP=几秒 做什么 [哪条];…  foe 几号船：点在她身上；mark 几号船：点她的标记；sea：点没有船的海面；push、pad：往右推舵轮、推左杆，后头是推几成（0 当推满，负的往左），按一秒，前头加 long（longpush）按十二秒；key：按右方向键，后头是按多少毫秒（0 当一秒，负的按左键）；next：手柄 RB；tab：键盘 Tab；moor：停泊，再来一下是启航。
// 走的就是手指、手柄、键盘那几条路，每样做完记一行 TAP129：盯着谁（-1 是玩家掌舵），下一格再记一行
-(void)tapTest{
    static const char *const plan=getenv("FRAY_TAP");static std::vector<std::array<double,3>> todo;static std::vector<std::string> what;static size_t at=0;static double until=0;static int echo=0;if(!plan||!sea||!fit||ring)return;auto &g=*sea->fight;
    if(what.empty()){std::stringstream s(plan);std::string one;while(std::getline(s,one,';')){std::stringstream q(one);double t=0,k=0;std::string w;q>>t>>w>>k;todo.push_back({t,k,0});what.push_back(w);}}
    auto told=[&](const char *when){fprintf(stderr,"TAP129 %.2f %s %s %.0f → 盯着 %d 船头 %.2f\n",g.clock,when,at<what.size()?what[at].c_str():"",at<todo.size()?todo[at][1]:0,g.prey129,sea->heading-sea->lean116);};
    if(echo){if(!--echo)told("下一格"),at++;return;}if(at>=what.size()||!self.fighting)return;const std::string &w=what[at];const double t=g.clock;const int k=int(todo[at][1]);const float much=k?k/100.f:1;const bool west=k<0;auto arrow=[&](NSEventType type){NSString *s=west?@"\uF702":@"\uF703";NSEvent *e=[NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:s charactersIgnoringModifiers:s isARepeat:NO keyCode:west?123:124];if(type==NSEventTypeKeyDown)[self key:e];else [self turnUp:west?-1:1];};
    if(until){                                              // 正推着
        if(w=="push"||w=="longpush")[self push:CGPointMake(thumb.x+much*126*board.ui,thumb.y-20*board.ui)];else if(w=="pad"){std::lock_guard<std::mutex> l(padGate);padStick.lx=much;padStick.ly=.1f;}
        if(t<until)return;until=0;if(w=="push"||w=="longpush")[self letGo],grip=0;else if(w=="key")arrow(NSEventTypeKeyUp);else if(w=="pad"){std::lock_guard<std::mutex> l(padGate);padStick.lx=padStick.ly=0;}told("松手");echo=2;return;}
    if(t<todo[at][0])return;CGPoint c=CGPointMake(board.w/2,board.h/2);
    if(w=="foe"||w=="mark"){bool ok=false;if(w=="foe"){for(float up=2;k<g.n&&up<20&&!ok;up+=1.5f){      // 挑她身上一处没被别人标记压着的
            ok=[self project:g.b[k].at up:up*g.b[k].scale to:&c unit:nullptr]&&c.x>0&&c.x<board.w&&c.y>0&&c.y<board.h;const CGPoint s=[self seat:c];for(int j=0;j<g.n&&ok;j++)if(j!=k&&g.side[j]&&!g.lost[j]){CALayer *l=j==sea->banner127()?crown:spot[j];ok=l.opacity<=.3f||hypot(s.x-l.position.x,s.y-l.position.y)>60*fit;}}}
        else if(k<g.n){CALayer *l=k==sea->banner127()?crown:spot[k];ok=l.opacity>.3f;c=CGPointMake(l.position.x/fit,(self.bounds.size.height-l.position.y)/fit);}
        if(!ok){if(t<todo[at][0]+6)return;told("点不着");at++;return;}[self touch:c];[self lift];}
    else if(w=="sea"){for(double y=board.h*.55;y<board.h*.8;y+=40)for(double x=board.w*.2;x<board.w*.8;x+=60)if(c=CGPointMake(x,y);![self hit:c]&&[self asea:c]&&[self foeAt:c]<0)goto here;here:[self touch:c];[self lift];}
    else if(w=="push"||w=="longpush"){thumb=CGPointMake(board.left+190*board.ui,board.h-190*board.ui);until=t+(w=="push"?1:12);[self push:CGPointMake(thumb.x+much*126*board.ui,thumb.y-20*board.ui)];}
    else if(w=="pad"){until=t+1;std::lock_guard<std::mutex> l(padGate);padStick.lx=much;padStick.ly=.1f;return;}
    else if(w=="key"){until=t+(k?abs(k)/1000.:1);arrow(NSEventTypeKeyDown);}
    else if(w=="tab"){NSString *s=w=="tab"?@"\t":@"";[self key:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:s charactersIgnoringModifiers:s isARepeat:NO keyCode:w=="tab"?48:124]];}
    else if(w=="next")[self padHit:PAD_R];
    else if(w=="moor")[self moorFlip];                        // 停船、开船
    told("做了");if(!until)echo=2;
}
// 出片、自检用的手：FRAY_HAND=几秒按下,x,y,推到x,y,几秒松开;…  画布坐标，走的就是手指那条路
-(void)hand{
    static const char *const plan=getenv("FRAY_HAND");static int step=0,at=0;if(!plan)return;
    if(!strcmp(plan,"auto")){                               // 学人手推：远了追，近了横过船舷绕着打；手有快慢，一秒改十来回主意。拍片用，别和 DUEL_DEMO 一起开
        auto &g=*sea->fight;const double t=g.clock;const CGPoint o=CGPointMake(board.left+190*board.ui,board.h-190*board.ui);static double a=M_PI_2,want=M_PI_2,next=0,way=1;if(!self.fighting){if(at)at=0,[self lift];return;}if(!at){at=1;[self touch:o];}
        if(t>=next){next=t+.08;const auto v=g.b[g.foe[0]].vel*6.6f,d=g.b[g.foe[0]].at+v*.25f-g.b[0].at;const double to=atan2(d.y,d.x),far=simd_length(d)/g.reach102(0),off=remainder(sea->heading-to,2*M_PI);if(fabs(off)>.5&&fabs(off)<2.6)way=off>0?1:-1;want=to+way*(M_PI_2-clamp((far-.62)*2.4,-.5,1.45));}
        a+=remainder(want-a,2*M_PI)*.16;[self drag:CGPointMake(o.x+cos(a)*85*board.ui,o.y-sin(a)*85*board.ui)];return;}
    const char *q=plan;for(int i=0;i<step&&q;i++){q=strchr(q,';');if(q)q++;}if(!q||!*q)return;
    double a,x,y,X,Y,b;if(sscanf(q,"%lf,%lf,%lf,%lf,%lf,%lf",&a,&x,&y,&X,&Y,&b)!=6)return;const double t=sea->fight->clock;
    if(!at&&t>=a){at=1;[self touch:CGPointMake(x,y)];}if(at&&t<b){const double k=clamp((t-a)/(grip==5?.12:b-a),0.,1.);const CGPoint u=CGPointMake(x+(X-x)*k,y+(Y-y)*k);[self drag:u];stage_dot(pane,[self seat:u],YES);}if(at&&t>=b){at=0;step++;[self lift];stage_dot(pane,CGPointZero,NO);}
}
// 离线出片时把界面也叠上去：每格画进一张透明底的图。手机的样子：FRAY_SCREEN=宽x高@点数，见 app/screen.h
+(void)paint:(Sea&)sea solo:(Stage105*)s on:(CGContextRef)c width:(int)w{
    static BOOL halt=NO,mute=NO;static FrayHUD *v=nil;
    const int h=int(CGBitmapContextGetHeight(c));if(!v){v=[[FrayHUD alloc]initWithFrame:NSMakeRect(0,0,1920,1920.*h/w)];v->sea=&sea;v->halt=&halt;v->mute=&mute;v->press=^(NSString*,unsigned short){};v->atOnce=YES;v->plate=getenv("FRAY_SEE")&&!strcmp(getenv("FRAY_SEE"),"plate");}
    if(auto &a=sea.fight->solo105.all;a.any&&!frayNames.who[0][0]){int i=0;for(auto *d:{&a.hands[a.me],&a.lord}){auto &f=a.faces[d->id];frayNames.bust[i]=f.bust;strlcpy(frayNames.who[i++],f.name.c_str(),48);}v->readAt=0;}
    if(s)[v bout:s];else{[v bout:nullptr];v->readAt=0;[v tick];[v hand];[v tapTest];[v handTrimAuto];}
    CGContextClearRect(c,CGRectMake(0,0,w,h));CGContextSaveGState(c);CGContextScaleCTM(c,w/1920.,w/1920.);[CATransaction flush];[v->pane renderInContext:c];CGContextRestoreGState(c);
}
// 离屏叠成一张透明底的图，出图和自检用
+(void)still:(Sea&)sea to:(NSString*)file{
    static BOOL halt=NO,mute=NO;const char *see=getenv("FRAY_SEE")?:"";halt=!strcmp(see,"halt");FrayHUD *v=[[FrayHUD alloc]initWithFrame:NSMakeRect(0,0,1920,1080)];v->sea=&sea;v->halt=&halt;v->mute=&mute;v->home=sea.met97;v->press=^(NSString*,unsigned short){};v->atOnce=YES;v->menu=!strcmp(see,"menu");v->plate=!strcmp(see,"plate");if(getenv("FRAY_HOT"))v->hot=atoi(getenv("FRAY_HOT"));sea.battleHUD=strcmp(see,"bare");
    [v tick];CGContextRef c=CGBitmapContextCreate(NULL,3840,2160,8,0,CGColorSpaceCreateWithName(kCGColorSpaceSRGB),(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGContextScaleCTM(c,2,2);[CATransaction flush];[v->pane renderInContext:c];
    CGImageRef m=CGBitmapContextCreateImage(c);NSData *png=stage_png(m);[png writeToFile:file atomically:YES];CGImageRelease(m);CGContextRelease(c);v->sea=nullptr;
}
@end
