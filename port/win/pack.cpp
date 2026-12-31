// 素材分两处：盘上 game/ 里有的用盘上的；没有，再看资源包；res.txt 点了名不要的，当它不存在。
// 资源包整个映射进来，里头一样都不压缩，要哪份就是哪一段。这里接管标准库读文件的几个口子（game.py 链接时的 --wrap）；mmap、pread、w_stat、opendir 是我们自己写的，它们来问 pack_ 开头那几个。
// 开着的包里的文件给一个假号（HELD 起），只认这里接管了的那几样读法。
#include "pack.h"
#include <CommonCrypto/CommonDigest.h>
#include <windows.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using std::string;using std::string_view;
extern "C"{int __real_open(const char*,int,...);int __real_close(int);int __real_read(int,void*,unsigned);int __real_access(const char*,int);int __real_fstat64(int,struct _stat64*);FILE *__real_fopen(const char*,const char*);}
PackNeed pack_need;
namespace{
struct Span{const uint8_t *at;size_t n;string file;};      // 包里的一段；file 不空的是解压开的夹子里那一份
typedef std::vector<std::pair<string,bool>> Names;
struct Shelf{std::unordered_map<string,Span> file;std::unordered_map<string,Names> dir;const uint8_t *view=nullptr;size_t size=0;~Shelf(){if(view)UnmapViewOfFile(view);}};      // 接上的那个从不放
std::atomic<const Shelf*> S;string home,cwd;std::unordered_set<string> mine,drop;std::unordered_set<string> folders;      // mine：盘上有的；folders：盘上有的夹子
constexpr int HELD=0x50000000,MOST=4096;struct Open{const Span *s=nullptr;int64_t at=0;};Open held[MOST];std::mutex gate;
wchar_t *wide(const string &s,std::unique_ptr<wchar_t[]> &b){const int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,0,0);b.reset(new wchar_t[n]);MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,b.get(),n);return b.get();}
string narrow(const wchar_t *w){char b[2048];return WideCharToMultiByte(CP_UTF8,0,w,-1,b,sizeof b,0,0)?b:"";}
char low(char c){return c=='\\'?'/':c>='A'&&c<='Z'?c+32:c;}
// 路径 → 素材夹里的名字。不在素材夹里回 false
bool inside(const char *p,string &o,bool *turned=nullptr){
 if(!p||!*p||home.empty())return false;string s=p;for(char &c:s)if(c=='\\')c='/';if(s[0]!='/'&&!(s.size()>1&&s[1]==':'))s=cwd+"/"+s;
 std::vector<string_view> w;const string_view v=s;for(size_t i=0;i<v.size();){while(i<v.size()&&v[i]=='/')i++;const size_t j=std::min(v.find('/',i),v.size());const auto x=v.substr(i,j-i);i=j;if(x.empty()||x==".")continue;if(x==".."){if(w.size()>1)w.pop_back();}else w.push_back(x);}
 string t;t.reserve(s.size());for(auto x:w){if(!t.empty())t+='/';t+=x;}if(t.size()<home.size()||(t.size()>home.size()&&t[home.size()]!='/'))return false;for(size_t i=0;i<home.size();i++)if(low(t[i])!=low(home[i]))return false;      // 盘符大小写两种写法都有
 o=t.size()>home.size()?t.substr(home.size()+1):"";
 static const char *const A[][2]={{"main/coasts/sailing/bin","main/coasts/sailing/build/bin"},{"main/coasts/sailing/model","main/model"},{"main/coasts/sailing/shore","main/coasts/reference/shore"}};      // 源码里的这三个名字，在苹果电脑上是指出去的链接
 for(auto &a:A){const size_t n=strlen(a[0]);if(!o.compare(0,n,a[0])&&(o.size()==n||o[n]=='/')){o=a[1]+o.substr(n);if(turned)*turned=true;break;}}return true;}
// 那三个名字在盘上换成真路径。以前靠开机建目录联接，要往游戏夹子里写，放在 Program Files 就开不起来
const char *route(const char *p,string &b){bool t=false;string k;if(!inside(p,k,&t)||!t)return p;b=home+"/"+k;return b.c_str();}
const Span *find(const char *p){const Shelf *s=S;string k;if(!s||!inside(p,k))return nullptr;auto i=s->file.find(k);return i==s->file.end()?nullptr:&i->second;}
const Names *folder(const char *p){const Shelf *s=S;string k;if(!s||!inside(p,k))return nullptr;auto i=s->dir.find(k);return i==s->dir.end()?nullptr:&i->second;}
uint32_t u32(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}uint32_t u16(const uint8_t *p){return p[0]|p[1]<<8;}
string hex(string_view s){uint8_t g[32];CC_SHA256(s.data(),(CC_LONG)s.size(),g);string o;char b[3];for(int i=0;i<32;i++)snprintf(b,3,"%02x",g[i]),o+=b;return o;}
void walk(const string &at,const string &name){
 std::unique_ptr<wchar_t[]> b;WIN32_FIND_DATAW f;const HANDLE h=FindFirstFileW(wide(at+"/*",b),&f);if(h==INVALID_HANDLE_VALUE)return;folders.insert(name);
 do{if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L"..")||f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)continue;const string n=narrow(f.cFileName),k=name.empty()?n:name+"/"+n;if(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)walk(at+"/"+n,k);else mine.insert(k);}while(FindNextFileW(h,&f));FindClose(h);}
template<class F>void lines(string_view t,F f){for(size_t a=0,k=0;a<t.size();k++){const size_t q=std::min(t.find('\n',a),t.size());if(q>a)f(k,t.substr(a,q-a));a=q+1;}}
bool all(const string &f,string &o){FILE *h=__real_fopen(f.c_str(),"rb");if(!h)return false;char b[65536];size_t n;o.clear();while((n=fread(b,1,sizeof b,h)))o.append(b,n);fclose(h);return true;}
}
bool pack_app(const string &h,const string &c){
 home=h;cwd=c;walk(home,"");string t;if(!all(home+"/res.txt",t))return false;
 lines(t,[&](size_t k,string_view l){if(k)drop.insert(string(l));else{char a[8]="",sum[80]="";int f=0,v=0;if(sscanf(string(l).c_str(),"%7s %d %d %79s",a,&f,&v,sum)==4&&f==1)pack_need={v,sum};}});return pack_need.version>=0;}
namespace{
struct Item{string name,sum;Span at;uint64_t off=0;};      // off：在包里从第几个字节起
struct Shut{HANDLE h=INVALID_HANDLE_VALUE;~Shut(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}};
string where(const wchar_t *p){                             // 放在哪种盘上：“K:/ 固定盘 NTFS”
 wchar_t v[300]=L"",k[64]=L"";GetVolumePathNameW(p,v,300);GetVolumeInformationW(v,0,0,0,0,0,k,64);const UINT t=GetDriveTypeW(v);string s=narrow(v);for(char &c:s)if(c=='\\')c='/';
 return s+(t==DRIVE_FIXED?" 固定盘 ":t==DRIVE_REMOVABLE?" 移动盘 ":t==DRIVE_REMOTE?" 网络盘 ":t==DRIVE_CDROM?" 光盘 ":t==DRIVE_RAMDISK?" 内存盘 ":" 不认得的盘 ")+narrow(k);}
PackWhy opening(DWORD e){return e==ERROR_SHARING_VIOLATION||e==ERROR_LOCK_VIOLATION?PACK_BUSY:PACK_SHUT;}
PackWhy reading(DWORD e){return opening(e)==PACK_BUSY?PACK_BUSY:PACK_DISK;}      // 有的软件不拦着开，锁住里头一段
// 读一个资源包（或解压开的夹子）的清单，逐个找到位置、对上大小。回空是不认，为什么写在 said 里。f：包开着的句柄，映射不上的时候靠它读
std::unique_ptr<Shelf> read(const string &at,std::vector<Item> &V,PackSaid &said,Shut &f){
 auto s=std::make_unique<Shelf>();std::unique_ptr<wchar_t[]> b;const wchar_t *path=wide(at,b);uint64_t size=0;
 auto no=[&](PackWhy w,const string &step,DWORD err=0,string file=""){said.why=w;said.file=file;said.note=step+(err?"，错误 "+std::to_string(err):"")+(size?"，文件 "+std::to_string(size)+" 字节":"")+"，"+where(path);return std::unique_ptr<Shelf>();};
 const DWORD a=GetFileAttributesW(path);if(a==INVALID_FILE_ATTRIBUTES)return no(PACK_SHUT,"找不到了",GetLastError());string list;struct At{uint64_t off,n;};std::unordered_map<string,At> in;const bool loose=a&FILE_ATTRIBUTE_DIRECTORY;
 if(loose){if(!all(at+"/res.tsv",list))return no(PACK_TORN,"夹子里的清单打不开",GetLastError(),"res.tsv");}
 else{
  // 三样共享都给：下载软件、网盘常常下完了还攥着写句柄，少给一样就开不了（32 号）
  f.h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(f.h==INVALID_HANDLE_VALUE){const DWORD e=GetLastError();return no(opening(e),"打不开",e);}
  LARGE_INTEGER z{};if(!GetFileSizeEx(f.h,&z)){const DWORD e=GetLastError();return no(PACK_DISK,"问不出大小",e);}size=z.QuadPart;if(size<=22)return no(PACK_CUT,"太小了");
  const char *t=getenv("PACK_NOMAP");const HANDLE m=t&&at.find(t)!=at.npos?(SetLastError(ERROR_NOT_SUPPORTED),HANDLE(0)):CreateFileMappingW(f.h,0,PAGE_READONLY,0,0,0);s->view=m?(const uint8_t*)MapViewOfFile(m,FILE_MAP_READ,0,0,0):nullptr;s->size=size;      // PACK_NOMAP：走查用，路径里有这几个字的当成映射不上
  if(!s->view){said.piecemeal=true;fprintf(stderr,"[资源包] 映射不上（错误 %lu，%s），改成一段段读\n",GetLastError(),where(path).c_str());}if(m)CloseHandle(m);
  DWORD err=0;auto grab=[&](uint64_t o,void *to,size_t n){if(o+n>size||o+n<o){err=0;return false;}      // 盘坏了，直接碰映射会整个停机；这么抄会好好地说读不了
   if(s->view){size_t g=0;if(ReadProcessMemory(GetCurrentProcess(),s->view+o,to,n,&g)&&g==n)return true;err=GetLastError();return false;}
   for(size_t k=0;k<n;){OVERLAPPED v={};v.Offset=DWORD(o+k);v.OffsetHigh=DWORD((o+k)>>32);DWORD g=0;if(!ReadFile(f.h,(char*)to+k,DWORD(std::min<size_t>(n-k,1u<<26)),&g,&v)||!g){err=GetLastError();return false;}k+=g;}return true;};
  uint8_t e[22];if(!grab(size-22,e,22))return no(reading(err),"读不出末尾",err);const uint64_t dir=u32(e+16),len=u32(e+12);if(u32(e)!=0x06054b50||dir+len+22!=size)return no(PACK_CUT,u32(e)==0x06054b50?"大小不对，照末尾该是 "+std::to_string(dir+len+22):"末尾不是资源包的末尾");
  string d(len,0);if(!grab(dir,&d[0],len))return no(reading(err),"读不出目录",err);
  for(size_t p=0;p<d.size();){const uint8_t *q=(const uint8_t*)&d[p];if(p+46>d.size()||u32(q)!=0x02014b50||u16(q+10)||p+46+u16(q+28)>d.size())return no(PACK_BAD,"目录第 "+std::to_string(in.size()+1)+" 条不对",0,"目录");
   string n((const char*)q+46,u16(q+28));uint8_t h[30];const uint64_t k=u32(q+42);if(k+30>size)return no(PACK_BAD,"目录里的位置不对",0,n);if(!grab(k,h,30))return no(reading(err),"读不出文件头",err,n);const uint64_t o=k+30+u16(h+26)+u16(h+28);if(o+u32(q+24)>size)return no(PACK_BAD,"目录里的大小不对",0,n);
   in[std::move(n)]={o,u32(q+24)};p+=46+u16(q+28)+u16(q+30)+u16(q+32);}
  auto r=in.find("res.tsv");if(r==in.end())return no(PACK_BAD,"没有清单",0,"res.tsv");list.resize(r->second.n);if(!grab(r->second.off,&list[0],list.size()))return no(reading(err),"读不出清单",err,"res.tsv");}
 if(hex(list)!=pack_need.sum)return no(loose?PACK_TORN:PACK_BAD,"清单不对",0,"res.tsv");string lost,why;
 lines(list,[&](size_t k,string_view l){if(!k||!lost.empty())return;const size_t q=l.find('\t',65);if(q==l.npos){lost="res.tsv";why="清单里有一行认不得";return;}Item x{string(l.substr(q+1)),string(l.substr(0,64)),{}};const size_t z=strtoull(string(l.substr(65,q-65)).c_str(),0,10);
  if(!loose){auto i=in.find(x.name);if(i==in.end()||i->second.n!=z){lost=x.name;why=i==in.end()?"目录里没有它":"目录里它是 "+std::to_string(i->second.n)+"，该是 "+std::to_string(z);return;}x.off=i->second.off;x.at={s->view?s->view+x.off:nullptr,z,""};}
  else{x.at={nullptr,z,at+"/"+x.name};std::unique_ptr<wchar_t[]> c;WIN32_FILE_ATTRIBUTE_DATA d;if(!GetFileAttributesExW(wide(x.at.file,c),GetFileExInfoStandard,&d)||(uint64_t(d.nFileSizeHigh)<<32|d.nFileSizeLow)!=z){lost=x.name;why="夹子里没有它，或者大小不对";return;}}
  V.push_back(std::move(x));});
 return lost.empty()?std::move(s):no(loose?PACK_TORN:PACK_BAD,why,0,lost);}
}
// 内容不对，又正有别的程序开着它写：是还没下完，不是坏了
static PackSaid late(const string &at,PackSaid s){
 if(s.why!=PACK_BAD)return s;std::unique_ptr<wchar_t[]> b;const HANDLE h=CreateFileW(wide(at,b),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);else if(GetLastError()==ERROR_SHARING_VIOLATION)s.why=PACK_CUT,s.note+="，别的程序正开着它写";return s;}
PackSaid pack_check(const string &at,std::atomic<float> *done){
 std::vector<Item> V;PackSaid said;Shut f;const auto s=read(at,V,said,f);if(!s)return late(at,said);uint64_t all=0;for(auto &x:V)all+=x.at.n;std::sort(V.begin(),V.end(),[](const Item &a,const Item &b){return a.off!=b.off?a.off<b.off:a.name<b.name;});      // 照在盘上的先后读
 std::unique_ptr<wchar_t[]> pb;const string disk="，"+where(wide(at,pb));std::atomic<size_t> i{0};std::atomic<uint64_t> got{0};std::mutex g;std::vector<std::thread> T;
 for(unsigned k=0;k<std::min(8u,std::max(2u,std::thread::hardware_concurrency()/2));k++)T.emplace_back([&]{std::vector<uint8_t> b(1<<20);for(size_t q;(q=i++)<V.size();){{std::lock_guard<std::mutex> l(g);if(said.why)return;}const Item &x=V[q];CC_SHA256_CTX c;CC_SHA256_Init(&c);size_t n=0;DWORD err=0;
   HANDLE h=f.h;Shut own;if(x.at.file.size()){std::unique_ptr<wchar_t[]> w;h=own.h=CreateFileW(wide(x.at.file,w),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(h==INVALID_HANDLE_VALUE)err=GetLastError();}const bool opened=h!=INVALID_HANDLE_VALUE;
   while(opened&&n<x.at.n){size_t m=std::min(b.size(),x.at.n-n);if(x.at.at){if(!ReadProcessMemory(GetCurrentProcess(),x.at.at+n,b.data(),m,&m)||!m){err=GetLastError();break;}}else{OVERLAPPED v={};const uint64_t o=x.off+n;v.Offset=DWORD(o);v.OffsetHigh=DWORD(o>>32);DWORD r=0;if(!ReadFile(h,b.data(),DWORD(m),&r,&v)||!r){err=GetLastError();break;}m=r;}CC_SHA256_Update(&c,b.data(),(CC_LONG)m);n+=m;got+=m;if(done)*done=float(double(got)/all);}
   uint8_t d[32];CC_SHA256_Final(d,&c);char o[65];for(int j=0;j<32;j++)snprintf(o+2*j,3,"%02x",d[j]);if(n==x.at.n&&x.sum==o)continue;std::lock_guard<std::mutex> l(g);if(said.why)return;
   said.why=!opened?opening(err):n<x.at.n?reading(err):PACK_BAD;said.file=x.name;said.note=(!opened?"打不开它，错误 "+std::to_string(err):n<x.at.n?"读到第 "+std::to_string(n)+" 个字节读不下去，错误 "+std::to_string(err):"指纹不对，在包里第 "+std::to_string(x.off)+" 个字节起、"+std::to_string(x.at.n)+" 字节")+disk;}});
 for(auto &t:T)t.join();return late(at,said);}
bool pack_mount(const string &at,PackSaid *to){
 std::vector<Item> V;PackSaid said;Shut f;auto s=read(at,V,said,f);if(s&&said.piecemeal)said.why=PACK_MAP;if(to)*to=said;if(!s||said.piecemeal){fprintf(stderr,"[资源包] 接不上：%s %s\n",said.note.c_str(),said.file.c_str());return false;}for(auto &x:V)if(!mine.count(x.name)&&!drop.count(x.name))s->file[x.name]=std::move(x.at);
 std::unordered_set<string> seen;for(auto &x:s->file){string p=x.first;for(bool leaf=true;;leaf=false){if(!leaf&&!seen.insert(p).second)break;const size_t q=p.rfind('/');const string up=q==p.npos?"":p.substr(0,q);if(leaf||!folders.count(p))s->dir[up].push_back({p.substr(q==p.npos?0:q+1),!leaf});else s->dir[up];if(up.empty())break;p=up;}}
 fprintf(stderr,"[素材] 盘上 %zu 个，资源包里 %zu 个（%s）\n",mine.size(),s->file.size(),at.c_str());S=s.release();return true;}
extern "C"{
const char *pack_route(const char *p,char *o,size_t n){string b;const char *r=route(p,b);if(r==p)return p;snprintf(o,n,"%s",r);return o;}
static void fill(void *st,const Span *f){struct _stat64 *s=(struct _stat64*)st;memset(s,0,sizeof *s);s->st_mode=f?_S_IFREG|0644:_S_IFDIR|0755;s->st_nlink=1;if(f)s->st_size=f->n;s->st_mtime=1767225600;}      // 包里的时刻一律是 2026-01-01，和打包时写的一样
static const Open *open_of(int fd){return fd>=HELD&&fd<HELD+MOST&&held[fd-HELD].s?&held[fd-HELD]:nullptr;}
int pack_stat(const char *p,void *st){if(auto *f=find(p)){fill(st,f);return 1;}string k;if(folder(p)&&inside(p,k)&&!folders.count(k)){fill(st,nullptr);return 1;}return 0;}
const void *pack_view(int fd,size_t *n){auto *o=open_of(fd);if(!o)return nullptr;*n=o->s->n;return o->s->at;}
int pack_ours(const void *p){const Shelf *s=S;return s&&s->view&&(const uint8_t*)p>=s->view&&(const uint8_t*)p<s->view+s->size;}
int pack_ready(const void *p,size_t n){static thread_local char b[1<<16];for(size_t k=0;k<n;){size_t g=0;const size_t m=std::min(n-k,sizeof b);if(!ReadProcessMemory(GetCurrentProcess(),(const char*)p+k,b,m,&g)||!g){const int e=int(GetLastError());static std::atomic<int> said{0};if(said++<20)fprintf(stderr,"[读盘] 映着的一段读不出：在包里第 %zu 个字节起、%zu 字节，读到第 %zu 个，错误 %d\n",S&&pack_ours(p)?size_t((const uint8_t*)p-S.load()->view):size_t(0),n,k,e);return e?e:-1;}k+=g;}return 0;}      // 见 main/pack/pack.h
const char *pack_list(const char *d,int i,int *isdir){auto *n=folder(d);if(!n||i>=(int)n->size())return nullptr;*isdir=(*n)[i].second;return (*n)[i].first.c_str();}
const char *pack_real(const char *p,char *o,size_t n){const Span *f=find(p);string k;if(!f&&!folder(p))return nullptr;inside(p,k);if(!f&&folders.count(k))return nullptr;snprintf(o,n,"%s",f&&f->file.size()?f->file.c_str():(home+"/"+k).c_str());return o;}
int __wrap_open(const char *p,int f,...){int m=0;if(f&_O_CREAT){va_list a;va_start(a,f);m=va_arg(a,int);va_end(a);}
 if(!(f&(_O_WRONLY|_O_RDWR)))if(auto *s=find(p)){if(s->file.size())return __real_open(s->file.c_str(),f);std::lock_guard<std::mutex> l(gate);for(int i=0;i<MOST;i++)if(!held[i].s){held[i].at=0;held[i].s=s;return HELD+i;}errno=EMFILE;return -1;}string b;return __real_open(route(p,b),f,m);}
int __wrap_close(int fd){if(open_of(fd)){std::lock_guard<std::mutex> l(gate);held[fd-HELD].s=nullptr;return 0;}return __real_close(fd);}
int __wrap_read(int fd,void *b,unsigned n){if(!open_of(fd))return __real_read(fd,b,n);Open &o=held[fd-HELD];const size_t k=std::min<size_t>(n,o.s->n-std::min<size_t>(o.at,o.s->n));memcpy(b,o.s->at+o.at,k);o.at+=k;return int(k);}
int __wrap_fstat64(int fd,struct _stat64 *s){if(auto *o=open_of(fd)){fill(s,o->s);return 0;}return __real_fstat64(fd,s);}
int __wrap_access(const char *p,int m){struct _stat64 s;if(pack_stat(p,&s)){if(m&2){errno=EROFS;return -1;}return 0;}string b;return __real_access(route(p,b),m);}
// 用 fopen 读包里东西的只有几处小的：抄进一个用完就没的临时文件，系统会尽量留在内存里
FILE *__wrap_fopen(const char *p,const char *m){const Span *f=*m=='r'&&!strchr(m,'+')?find(p):nullptr;string b;if(!f)return __real_fopen(route(p,b),m);if(f->file.size())return __real_fopen(f->file.c_str(),m);
 wchar_t d[MAX_PATH],t[MAX_PATH];GetTempPathW(MAX_PATH,d);if(!GetTempFileNameW(d,L"hlu",0,t)){errno=EACCES;return nullptr;}const HANDLE h=CreateFileW(t,GENERIC_READ|GENERIC_WRITE|DELETE,FILE_SHARE_READ|FILE_SHARE_DELETE,0,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,0);if(h==INVALID_HANDLE_VALUE){errno=EACCES;return nullptr;}
 for(size_t k=0;k<f->n;){DWORD g=0;if(!WriteFile(h,f->at+k,DWORD(std::min<size_t>(f->n-k,1u<<26)),&g,0)||!g){CloseHandle(h);errno=ENOSPC;return nullptr;}k+=g;}LARGE_INTEGER z{};SetFilePointerEx(h,z,0,FILE_BEGIN);fprintf(stderr,"[素材] 抄成临时文件读 %s，%zu 字节\n",p,f->n);
 const int fd=_open_osfhandle((intptr_t)h,_O_RDONLY|_O_BINARY);return fd<0?nullptr:_fdopen(fd,"rb");}
}
