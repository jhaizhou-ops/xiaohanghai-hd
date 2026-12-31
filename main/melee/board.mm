#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#import <QuartzCore/QuartzCore.h>
#include <cmath>
#include <map>
#include <random>
#include "board.h"
#include "../pack/pack.h"
#include "../app/input.h"
#include "../app/keycap.h"
__asm__(".linker_option \"-framework\", \"CoreText\"");      // 用到它的程序不用另写
using namespace std;using simd::float2;using simd::float4;
namespace board{
namespace{
constexpr double LINE=melee::Bout::LINE/100.;                // 剑上那对钉子钉在哪儿：斩杀的血线
typedef id<MTLTexture> Tex;
struct Ink{double r,g,b;};
constexpr Ink PAPER{.925,.863,.706},DARK{.180,.110,.063},UMBER{.478,.349,.216},WINE{.604,.165,.133},TEAL{.122,.353,.341},BRASS{.941,.824,.604},CREAM{1,.945,.80};
float4 tone(Ink c,double a=1){return {float(c.r),float(c.g),float(c.b),float(a)};}
struct Item{float4 rect,uv,color,misc;};                     // 像素：中心、半宽高；图上哪一块；颜色；转多少、哪种画法、两个参数。和 melee.metal 的 Item 一样
enum{PICTURE,PLAIN,GLOW,VIGNETTE,CIRCLE,DASH,PLATE,FUSE,BROKEN,DUSK,FURY};
struct Text{Tex t;double w=0,h=0;};
constexpr double BAR_H=92,TOOL=92,GAP=10,EDGE=20;           // 设计单位：顶条多高，开关多大，间隔，离边
struct Panel:Board{
 id<MTLDevice> dev;id<MTLRenderPipelineState> over,add;Tex ring,rope,shield,icon[4],white,hilt,blade,worn,digits,slash,badge,title,zone,disc,aim,kill,wrath,fire,head[2];struct Stand{mutex gate;Tex t[2];bool over=false;};shared_ptr<Stand> stand=make_shared<Stand>();CTFontDescriptorRef face=nullptr;NSString*name[2];map<string,Text> words;double clock=0,rage=0,flash=9,called=0;int rung=0;bool manual=false;struct Grip{double hp=-1,ghost=0,wait=0,age=9,power=0;}grip[2];struct Ash{double x,y,vx,vy,t;int steel=0;};vector<Ash> ash;mt19937 g{3};ScreenBox key[3]{};struct Pose{double x,y,turn,m,face;};
 ~Panel(){if(face)CFRelease(face);}
 double rnd(double a=0,double b=1){return a+(b-a)*(g()/4294967296.);}
 Tex upload(CGContextRef c){return raise(dev,c);}
 static Tex raise(id<MTLDevice>dev,CGContextRef c){const int w=int(CGBitmapContextGetWidth(c)),h=int(CGBitmapContextGetHeight(c));auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:YES];d.usage=MTLTextureUsageShaderRead;d.storageMode=MTLStorageModeShared;Tex t=[dev newTextureWithDescriptor:d];
  vector<uint8_t> a((uint8_t*)CGBitmapContextGetData(c),(uint8_t*)CGBitmapContextGetData(c)+CGBitmapContextGetBytesPerRow(c)*h);size_t row=CGBitmapContextGetBytesPerRow(c);int W=w,H=h;for(NSUInteger m=0;m<t.mipmapLevelCount;m++){[t replaceRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:m withBytes:a.data() bytesPerRow:row];const int u=max(1,W/2),v=max(1,H/2);vector<uint8_t> b(size_t(u)*v*4);for(int y=0;y<v;y++)for(int x=0;x<u;x++)for(int k=0;k<4;k++){const int x1=min(W-1,2*x+1),y1=min(H-1,2*y+1);b[(size_t(y)*u+x)*4+k]=(a[2*y*row+8*x+k]+a[2*y*row+4*x1+k]+a[y1*row+8*x+k]+a[y1*row+4*x1+k]+2)/4;}a=std::move(b);row=u*4;W=u;H=v;}return t;}
 static CGContextRef sheet(int w,int h){auto s=CGColorSpaceCreateDeviceRGB();auto c=CGBitmapContextCreate(nullptr,w,h,8,0,s,kCGBitmapByteOrder32Little|kCGImageAlphaPremultipliedFirst);CGColorSpaceRelease(s);return c;}
 Tex picture(NSString*p){auto s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:p],nil);if(!s)return nil;auto im=CGImageSourceCreateImageAtIndex(s,0,nil);CFRelease(s);if(!im)return nil;const int w=int(CGImageGetWidth(im)),h=int(CGImageGetHeight(im));auto c=sheet(w,h);CGContextDrawImage(c,CGRectMake(0,0,w,h),im);CGImageRelease(im);Tex t=upload(c);CGContextRelease(c);return t;}
 // 亮相用的两张立绘，melee/tools/board.py 裁好的，后台读；收完就放
 void invite(NSString*root,const int*bust){
  for(int i=0;i<2;i++)if(bust[i]>=0){auto s=stand;auto d=dev;const string p=[root stringByAppendingFormat:@"/melee/board/stand/%03d.pack",bust[i]].fileSystemRepresentation;dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{Tex t=pack_texture(d,p.c_str());lock_guard<mutex> l(s->gate);if(!s->over)s->t[i]=t;});}}
 void farewell(){lock_guard<mutex> l(stand->gate);stand->over=true;stand->t[0]=stand->t[1]=nil;}
 // 一行字，照实际像素画，字号变了才重画。rim：描边多宽；soft：底下垫一层影
 const Text&text(const string&s,double px,Ink ink,double rim=0,Ink edge=DARK,double soft=0){
  const string k=s+"/"+to_string(int(px*4))+to_string(int(ink.r*999))+to_string(int(rim*9))+to_string(int(soft*9));auto&t=words[k];if(t.t)return t;if(words.size()>90){auto keep=k;words.clear();return text(s,px,ink,rim,edge,soft);}
  auto f=CTFontCreateWithFontDescriptor(face,px,nil);const CGFloat C[]={ink.r,ink.g,ink.b,1};auto sp=CGColorSpaceCreateDeviceRGB();auto col=CGColorCreate(sp,C);NSDictionary*a=@{(__bridge id)kCTFontAttributeName:(__bridge id)f,(__bridge id)kCTForegroundColorAttributeName:(__bridge id)col};
  NSString*said=@(s.c_str());const BOOL keys=key_in(said);const CGFloat tall=px*1.35;      // 句子里的键名写在 ⟦ ⟧ 里，见 app/keycap.h
  auto wide=^CGFloat(NSString*q){return max(tall,q.length*px*.62+tall*.5);};
  auto l=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)(keys?key_line(said,a,^CGFloat(NSString*q){return wide(q)+tall*.16;}):[[NSAttributedString alloc]initWithString:said attributes:a]));CGFloat up,down;const double w=CTLineGetTypographicBounds(l,&up,&down,nil);if(keys)up=max(up,px*.34+tall/2),down=max(down,tall/2-px*.34);const double m=ceil(rim+soft*2.5+2);const int W=int(ceil(w+2*m)),H=int(ceil(up+down+2*m));auto c=sheet(W,H);const CGFloat B[]={edge.r,edge.g,edge.b,1},Z[]={0,0,0,.75};
  if(soft){auto q=CGColorCreate(sp,Z);CGContextSetShadowWithColor(c,CGSizeMake(0,-soft*.4),soft*2,q);CGColorRelease(q);}CGContextSetTextPosition(c,m,m+down);if(rim){CGContextSetTextDrawingMode(c,kCGTextStroke);CGContextSetLineWidth(c,rim*2);CGContextSetLineJoin(c,kCGLineJoinRound);auto q=CGColorCreate(sp,B);CGContextSetStrokeColorWithColor(c,q);NSMutableAttributedString*e=[[NSMutableAttributedString alloc]initWithString:@(s.c_str()) attributes:@{(__bridge id)kCTFontAttributeName:(__bridge id)f,(__bridge id)kCTForegroundColorFromContextAttributeName:@YES}];auto o=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)e);CTLineDraw(o,c);CFRelease(o);CGColorRelease(q);CGContextSetTextDrawingMode(c,kCGTextFill);CGContextSetTextPosition(c,m,m+down);CGContextSetShadowWithColor(c,CGSizeZero,0,nil);}
  CTLineDraw(l,c);
  if(keys)key_each(l,^(NSString*q,CGFloat o){              // 铜圈、青绿底，和城里、海上的键帽一个样
   const CGFloat w=wide(q),x=m+o-w/2,y=m+down+px*.34-tall/2,z=px*(q.length>2?.58:q.length>1?.66:.8);
   auto pill=[&](CGFloat in,const CGFloat*v){auto r=CGRectInset(CGRectMake(x,y,w,tall),in,in);auto p=CGPathCreateWithRoundedRect(r,r.size.height/2,r.size.height/2,nil);auto g=CGColorCreate(sp,v);CGContextSetFillColorWithColor(c,g);CGColorRelease(g);CGContextAddPath(c,p);CGContextFillPath(c);CGPathRelease(p);};
   const CGFloat brass[]={.82,.64,.38,1},dark[]={.23,.13,.06,1},teal[]={.12,.36,.35,1};CGContextSaveGState(c);pill(0,brass);CGContextSetShadowWithColor(c,CGSizeZero,0,nil);pill(tall*.09,dark);pill(tall*.12,teal);
   auto small=CTFontCreateWithFontDescriptor(face,z,nil);NSMutableDictionary*b=[a mutableCopy];b[(__bridge id)kCTFontAttributeName]=(__bridge id)small;auto n=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)[[NSAttributedString alloc]initWithString:q attributes:b]);
   CGContextSetTextPosition(c,x+w/2-CTLineGetTypographicBounds(n,nil,nil,nil)/2,y+tall/2-z*.356);CTLineDraw(n,c);CFRelease(n);CFRelease(small);CGContextRestoreGState(c);});
  t={upload(c),double(W),double(H)};CFRelease(l);CFRelease(f);CGColorRelease(col);CGColorSpaceRelease(sp);CGContextRelease(c);return t;}
 // ———— 一笔一笔往上叠 ————
 id<MTLRenderCommandEncoder> e;double k=1,U=1,veil=1,rest=1;               // 画布一个单位几个像素；界面倍数
 void put(Tex t,double x,double y,double w,double h,float4 c={1,1,1,1},int kind=PICTURE,double turn=0,float4 uv={0,0,1,1},double p=0,double q=0,bool light=false){c.w*=veil;Item i{{float(x),float(y),float(w/2),float(h/2)},uv,c,{float(turn),float(kind),float(p),float(q)}};[e setRenderPipelineState:light?add:over];[e setVertexBytes:&i length:sizeof i atIndex:1];[e setFragmentBytes:&i length:sizeof i atIndex:1];[e setFragmentTexture:t?t:white atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
 void word(const Text&t,double x,double y,double ax=.5,double a=1,double s=1){put(t.t,x+(.5-ax)*t.w*s,y,t.w*s,t.h*s,{1,1,1,float(a)});}
 // 一块牌：皮面铜边，枯笔字。i：挑、劈、扫、斩；a 浓淡；z 刚冒出来时大一点；leather 牌面多实
 void token(double x,double y,double r,int i,double a,double z=1,double leather=1,double flare=0,double burning=0){
  r*=z;const double d=r*2.12;put(nil,x,y+r*.10,d*1.35,d*1.35,{0,0,0,float(.5*a*leather)},GLOW);put(disc,x,y,d,d,{1,1,1,float(a*leather)});if(flare>0)put(disc,x,y,d,d,{1,.72,.42,float(a*flare)},PICTURE,0,{0,0,1,1},0,0,true);
  if(burning>0)put(fire,x,y,r*1.66,r*1.66,{1,1,1,float(a*burning)},FURY,0,{0,0,1,1},1.2,fmod(clock,600.));
  if(i<3)put(zone,x,y,r*1.62,r*1.62,{1,1,1,float(a)},PICTURE,0,{i/3.f,0,(i+1)/3.f,1});else put(kill,x,y,r*1.36,r*1.36,{1,1,1,float(a)});}
 // 按哪个键，一直挂在牌的外侧。每一帧现问手上是什么：换了家伙当场跟着换；手指没有键，什么也不画
 void keys(double x,double y,double s,int i,double a){        // i：挑、劈、扫，3 是确定键。(x, y) 是键的正中，s 是画布一格多大
  const int h=hand_now();if(h==HAND_TOUCH||a<.01)return;const double z=max(s,.8*U);if(i==3||h==HAND_KEYS){static const char*const W[]={"↓","↑","←⟧⟦→"};word(text(string("⟦")+(i==3?hand_word(ACT_OK):W[i])+"⟧",round(26*z),CREAM,0,DARK,5*z),x,y,.5,a);return;}
  const double r=25*z,b=r*.56;put(nil,x,y+2*z,r*3,r*3,{0,0,0,float(.55*a)},GLOW);                     // 手柄：十字键，该按的那一臂亮着
  for(int g=0;g<3;g++){const double o=g==0?5*z:g==1?2.5*z:0;const float4 c=tone(g==0?Ink{.82,.64,.38}:g==1?Ink{.23,.13,.06}:Ink{.12,.36,.35},a);put(nil,x,y,r*2+o,b+o,c,PLAIN);put(nil,x,y,b+o,r*2+o,c,PLAIN);}
  auto arm=[&](double u,double v){put(nil,x+u*r*.66,y+v*r*.66,u?r*.62:b*.80,v?r*.62:b*.80,{1,.80,.36,float(a)},PLAIN);};if(i==1)arm(0,-1);else if(i==0)arm(0,1);else arm(-1,0),arm(1,0);}
 // 三块牌摆哪儿：劈在头顶上，扫贴着腰外侧，挑在脚边外侧，不压他的脸和身子
 static spar::Spot seat(const spar::Look&L,int i,spar::Spot q){return i==1?spar::Spot{q.x+6,max(q.y+62,240.)}:i==2?spar::Spot{q.x+92,max(q.y+6,138.)}:spar::Spot{q.x+112,36};}      // 他蹲着的时候也不叠
 static spar::Spot seat(const spar::Look&L,int i){return seat(L,i,L.zone[i]);}
 // 怒气牌，左下角。砍中一下火涨三分之一，满了整块烧着、字变成“斩”；断了火就灭下去。斩杀到手时这块牌飞到两人中间，就是要点的那一块
 float2 hearth(const Screen&S)const{return {float((S.left+(EDGE+84)*S.ui)*k),float((S.h-max(S.bottom,float(EDGE*S.ui))-78*S.ui)*k)};}
 void fury(const spar::Look&L,const Screen&S,double dt,float2 body){
  const float2 c=hearth(S);const double R=66*U,goal=min(3,L.chain)/3.;if(L.chain>rung){flash=0;for(int q=0;q<16;q++){const double t=rnd(.32,.55);ash.push_back({body.x+rnd(-26,26)*U,body.y+rnd(-40,40)*U,(c.x-body.x)/t+rnd(-50,50)*U,(c.y-body.y)/t-60*U*t+rnd(-40,40)*U,t,q%3?0:2});}}rung=L.chain;flash+=dt;
  rage+=(goal-rage)*(1-pow(goal>rage?.0004:.006,dt));if(rage<.004&&goal<=0)rage=0;
  const bool full=L.chain>=3;const double pop=exp(-flash*7),beat=full?.5+.5*sin(clock*5.5):0,r=R*(1+.16*pop+(full?.025*beat:0)),d=r*2.12;
  put(nil,c.x,c.y+r*.10,d*1.35,d*1.35,{0,0,0,.50},GLOW);if(rage>0)put(nil,c.x,c.y,d*(1.7+.5*beat),d*(1.7+.5*beat),{1,.32,.08,float(.20*rage+(full?.28+.22*beat:0)+.5*pop)},GLOW,0,{0,0,1,1},0,0,true);
  put(disc,c.x,c.y,d,d,{1,1,1,.94});if(rage>0)put(fire,c.x,c.y,r*1.66,r*1.66,{1,1,1,float(full?1:.94)},FURY,0,{0,0,1,1},full?1.2:rage,fmod(clock,600.));
  const double on=full?clamp(flash/.18,0.,1.):0,lit=.42+.58*min(1.,rage*1.5);if(on<1)put(wrath,c.x,c.y,r*1.36,r*1.36,{float(lit),float(lit),float(lit),float(1-on)});if(on>0)put(kill,c.x,c.y,r*1.36*(1.5-.5*on),r*1.36*(1.5-.5*on),{1,1,1,float(on)});
  for(int q=1;q<3;q++)for(int g:{-1,1}){const double h=1-2*q/3.,x=c.x+g*sqrt(1-h*h)*r*.93,y=c.y+h*r*.93;put(nil,x,y,r*.13,r*.13,{.16,.09,.05,.95},PLAIN,M_PI/4);put(nil,x,y,r*.082,r*.082,rage>=q/3.-.02?float4{1,.62,.24,1}:tone(BRASS),PLAIN,M_PI/4);}      // 牌边两对钉：三分之一、三分之二
  if(full&&rnd()<dt*26)ash.push_back({c.x+rnd(-.6,.6)*r,c.y-rnd(0,.5)*r,rnd(-26,26)*U,rnd(-150,-70)*U,rnd(.35,.8)});}
 // 黄铜刻度环：外圈带着刻度慢慢转着合拢，碰到里圈就到时候了，快合上时烧红
 void halo(double x,double y,double r,double R,double u,double s,double a){
  const double hot=u<.35?1-u/.35:0,f=min(1.,a*1.6);
  const double g=r*2.7;put(aim,x,y,g,g,{1,float(1-.35*hot),float(1-.6*hot),float(.95*f)},PICTURE,-(1-u)*.6);
  if(hot)put(nil,x,y,R*2.9,R*2.9,{1,.35,.12,float(hot*.5*f)},GLOW,0,{0,0,1,1},R/(R*1.45),0,true);
  put(ring,x,y,R*2.18,R*2.18,{1,float(1-.25*hot),float(1-.45*hot),float(f)},PICTURE,(1-u)*.9);}
 // 人物说的话：一张纸条贴着他背后，和头脸一样高，尖角朝着他；跟着镜头走，不跟着身子晃。人和刀都在画面中间，挡不着；操作提示在左上角，两样分开
 struct Slip{unsigned turn=0;vector<string> rows;double w=0;}slip[2];
 static vector<string> wrap(const string&s,int cols){       // 按字折行：标点不打头，能在标点后面断就在那儿断，各行长短差不多
  vector<string> c;for(size_t i=0;i<s.size();){const unsigned char a=s[i];const int n=a<128?1:a<224?2:a<240?3:4;c.push_back(s.substr(i,n));i+=n;}
  static const string STOP="，。！？、；：…—）”";auto stop=[&](const string&q){return q.size()>1&&STOP.find(q)!=string::npos;};
  const int all=int(c.size()),n=(all+cols-1)/cols,per=min(cols,(all+n-1)/n+1);vector<string> o;for(int i=0;i<all;){
   int j=min(all,i+per);while(j<all&&stop(c[j]))j++;if(j<all)for(int k=j;k>i+per/2;k--)if(stop(c[k-1])&&!stop(c[k])){j=k;break;}
   if(all-j<=2&&all-j>0)j=all-i<=cols+2?all:j-2;string t;for(;i<j;i++)t+=c[i];o.push_back(t);}
  return o;}
 void slips(spar::Duel&d,const spar::Look&L,const Screen&S,double W,double H,double top){
  const double u=U,px=34*u,line=45*u;
  for(int s=0;s<2;s++){auto&t=L.talk[s];const double a=t.turn?min({1.,t.age/.12,(t.stay-t.age)/.25})*(s&&L.mode==spar::TELL&&L.blade.x>t.x-60?1-min(1.,L.burn*1.4):1):0;if(a<=0)continue;      // 他的刀举到身后去了，要点的环在那儿，纸条先收起来
  auto&q=slip[s];const double edge=(s?W-(S.right+EDGE*S.ui)*k:(S.left+EDGE*S.ui)*k);const auto v=d.place({t.x,285});const double back=v.x*W;
   if(q.turn!=t.turn){q.turn=t.turn;const double room=(s?edge-back:back-edge)-54*u;q.rows=wrap(t.what,int(clamp(room/px,7.,15.)));q.w=0;for(auto&z:q.rows)q.w=max(q.w,text(z,px,DARK).w);}
   const double w=q.w+36*u,h=line*q.rows.size()+22*u,in=1-min(1.,t.age/.16),X=(s?min(edge-w/2,back+w/2+12*u):max(edge+w/2,back-w/2-12*u))+(s?1:-1)*in*in*26*u,Y=max(top+h/2,t.low?max(double(v.y*H),H*(s?.575:.5)+h/2+8*u):v.y*H),side=s?-1:1;
   put(nil,X,Y+3*u,w+18*u,h+18*u,{0,0,0,float(.42*a)},PLATE,0,{0,0,1,1},1,8*u);put(nil,X+side*w/2,Y,17*u,17*u,tone(PAPER,a),PLAIN,M_PI/4);put(nil,X,Y,w,h,tone(PAPER,a),PLAIN);
   for(size_t i=0;i<q.rows.size();i++)word(text(q.rows[i],px,DARK),X-w/2+18*u,Y-h/2+11*u+line*(i+.5),0,a);}}
 void start(id<MTLRenderCommandEncoder>on,Tex to,const Screen&S,double dt){
  clock+=dt;k=to.width/double(S.w);U=S.ui*k;e=on;float2 size={float(to.width),float(to.height)};[e setVertexBytes:&size length:8 atIndex:0];[e setFragmentBytes:&size length:8 atIndex:0];}
 // 全员一对一：两边名下各记几面盾，分出胜负就从两人中间飞过去；谁喊了话，话在他头上；全判完报几胜几败
 void draw(id<MTLRenderCommandEncoder>on,Tex to,brawl::Brawl&d,const Screen&S,bool fast,double dt,float light)override{
  start(on,to,S,dt);auto&L=d.look();const double W=to.width,H=to.height,u=U,room=(S.w-S.left-S.right)/S.ui-2*EDGE-2*TOOL-GAP-24,wide=min(1240.,room);const auto b=screen_pin(&S,EDGE_LEFT|EDGE_TOP,EDGE,EDGE,wide,BAR_H);const double x=b.x*k,y=b.y*k,w=b.w*k,h=b.h*k,mid=x+w/2;
  put(nil,mid,y+h/2+4*u,w+18*u,h+18*u,{0,0,0,.45},PLATE,0,{0,0,1,1},1,9*u);put(nil,mid,y+h/2,w,h,tone(PAPER),PLAIN);word(text("全员对决",34*u,WINE),mid,y+34*u);word(text(to_string(L.of)+" 对",21*u,UMBER),mid,y+69*u);
  const double step=min(46.,(wide/2-120)/max(7,(L.of+1)/2)),big=step*.9;auto seat=[&](int side,int n){const int per=max(7,(L.of+1)/2),row=n/per;return float2{float(side?x+w-(30+big/2+step*(n%per))*u:x+(30+big/2+step*(n%per))*u),float(y+(62+row*22)*u)};};
  for(int i=0;i<2;i++)word(text(name[i].UTF8String,28*u,DARK),i?x+w-26*u:x+26*u,y+22*u,i?1:0);
  for(auto&q:L.fly){const double t=min(1.,q.age/.55),z=t*t*(3-2*t);auto a=d.head(q.pair,q.side);auto g=seat(q.side,q.slot);const float2 from={float(a.x*W),float(a.y*H)};const double r=(big*(1-z)*1.9+big*z)*u;const float2 at=from+(g-from)*float(z);const Ink c=q.side?Ink{1,.62,.55}:Ink{.62,.92,.88};
   put(nil,at.x,at.y+2*u,r*1.12,r*1.12,{0,0,0,.35},GLOW);put(shield,at.x,at.y-float(sin(z*M_PI)*60*u),r,r,tone(c,min(1.,t*5)),PICTURE,(1-z)*4*(q.side?1:-1));}
  if(L.say[0]){const double a=min({1.,L.said/.12,(1.7-L.said)/.25});if(a>0){auto q=d.head(L.pair,L.side);auto&t=text(L.say,30*u,DARK);const double X=max(t.w/2+30*u,min(W-t.w/2-30*u,double(q.x*W))),Y=max(y+h+50*u,q.y*H-34*u);put(nil,X,Y+3*u,t.w+34*u,58*u,{0,0,0,float(.4*a)},PLATE,0,{0,0,1,1},1,8*u);put(nil,X,Y,t.w+22*u,46*u,tone(PAPER,a),PLAIN);put(nil,X,Y+25*u,14*u,14*u,tone(PAPER,a),PLAIN,M_PI/4);word(t,X,Y,.5,a);}}
  if(L.mode>=brawl::TALLY){                                 // 横着滑进来、停住、滑出去
   const double in=min(1.,L.told/.32),out=max(0.,(L.told-2.25)/.35),slide=(1-in)*(1-in)*-W*.5+out*out*W*.6,a=min(in,1-out);put(nil,W/2,H*.46,W,210*u,{.05,.03,.02,float(.62*a)},PLAIN);
   const int draws=max(0,L.of-L.wins[0]-L.wins[1]);const bool all=L.wins[0]==L.of;auto&t=text(to_string(L.wins[0])+" 胜 "+to_string(L.wins[1])+" 败"+(draws?" "+to_string(draws)+" 平":""),112*u,L.wins[0]>=L.wins[1]?Ink{1,.90,.62}:Ink{.80,.80,.78},5*u,DARK,10*u);word(t,W/2+slide,H*.46-(all?26*u:0),.5,a);if(all)word(text("全胜",52*u,{1,.62,.42},3*u,DARK,6*u),W/2-slide,H*.46+66*u,.5,a);}
  switches(S,-1,fast);if(light<1)put(nil,W/2,H/2,W,H,{0,0,0,1-light},PLAIN);[e endEncoding];e=nil;}
 void draw(id<MTLRenderCommandEncoder>on,Tex to,spar::Duel&d,const Screen&S,bool automatic,bool fast,double dt,float light)override{
  if(!stand->over)farewell();start(on,to,S,dt);auto&L=d.look();const double H=to.height,W=to.width;
  if(L.burn>.01)put(nil,W/2,H/2,W,H,{.043,.024,.016,float(.72*L.burn)},VIGNETTE);
  auto at=[&](spar::Spot q,double&s){auto v=d.place(q);s=v.z*H;return float2{float(v.x*W),float(v.y*H)};};double s;
  if(L.mode==spar::SHAM){auto q=at(L.blade,s);const double r=52*s*(1+.06*sin(clock*13));put(nil,q.x,q.y,r*3,r*3,{0,0,0,.35},GLOW);put(ring,q.x,q.y,r*2.18,r*2.18,{.86,.93,1,.95},PICTURE,clock*1.7,{0,0,1,1},0,0,true);}      // 假动作：一只发白的空环晃着，不套实，天不暗、火绳不烧
  if(L.mode==spar::TELL){auto q=at(L.blade,s);halo(q.x,q.y,46*s,(46+96*L.left)*s,L.left,s,L.burn);keys(q.x,q.y+84*s,s,3,min(1.,L.burn*1.25));}
  if(L.mode==spar::ASK)for(int i:{1,2,0}){auto q=at(seat(L,i),s);token(q.x,q.y,46*s,i,min(1.,L.burn*1.25),1.35-.35*min(1.,L.burn*1.25),.60);keys(q.x+88*s,q.y,s,i,min(1.,L.burn*1.25));}
  called=L.mode==spar::CALL?called+dt:0;
  if(L.mode==spar::CALL){auto q=at(L.call,s);const double fly=min(1.,called/.34),go=fly*fly*(3-2*fly);q=hearth(S)+(q-hearth(S))*float(go);const double u=L.left,R=(66*U)*(1-go)+86*s*go,hot=max(0.,1-u/.4),beat=1+.035*sin(clock*9);      // 斩的牌：暗下来，牌立起来，外圈铜环往里合，合上就放
   put(nil,q.x,q.y,R*7,R*7,{1,.44,.14,float((.28+.25*hot)*L.burn)},GLOW,0,{0,0,1,1},0,0,true);const double O=R*(1.16+.95*u);put(ring,q.x,q.y,O*2.18,O*2.18,{1,float(1-.25*hot),float(1-.45*hot),float(.95*L.burn)},PICTURE,(1-u)*.9);
   token(q.x,q.y,R*beat,3,1,1,.95,.35*(1-go),1);keys(q.x+R*1.75,q.y,s,3,go);}
  for(auto&r:L.rings)if(r.what){                             // 点着的那块牌：猛一亮，字迸开，顺着出刀的方向划一道
   const double t=r.age/.42,o=1-t;const int i=r.what=='S'?3:r.what-'A';auto q=at(r.what=='S'?r.at:seat(L,i,r.at),s);const double R=r.r*s*(1+(r.what=='S'?r.ok?1.1:.35:.35)*(1-o*o*o)),T[]={-1.05,1.35,0,-.35};
   put(nil,q.x,q.y,R*4,R*4,{1,.62,.28,float(.8*o*o)},GLOW,0,{0,0,1,1},0,0,true);token(q.x,q.y,R,i,o*o,1,1,.6*o,i==3);const double L_=R*(3+3*min(1.,t*4));if(r.ok)put(slash,q.x,q.y,L_,L_*.34,{1,.90,.72,float(o*o)},PICTURE,T[i]);}
  else{const double t=r.age/.42;auto q=at(r.at,s);const double R=r.r*(r.ok?1+t*1.5:1-t*.35)*s;put(ring,q.x,q.y,R*2,R*2,r.ok?float4{1,1,1,float(1-t)}:float4{.55,.45,.42,float(1-t)});if(r.ok)put(aim,q.x,q.y,R*2.6,R*2.6,{1,.94,.80,float(1-t)},PICTURE,t*.5);}
  for(auto&l:L.losses){double z;const float2 body=at({l.at.x,l.at.y-55},z);wound(l,body,at({l.at.x+(l.side?-1:1)*(l.held?165.:58.),l.at.y+100},s),s,H);}
  if(L.hp[0]>0&&L.hp[1]>0){veil=rest;float2 body=hearth(S);if(!L.losses.empty()){double z;body=at({L.losses.back().at.x,L.losses.back().at.y-55},z);}if(L.mode!=spar::CALL&&L.mode!=spar::ART&&!L.spent)fury(L,S,dt,body);veil=1;}
  bars(S,L,automatic,fast,dt);slips(d,L,S,W,H,(S.top+(EDGE+BAR_H+200)*S.ui)*k);if(L.dark>0)put(nil,W/2,H/2,W,H,{.07,.047,.03,float(min(1.,L.dark))},PLAIN);if(light<1)put(nil,W/2,H/2,W,H,{0,0,0,1-light},PLAIN);[e endEncoding];e=nil;}
 // 右上角的开关。群战没有手动，只有后两个
 void switches(const Screen&S,int automatic,bool fast){
  const double u=U;const char*say[]={automatic>0?"自动":"手动","2 倍速","跳过"};key[0]={};for(int i=automatic<0;i<3;i++){auto&q=key[i]=screen_pin(&S,EDGE_RIGHT|EDGE_TOP,EDGE+(2-i)*(TOOL+GAP),EDGE,TOOL,BAR_H);const double X=(q.x+q.w/2)*k,Y=(q.y+q.h/2)*k;const bool on=i==0?automatic>0:i==1&&fast;put(nil,X,Y+3*u,q.w*k+14*u,q.h*k+14*u,{0,0,0,.4},PLATE,0,{0,0,1,1},1,7*u);put(nil,X,Y,q.w*k,q.h*k,tone(on?Ink{.847,.722,.471}:PAPER),PLAIN);
   put(nil,X,Y,q.w*k-10*u,q.h*k-10*u,tone(on?WINE:Ink{.70,.60,.40},.9),DASH,0,{0,0,1,1},-1,1.8*u);Tex t=icon[i?i==1?2:3:automatic>0?1:0];const double z=min(68*u/t.width,46*u/t.height);put(t,X,Y-13*u,t.width*z,t.height*z);word(text(say[i],20*u,on?WINE:DARK),X,Y+28*u);
   const char*on_=hand_word(ACT_AUTO+i);if(*on_)word(text(on_,20*u,CREAM,0,DARK,5*u),X,q.y*k+(q.h+16)*k);}}      // 哪个键，写在牌子底下
 // 一边的剑：血就是剑身。剩多少，从护手起亮到哪儿；挨一刀，剑尖那头崩下来，断口先烧白、再红、慢慢暗成锈铁；整把剑跟着一震
 void sword(const spar::Look&L,int i,double mid,double top,double m,double dt,const Pose*from=nullptr,double z=1){      // from、z：亮相时剑从哪儿来，收上去几成
  constexpr double K=.463,BX=309*K,BL=905*K;auto&g=grip[i];const double full=max(1,L.top[i]),dir=i?-1:1;double now=clamp(L.hp[i]/full,0.,1.);if(rest<.6&&g.hp>=0)now=g.hp;      // 奥义时让开了，掉的血等剑回来再崩

  if(g.hp<0)g.hp=g.ghost=now;if(now<g.hp-1e-6){g.power=min(1.,.35+(g.hp-now)*2.6);g.age=0;g.wait=.34;const double cx=mid-dir*(610-BX-BL*now)*m,cy=top+72*m;
   for(int q=0;q<int(10+26*g.power);q++){const double a=rnd(-.95,.95),v=rnd(120,520)*m*(.6+g.power);ash.push_back({cx+rnd(-6,6)*m,cy+rnd(-10,10)*m,dir*fabs(cos(a))*v,sin(a)*v-60*m,rnd(.22,.62),q%4?1:2});}}
  g.hp=now;g.age+=dt;if((g.wait-=dt)<0)g.ghost+=(g.hp-g.ghost)*(1-pow(.004,dt));g.ghost=max(g.ghost,g.hp);
  const double s=exp(-g.age*8.5)*g.power;double turn=dir*s*sin(g.age*46)*.052,px=mid-dir*(610-167*K)*m-dir*s*13*m*cos(g.age*31),py=top+77*m+s*7*m*sin(g.age*52),face=1;if(from){turn=from->turn*(1-z);px=from->x+(px-from->x)*z;py=from->y+(py-from->y)*z;m=from->m+(m-from->m)*z;face=from->face+(1-from->face)*z;}const double c=cos(turn),n=sin(turn);      // 绕着护手震
  auto lay=[&](Tex t,double x0,double y0,double w,double h,float4 tint,double a,double b,bool light=false){      // x0、y0、w、h：底座图里的位置；a、b：只画图的这一截
   const double X=dir*(x0+w/2-167)*K*m,Y=(y0+h/2-164)*K*m;put(t,px+X*c-Y*n,py+X*n+Y*c,w*K*m,h*K*m,tint,a>0||b<1?BROKEN:PICTURE,turn,i?float4{1,0,0,1}:float4{0,0,1,1},b>=1?2:b,a<=0?-1:a,light);};
  put(nil,px+dir*150*m,py+6*m,560*m,150*m,{0,0,0,float(.36*(from?z*z:1))},PLATE,0,{0,0,1,1},1,26*m);
  const double T=74,Y0=156-T/2,low=now<LINE?.5+.5*sin(clock*6.5):0;
  lay(worn,309,Y0,905,T,float4{1,1,1,1},0,1);if(now>0)lay(blade,309,Y0,905,T,float4{1,1,1,1},0,now);
  if(g.ghost>now+.002){const double hot=clamp(1-g.age/.12,0.,1.),red=clamp(1-(g.age-.1)/.8,.0,1.);lay(blade,309,Y0,905,T,float4{float(.70+.30*hot),float(.15+.85*hot),float(.10+.9*hot),float(max(hot,.40+.5*red))},now,g.ghost);if(hot>0)lay(blade,309,Y0,905,T,float4{1,.92,.75,float(hot)},now,g.ghost,true);}
  if(low>0)lay(blade,309,Y0,905,T,float4{.62,.06,.03,float(.42*low)},0,now,true);
  if(now>0&&now<.999){const double X=dir*(309+905*now-167)*K*m,Y=-8*K*m,heat=max(.32,exp(-g.age*2.2));put(nil,px+X*c-Y*n,py+X*n+Y*c,58*m*(1+heat),46*m*(1+heat),{1,float(.30+.4*heat),.10,float(.85*heat)},GLOW,0,{0,0,1,1},0,0,true);}      // 断口
  if(!from){const double X=dir*(309+905*LINE-167)*K*m,ripe=i&&L.chain>=3?.55+.45*sin(clock*7):0;for(int q:{-1,1}){const double Y=-8*K*m+q*(T/2+7)*K*m,x=px+X*c-Y*n,y=py+X*n+Y*c;put(nil,x,y,13*m,13*m,{.16,.09,.05,.9},PLAIN,M_PI/4+turn);put(nil,x,y,8.5*m,8.5*m,ripe?float4{1,float(.42+.3*ripe),.16,1}:now<LINE?float4{.86,.20,.10,1}:tone(BRASS),PLAIN,M_PI/4+turn);if(ripe)put(nil,x,y,46*m,46*m,{1,.36,.10,float(.7*ripe)},GLOW,0,{0,0,1,1},0,0,true);}}      // 四成那儿上下两颗钉：血退过这条线，就挨得上斩杀
  lay(hilt,0,0,1015,329,float4{1,1,1,1},0,1);if(head[i]){const double q=1-clamp(g.age/.5,0.,1.)*1;put(head[i],px,py,226*K*m,226*K*m,{1,float(1-.48*q*g.power),float(1-.54*q*g.power),float(face)},PICTURE,turn*.6);if(now<=0)put(nil,px,py,226*K*m,226*K*m,{0,0,0,.5},GLOW);}
  const double wide=272*m;auto line=[&](const string&s,double z,Ink ink,double down){const double M=from?from->m:m;auto&t=text(s,z*M,ink);const double k=min(1.,wide/(t.w*m/M))*m/M,w=t.w*k,X=dir*104*m+dir*w/2,Y=down*m;put(t.t,px+X*c-Y*n,py+X*n+Y*c,w,t.h*k,{1,1,1,1},PICTURE,turn);};      // 字跟着剑一起斜；收的时候只缩放，不逐格重画
  line(name[i].UTF8String,24,DARK,36);line("生命 "+to_string(L.hp[i])+"　剑术 "+to_string(L.sword[i]),18.5,now<LINE?WINE:Ink{.33,.22,.13},57.5);}
 // 顶条摆哪儿：正中、上沿、一个单位多大
 struct Rail{double mid,top,m;};
 Rail rail(const Screen&S){                                  // 两把剑居中对峙，剑尖冲着正中的章；开关在右上角，两边各让出那么宽。屏幕窄就整组缩，缩到七成四还放不下就靠左，占满开关左边那一截
  const double tools=3*TOOL+2*GAP+EDGE+14,half=(S.w-S.left-S.right)/S.ui/2,c=(half-tools)/614,z=c<.74?clamp((2*half-tools-EDGE)/1228,.5,.74):min(c,1.),m=U*z;return {c<.74?(S.left+EDGE*S.ui)*k+610*m:(S.left+S.w-S.right)/2*k,S.top*k+7*U,m};}
 void crest(const spar::Look&L,double mid,double top,double m){put(nil,mid,top+82*m,150*m,150*m,{0,0,0,.42},GLOW);put(badge,mid,top+70*m,132*m,132.*m*badge.height/badge.width);word(text("单挑",19*m,BRASS),mid,top+57*m);if(L.round>0)word(text("第"+to_string(L.round)+"招",25*m,CREAM),mid,top+82*m);}
 // 开场亮相。甲板压暗，两人立绘左右逼近；两把剑从两边刺进来，在当中相撞，迸火，盖上“单挑”；收的时候剑飞上去，就是血条
 void meet(id<MTLRenderCommandEncoder>on,Tex to,spar::Duel&d,const Screen&S,bool automatic,bool fast,double t,double dt,float light)override{
  start(on,to,S,dt);auto&L=d.look();const double W=to.width,H=to.height;auto ease=[](double x){x=clamp(x,0.,1.);return x*x*(3-2*x);};auto rush=[](double x){x=clamp(x,0.,1.);return 1-pow(1-x,3);};
  const double z=ease((t-PART)/(MEET-PART)),stay=1-z,hit=t-CROSS,jolt=hit>0?exp(-hit*9):0,jx=jolt*.012*W*sin(hit*71),jy=jolt*.012*H*cos(hit*63);
  put(nil,W/2,H/2,W,H,{.045,.030,.022,float(.80*stay)},PLAIN);put(nil,W/2,H*.45,W*1.1,W*1.1,{.62,.34,.13,float(.32*stay)},GLOW);
  {Tex p[2];{lock_guard<mutex> l(stand->gate);p[0]=stand->t[0];p[1]=stand->t[1];}const double q=min(.56*H,.30*W)/640,w=2160*q,h=1440*q,out=ease((t-PART)/.42),gap=min(.285*W,.62*H);      // 脸一样大、一样高
   for(int i:{1,0})if(p[i]){const double dir=i?-1:1,in=rush(t/.5),x=W/2-dir*(gap+(1-in)*.42*W+out*.5*W-.018*W*min(1.,t/PART))+jx,y=.385*H+(1440/2-610)*q+jy;put(p[i],x,y,w,h,{1,1,1,float(min(in*1.6,1.)*(1-out))});}}
  put(nil,W/2,H*.74,W,H*.52,{.035,.022,.016,float(.93*stay)},DUSK);
  const auto r=rail(S);const double M=.00135*W,A=.13,cx=W/2+jx,cy=.655*H+jy;      // 护手留在画外，只露剑身和名牌
  
  for(int i:{1,0}){const double dir=i?-1:1,in=rush((t-.30)/(CROSS-.30)),D=(405+(1-in)*420)*M;const Pose p={cx-dir*cos(A)*D,cy+sin(A)*D,-dir*A,M,0};sword(L,i,r.mid,r.top,r.m,dt,&p,z);}
  if(hit>=0&&hit-dt<0)for(int q=0;q<70;q++){const double a=rnd(0,2*M_PI),v=rnd(.10,.75)*H;ash.push_back({cx+rnd(-8,8)*U,cy+rnd(-8,8)*U,cos(a)*v*1.5,sin(a)*v-.12*H,rnd(.25,.8),1});}
  if(hit>=0){const double f=exp(-hit*7);put(nil,cx,cy,H*1.5*(.5+.5*f),H*1.5*(.5+.5*f),{1,.80,.50,float(.85*f)},GLOW,0,{0,0,1,1},0,0,true);put(nil,cx,cy,H*.16,H*.16,{1,.55,.22,float((.35*exp(-hit*1.4)+.6*f)*stay)},GLOW,0,{0,0,1,1},0,0,true);
   const double s=hit<.10?2.1-1.16*(hit/.10):hit<.19?.94+.06*(hit-.10)/.09:1,a=min(1.,hit/.06)*(1-ease((t-PART)/.30)),h=min(.33*H,.30*W*title.height/title.width)*s,w=h*title.width/title.height,ty=.345*H+jy;put(nil,W/2,ty,w*1.5,w*1.5,{.03,.015,.01,float(.66*a)},GLOW);put(title,W/2+jx,ty,w,h,{1,1,1,float(a)});}
  sparks(dt);if(z>.55){veil=(z-.55)/.45;crest(L,r.mid,r.top,r.m);switches(S,automatic,fast);veil=1;}
  if(light<1)put(nil,W/2,H/2,W,H,{0,0,0,1-light},PLAIN);[e endEncoding];e=nil;}
 void sparks(double dt){const double u=U;for(auto&q:ash){q.t-=dt;q.x+=q.vx*dt;q.y+=q.vy*dt;q.vy+=120*u*dt;if(q.t>0)put(nil,q.x,q.y,2.6*u,2.6*u,q.steel==2?tone({.42,.02,.03},min(1.,q.t*4)):q.t>.3?float4{1,.91,.63,1}:float4{1,.54,.24,1},PLAIN);}ash.erase(remove_if(ash.begin(),ash.end(),[](auto&q){return q.t<=0;}),ash.end());}
 // 掉的血：刀口在身上一闪就过，数字砸在他头顶外侧，不盖脸，顿一下，再往下坠着散掉。招越重，字越大越斜
 // held：挡住了还震掉的，小一号、颜色浅，没有刀光
 void wound(const spar::Loss&l,float2 body,float2 at,double s,double H){
  static const double W[]={128,58,133,99,153,115,124,138,117,112};const double t=l.age,big=(l.held?.84:l.kind==3?1.55:l.kind==1?1.36:l.kind==2?1.28:1)*(.86+min(.34,l.hurt/90.)),h=max(58*s,.078*H)*big,dir=l.side?-1:1,lean=dir*-.10-(l.kind?dir*.05:0);
  const double lift=l.kind==3?1.5:2.0,hit=t<.07?lift-(lift-.88)*(t/.07):t<.15?.88+.12*(t-.07)/.08:1,out=clamp((t-.72)/.45,0.,1.),a=1-out*out,shake=exp(-t*15)*9*s*big,x=at.x+shake*sin(t*95),y=at.y+out*out*46*s+shake*cos(t*83);
  const double cut=min(1.,t/.055),fade=clamp(1-(t-.09)/.26,0.,1.);if(fade>0&&!l.held){const double L=250*s*sqrt(big)*(.25+.75*cut),B=body.x,D=body.y,V=L*.40;put(slash,B,D,L,V,{.72,.62,.60,float(.86*fade)},PICTURE,dir*.12,dir>0?float4{0,0,1,1}:float4{1,0,0,1});if(t<.09)put(slash,B,D,L*1.05,V*1.1,{1,.75,.6,float(1-t/.09)},PICTURE,dir*.12,dir>0?float4{0,0,1,1}:float4{1,0,0,1},0,0,true);}
  if(l.kill){const double z=h*1.55*hit;put(nil,x,y,z*2.1,z*2.1,{.05,.02,.01,float(.42*a)},GLOW);put(kill,x,y,z,z,{1,1,1,float(a)},PICTURE,lean*.6);return;}      // 斩杀不报数，盖一个“斩”
  const string n=to_string(l.hurt);const double k=h*hit/236,gap=-12*k;double all=gap*(n.size()-1);for(char c:n)all+=W[c-'0']*k;double q=-all/2;
  put(nil,x,y+h*.06,all*1.9,h*1.75,{.05,.02,.01,float(.30*a)},GLOW);      // 底下一团淡影，托住字，不描边不立体
  for(size_t i=0;i<n.size();i++){const int d=n[i]-'0';const double w=W[d]*k,cx=q+w/2;q+=w+gap;put(digits,x+cx*cos(lean),y+cx*sin(lean)+(i%2?-5:4)*k,200*k,250*k,l.held?float4{.92,.80,.62,float(a)}:float4{1,1,1,float(a)},PICTURE,lean,{d/10.f,0,(d+1)/10.f,1});}
  if(l.held)word(text("力气不敌",30*U,CREAM,0,DARK,7*U),x,y+h*.62+16*U,.5,a);}      // 一格 200×250，字居中
 void bars(const Screen&S,const spar::Look&L,bool automatic,bool fast,double dt){
  const auto r=rail(S);const double u=U,m=r.m,mid=r.mid,top=r.top,w=1010*m,x=mid-w/2,y=top,h=158*m;
  rest+=((L.mode==spar::ART?0:1)-rest)*(1-pow(.002,dt));veil=rest;      // 放奥义时让开，招名才露得全
  for(int i=0;i<2;i++)sword(L,i,mid,top,m,dt);
  crest(L,mid,top,m);
  veil=1;switches(S,automatic,fast);
  if(L.burn>.02){                                            // 火绳：从右往左烧，烧过的剩一线灰
   const double Y=y+h+14*u,T=20*u,X=x+w*L.left,a=L.burn;put(nil,(X+x+w)/2,Y,max(1.,x+w-X),2.2*u,tone({.81,.77,.70},.42*a),DASH,0,{0,0,1,1},7*u);const double n=rope.width*T/rope.height;put(nil,(x+X)/2,Y+3*u,X-x+8*u,T+10*u,{0,0,0,float(.4*a)},PLATE,0,{0,0,1,1},1,5*u);for(double q=x;q<X;q+=n){const double z=min(n,X-q);put(rope,q+z/2,Y,z,T,{1,1,1,float(a)},FUSE,0,{0,0,float(z/n),1},(X-q)/z,30*u/z);}
   if(L.left>0){for(int i=0;i<2;i++)ash.push_back({X,Y,rnd(20,110)*u,rnd(-.75,.25)*90*u,rnd(.25,.6)});const double z=(1+.16*sin(clock*27))*42*u;put(nil,X,Y,z*2.6,z*2.6,{1,.42,.12,float(.85*a)},GLOW,0,{0,0,1,1},0,0,true);put(nil,X,Y,z*.9,z*.9,{1,.95,.72,float(a)},GLOW,0,{0,0,1,1},0,0,true);}}
  sparks(dt);
  const bool stay=L.mode==spar::ASK||L.mode==spar::TELL;const double a=stay||L.mode==spar::LAST?1:max(0.,min(1.,(.75-L.said)/.2));if(L.say[0]&&a>0){const double Y=y+h+70*u,x=(S.left+EDGE*S.ui)*k;word(text(L.say,56*u,CREAM,0,DARK,8*u),x,Y,0,a);if(L.hint[0])word(text(L.hint,26*u,CREAM,0,DARK,6*u),x,Y+48*u,0,a);      // 靠左，不压我方的脸
   }}
 Key touch(const Screen&S,float x,float y)override{for(int i=0;i<3;i++){auto&q=key[i];if(q.w<=0)continue;const float m=max(0.f,(S.tap-q.w)/2)+4;if(x>=q.x-m&&x<=q.x+q.w+m&&y>=q.y-m&&y<=q.y+q.h+m)return Key(i+1);}return NONE;}
};
}
unique_ptr<Board> open(id<MTLDevice>dev,NSString*root,NSString*me,NSString*foe,int bustMe,int bustFoe,string*why){
 auto fail=[&](const char*s){if(why)*why=s;return unique_ptr<Board>();};auto p=make_unique<Panel>();p->dev=dev;p->name[0]=me;p->name[1]=foe;NSError*e=nil;auto lib=[dev newLibraryWithURL:[NSURL fileURLWithPath:[root stringByAppendingPathComponent:@"bin/melee.metallib"]] error:&e];if(!lib)return fail("读不到着色器");
 for(int i=0;i<2;i++){auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@"itemV"];d.fragmentFunction=[lib newFunctionWithName:@"itemF"];auto c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatBGRA8Unorm;c.blendingEnabled=YES;c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=i?MTLBlendFactorOne:MTLBlendFactorOneMinusSourceAlpha;(i?p->add:p->over)=[dev newRenderPipelineStateWithDescriptor:d error:&e];}
 NSArray*a=(__bridge_transfer NSArray*)CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)[NSURL fileURLWithPath:[root stringByAppendingPathComponent:@"towns/navigation/fonts/LXGWWenKaiScreen.ttf"]]);if(!a.count)return fail("没有字体：霞鹜文楷");p->face=(CTFontDescriptorRef)CFRetain((__bridge CFTypeRef)a[0]);
 auto pic=[&](NSString*n){return p->picture([root stringByAppendingFormat:@"/melee/board/%@.png",n]);};p->ring=pic(@"ring");p->rope=pic(@"rope");p->shield=pic(@"shield");for(auto&[t,n]:{pair{&p->hilt,@"hilt"},{&p->blade,@"blade"},{&p->worn,@"worn"},{&p->digits,@"digits"},{&p->slash,@"cut"},{&p->badge,@"badge"},{&p->title,@"title"},{&p->zone,@"zone"},{&p->disc,@"disc"},{&p->aim,@"aim"},{&p->kill,@"kill"},{&p->wrath,@"wrath"},{&p->fire,@"fire"}})if(!(*t=pack_layers(dev,[root stringByAppendingFormat:@"/melee/board/%@.pack",n].fileSystemRepresentation)))return fail("单挑界面缺图");
 const int bust[]={bustMe,bustFoe};for(int s=0;s<2;s++)if(bust[s]>=0)p->head[s]=pack_layers(dev,[root stringByAppendingFormat:@"/melee/board/face/%03d.pack",bust[s]].fileSystemRepresentation);      // 护手里嵌的脸，melee/tools/board.py 裁好的
 p->invite(root,bust);
 int i=0;for(NSString*n in @[@"hand",@"clock",@"ship",@"skip"])if(!(p->icon[i++]=pic(n)))return fail("单挑界面缺图");if(!p->ring||!p->rope||!p->shield)return fail("单挑界面缺图");
 auto c=Panel::sheet(1,1);CGContextSetRGBFillColor(c,1,1,1,1);CGContextFillRect(c,CGRectMake(0,0,1,1));p->white=p->upload(c);CGContextRelease(c);return p;}
}
