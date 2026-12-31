// 素材分在两处：常改的在安装包里，大的在资源包里（格式见 交接/分包.md）。两边都不解出来，直接在包里读，手机上只占一份。
// 先找安装包，没有再找资源包；安装包里的 res.txt 点名不要的，当它不存在。两个包里的素材都不压缩，一样就是包里连着的一段。这里接管标准库读文件的那十几个口子（gpu.py 链接时的 --wrap）：
// 路径落在素材夹里、包里又有的，换成那一段；别的原样放行。导入在 bring.cpp。
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "parcels.h"
extern "C"{
#define REAL(r,n,...) r __real_##n(__VA_ARGS__);
REAL(int,open,const char*,int,...)REAL(int,close,int)REAL(ssize_t,read,int,void*,size_t)REAL(ssize_t,pread,int,void*,size_t,off_t)REAL(off_t,lseek,int,off_t,int)
REAL(FILE*,fopen,const char*,const char*)REAL(int,stat,const char*,struct stat*)REAL(int,lstat,const char*,struct stat*)REAL(int,fstat,int,struct stat*)REAL(int,fstatat,int,const char*,struct stat*,int)
REAL(int,access,const char*,int)REAL(DIR*,opendir,const char*)REAL(struct dirent*,readdir,DIR*)REAL(int,closedir,DIR*)REAL(int,dirfd,DIR*)REAL(char*,realpath,const char*,char*)
REAL(void*,mmap,void*,size_t,int,int,int,off_t)
}
using std::string;using std::string_view;
namespace{
struct Span{off_t at;size_t n;int box;};                       // box：0 安装包，1 资源包
struct Shelf{string bytes[2],home,also,cwd;std::unordered_map<string,Span> file;std::unordered_map<string,std::vector<std::pair<string,bool>>> dir;struct stat base;};      // file、dir 的名字从素材夹算起，不带头上的斜杠
Shelf *S;                                                  // 开机装好，往后只读。头一次导入完换一份新的，旧的不还：有人可能还拿着里头的名字
struct Open{off_t at=0;size_t n=0;const string *dir=nullptr;};Open held[4096];      // 开着的号：指着安装包的哪一段；或者是哪个夹子。号由系统发，同一刻只有一个主人，不用锁
struct Folder{int magic;const string *name;const std::vector<std::pair<string,bool>> *all;size_t i;int fd;struct dirent e;};enum{MAGIC=0x5ea7a2e};
std::mutex foldGate;std::vector<Folder*> folds;
// 路径 → 素材夹里的名字。不在素材夹里回 false
bool inside(const char *p,string &o){
    if(!S||!p||!*p)return false;string_view s=p,h=S->home;string full;if(s[0]!='/'){full=S->cwd+"/"+p;s=full;}
    if(s.substr(0,S->also.size())==S->also&&(s.size()==S->also.size()||s[S->also.size()]=='/')){string n=S->home+string(s.substr(S->also.size()));full=std::move(n);s=full;}      // 应用自己的夹子有两个叫法：/data/user/0/ 是指向 /data/data/ 的链接，问运行目录得到的是后一个
    if(s.substr(0,h.size())!=h&&s.find("/..")==s.npos)return false;std::vector<string_view> w;
    for(size_t i=0;i<s.size();){while(i<s.size()&&s[i]=='/')i++;const size_t j=std::min(s.find('/',i),s.size());const auto x=s.substr(i,j-i);i=j;if(x.empty()||x==".")continue;if(x==".."){if(w.size())w.pop_back();}else w.push_back(x);}
    string t;for(auto x:w)(t+='/')+=x;if(t.compare(0,h.size(),h)||(t.size()>h.size()&&t[h.size()]!='/'))return false;o=t.size()>h.size()?t.substr(h.size()+1):"";
    // 电脑上这三个是指出去的链接，包里没有链接
    static const char *const A[][2]={{"main/coasts/sailing/bin","main/coasts/sailing/build/bin"},{"main/coasts/sailing/model","main/model"},{"main/coasts/sailing/shore","main/coasts/reference/shore"}};
    for(auto &a:A){const size_t n=strlen(a[0]);if(!o.compare(0,n,a[0])&&(o.size()==n||o[n]=='/')){o=a[1]+o.substr(n);break;}}return true;}
const Span *find(const char *p){string k;if(!inside(p,k))return nullptr;auto i=S->file.find(k);return i==S->file.end()?nullptr:&i->second;}
const std::pair<const string,std::vector<std::pair<string,bool>>> *folder(const char *p){string k;if(!inside(p,k))return nullptr;auto i=S->dir.find(k);return i==S->dir.end()?nullptr:&*i;}
// 权限照平常文件报：开局档是连权限一起抄出去的，报成只读，抄出来的存档夹就写不进
void fill(struct stat *s,const Span *f){*s=S->base;s->st_mode=f?S_IFREG|0644:S_IFDIR|0755;s->st_size=f?f->n:0;s->st_blocks=(s->st_size+511)/512;s->st_ino=f?uint64_t(f->box+1)<<40|f->at:1;s->st_nlink=1;}
bool ours(int fd){return fd>=0&&fd<4096&&(held[fd].at||held[fd].dir);}
int hand(const Span &f){const int fd=__real_open(S->bytes[f.box].c_str(),O_RDONLY|O_CLOEXEC);if(fd<0)return fd;if(fd>=4096){__real_close(fd);errno=EMFILE;return -1;}held[fd]={f.at,f.n,nullptr};__real_lseek(fd,f.at,SEEK_SET);return fd;}
int handDir(const string *name){const int fd=__real_open("/dev/null",O_RDONLY|O_CLOEXEC);if(fd>=4096){__real_close(fd);errno=EMFILE;return -1;}if(fd>=0)held[fd]={0,0,name};return fd;}
Folder *fold(DIR *d){if(!S)return nullptr;std::lock_guard<std::mutex> l(foldGate);auto i=std::find(folds.begin(),folds.end(),(Folder*)d);return i==folds.end()?nullptr:*i;}
uint32_t u32(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}uint32_t u16(const uint8_t *p){return p[0]|p[1]<<8;}
// 把一个包的目录读一遍，prefix 底下每一样在哪都报上来。回 false 是认不得、不完整、有压缩过的，或者目录里的名字和文件自己头上写的对不上
struct Book{const uint8_t *m=nullptr;size_t n=0;struct stat st{};~Book(){if(m)munmap((void*)m,n);}
    bool open(const char *f){const int fd=__real_open(f,O_RDONLY|O_CLOEXEC);if(fd<0)return false;if(!__real_fstat(fd,&st)&&st.st_size>22){void *p=__real_mmap(0,n=st.st_size,PROT_READ,MAP_PRIVATE,fd,0);if(p!=MAP_FAILED)m=(uint8_t*)p;}__real_close(fd);return m;}
    template<class F> bool each(string_view prefix,F f)const{const uint8_t *e=m+n-22;for(int i=0;e>m&&u32(e)!=0x06054b50&&i<65535;i++)e--;if(u32(e)!=0x06054b50||uint64_t(u32(e+12))+u32(e+16)>n)return false;
        for(const uint8_t *p=m+u32(e+16),*z=p+u32(e+12);p+46<=z;p+=46+u16(p+28)+u16(p+30)+u16(p+32)){if(u32(p)!=0x02014b50)return false;const string_view name((const char*)p+46,u16(p+28));if(name.substr(0,prefix.size())!=prefix)continue;
            if(u16(p+10))return false;const uint8_t *h=m+u32(p+42);if(h+30+name.size()>m+n||u32(h)!=0x04034b50||u16(h+26)!=name.size()||memcmp(h+30,name.data(),name.size()))return false;const off_t at=h-m+30+u16(h+26)+u16(h+28);if(at+uint64_t(u32(p+24))>n)return false;f(name.substr(prefix.size()),at,size_t(u32(p+24)));}return true;}};
}
PackNeed pack_need;
string pack_res(const string &dir){return dir+"/"+pack_need.sum.substr(0,16)+".hailu";}
bool pack_whole(const char *f){
    Book b;if(!b.open(f))return false;string_view list;std::unordered_map<string_view,size_t> has;if(!b.each("",[&](string_view k,off_t at,size_t z){if(k=="res.tsv")list={(const char*)b.m+at,z};else has[k]=z;})||list.empty())return false;
    uint8_t g[32];CC_SHA256(list.data(),(CC_LONG)list.size(),g);if(pack_hex(g)!=pack_need.sum)return false;
    size_t n=0;for(size_t a=list.find('\n')+1;a<list.size();n++){const size_t q=std::min(list.find('\n',a),list.size());const string_view l=list.substr(a,q-a);a=q+1;const size_t p=l.find('\t',65);if(p==l.npos)return false;const auto i=has.find(l.substr(p+1));if(i==has.end()||i->second!=strtoull(l.data()+65,0,10))return false;}return n==has.size();}      // 清单上每一样都在、大小都对，也没有多出来的
// 认两个包：安装包里 assets/game/ 底下的，和 res 夹里那一个资源包。home 是素材夹该在的地方，cwd 是程序的运行目录。回 0 安装包里没带素材，1 还缺资源包，2 齐了
int pack_open(const string &apk,const string &res,const string &home,const string &cwd){
    Shelf *s=new Shelf;s->bytes[0]=apk;s->home=home;s->cwd=cwd;{const size_t q=home.rfind('/');char *r=__real_realpath(home.substr(0,q).c_str(),nullptr);s->also=r?r+home.substr(q):home;free(r);}std::unordered_map<string,bool> gone;
    {Book b;if(!b.open(apk.c_str())||!b.each("assets/game/",[&](string_view k,off_t at,size_t z){s->file[string(k)]={at,z,0};})||s->file.empty()){delete s;return 0;}s->base=b.st;
        if(auto i=s->file.find("res.txt");i!=s->file.end()){string_view t((const char*)b.m+i->second.at,i->second.n);for(bool head=true;t.size();head=false){const size_t q=std::min(t.find('\n'),t.size());const string l(t.substr(0,q));t.remove_prefix(std::min(q+1,t.size()));if(!head){if(l.size())gone[l]=true;continue;}
            char k[8]="",sum[80]="";int f=0,v=0;if(sscanf(l.c_str(),"%7s %d %d %79s",k,&f,&v,sum)==4&&f==1)pack_need={v,sum};}}}
    int k=1;if(pack_need.version>=0){Book b;const string f=pack_res(res);s->bytes[1]=f;if(b.open(f.c_str())){const bool ok=pack_whole(f.c_str())&&b.each("",[&](string_view n,off_t at,size_t z){string q(n);if(q!="res.tsv"&&!gone.count(q))s->file.emplace(std::move(q),Span{at,z,1});});if(ok)k=2;}}else k=2;      // 没写配哪个资源包，就是全带在身上
    for(auto &x:s->file){string p=x.first;for(bool leaf=true;;leaf=false){const size_t q=p.rfind('/');string up=q==p.npos?"":p.substr(0,q),me=p.substr(q==p.npos?0:q+1);const bool seen=s->dir.count(up);s->dir[up].push_back({me,!leaf});if(seen||up.empty())break;p=up;}}      // 夹子头一次见才往上挂
    __atomic_store_n(&S,s,__ATOMIC_RELEASE);fprintf(stderr,"[素材] 安装包带 %d 个，%s\n",int(std::count_if(s->file.begin(),s->file.end(),[](auto &x){return !x.second.box;})),k==2?("一共 "+std::to_string(s->file.size())+" 个").c_str():"还没有资源包");return k;}
extern "C"{
int __wrap_open(const char *p,int f,...){
    mode_t m=0;if(f&(O_CREAT|O_TMPFILE)){va_list a;va_start(a,f);m=va_arg(a,int);va_end(a);}
    if((f&O_ACCMODE)==O_RDONLY){if(auto *s=find(p))return hand(*s);if(auto *d=folder(p))return handDir(&d->first);}return __real_open(p,f,m);}
int __wrap_close(int fd){if(ours(fd))held[fd]={};return __real_close(fd);}
ssize_t __wrap_pread(int fd,void *b,size_t n,off_t o){if(!ours(fd))return __real_pread(fd,b,n,o);const Open &h=held[fd];if(o<0){errno=EINVAL;return -1;}if(size_t(o)>=h.n)return 0;return __real_pread(fd,b,std::min(n,h.n-size_t(o)),h.at+o);}
ssize_t __wrap_read(int fd,void *b,size_t n){if(!ours(fd))return __real_read(fd,b,n);const Open &h=held[fd];const off_t o=__real_lseek(fd,0,SEEK_CUR)-h.at;if(size_t(o)>=h.n)return 0;return __real_read(fd,b,std::min(n,h.n-size_t(o)));}
off_t __wrap_lseek(int fd,off_t o,int w){if(!ours(fd))return __real_lseek(fd,o,w);const Open &h=held[fd];const off_t to=w==SEEK_SET?o:w==SEEK_END?off_t(h.n)+o:__real_lseek(fd,0,SEEK_CUR)-h.at+o;if(to<0){errno=EINVAL;return -1;}const off_t r=__real_lseek(fd,h.at+to,SEEK_SET);return r<0?r:to;}
// 大的在包里按 16 K 对齐，直接映射；小的读进一块匿名内存，给的一样是整页
void *__wrap_mmap(void *a,size_t n,int prot,int f,int fd,off_t o){
    if(f&MAP_ANONYMOUS||!ours(fd))return __real_mmap(a,n,prot,f,fd,o);const Open &h=held[fd];const long pg=getpagesize();if(!((h.at+o)%pg))return __real_mmap(a,n,prot,f,fd,h.at+o);
    void *p=__real_mmap(a,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|(f&MAP_FIXED),-1,0);if(p==MAP_FAILED)return p;for(size_t k=0;k<n;){const ssize_t r=__wrap_pread(fd,(char*)p+k,n-k,o+k);if(r<=0)break;k+=r;}if(prot!=(PROT_READ|PROT_WRITE))mprotect(p,n,prot);return p;}
int __wrap_fstat(int fd,struct stat *s){if(!ours(fd))return __real_fstat(fd,s);const Span f{held[fd].at,held[fd].n,0};fill(s,held[fd].dir?nullptr:&f);return 0;}
int __wrap_stat(const char *p,struct stat *s){if(auto *f=find(p)){fill(s,f);return 0;}if(folder(p)){fill(s,nullptr);return 0;}return __real_stat(p,s);}
int __wrap_lstat(const char *p,struct stat *s){if(auto *f=find(p)){fill(s,f);return 0;}if(folder(p)){fill(s,nullptr);return 0;}return __real_lstat(p,s);}
int __wrap_fstatat(int d,const char *p,struct stat *s,int f){if(d>=0&&d<4096&&held[d].dir&&*p!='/')return __wrap_stat((S->home+"/"+*held[d].dir+"/"+p).c_str(),s);return __real_fstatat(d,p,s,f);}
int __wrap_access(const char *p,int m){if(find(p)||folder(p)){if(m&W_OK){errno=EROFS;return -1;}return 0;}return __real_access(p,m);}
char *__wrap_realpath(const char *p,char *o){string k;if(find(p)||folder(p)){inside(p,k);k=S->home+(k.empty()?"":"/"+k);if(!o)return strdup(k.c_str());return strcpy(o,k.c_str());}return __real_realpath(p,o);}
FILE *__wrap_fopen(const char *p,const char *m){
    const Span *f=*m=='r'&&!strchr(m,'+')?find(p):nullptr;if(!f)return __real_fopen(p,m);const int fd=hand(*f);if(fd<0)return nullptr;
    FILE *o=funopen((void*)(intptr_t)fd,[](void *c,char *b,int n){return int(__wrap_read(int(intptr_t(c)),b,n));},nullptr,[](void *c,fpos_t a,int w)->fpos_t{return __wrap_lseek(int(intptr_t(c)),a,w);},[](void *c){return __wrap_close(int(intptr_t(c)));});
    if(!o)__wrap_close(fd);else setvbuf(o,nullptr,_IOFBF,65536);return o;}
DIR *__wrap_opendir(const char *p){auto *d=folder(p);if(!d)return __real_opendir(p);auto *f=new Folder{MAGIC,&d->first,&d->second,0,-1,{}};std::lock_guard<std::mutex> l(foldGate);folds.push_back(f);return (DIR*)f;}
struct dirent *__wrap_readdir(DIR *d){auto *f=fold(d);if(!f)return __real_readdir(d);if(f->i>=f->all->size())return nullptr;auto &x=(*f->all)[f->i++];f->e={};f->e.d_ino=f->i;f->e.d_reclen=sizeof f->e;f->e.d_type=x.second?DT_DIR:DT_REG;strlcpy(f->e.d_name,x.first.c_str(),sizeof f->e.d_name);return &f->e;}
int __wrap_dirfd(DIR *d){auto *f=fold(d);if(!f)return __real_dirfd(d);if(f->fd<0)f->fd=handDir(f->name);return f->fd;}
int __wrap_closedir(DIR *d){auto *f=fold(d);if(!f)return __real_closedir(d);{std::lock_guard<std::mutex> l(foldGate);folds.erase(std::find(folds.begin(),folds.end(),f));}if(f->fd>=0)__wrap_close(f->fd);delete f;return 0;}
}
