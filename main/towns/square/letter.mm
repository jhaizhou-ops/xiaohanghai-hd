#include <simd/simd.h>
#import <AppKit/AppKit.h>
#import <CoreText/CoreText.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace std;
struct Pix { unsigned char r,g,b,a; };
using Color=simd_float4;
static inline float sat(float x){return max(0.f,min(1.f,x));}
static inline Color over(Color a,Color b){return a+b*(1.f-a.w);}
static inline Color dye(float r,float g,float b,float a=1){return Color{r*a/255,g*a/255,b*a/255,a};}
struct Frame {
 int w,h;vector<Pix> pixels;
 Frame(int w,int h):w(w),h(h),pixels(w*h){}
 Frame(int w,int h,const char* path,bool keyed=false):Frame(w,h){
   FILE*f=fopen(path,"rb");if(!f||fread(pixels.data(),4,w*h,f)!=w*h)abort();fclose(f);
   for(auto &z:pixels) {
      float m=keyed?sat((float(z.a)-213)/31)*sat((254.f-min(z.r,min(z.g,z.b)))/21):sat((float(z.a)-7)/241);
      float y=z.r*.26+z.g*.61+z.b*.13;
      z={(uint8_t)((.76*z.r+.24*y)*m+.5),(uint8_t)((.82*z.g+.18*y)*m+.5),(uint8_t)((.84*z.b+.16*y)*m+.5),(uint8_t)(m*255+.5)};
   }
 }
 Color get(int x,int y) const {
   if(x<0||y<0||x>=w||y>=h)return {};
   Pix z=pixels[x+y*w];return Color{float(z.r),float(z.g),float(z.b),float(z.a)}/255.f;
 }
 Color point(float x,float y) const{
    int i=floorf(x),j=floorf(y);float a=x-i,b=y-j;
    return (1-b)*((1-a)*get(i,j)+a*get(i+1,j))+b*((1-a)*get(i,j+1)+a*get(i+1,j+1));
 }
 void put(int x,int y,Color c){
   if(x>=w||y>=h||x<0||y<0)return;
   auto a=[](float q){return (uint8_t)(sat(q)*255+.5);};
   pixels[x+y*w]={a(c.x),a(c.y),a(c.z),a(c.w)};
 }
 void place(const Frame &src,float X,float Y,float W,float H,float l,float t,float r,float b, float tint=1, float opacity=1){
    int sa=max(2,min(8,int(ceilf(abs((r-l)/W))))), sb=max(2,min(8,int(ceilf(abs((b-t)/H)))));
    for(int j=max(0,int(Y));j<min(h,(int)ceil(Y+H));j++)for(int i=max(0,int(X));i<min(w,(int)ceil(X+W));i++){
       Color s={};
       for(int a=0;a<sa;a++)for(int q=0;q<sb;q++){
         float u=(i-X+(a+.5f)/sa)/W,v=(j-Y+(q+.5f)/sb)/H;
         if(u>=0&&u<1&&v>=0&&v<1)s+=src.point(l+(r-l)*u-.5f,t+(b-t)*v-.5f);
       }
       s*=opacity/(sa*sb);
       s.xyz*=tint;
       put(i,j,over(s,get(i,j)));
    }
 }
 void text(NSString *name,float cx,float cy,float size,float kern=0.f,int appearance=0,bool left=false){
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef c=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,cs,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(cs);
    NSFont *f=[NSFont fontWithName:appearance==3?@"Baskerville-SemiBold":(appearance==1||appearance==4)?@"MaShanZheng-Regular":@"LXGWWenKaiScreen" size:size];
    if(!f)abort();
    bool dark=appearance==2;
    for(int j=0;j<2;j++){
        NSColor* ink;
        if(dark)ink=j?[NSColor colorWithSRGBRed:.17 green:.095 blue:.04 alpha:1]:[NSColor colorWithSRGBRed:1 green:.97 blue:.83 alpha:.66];
        else ink=j?[NSColor colorWithSRGBRed:1 green:appearance==1?.91:.95 blue:appearance==1?.68:.826 alpha:1]:[NSColor colorWithSRGBRed:.083 green:.048 blue:.036 alpha:.93];
        NSAttributedString*str=[[NSAttributedString alloc] initWithString:name attributes:@{NSFontAttributeName:f,NSForegroundColorAttributeName:ink,NSKernAttributeName:@(kern),NSStrokeWidthAttributeName:@(appearance==1||appearance==4?-.28:-1.46)}];
        // Ma Shan Zheng draws the rice radical of 料 as 禾, so the sign reads 科.
        // Hide that glyph and set 米 + 斗 from the same hand in its place.
        NSRange bad=appearance==1||appearance==4?[name rangeOfString:@"料"]:NSMakeRange(NSNotFound,0);
        if(bad.length){
            NSMutableAttributedString*blank=[str mutableCopy];
            [blank addAttribute:NSForegroundColorAttributeName value:NSColor.clearColor range:bad];
            [blank addAttribute:NSStrokeColorAttributeName value:NSColor.clearColor range:bad];
            str=blank;
        }
        CTLineRef line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)str);
        CGRect box=CTLineGetBoundsWithOptions(line,kCTLineBoundsUseGlyphPathBounds);
        CGContextSetTextPosition(c,cx-(left?CGRectGetMinX(box):CGRectGetMidX(box)),h-cy-CGRectGetMidY(box)-(j?0:1));
        CGPoint pen=CGContextGetTextPosition(c);
        CTLineDraw(line,c);
        if(bad.length){
            float em=size,x=pen.x+CTLineGetOffsetForStringIndex(line,bad.location,NULL);
            CGMutablePathRef rice=CGPathCreateMutable();
            const float part[2][4]={{.53f,.93f,.02f,.03f},{.66f,1.f,.355f,0.f}}; // width, height, left, rise
            for(int k=0;k<2;k++){
                UniChar u=k?0x6597:0x7c73;CGGlyph g;
                if(!CTFontGetGlyphsForCharacters((__bridge CTFontRef)f,&u,&g,1))abort();
                CGPathRef one=CTFontCreatePathForGlyph((__bridge CTFontRef)f,g,NULL);
                CGAffineTransform m=CGAffineTransformMake(part[k][0],0,0,part[k][1],x+part[k][2]*em,pen.y+part[k][3]*em);
                CGPathAddPath(rice,&m,one);CGPathRelease(one);
            }
            CGContextAddPath(c,rice);CGContextSetFillColorWithColor(c,ink.CGColor);
            CGContextSetStrokeColorWithColor(c,ink.CGColor);CGContextSetLineWidth(c,.024f*em);CGContextSetLineJoin(c,kCGLineJoinRound);
            CGContextDrawPath(c,kCGPathFillStroke);CGPathRelease(rice);
        }
        CFRelease(line);
    }
    CGContextRelease(c);
 }
 void save(const char *file){string path=string("assets/")+file+".rgba"; FILE*f=fopen(path.c_str(),"wb");fwrite(pixels.data(),4,w*h,f);fclose(f);}
};
int main(int argc,char **argv){@autoreleasepool{
 for(NSString *filename in @[@"navigation/fonts/LXGWWenKaiScreen.ttf",@"navigation/fonts/MaShanZheng-Regular.ttf"]){
    if(!CTFontManagerRegisterFontsForURL((__bridge CFURLRef)[NSURL fileURLWithPath:filename],kCTFontManagerScopeProcess,NULL))abort();
 }
 Frame brass(2172,724,"navigation/cartouche.rgba"),marks(260,84*6);
 if(argc==2 && string(argv[1])=="--governor"){
    Frame face(1254,1254,"ports/coast/governor.rgba");
    Frame medal(180,180),name(152,60),yamen(152,60);
    medal.place(face,37,3,106,163,290,0,962,1003,.93);
    name.place(brass,7,4,22,52,23,202,222,507,.92);
    name.place(brass,29,4,94,52,222,202,1949,507,.92);
    name.place(brass,123,4,22,52,1949,202,2149,507,.92);
    name.text(@"总督府",76,30,27,1.3,4);
    yamen.place(brass,20,4,22,52,23,202,222,507,.92);         // 中国的叫衙门，两个字，牌子窄一点
    yamen.place(brass,42,4,68,52,222,202,1949,507,.92);
    yamen.place(brass,110,4,22,52,1949,202,2149,507,.92);
    yamen.text(@"衙门",76,30,27,1.3,4);yamen.save("../ports/common/yamen-name");
    medal.save("../ports/common/office");
    name.save("../ports/common/office-name");
    return 0;
 }
 if(argc==2 && string(argv[1])=="--errands"){               // 广场上另外两块牌：每块一行平时、一行选中，牌心在 66，选中的上面多一颗宝石。亮法和 plaza.metal 的 plaque、marker 一致
    Frame out(260,440);NSArray *names=@[@"寻求支持",@"发放交易品"];
    auto step=[](float a,float b,float v){float t=sat((v-a)/(b-a));return t*t*(3-2*t);};
    for(int k=0;k<4;k++){
        NSString *s=names[k/2];Frame one(260,110);const int width=s.length>4?236:200,l=130-width/2,t=32;const float on=k&1;
        one.place(brass,l,t,30,66,23,202,222,507,.97);one.place(brass,l+30,t,width-60,66,222,202,1949,507,.97);one.place(brass,l+width-30,t,30,66,1949,202,2149,507,.97);
        one.text(s,130,t+33,32,3.5,4);
        for(int y=0;y<110;y++)for(int x=0;x<260;x++){
            Color c=one.get(x,y);const float a=c.w,gold=step(.02,.115,c.x-c.z);
            c.xyz*=.86f+.20f*on;c.x+=a*on*(gold*.165f+.013f);c.y+=a*on*(gold*.129f+.034f);c.z+=a*on*(gold*.052f+.048f);c.x=sat(c.x);c.y=sat(c.y);c.z=sat(c.z);
            const float shade=.38f*one.get(x+1,y-3).w;c+=Color{0,0,0,shade}*(1-a);
            const float px=x-130,py=y-22,h=fabsf(px)/12+fabsf(py)/14;auto lay=[&](Color d,float m){m*=on;c=c*(1-m)+d*m;};
            const float g=step(-7,3,-py-px),e=step(-12,9,py);
            lay(Color{.185f,.103f,.05f,1},1-step(1,1.18f,h));lay(Color{1-.22f*e,.868f-.35f*e,.467f-.297f*e,1},1-step(.87f,.96f,h));lay(Color{.072f+.098f*g,.247f+.243f*g,.324f+.229f*g,1},1-step(.34f,.49f,h));
            out.put(x,y+k*110,c);
        }
    }
    out.save("errands");return 0;
 }
 NSArray *places=@[@"珍品店",@"食品店",@"纤维店",@"纺织品店",@"离开广场",@"里斯本广场"];
 bool sweden=argc==2 && string(argv[1])=="sto";
 bool north=argc==2 && string(argv[1])=="ams";
 if(north)places=@[@"嗜好品店",@"食品店",@"装饰品店",@"",@"离开广场",@"阿姆斯特丹"];
 if(sweden)places=@[@"酒类店",@"珍品店",@"",@"",@"离开广场",@"斯德哥尔摩"];
 bool recipe=argc>=4 && string(argv[1])=="--market";
 if(recipe){
    NSMutableArray *labels=[NSMutableArray array];
    for(int j=3;j<argc;j++)[labels addObject:[NSString stringWithUTF8String:argv[j]]];
    while(labels.count<4)[labels addObject:@""];
    [labels addObject:@"离开广场"];[labels addObject:@""];
    places=labels;
 }
 for(int i=0;i<6;i++){
    if(recipe && ![places[i] length])continue;
    if(sweden && (i==2 || i==3))continue;
    if(north&&i==3)continue;
    int width=i==5?248:(i>=3||(north&&i!=1))?200:169;
    if(recipe)width=[places[i] length]>3?200:169;
    int l=130-width/2,t=i*84+8;
    marks.place(brass,l,t,30,66,23,202,222,507,.97);
    marks.place(brass,l+30,t,width-60,66,222,202,1949,507,.97);
    marks.place(brass,l+width-30,t,30,66,1949,202,2149,507,.97);
    marks.text(places[i],130,t+33,i==5?35:32,3.5,4);
 }
 if(recipe)marks.save(argv[2]);
 else marks.save(sweden?"../ports/sto/shops":north?"../ports/ams/shops":"shops");
 return 0;
}}
