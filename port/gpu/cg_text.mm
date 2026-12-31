// CoreText 和 NSAttributedString 的替身。排字用 HarfBuzz，字形自己描、自己存浓淡图；落格、加粗的规矩是对着苹果量出来的
#include "cg_in.h"
#include <map>
#include <unordered_map>
#include "hb.h"
#include "hb-ot.h"
#pragma clang diagnostic ignored "-Weverything"
static const unsigned char FIGURES[]={
#embed "font/figures.ttf"
};
struct Face{hb_face_t *f;hb_font_t *h;int id;double em,up,down,lead,cap,x;std::string name;NSData *keep;bool has(uint32_t u){hb_codepoint_t g;return hb_font_get_nominal_glyph(h,u,&g);}};
static std::mutex faceLock;static std::map<std::string,Face*> &faces=*new std::map<std::string,Face*>;static int faceCount;
static Face *load(const void *p,size_t n,const std::string &key,NSData *keep){std::lock_guard<std::mutex> l(faceLock);auto i=faces.find(key);if(i!=faces.end())return i->second;hb_blob_t *b=hb_blob_create((const char*)p,(unsigned)n,HB_MEMORY_MODE_READONLY,NULL,NULL);hb_face_t *f=hb_face_create(b,0);hb_blob_destroy(b);if(!hb_face_get_glyph_count(f)){hb_face_destroy(f);return NULL;}
    Face *o=new Face;o->f=f;o->h=hb_font_create(f);o->em=hb_face_get_upem(f);hb_font_set_scale(o->h,(int)o->em,(int)o->em);hb_font_extents_t e={};hb_font_get_h_extents(o->h,&e);
    // 升降直接取 hhea，和苹果一样；HarfBuzz 会挑 OS/2 里的
    hb_blob_t *t=hb_face_reference_table(f,HB_TAG('h','h','e','a'));unsigned k;const uint8_t *q=(const uint8_t*)hb_blob_get_data(t,&k);auto s16=[](const uint8_t *p){return (int16_t)(p[0]<<8|p[1]);};if(k>=10)e.ascender=s16(q+4),e.descender=s16(q+6),e.line_gap=s16(q+8);hb_blob_destroy(t);o->up=e.ascender;o->down=-e.descender;o->lead=e.line_gap;
    t=hb_face_reference_table(f,HB_TAG('O','S','/','2'));q=(const uint8_t*)hb_blob_get_data(t,&k);o->cap=k>=90?s16(q+88):o->em*.7;o->x=k>=88?s16(q+86):o->em*.5;hb_blob_destroy(t);
    char nm[128]={0};unsigned z=sizeof nm;hb_ot_name_get_utf8(f,6,HB_LANGUAGE_INVALID,&z,nm);o->name=nm;o->keep=keep;o->id=++faceCount;hb_font_make_immutable(o->h);faces[key]=o;faces["名 "+o->name]=o;return o;}
static Face *figures(){static Face *f=load(FIGURES,sizeof FIGURES,"数字",nil);return f;}
static Face *fromFile(const std::string &p){{std::lock_guard<std::mutex> l(faceLock);auto i=faces.find(p);if(i!=faces.end())return i->second;}NSData *d=[NSData dataWithContentsOfFile:[NSString stringWithUTF8String:p.c_str()]];return d?load(d.bytes,d.length,p,d):NULL;}
static Face *named(const std::string &n){{std::lock_guard<std::mutex> l(faceLock);auto i=faces.find("名 "+n);if(i!=faces.end())return i->second;if(n.find("askerville")==std::string::npos){i=faces.find("名 LXGWWenKaiScreen");if(i!=faces.end())return i->second;}}return figures();}      // 没有的名字回楷体，楷体也没载入就回数字那款
static Face *backup(Face *f,uint32_t u){Face *k=named("LXGWWenKaiScreen");if(k!=f&&k->has(u))return k;k=figures();return k!=f&&k->has(u)?k:f;}      // 这款里没有的字借楷体的，楷体也没有的（回车键 ↵）在数字那款里补画了
@interface CG_Font:NSObject{@public Face *f;}@end @implementation CG_Font @end
@interface CT_Desc:NSObject{@public Face *f;}@end @implementation CT_Desc @end
@interface CT_Font:NSObject{@public Face *f;double z;}@end
@implementation CT_Font -(CTFontRef)CTFont{return (__bridge CTFontRef)self;}-(BOOL)isEqual:(id)o{return [o isKindOfClass:CT_Font.class]&&((CT_Font*)o)->f==f&&((CT_Font*)o)->z==z;}-(NSUInteger)hash{return f->id*1000003u+(NSUInteger)(z*64);}@end
static CT_Font *fontOf(const void *x){id o=(__bridge id)x;if(!o)return nil;if([o isKindOfClass:CT_Font.class])return o;return [o respondsToSelector:@selector(CTFont)]?OBJ(CT_Font,[(CT_Font*)o CTFont]):nil;}
static CTFontRef cast(Face *f,double z){CT_Font *o=[CT_Font new];o->f=f;o->z=z>0?z:12;return GIVE(CTFontRef,o);}
static NSString *text8(const std::string &s){return [NSString stringWithUTF8String:s.c_str()];}
static Path shape(Face *f,uint32_t g){      // 字形的轮廓，字体单位，y 朝上
    static hb_draw_funcs_t *d=[]{hb_draw_funcs_t *d=hb_draw_funcs_create();hb_draw_funcs_set_move_to_func(d,[](hb_draw_funcs_t*,void *p,hb_draw_state_t*,float x,float y,void*){((Path*)p)->go(0,0,{{x,y}});},0,0);hb_draw_funcs_set_line_to_func(d,[](hb_draw_funcs_t*,void *p,hb_draw_state_t*,float x,float y,void*){((Path*)p)->go(1,0,{{x,y}});},0,0);
        hb_draw_funcs_set_quadratic_to_func(d,[](hb_draw_funcs_t*,void *p,hb_draw_state_t*,float a,float b,float x,float y,void*){((Path*)p)->go(2,0,{{a,b},{x,y}});},0,0);hb_draw_funcs_set_cubic_to_func(d,[](hb_draw_funcs_t*,void *p,hb_draw_state_t*,float a,float b,float c,float e,float x,float y,void*){((Path*)p)->go(3,0,{{a,b},{c,e},{x,y}});},0,0);hb_draw_funcs_set_close_path_func(d,[](hb_draw_funcs_t*,void *p,hb_draw_state_t*,void*){((Path*)p)->go(4,0,{});},0,0);hb_draw_funcs_make_immutable(d);return d;}();
    Path p;hb_font_draw_glyph(f->h,g,d,&p);return p;}
NSString *const NSFontAttributeName=@"NSFont",*const NSForegroundColorAttributeName=@"NSColor",*const NSKernAttributeName=@"NSKern",*const NSStrokeWidthAttributeName=@"NSStrokeWidth",*const NSStrokeColorAttributeName=@"NSStrokeColor",*const NSUnderlineStyleAttributeName=@"NSUnderline";
extern "C"{
const CFStringRef kCTFontAttributeName=(__bridge CFStringRef)@"NSFont",kCTForegroundColorAttributeName=(__bridge CFStringRef)@"CTForegroundColor",kCTForegroundColorFromContextAttributeName=(__bridge CFStringRef)@"CTForegroundColorFromContext",kCTKernAttributeName=(__bridge CFStringRef)@"NSKern",kCTStrokeWidthAttributeName=(__bridge CFStringRef)@"NSStrokeWidth",kCTStrokeColorAttributeName=(__bridge CFStringRef)@"CTStrokeColor";
CGFontRef CGFontCreateWithDataProvider(CGDataProviderRef p){if(!p)return NULL;CG_Data *d=OBJ(CG_Data,p);Face *f;if(d->file.size())f=fromFile(d->file);else{char k[64];snprintf(k,64,"块 %p %zu",d->p,d->n);NSData *keep=d->d?:[NSData dataWithBytes:d->p length:d->n];f=load(keep.bytes,keep.length,k,keep);}if(!f)return NULL;CG_Font *o=[CG_Font new];o->f=f;return GIVE(CGFontRef,o);}
CGFontRef CGFontCreateWithFontName(CFStringRef n){CG_Font *o=[CG_Font new];o->f=named(((__bridge NSString*)n).UTF8String);return GIVE(CGFontRef,o);}CGFontRef CGFontRetain(CGFontRef f){return (CGFontRef)cg_retain(f);}void CGFontRelease(CGFontRef f){cg_release(f);}CFStringRef CGFontCopyPostScriptName(CGFontRef f){return f?GIVE(CFStringRef,text8(OBJ(CG_Font,f)->f->name)):NULL;}
CTFontRef CTFontCreateWithGraphicsFont(CGFontRef f,CGFloat z,const CGAffineTransform*,CTFontDescriptorRef){return f?cast(OBJ(CG_Font,f)->f,z):NULL;}CTFontRef CTFontCreateWithName(CFStringRef n,CGFloat z,const CGAffineTransform*){return cast(named(((__bridge NSString*)n).UTF8String),z);}CTFontRef CTFontCreateWithFontDescriptor(CTFontDescriptorRef d,CGFloat z,const CGAffineTransform*){return cast(d?OBJ(CT_Desc,d)->f:named(""),z);}
CTFontRef CTFontCreateCopyWithAttributes(CTFontRef f,CGFloat z,const CGAffineTransform*,CTFontDescriptorRef){CT_Font *k=fontOf(f);return k?cast(k->f,z>0?z:k->z):NULL;}
#define FACE(T,name,e) T name(CTFontRef r){CT_Font *k=fontOf(r);if(!k)return 0;Face *f=k->f;const double s=k->z/f->em;(void)s;return (T)(e);}
FACE(CGFloat,CTFontGetSize,k->z)FACE(CGFloat,CTFontGetAscent,f->up*s)FACE(CGFloat,CTFontGetDescent,f->down*s)FACE(CGFloat,CTFontGetLeading,f->lead*s)FACE(CGFloat,CTFontGetCapHeight,f->cap*s)FACE(CGFloat,CTFontGetXHeight,f->x*s)FACE(unsigned,CTFontGetUnitsPerEm,f->em)CFStringRef CTFontCopyPostScriptName(CTFontRef f){CT_Font *k=fontOf(f);return k?GIVE(CFStringRef,text8(k->f->name)):NULL;}
bool CTFontGetGlyphsForCharacters(CTFontRef r,const UniChar *u,CGGlyph *g,CFIndex n){CT_Font *k=fontOf(r);bool all=k!=nil;for(CFIndex i=0;i<n;i++){uint32_t c=u[i];const bool two=c>=0xd800&&c<0xdc00&&i+1<n;if(two)c=0x10000+((c-0xd800)<<10)+(u[i+1]-0xdc00);hb_codepoint_t q=0;all&=k&&hb_font_get_nominal_glyph(k->f->h,c,&q);g[i]=(CGGlyph)q;if(two)g[++i]=0;}return all;}
CGPathRef CTFontCreatePathForGlyph(CTFontRef r,CGGlyph g,const CGAffineTransform *t){CT_Font *k=fontOf(r);if(!k)return NULL;Path p=shape(k->f,g);if(p.v.empty())return NULL;CGAffineTransform s=CGAffineTransformMakeScale(k->z/k->f->em,k->z/k->f->em);if(t)s=CGAffineTransformConcat(s,*t);p.apply(s);return cg_hand(std::move(p));}
double CTFontGetAdvancesForGlyphs(CTFontRef r,CTFontOrientation,const CGGlyph *g,CGSize *a,CFIndex n){CT_Font *k=fontOf(r);double w=0;for(CFIndex i=0;k&&i<n;i++){const double x=hb_font_get_glyph_h_advance(k->f->h,g[i])*k->z/k->f->em;w+=x;if(a)a[i]=CGSizeMake(x,0);}return w;}
CFArrayRef CTFontManagerCreateFontDescriptorsFromURL(CFURLRef u){Face *f=u?fromFile(((__bridge NSURL*)u).path.UTF8String):NULL;if(!f)return NULL;CT_Desc *d=[CT_Desc new];d->f=f;return GIVE(CFArrayRef,@[d]);}bool CTFontManagerRegisterFontsForURL(CFURLRef u,CTFontManagerScope,CFErrorRef*){return u&&fromFile(((__bridge NSURL*)u).path.UTF8String);}
}
// ---------- 带属性的字串 ----------
struct Span{NSUInteger at,n;NSDictionary *a;};
@implementation NSAttributedString{@public NSString *s;std::vector<Span> v;}
-(instancetype)initWithString:(NSString*)t{return [self initWithString:t attributes:nil];}-(instancetype)initWithString:(NSString*)t attributes:(NSDictionary*)a{s=[t copy]?:@"";if(s.length)v.push_back({0,s.length,a?[a copy]:@{}});return self;}
-(instancetype)init{s=@"";return self;}      // 不给空串，往后接的字全接在空对象上，整句没了
-(instancetype)initWithAttributedString:(NSAttributedString*)o{s=o?[o->s copy]:@"";if(o)v=o->v;return self;}-(NSString*)string{return s;}-(NSUInteger)length{return s.length;}-(id)copy{return [[NSAttributedString alloc]initWithAttributedString:self];}-(id)mutableCopy{return [[NSMutableAttributedString alloc]initWithAttributedString:self];}
-(NSDictionary*)attributesAtIndex:(NSUInteger)i effectiveRange:(NSRange*)r{for(auto &p:v)if(i>=p.at&&i<p.at+p.n){if(r)*r=NSMakeRange(p.at,p.n);return p.a;}if(r)*r=NSMakeRange(0,0);return nil;}-(id)attribute:(NSString*)k atIndex:(NSUInteger)i effectiveRange:(NSRange*)r{return [self attributesAtIndex:i effectiveRange:r][k];}
-(NSAttributedString*)attributedSubstringFromRange:(NSRange)r{NSAttributedString *o=[NSAttributedString new];o->s=[s substringWithRange:r];for(auto &p:v){const NSUInteger a=std::max(p.at,r.location),b=std::min(p.at+p.n,r.location+r.length);if(b>a)o->v.push_back({a-r.location,b-a,p.a});}return o;}
@end
@implementation NSMutableAttributedString
-(void)each:(NSRange)r with:(NSDictionary*(^)(NSDictionary*))f{std::vector<Span> o;for(auto &p:v){const NSUInteger a=std::max(p.at,r.location),b=std::min(p.at+p.n,r.location+r.length);if(b<=a){o.push_back(p);continue;}if(a>p.at)o.push_back({p.at,a-p.at,p.a});o.push_back({a,b-a,f(p.a)});if(p.at+p.n>b)o.push_back({b,p.at+p.n-b,p.a});}v=std::move(o);}
-(void)addAttribute:(NSString*)k value:(id)x range:(NSRange)r{if(x)[self addAttributes:@{k:x} range:r];}-(void)addAttributes:(NSDictionary*)a range:(NSRange)r{[self each:r with:^(NSDictionary *d){NSMutableDictionary *m=[NSMutableDictionary dictionary];for(id k in d)m[k]=d[k];for(id k in a)m[k]=a[k];return (NSDictionary*)m;}];}
-(void)removeAttribute:(NSString*)q range:(NSRange)r{[self each:r with:^(NSDictionary *d){NSMutableDictionary *m=[NSMutableDictionary dictionary];for(id k in d)if(![k isEqual:q])m[k]=d[k];return (NSDictionary*)m;}];}-(void)setAttributes:(NSDictionary*)a range:(NSRange)r{[self each:r with:^(NSDictionary*){return a?[a copy]:@{};}];}
-(void)appendAttributedString:(NSAttributedString*)o{if(!o)return;const NSUInteger n=s.length;s=[s stringByAppendingString:o->s];for(auto p:o->v)p.at+=n,v.push_back(p);}
@end
// ---------- 排一行 ----------
struct Glyph{uint16_t g;double x,w,dy;int at;};      // at：对应原文第几个 UTF-16
@interface CT_Run:NSObject{@public Face *f;double z;std::vector<Glyph> v;NSDictionary *a;int from,n;}@end @implementation CT_Run @end
@interface CT_Line:NSObject{@public std::vector<CT_Run*> r;double w,up,down,lead;int n;std::vector<double> edge;}@end @implementation CT_Line @end
@interface CT_Set:NSObject{@public NSAttributedString *s;std::u16string t;std::vector<double> w;}@end @implementation CT_Set @end
@interface CT_Gap:NSObject{@public CTRunDelegateCallbacks c;void *x;}@end @implementation CT_Gap -(void)dealloc{if(c.dealloc)c.dealloc(x);}@end
struct Mark{uint16_t g;int w,dx,dy,at;};typedef std::shared_ptr<std::vector<Mark>> Marks;
static std::u16string wide(NSString *s){const NSUInteger n=s.length;std::u16string o(n,0);if(n)[s getCharacters:(unichar*)&o[0] range:NSMakeRange(0,n)];return o;}
static uint32_t rune(const std::u16string &t,size_t i,int &n){const uint32_t c=t[i];n=1;if(c>=0xd800&&c<0xdc00&&i+1<t.size()){n=2;return 0x10000+((c-0xd800)<<10)+(t[i+1]-0xdc00);}return c;}
static Marks shaped(Face *f,const std::u16string &t){      // 同样的字反复量、反复画，排过的记着；和字号无关
    static std::mutex g;static auto *m=new std::unordered_map<std::u16string,Marks>[8];const int k=f->id&7;{std::lock_guard<std::mutex> l(g);auto i=m[k].find(t);if(i!=m[k].end())return i->second;}
    hb_buffer_t *b=hb_buffer_create();hb_buffer_add_utf16(b,(const uint16_t*)t.data(),(int)t.size(),0,(int)t.size());hb_buffer_guess_segment_properties(b);hb_buffer_set_direction(b,HB_DIRECTION_LTR);static const hb_feature_t off[]={{HB_TAG('c','h','w','s'),0,0,(unsigned)-1}};hb_shape(f->h,b,off,1);unsigned n;const hb_glyph_info_t *i=hb_buffer_get_glyph_infos(b,&n);const hb_glyph_position_t *p=hb_buffer_get_glyph_positions(b,&n);
    auto o=std::make_shared<std::vector<Mark>>(n);for(unsigned j=0;j<n;j++)(*o)[j]={(uint16_t)i[j].codepoint,p[j].x_advance,p[j].x_offset,p[j].y_offset,(int)i[j].cluster};hb_buffer_destroy(b);std::lock_guard<std::mutex> l(g);if(m[k].size()>6000)m[k].clear();m[k][t]=o;return o;}
// 行书里没有的字苹果借系统字体（间隔号借 Helvetica，箭头借 Lucida，汉字借冬青黑），宽和升降都不是楷体的。我们画楷体的字，占的地方照它的，排版才不走样
struct Loan{double wide,up,down;};static Loan loan(uint32_t c){return c==0xb7?Loan{569/2048.,.77,.23}:c==0x2191||c==0x2193?Loan{.645,.967,.211}:c>=0x2190&&c<0x2200?Loan{0,.967,.211}:Loan{0,.88,.12};}
static CT_Line *typeset(NSAttributedString *s){COST(ty,"排字");CT_Line *o=[CT_Line new];const std::u16string t=wide(s.string);o->n=(int)t.size();double x=0;o->up=o->down=o->lead=0;o->edge.assign(t.size()+1,-1);
    for(size_t i=0;i<t.size();){NSRange r;NSDictionary *a=[s attributesAtIndex:i effectiveRange:&r];CT_Font *k=fontOf((__bridge const void*)a[@"NSFont"]);static CT_Font *plain=OBJ(CT_Font,cast(named(""),12));if(!k)k=plain;const size_t end=std::min<size_t>(t.size(),r.location+r.length);const double kern=[a[@"NSKern"] doubleValue];
        if(CT_Gap *g=a[@"CTRunDelegate"]){CT_Run *w=[CT_Run new];w->f=k->f;w->z=k->z;w->from=(int)i;w->n=(int)(end-i);w->a=a;for(;i<end;i++){o->edge[i]=x;const double adv=g->c.getWidth(g->x)+kern;w->v.push_back({0xffff,x,adv,0,(int)i});x+=adv;}o->r.push_back(w);o->up=fmax(o->up,g->c.getAscent(g->x));o->down=fmax(o->down,g->c.getDescent(g->x));continue;}
        while(i<end){int n;uint32_t u=rune(t,i,n);Face *f=u<32||k->f->has(u)?k->f:backup(k->f,u);const Loan lend=loan(u);size_t j=i+n;while(j<end){u=rune(t,j,n);Face *q=u<32||k->f->has(u)?k->f:backup(k->f,u);if(q!=f||(f!=k->f&&(loan(u).wide!=lend.wide||loan(u).up!=lend.up)))break;j+=n;}
            CT_Run *w=[CT_Run new];w->f=f;w->z=k->z;w->from=(int)i;w->n=(int)(j-i);if(f==k->f)w->a=a;else{NSMutableDictionary *m=[NSMutableDictionary dictionary];for(id q in a)m[q]=a[q];m[@"NSFont"]=(__bridge_transfer id)(void*)cast(f,k->z);w->a=m;}
            const double z=k->z/f->em;Marks m=shaped(f,t.substr(i,j-i));for(const Mark &q:*m){double adv=q.w*z;const uint32_t c=t[i+q.at];double shift=0;if(c<32)adv=0;else if(f!=k->f&&lend.wide)shift=(lend.wide*k->z-adv)/2,adv=lend.wide*k->z;if(o->edge[i+q.at]<0)o->edge[i+q.at]=x;w->v.push_back({c<32?(uint16_t)0xffff:q.g,x+shift+q.dx*z,adv+kern,q.dy*z,(int)i+q.at});x+=adv+kern;}
            o->r.push_back(w);const bool own=f==k->f;o->up=fmax(o->up,own?f->up*z:lend.up*k->z);o->down=fmax(o->down,own?f->down*z:lend.down*k->z);if(own)o->lead=fmax(o->lead,f->lead*z);i=j;}}
    o->w=x;o->edge[t.size()]=x;for(size_t i=0;i<t.size();)if(o->edge[i]>=0)i++;else{size_t j=i;while(o->edge[j]<0)j++;const double a=i?o->edge[i-1]:0,b=o->edge[j];const size_t n=j-i+1;for(size_t k=0;k<j-i;k++)o->edge[i+k]=a+(b-a)*(k+1)/n;i=j;}      // 连字：里头的字按份数摊
    return o;}
extern "C"{
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef s){return s?GIVE(CTLineRef,typeset(OBJ(NSAttributedString,s))):NULL;}
double CTLineGetTypographicBounds(CTLineRef r,CGFloat *u,CGFloat *d,CGFloat *g){if(!r)return 0;CT_Line *l=OBJ(CT_Line,r);if(u)*u=l->up;if(d)*d=l->down;if(g)*g=l->lead;return l->w;}
static CGRect inkBox(CT_Line *l){CGRect b=CGRectNull;for(CT_Run *r:l->r)for(auto &g:r->v){if(g.g==0xffff)continue;const Path p=shape(r->f,g.g);if(p.v.empty())continue;const double s=r->z/r->f->em;b=CGRectUnion(b,CGRectApplyAffineTransform(p.tight(),CGAffineTransformMake(s,0,0,s,g.x,g.dy)));}return b;}
CGRect CTLineGetBoundsWithOptions(CTLineRef r,CTLineBoundsOptions o){if(!r)return CGRectNull;CT_Line *l=OBJ(CT_Line,r);if(o&(kCTLineBoundsUseGlyphPathBounds|kCTLineBoundsUseOpticalBounds)){const CGRect b=inkBox(l);return CGRectIsNull(b)?CGRectZero:b;}return CGRectMake(0,-l->down,l->w,l->up+l->down);}CGRect CTLineGetImageBounds(CTLineRef r,CGContextRef c){if(!r)return CGRectNull;const CGPoint p=c?CGContextGetTextPosition(c):CGPointZero;return CGRectOffset(inkBox(OBJ(CT_Line,r)),p.x,p.y);}
CGFloat CTLineGetOffsetForStringIndex(CTLineRef r,CFIndex i,CGFloat *s){if(!r)return 0;CT_Line *l=OBJ(CT_Line,r);const double x=l->edge[std::clamp<CFIndex>(i,0,l->n)];if(s)*s=x;return x;}
CFIndex CTLineGetStringIndexForPosition(CTLineRef r,CGPoint p){if(!r)return -1;CT_Line *l=OBJ(CT_Line,r);int i=0;while(i<l->n&&p.x>=(l->edge[i]+l->edge[i+1])/2)i++;return i;}CFIndex CTLineGetGlyphCount(CTLineRef r){CFIndex n=0;if(r)for(CT_Run *k:OBJ(CT_Line,r)->r)n+=k->v.size();return n;}CFRange CTLineGetStringRange(CTLineRef r){return CFRangeMake(0,r?OBJ(CT_Line,r)->n:0);}
CFArrayRef CTLineGetGlyphRuns(CTLineRef r){static char key;if(!r)return NULL;CT_Line *l=OBJ(CT_Line,r);NSArray *a=objc_getAssociatedObject(l,&key);if(!a){NSMutableArray *m=[NSMutableArray array];for(CT_Run *k:l->r)[m addObject:k];a=m;objc_setAssociatedObject(l,&key,a,OBJC_ASSOCIATION_RETAIN);}return (__bridge CFArrayRef)a;}
CFDictionaryRef CTRunGetAttributes(CTRunRef r){return r?(__bridge CFDictionaryRef)OBJ(CT_Run,r)->a:NULL;}CFIndex CTRunGetGlyphCount(CTRunRef r){return r?OBJ(CT_Run,r)->v.size():0;}
const CFStringRef kCTRunDelegateAttributeName=(__bridge CFStringRef)@"CTRunDelegate";CTRunDelegateRef CTRunDelegateCreate(const CTRunDelegateCallbacks *c,void *x){CT_Gap *g=[CT_Gap new];g->c=*c;g->x=x;return GIVE(CTRunDelegateRef,g);}CFRange CTRunGetStringRange(CTRunRef r){if(!r)return CFRangeMake(0,0);CT_Run *k=OBJ(CT_Run,r);return CFRangeMake(k->from,k->n);}
double CTRunGetTypographicBounds(CTRunRef r,CFRange a,CGFloat *u,CGFloat *d,CGFloat *g){if(!r)return 0;CT_Run *k=OBJ(CT_Run,r);const double s=k->z/k->f->em;CT_Gap *q=k->a[@"CTRunDelegate"];if(u)*u=q?q->c.getAscent(q->x):k->f->up*s;if(d)*d=q?q->c.getDescent(q->x):k->f->down*s;if(g)*g=q?0:k->f->lead*s;double w=0;const size_t end=a.length?std::min<size_t>(k->v.size(),a.location+a.length):k->v.size();for(size_t i=a.location;i<end;i++)w+=k->v[i].w;return w;}
}
// ---------- 画字 ----------
struct Dab{int l,t,w,h;Bytes a;};struct Key{int f,g,px,py,bold;float m[4];bool operator==(const Key &o)const{return !memcmp(this,&o,sizeof o);}};struct Hash{size_t operator()(const Key &k)const{const uint32_t *p=(const uint32_t*)&k;uint64_t h=1469598103934665603ull;for(size_t i=0;i<sizeof k/4;i++)h=(h^p[i])*1099511628211ull;return h^h>>31;}};
typedef std::shared_ptr<Dab> DabP;static std::mutex dabLock;static auto &dabs=*new std::unordered_map<Key,DabP,Hash>;static size_t dabSize;
static DabP dab(Face *f,int g,const float m[4],double px,double py,double bold){      // 一个字的浓淡图。m：字体单位 → 像素（y 朝下）；px、py：落在一个像素里的哪儿
    Key k={f->id,g,(int)lround(px*64),(int)lround(py*64),(int)lround(bold*1024),{m[0],m[1],m[2],m[3]}};{std::lock_guard<std::mutex> l(dabLock);auto i=dabs.find(k);if(i!=dabs.end())return i->second;}
    auto o=std::make_shared<Dab>();Path p=shape(f,g);p.apply(CGAffineTransformMake(m[0],m[1],m[2],m[3],px,py));if(bold>0){Path e;p.stroke(e,bold,0,0,4,{},0);p.add(NULL,e);p.apply(CGAffineTransformMakeTranslation(0,-bold/2));}
    const Box b=around(p.hull()).grow(1);if(p.v.size()&&!b.none()&&b.w()<8192&&b.h()<8192){o->l=b.l;o->t=b.t;o->w=b.w();o->h=b.h();o->a.resize((size_t)o->w*o->h);cg_cover(p,false,b,o->a.data(),o->w);}else o->w=o->h=0;
    std::lock_guard<std::mutex> l(dabLock);if(dabSize>48u<<20)dabs.clear(),dabSize=0;dabs[k]=o;dabSize+=o->a.size()+128;return o;}
extern "C" void CTLineDraw(CTLineRef r,CGContextRef ctx){COST(dl,"画字");if(!r||!ctx)return;CG_Ctx *c=OBJ(CG_Ctx,ctx);CT_Line *l=OBJ(CT_Line,r);const Box reach=cg_reach(c);if(reach.none())return;const GS &g=c->g;
    for(CT_Run *u:l->r){NSDictionary *a=u->a;id fg=a[@"CTForegroundColor"]?:a[@"NSColor"];const bool own=[a[@"CTForegroundColorFromContext"] boolValue];const Ink4 ink=own?g.fill:fg?cg_ink((__bridge const void*)fg):Ink4{};id sc=a[@"CTStrokeColor"]?:a[@"NSStrokeColor"];const double sw=[a[@"NSStrokeWidth"] doubleValue],s=u->z/u->f->em;
        const CGAffineTransform t=CGAffineTransformConcat(c->T,cg_dev(c)),e=CGAffineTransformMake(t.a*s,t.b*s,t.c*s,t.d*s,0,0);const double zx=u->z*hypot(t.a,t.b),zy=u->z*hypot(t.c,t.d);if(!(zx>.1&&zy>.1))continue;
        // 落格：字越大档越少。横向 1/n 像素一档，往左靠；纵向除了八磅以下一律落整，往下靠
        const int nx=(int)floor(33.33/zx)+1,ny=(int)floor(8.33/zy)+1;auto spot=[&](const Glyph &q,int &X,int &Y,double &px,double &py){const CGPoint o=CGPointApplyAffineTransform(CGPointMake(q.x,q.dy),t);const double x=floor((o.x+.001)*nx)/nx,y=c->h-floor((c->h-o.y+.001)*ny)/ny;X=(int)floor(x+1e-9);Y=(int)floor(y+1e-9);px=x-X;py=y-Y;};
        const bool stroke=sw!=0||g.text==kCGTextStroke||g.text==kCGTextFillStroke,fill=sw?sw<0:g.text==kCGTextFill||g.text==kCGTextFillStroke;if(g.text==kCGTextInvisible)continue;
        if(stroke){Path p;for(auto &q:u->v){if(q.g==0xffff)continue;int X,Y;double px,py;spot(q,X,Y,px,py);CGAffineTransform m=e;m.tx=X+px;m.ty=Y+py;p.add(&m,shape(u->f,q.g));}
            if(fill)cg_fill(c,p,false,ink);cg_stroke(c,p,sw?sc?cg_ink((__bridge const void*)sc):ink:g.line,sw?fabs(sw)/100*u->z:g.lw,g.cap,g.join,g.miter,g.dash,g.phase);continue;}
        const double bold=g.smooth?fmin(.6,zy*(.0116+.005*round(4*cg_luma(ink)))):0;const float m[4]={(float)e.a,(float)e.b,(float)e.c,(float)e.d};      // “平滑字体”开着时苹果会把字加粗，墨越亮加得越多
        std::vector<std::pair<DabP,CGPoint>> v;Box b;for(auto &q:u->v){if(q.g==0xffff)continue;int X,Y;double px,py;spot(q,X,Y,px,py);DabP d=dab(u->f,q.g,m,px,py,bold);if(!d->w)continue;const Box at={X+d->l,Y+d->t,X+d->l+d->w,Y+d->t+d->h};if((at&reach).none())continue;b=b|at;v.push_back({d,CGPointMake(at.l,at.t)});}b=b&reach;if(b.none())continue;
        Bytes z((size_t)b.w()*b.h());for(auto &p:v){const Dab &d=*p.first;const int x0=(int)p.second.x,y0=(int)p.second.y;const Box q=Box{x0,y0,x0+d.w,y0+d.h}&b;for(int y=q.t;y<q.b;y++){uint8_t *o=&z[(size_t)(y-b.t)*b.w()+(q.l-b.l)];const uint8_t *i=&d.a[(size_t)(y-y0)*d.w+(q.l-x0)];for(int x=0;x<q.w();x++){const int A=o[x],B=i[x];o[x]=(uint8_t)(A+B-(A*B+127)/255);}}}
        cg_stencil(c,z.data(),b.w(),b,ink);}}
// ---------- 断行 ----------
// 按苹果的规矩：汉字之间随处可断；收尾的标点不放行首，开头的括号引号不留行尾；西文整词走，实在放不下才拆
static bool han(uint32_t c){return (c>=0x2e80&&c<0xa000&&!(c>=0x3000&&c<0x3030))||(c>=0xac00&&c<0xd7a4)||(c>=0xf900&&c<0xfb00)||(c>=0xff10&&c<0xff1a)||(c>=0xff21&&c<0xff3b)||(c>=0xff41&&c<0xff5b)||c>=0x20000;}
static bool blank(uint32_t c){return c==' '||c=='\t'||c==0x3000;}
static bool shutter(uint32_t c){static const std::u16string s=u")]},.!?:;%，。、：；！？）］｝」』】》〉〕〗〙”’…‥—·・％‰℃°′″ー々〜～";return c<65536&&s.find((char16_t)c)!=std::u16string::npos;}static bool opener(uint32_t c){static const std::u16string s=u"([{（［｛「『【《〈〔〖〘“‘〝";return c<65536&&s.find((char16_t)c)!=std::u16string::npos;}
static bool splits(uint32_t a,uint32_t b){if(blank(b))return false;if(blank(a))return !(shutter(b)&&b!=0xb7&&b!=0x2026&&b!=0x2014&&b!=0x2025)&&b!='/';if(shutter(b)||opener(a))return false;if(han(a)||han(b))return true;if(a==0x2010||a==0x2013)return true;if(a=='-')return !(b>='0'&&b<='9');if(shutter(a)&&a>127)return true;if(opener(b)&&b>127)return true;return false;}
extern "C"{
CTTypesetterRef CTTypesetterCreateWithAttributedString(CFAttributedStringRef s){if(!s)return NULL;CT_Set *o=[CT_Set new];o->s=OBJ(NSAttributedString,s);o->t=wide(o->s.string);CT_Line *l=typeset(o->s);o->w=l->edge;return GIVE(CTTypesetterRef,o);}
CFIndex CTTypesetterSuggestLineBreak(CTTypesetterRef r,CFIndex from,double width){if(!r)return 0;CT_Set *o=OBJ(CT_Set,r);const auto &t=o->t;const CFIndex n=t.size();if(from<0||from>=n)return 0;CFIndex best=0;const double x0=o->w[from];
    for(CFIndex i=from;i<n;){int k;const uint32_t c=rune(t,i,k);if(c=='\n'||c==0x2028||c==0x2029)return i+k-from;const CFIndex j=i+k;if(!blank(c)&&o->w[j]-x0>width+1e-6){if(best)return best;return std::max<CFIndex>(i-from,k);}if(j>=n)return n-from;int q;if(splits(c,rune(t,j,q)))best=j-from;i=j;}return n-from;}
CTLineRef CTTypesetterCreateLine(CTTypesetterRef r,CFRange a){if(!r)return NULL;CT_Set *o=OBJ(CT_Set,r);const CFIndex n=o->t.size();if(!a.length)a.length=n-a.location;return GIVE(CTLineRef,typeset([o->s attributedSubstringFromRange:NSMakeRange(a.location,a.length)]));}
}
