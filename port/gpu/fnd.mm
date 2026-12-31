// 迷你 Foundation 的实现，见 inc/fnd.h。底下是 libobjc2（引用计数、块、自动释放池都是它的）
#include "fnd.h"
#include <objc/objc-arc.h>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <mutex>
#include <cstdarg>
#include <sys/stat.h>
#include <dirent.h>
#include <pthread.h>
#include <dispatch/dispatch.h>
extern "C" id objc_retain(id);extern "C" void objc_release(id);extern "C" id objc_autorelease(id);extern "C" BOOL objc_registerSmallObjectClass_np(Class,uintptr_t);
#pragma clang diagnostic ignored "-Weverything"
// 代码块也是对象：登记了它的类，[block copy] 才收得到
extern "C" BOOL objc_create_block_classes_as_subclasses_of(Class c);extern "C" void *_Block_copy(const void*);extern "C" void *_NSConcreteStackBlock[];
// 代码块的 copy 要还回堆上那份。用下面 NSObject 的 return self 不行：编译器在里头多攥一下，运行库碰到栈上的块就复制一份出来，还回去的却是旧的，那份连同它带走的东西再没人放（单挑每格漏一张大图，漏到 3 GB）
static void *copyBlock(void *b,SEL){return _Block_copy(b);}
@implementation NSObject
+(void)load{objc_create_block_classes_as_subclasses_of(self);class_addMethod(class_getSuperclass((__bridge Class)(void*)_NSConcreteStackBlock),@selector(copy),(IMP)copyBlock,"@@:");}+(void)initialize{}+(instancetype)alloc{return class_createInstance(self,0);}+(instancetype)new{return [[self alloc] init];}+(Class)class{return self;}-(Class)class{return object_getClass(self);}-(instancetype)init{return self;}-(instancetype)self{return self;}-(void)dealloc{}
-(BOOL)isEqual:(id)o{return self==o;}-(NSUInteger)hash{return (NSUInteger)(__bridge void*)self>>4;}-(NSString*)description{return [NSString stringWithFormat:@"<%s %p>",class_getName(object_getClass(self)),(__bridge void*)self];}
-(BOOL)isKindOfClass:(Class)c{for(Class k=object_getClass(self);k;k=class_getSuperclass(k))if(k==c)return YES;return NO;}-(BOOL)respondsToSelector:(SEL)s{return class_respondsToSelector(object_getClass(self),s);}-(BOOL)conformsToProtocol:(Protocol*)p{for(Class k=object_getClass(self);k;k=class_getSuperclass(k))if(class_conformsToProtocol(k,p))return YES;return NO;}
-(id)copy{return self;}-(id)mutableCopy{return self;}-(void)_ARCCompliantRetainRelease{}
@end
// ---------- 字符串：一律 UTF-8 ----------
@interface Str:NSString{@public std::string s;}@end
static NSString *mk(std::string v){Str *x=[Str new];x->s=std::move(v);return x;}
static std::string S(NSString *x){return x?std::string(x.UTF8String):std::string();}
static std::string utf8(const char16_t *p,unsigned n){std::string o;for(unsigned i=0;i<n;i++){unsigned c=p[i];if(c>=0xd800&&c<0xdc00&&i+1<n)c=0x10000+((c-0xd800)<<10)+(p[++i]-0xdc00);if(c<0x80)o+=char(c);else if(c<0x800)o+=char(0xc0|c>>6),o+=char(0x80|c&63);else if(c<0x10000)o+=char(0xe0|c>>12),o+=char(0x80|c>>6&63),o+=char(0x80|c&63);else o+=char(0xf0|c>>18),o+=char(0x80|c>>12&63),o+=char(0x80|c>>6&63),o+=char(0x80|c&63);}return o;}
static std::u16string u16(const std::string &s){std::u16string o;for(size_t i=0;i<s.size();){unsigned c=(unsigned char)s[i],n=c<0x80?1:c<0xe0?2:c<0xf0?3:4;c&=n==1?127:n==2?31:n==3?15:7;for(unsigned k=1;k<n&&i+k<s.size();k++)c=c<<6|(s[i+k]&63);i+=n;if(c>0xffff)c-=0x10000,o+=char16_t(0xd800+(c>>10)),o+=char16_t(0xdc00+(c&1023));else o+=char16_t(c);}return o;}
// UTF-8 里直接数 UTF-16 的格子，不必整串转
static NSUInteger ulen(const char *p){NSUInteger n=0;for(;*p;p++){const unsigned char c=*p;n+=(c&0xc0)!=0x80;n+=c>=0xf0;}return n;}
static size_t at8(const char *p,NSUInteger i){const char *q=p;while(i&&*q){const unsigned char c=*q;const int n=c<0x80?1:c<0xe0?2:c<0xf0?3:4;if(n==4){if(i==1)break;i-=2;}else i--;for(int k=0;k<n&&*q;k++)q++;}return q-p;}
static NSUInteger at16(const std::string &s,size_t b){return ulen(s.substr(0,b).c_str());}
static NSString *fmt(NSString *f,va_list a){                  // printf 那一套，加一个 %@
 std::string o;const std::string t=S(f);for(size_t i=0;i<t.size();){if(t[i]!='%'){o+=t[i++];continue;}size_t j=i+1;while(j<t.size()&&strchr("-+ #0123456789.*",t[j]))j++;std::string m;while(j<t.size()&&strchr("hlqzjtL",t[j]))m+=t[j++];const char c=t[j];std::string spec=t.substr(i,j-i-m.size());i=j+1;
  if(c=='%'){o+='%';continue;}if(c=='@'){id x=va_arg(a,id);o+=x?S([x isKindOfClass:[NSString class]]?x:[x description]):"(null)";continue;}
  int st[2],ns=0;for(char k:spec)if(k=='*')st[ns++]=va_arg(a,int);std::string q;ns=0;for(char k:spec)if(k=='*')q+=std::to_string(st[ns++]);else q+=k;char b[512];int n=0;
  if(strchr("diuxXoc",c)){const bool L=m.find("ll")!=m.npos||m.find('q')!=m.npos||m.find('z')!=m.npos||m.find('j')!=m.npos||m.find('t')!=m.npos||m=="l";if(L)n=snprintf(b,sizeof b,(q+"ll"+c).c_str(),va_arg(a,long long));else n=snprintf(b,sizeof b,(q+c).c_str(),va_arg(a,int));}
  else if(strchr("fFeEgGaA",c))n=snprintf(b,sizeof b,(q+c).c_str(),va_arg(a,double));else if(c=='s'){const char *p=va_arg(a,const char*);std::vector<char> v(strlen(p?p:"(null)")+256);snprintf(v.data(),v.size(),(q+c).c_str(),p?p:"(null)");o+=v.data();continue;}else if(c=='p')n=snprintf(b,sizeof b,"%p",va_arg(a,void*));else{fprintf(stderr,"[fnd] 没见过的格式 %s\n",t.c_str());abort();}
  o.append(b,n);}
 return mk(o);}
@implementation NSString
+(instancetype)stringWithFormat:(NSString*)f,...{va_list a;va_start(a,f);NSString *r=fmt(f,a);va_end(a);return r;}+(instancetype)stringWithUTF8String:(const char*)s{return s?mk(s):nil;}+(instancetype)string{return @"";}
+(instancetype)stringWithContentsOfFile:(NSString*)p encoding:(NSStringEncoding)e error:(NSError**)r{NSData *d=[NSData dataWithContentsOfFile:p];return d?mk(std::string((const char*)d.bytes,d.length)):nil;}
-(const char*)UTF8String{return "";}-(const char*)fileSystemRepresentation{return self.UTF8String;}-(NSUInteger)length{return ulen(self.UTF8String);}-(unichar)characterAtIndex:(NSUInteger)i{const char *p=self.UTF8String;const auto w=u16(std::string(p+at8(p,i),std::min<size_t>(8,strlen(p+at8(p,i)))));return w.empty()?0:w[0];}-(NSString*)description{return self;}
-(int)intValue{return atoi(self.UTF8String);}-(NSInteger)integerValue{return atoll(self.UTF8String);}-(float)floatValue{return atof(self.UTF8String);}-(double)doubleValue{return atof(self.UTF8String);}-(BOOL)boolValue{const char *s=self.UTF8String;return *s=='Y'||*s=='y'||*s=='t'||*s=='T'||atoi(s);}
-(BOOL)isEqualToString:(NSString*)o{return o&&!strcmp(self.UTF8String,o.UTF8String);}-(BOOL)isEqual:(id)o{return o==self||([o isKindOfClass:[NSString class]]&&[self isEqualToString:o]);}-(NSUInteger)hash{return std::hash<std::string>()(S(self));}
-(BOOL)hasPrefix:(NSString*)o{return S(self).rfind(S(o),0)==0;}-(BOOL)hasSuffix:(NSString*)o{const auto a=S(self),b=S(o);return a.size()>=b.size()&&!a.compare(a.size()-b.size(),b.size(),b);}-(BOOL)containsString:(NSString*)o{return S(self).find(S(o))!=std::string::npos;}
-(NSString*)stringByAppendingString:(NSString*)o{return mk(S(self)+S(o));}-(NSString*)stringByAppendingFormat:(NSString*)f,...{va_list a;va_start(a,f);NSString *r=fmt(f,a);va_end(a);return mk(S(self)+S(r));}-(NSString*)stringByAppendingPathComponent:(NSString*)o{auto a=S(self);if(a.empty())return o;if(a.back()!='/')a+='/';return mk(a+S(o));}
-(NSString*)stringByReplacingOccurrencesOfString:(NSString*)x withString:(NSString*)y{auto a=S(self);const auto f=S(x),t=S(y);if(f.empty())return self;for(size_t i=0;(i=a.find(f,i))!=a.npos;i+=t.size())a.replace(i,f.size(),t);return mk(a);}
-(NSArray*)componentsSeparatedByString:(NSString*)x{const auto a=S(self),f=S(x);NSMutableArray *r=[NSMutableArray new];size_t i=0,j;while((j=a.find(f,i))!=a.npos){[r addObject:mk(a.substr(i,j-i))];i=j+f.size();}[r addObject:mk(a.substr(i))];return r;}
static std::string lower(std::string a,int up){for(char &c:a)c=up?toupper((unsigned char)c):tolower((unsigned char)c);return a;}-(NSString*)lowercaseString{return mk(lower(S(self),0));}-(NSString*)uppercaseString{return mk(lower(S(self),1));}
-(NSString*)lastPathComponent{auto a=S(self);while(a.size()>1&&a.back()=='/')a.pop_back();const auto k=a.rfind('/');return mk(k==a.npos||a.size()==1?a:a.substr(k+1));}-(NSString*)pathExtension{auto a=S(self.lastPathComponent);const auto i=a.rfind('.');return i==a.npos?@"":mk(a.substr(i+1));}-(NSString*)stringByDeletingPathExtension{auto a=S(self);const auto i=a.rfind('.'),j=a.rfind('/');return i==a.npos||(j!=a.npos&&i<j)?self:mk(a.substr(0,i));}-(NSString*)stringByDeletingLastPathComponent{auto a=S(self);const auto i=a.rfind('/');return i==a.npos?@"":mk(a.substr(0,i));}
-(NSString*)stringByStandardizingPath{const bool abs=[self hasPrefix:@"/"];std::vector<std::string> v;for(NSString *q in [self componentsSeparatedByString:@"/"]){const auto p=S(q);if(p.empty()||p==".")continue;if(p==".."&&!v.empty()&&v.back()!="..")v.pop_back();else v.push_back(p);}std::string o=abs?"/":"";for(size_t i=0;i<v.size();i++)o+=(i?"/":"")+v[i];return mk(o);}
-(BOOL)writeToFile:(NSString*)p atomically:(BOOL)a encoding:(NSStringEncoding)e error:(NSError**)r{const auto s=S(self);return [[NSData dataWithBytes:s.data() length:s.size()] writeToFile:p atomically:a];}
@end
@implementation Str -(const char*)UTF8String{return s.c_str();}@end
@interface NSConstantString:NSString{@public uint32_t flags,len,size,hash_;const char *data;}@end      // 编译器直接摆进程序里的那种：英文是一字节一个，带中文的是 UTF-16
@implementation NSConstantString
-(const char*)UTF8String{if((flags&3)!=2)return data;static std::mutex g;static std::unordered_map<const void*,std::string> *all=new std::unordered_map<const void*,std::string>;std::lock_guard<std::mutex> l(g);auto &s=(*all)[data];if(s.empty()&&len)s=utf8((const char16_t*)data,len);return s.c_str();}
@end
@interface TinyStr:NSString @end                          // 八个字母以内的，编译器塞在指针里
@implementation TinyStr
+(void)load{objc_registerSmallObjectClass_np(self,4);}
-(const char*)UTF8String{const uint64_t v=(uint64_t)(__bridge void*)self;const unsigned n=v>>3&31;static thread_local char ring[64][16];static thread_local unsigned at;char *b=ring[at++&63];for(unsigned i=0;i<n;i++)b[i]=char(v>>(57-7*i)&127);b[n]=0;return b;}
-(Class)class{return [TinyStr class];}
@end
@implementation NSNumber{@public double d;long long i;BOOL real,flag;}
static NSNumber *ni(long long v){NSNumber *n=[NSNumber new];n->i=v;n->d=double(v);return n;}static NSNumber *nd(double v){NSNumber *n=[NSNumber new];n->d=v;n->i=(long long)v;n->real=YES;return n;}
#define NI(n,t) +(instancetype)numberWith##n:(t)v{return ni((long long)v);}
NI(Int,int)NI(UnsignedInt,unsigned)NI(Long,long)NI(UnsignedLong,unsigned long)NI(LongLong,long long)NI(UnsignedLongLong,unsigned long long)NI(Integer,NSInteger)NI(UnsignedInteger,NSUInteger)+(instancetype)numberWithBool:(BOOL)v{NSNumber *n=ni(v!=0);n->flag=YES;return n;}NI(Char,char)NI(UnsignedChar,unsigned char)NI(Short,short)NI(UnsignedShort,unsigned short)+(instancetype)numberWithFloat:(float)v{return nd(v);}+(instancetype)numberWithDouble:(double)v{return nd(v);}
-(int)intValue{return (int)i;}-(unsigned)unsignedIntValue{return (unsigned)i;}-(NSInteger)integerValue{return i;}-(NSUInteger)unsignedIntegerValue{return i;}-(unsigned long long)unsignedLongLongValue{return i;}-(float)floatValue{return d;}-(double)doubleValue{return d;}-(BOOL)boolValue{return d!=0;}
-(BOOL)isEqual:(id)o{return [o isKindOfClass:[NSNumber class]]&&((NSNumber*)o)->d==d&&((NSNumber*)o)->i==i;}-(NSUInteger)hash{return std::hash<double>()(d);}-(NSString*)description{return real?[NSString stringWithFormat:@"%g",d]:[NSString stringWithFormat:@"%lld",i];}
@end
// ---------- 装东西的 ----------
#define WALK(V) -(unsigned long)countByEnumeratingWithState:(NSFastEnumerationState*)s objects:(id __unsafe_unretained*)b count:(unsigned long)n{static unsigned long still;s->mutationsPtr=&still;s->itemsPtr=b;unsigned long k=0;for(;k<n&&s->state<V;s->state++)b[k++]=[self at__:s->state];return k;}
@implementation NSArray{@public std::vector<id> v;}
+(instancetype)array{return [self new];}+(instancetype)arrayWithObjects:(const id[])o count:(NSUInteger)n{NSArray *a=[self new];a->v.assign(o,o+n);return a;}-(NSUInteger)count{return v.size();}-(id)firstObject{return v.empty()?nil:v.front();}-(id)lastObject{return v.empty()?nil:v.back();}
-(id)objectAtIndex:(NSUInteger)i{if(i>=v.size()){fprintf(stderr,"[fnd] 数组越界 %llu/%zu\n",i,v.size());abort();}return v[i];}-(id)objectAtIndexedSubscript:(NSUInteger)i{return [self objectAtIndex:i];}-(BOOL)containsObject:(id)o{for(id x:v)if([x isEqual:o])return YES;return NO;}-(id)at__:(size_t)i{return v[i];}WALK(v.size())
-(id)copy{NSArray *a=[NSArray new];a->v=v;return a;}
@end
@implementation NSMutableArray -(void)addObject:(id)o{v.push_back(o);}-(void)removeObject:(id)o{for(size_t i=0;i<v.size();)if([v[i] isEqual:o])v.erase(v.begin()+i);else i++;}-(void)removeAllObjects{v.clear();}-(void)removeObjectAtIndex:(NSUInteger)i{v.erase(v.begin()+i);}-(void)setObject:(id)o atIndexedSubscript:(NSUInteger)i{if(i==v.size())v.push_back(o);else v[i]=o;}@end
struct HK{size_t operator()(id k)const{return [k hash];}};struct EK{bool operator()(id a,id b)const{return a==b||[a isEqual:b];}};
@implementation NSDictionary{@public std::unordered_map<id,id,HK,EK> m;}
+(instancetype)dictionary{return [self new];}+(instancetype)dictionaryWithObjects:(const id[])o forKeys:(const id[])k count:(NSUInteger)n{NSDictionary *d=[self new];for(NSUInteger i=0;i<n;i++)d->m[k[i]]=o[i];return d;}-(NSUInteger)count{return m.size();}-(NSArray*)allKeys{NSMutableArray *a=[NSMutableArray new];for(auto &e:m)[a addObject:e.first];return a;}
-(id)objectForKey:(id)k{auto i=m.find(k);return i==m.end()?nil:i->second;}-(id)objectForKeyedSubscript:(id)k{return [self objectForKey:k];}
-(unsigned long)countByEnumeratingWithState:(NSFastEnumerationState*)s objects:(id __unsafe_unretained*)b count:(unsigned long)n{static unsigned long still;s->mutationsPtr=&still;s->itemsPtr=b;unsigned long k=0;size_t i=0;for(auto &e:m){if(i++<s->state)continue;if(k==n)break;b[k++]=e.first;}s->state+=k;return k;}
@end
@implementation NSMutableDictionary -(void)setObject:(id)o forKey:(id)k{m[k]=o;}-(void)setObject:(id)o forKeyedSubscript:(id)k{if(o)m[k]=o;else m.erase(k);}-(void)removeObjectForKey:(id)k{m.erase(k);}-(void)removeAllObjects{m.clear();}@end
@implementation NSSet{@public std::vector<id> v;}+(instancetype)set{return [self new];}-(NSUInteger)count{return v.size();}-(BOOL)containsObject:(id)o{for(id x:v)if([x isEqual:o])return YES;return NO;}-(id)at__:(size_t)i{return v[i];}WALK(v.size())@end
@implementation NSMutableSet -(void)addObject:(id)o{if(![self containsObject:o])v.push_back(o);}-(void)removeObject:(id)o{for(size_t i=0;i<v.size();i++)if([v[i] isEqual:o]){v.erase(v.begin()+i);return;}}-(void)removeAllObjects{v.clear();}@end
struct WeakBox{__weak id w;__strong id s;bool weak;id get()const{return weak?w:s;}};static WeakBox box(id x,bool w){WeakBox b;b.weak=w;if(w)b.w=x;else b.s=x;return b;}
@implementation NSMapTable{std::vector<std::pair<WeakBox,WeakBox>> v;bool wk,wv;}
static NSMapTable *mt(bool a,bool b){NSMapTable *t=[NSMapTable new];t->wk=a;t->wv=b;return t;}+(instancetype)strongToWeakObjectsMapTable{return mt(0,1);}+(instancetype)weakToStrongObjectsMapTable{return mt(1,0);}+(instancetype)strongToStrongObjectsMapTable{return mt(0,0);}
-(void)sweep{for(size_t i=0;i<v.size();)if(!v[i].first.get()||!v[i].second.get()){std::swap(v[i],v.back());v.pop_back();}else i++;}
-(id)objectForKey:(id)k{for(auto &e:v){id a=e.first.get();if(a==k||[a isEqual:k])return e.second.get();}return nil;}-(void)setObject:(id)o forKey:(id)k{[self sweep];for(auto &e:v){id a=e.first.get();if(a==k||[a isEqual:k]){e.second=box(o,wv);return;}}v.push_back({box(k,wk),box(o,wv)});}-(void)removeObjectForKey:(id)k{for(size_t i=0;i<v.size();i++)if(EK()(v[i].first.get(),k)){v.erase(v.begin()+i);return;}}
-(NSArray*)keyEnumerator{NSMutableArray *a=[NSMutableArray new];for(auto &e:v)if(id k=e.first.get();k&&e.second.get())[a addObject:k];return a;}-(NSUInteger)count{[self sweep];return v.size();}
@end
// ---------- 文件 ----------
@implementation NSData{@public std::vector<uint8_t> own;void *p;size_t n;void(^drop)(void*,NSUInteger);}
static NSData *dm(Class c,std::vector<uint8_t> v){NSData *d=[c new];d->own=std::move(v);d->p=d->own.data();d->n=d->own.size();return d;}
static NSData *mapped(Class c,NSString *p);+(instancetype)dataWithContentsOfFile:(NSString*)p{if(self==[NSData class]){struct stat z;if(!w_stat(p.fileSystemRepresentation,&z)&&z.st_size>=1<<20)if(NSData *d=mapped(self,p))return d;}const int f=open(p.fileSystemRepresentation,O_RDONLY|O_CLOEXEC);struct stat q;if(f<0||fstat(f,&q)){if(f>=0)close(f);return nil;}std::vector<uint8_t> v(q.st_size);size_t k=0;for(int64_t r;k<v.size()&&(r=pread(f,v.data()+k,v.size()-k,k))>0;)k+=r;close(f);v.resize(k);return dm(self,std::move(v));}
+(instancetype)dataWithContentsOfFile:(NSString*)p options:(NSUInteger)o error:(NSError**)e{NSData *d=nil;struct stat z;if(o&NSDataReadingMappedIfSafe&&self==[NSData class]&&!w_stat(p.fileSystemRepresentation,&z)&&z.st_size>=1<<14)d=mapped(self,p);if(!d)d=[self dataWithContentsOfFile:p];if(!d&&e)*e=[NSError say:[NSString stringWithFormat:@"打不开 %@",p]];return d;}
+(instancetype)dataWithBytes:(const void*)p length:(NSUInteger)n{return dm(self,std::vector<uint8_t>((const uint8_t*)p,(const uint8_t*)p+n));}-(instancetype)initWithBytesNoCopy:(void*)q length:(NSUInteger)k deallocator:(void(^)(void*,NSUInteger))d{p=q;n=k;drop=d;return self;}-(void)dealloc{if(drop)drop(p,n);}
-(const void*)bytes{return p;}-(void*)mutableBytes{return p;}-(NSUInteger)length{return n;}-(BOOL)writeToFile:(NSString*)q atomically:(BOOL)a{FILE *f=fopen(q.fileSystemRepresentation,"wb");if(!f)return NO;const size_t k=fwrite(p,1,n,f);return !fclose(f)&&k==n;}
@end

@implementation NSError{NSString *t;NSInteger c;NSString *dom;NSDictionary *inf;}+(instancetype)say:(NSString*)s{NSError *e=[self new];e->t=s;return e;}+(instancetype)errorWithDomain:(NSString*)d code:(NSInteger)k userInfo:(NSDictionary*)u{NSError *e=[self new];e->dom=d;e->c=k;e->inf=u;e->t=u[NSLocalizedDescriptionKey]?:[NSString stringWithFormat:@"%@ %lld",d,k];return e;}-(NSInteger)code{return c;}-(NSString*)domain{return dom;}-(NSDictionary*)userInfo{return inf;}-(NSString*)localizedDescription{return t;}-(NSString*)description{return t;}@end
@implementation NSURL{NSString *t;}+(instancetype)fileURLWithPath:(NSString*)p{NSURL *u=[self new];u->t=[p copy];return u;}+(instancetype)fileURLWithPath:(NSString*)p isDirectory:(BOOL)d{return [self fileURLWithPath:p];}-(instancetype)initFileURLWithPath:(NSString*)p{t=[p copy];return self;}+(instancetype)URLWithString:(NSString*)s{return [self fileURLWithPath:[s hasPrefix:@"file://"]?[s substringFromIndex:7]:s];}-(NSString*)path{return t;}-(NSString*)absoluteString{return t;}-(NSString*)lastPathComponent{return t.lastPathComponent;}-(NSString*)pathExtension{return t.pathExtension;}-(const char*)fileSystemRepresentation{return t.UTF8String;}-(NSURL*)URLByAppendingPathComponent:(NSString*)s{return [NSURL fileURLWithPath:[t stringByAppendingPathComponent:s]];}-(NSURL*)URLByDeletingLastPathComponent{return [NSURL fileURLWithPath:t.stringByDeletingLastPathComponent];}-(NSString*)description{return t;}-(BOOL)isEqual:(id)o{return [o isKindOfClass:NSURL.class]&&[t isEqualToString:((NSURL*)o)->t];}-(NSUInteger)hash{return t.hash;}@end
@implementation NSFileManager
+(NSFileManager*)defaultManager{static NSFileManager *m;static dispatch_once_t o;dispatch_once(&o,^{m=[NSFileManager new];});return m;}-(NSString*)currentDirectoryPath{char b[2048];getcwd(b,sizeof b);std::string s=b;for(char &c:s)if(c=='\\')c='/';return mk(s);}
-(BOOL)fileExistsAtPath:(NSString*)p{struct stat s;return !w_stat(p.fileSystemRepresentation,&s);}-(NSArray*)contentsOfDirectoryAtPath:(NSString*)p error:(NSError**)e{DIR *d=opendir(p.fileSystemRepresentation);if(!d)return nil;NSMutableArray *a=[NSMutableArray new];for(struct dirent *x;(x=readdir(d));)if(strcmp(x->d_name,".")&&strcmp(x->d_name,".."))[a addObject:mk(x->d_name)];closedir(d);return a;}
-(BOOL)removeItemAtPath:(NSString*)p error:(NSError**)e{return !remove(p.fileSystemRepresentation);}      // 只删文件，目录不删
-(BOOL)createDirectoryAtPath:(NSString*)p withIntermediateDirectories:(BOOL)i attributes:(id)a error:(NSError**)e{const auto s=S(p);for(size_t k=1;k<=s.size();k++)if(k==s.size()||s[k]=='/')mkdir(s.substr(0,k).c_str(),0755);return [self fileExistsAtPath:p];}
@end
struct Json{const char *p,*e;void ws(){while(p<e&&strchr(" \t\r\n",*p))p++;}
 std::string str(){std::string o;p++;while(p<e&&*p!='"'){if(*p!='\\'){o+=*p++;continue;}p++;const char c=*p++;if(c=='n')o+='\n';else if(c=='t')o+='\t';else if(c=='r')o+='\r';else if(c=='u'){char16_t u[2];int n=1;u[0]=strtoul(std::string(p,4).c_str(),0,16);p+=4;if(u[0]>=0xd800&&u[0]<0xdc00&&p[0]=='\\'){u[1]=strtoul(std::string(p+2,4).c_str(),0,16);p+=6;n=2;}o+=utf8(u,n);}else o+=c;}p++;return o;}
 id val(){ws();if(p>=e)return nil;if(*p=='{'){p++;NSMutableDictionary *d=[NSMutableDictionary new];for(ws();p<e&&*p!='}';ws()){NSString *k=mk(str());ws();p++;id v=val();if(v)d[k]=v;ws();if(*p==',')p++,ws();}p++;return d;}if(*p=='['){p++;NSMutableArray *a=[NSMutableArray new];for(ws();p<e&&*p!=']';ws()){id v=val();if(v)[a addObject:v];ws();if(*p==',')p++;}p++;return a;}
  if(*p=='"')return mk(str());if(*p=='t'){p+=4;return [NSNumber numberWithBool:YES];}if(*p=='f'){p+=5;return [NSNumber numberWithBool:NO];}if(*p=='n'){p+=4;return [NSNull null];}const char *q=p;while(p<e&&strchr("+-0123456789.eE",*p))p++;const std::string s(q,p);if(p==q){p=e;return nil;}return s.find_first_of(".eE")==s.npos?ni(atoll(s.c_str())):nd(atof(s.c_str()));}};
@implementation NSJSONSerialization +(id)JSONObjectWithData:(NSData*)d options:(NSUInteger)o error:(NSError**)e{if(!d)return nil;Json j{(const char*)d.bytes,(const char*)d.bytes+d.length};return j.val();}@end
// ---------- 线程、通知、杂 ----------
#include "fnd_more.inc"
void NSLog(NSString *f,...){va_list a;va_start(a,f);NSString *s=fmt(f,a);va_end(a);fprintf(stderr,"%s\n",s.UTF8String);}
NSString *NSTemporaryDirectory(void){char b[1100];confstr(1,b,sizeof b);return mk(b);}double CACurrentMediaTime(void){return clock_gettime_nsec_np(1)*1e-9;}
extern "C" void __objc_exec_class(void *m){}                // 运行库自己那几个 .m 是按旧格式编的，里头没有类，登记可以略过
