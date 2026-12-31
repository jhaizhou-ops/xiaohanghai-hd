// 玩家要搬进搬出的几样：找资源包、认资源包、出存档备份、收存档备份、出日志。五个平台都用这一份，说的话也一样（交接/玩家找文件.md）。
// 只碰文件，不碰界面：弹窗、选文件、分享、要权限，各平台自己做。路径都是 UTF-8。都可以放在后台线程上跑，别放画面那条。
//   找包  hunt()     认包  look()，给玩家看的话 say()
//   备份  pack()     认备份  peek()     恢复  restore()，装好放在旁边，下回开机 settle() 才换上
//   日志  logs()，正文从 box.h 来
// 回来的 S 叫 no 的，空就是成了，不空就是给玩家看的一句话。
#pragma once
#include <CommonCrypto/CommonDigest.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <functional>
#include <set>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif
namespace Carry{
using S=std::string;using Files=std::vector<std::pair<S,S>>;      // 名字、内容

// ==================== 小工具 ====================
inline uint32_t u16(const void *q){const uint8_t *p=(const uint8_t*)q;return p[0]|p[1]<<8;}
inline uint32_t u32(const void *q){return u16(q)|u16((const uint8_t*)q+2)<<16;}
inline bool ends(const S &s,const char *t){const size_t n=strlen(t);return s.size()>=n&&!strcasecmp(s.c_str()+s.size()-n,t);}
inline bool starts(const S &s,const char *t){return !s.compare(0,strlen(t),t);}
inline S leaf(const S &p){const size_t k=p.find_last_of("/\\");return k==S::npos?p:p.substr(k+1);}
inline S sha(const S &b){uint8_t h[32];CC_SHA256_CTX c;CC_SHA256_Init(&c);CC_SHA256_Update(&c,b.data(),(CC_LONG)b.size());CC_SHA256_Final(h,&c);S s;char t[3];for(int i=0;i<32;i++){snprintf(t,3,"%02x",h[i]);s+=t;}return s;}
inline std::vector<S> cut(const S &s,char c){std::vector<S> v;for(size_t a=0;a<=s.size();){const size_t b=std::min(s.find(c,a),s.size());v.push_back(s.substr(a,b-a));a=b+1;}return v;}
inline std::vector<S> list(const S &dir){std::vector<S> v;if(DIR *d=opendir(dir.c_str())){while(dirent *e=readdir(d)){const S n=e->d_name;if(n!="."&&n!="..")v.push_back(n);}closedir(d);}std::sort(v.begin(),v.end());return v;}
inline bool isdir(const S &p){struct stat s;return !stat(p.c_str(),&s)&&S_ISDIR(s.st_mode);}
inline bool slurp(const S &f,S &to,int64_t most=256<<20){
    const int fd=open(f.c_str(),O_RDONLY|O_BINARY|O_CLOEXEC);struct stat s;if(fd<0)return false;if(fstat(fd,&s)||s.st_size>most){close(fd);return false;}
    to.resize((size_t)s.st_size);size_t at=0;while(at<to.size()){const auto n=read(fd,&to[at],(unsigned)(to.size()-at));if(n<0&&errno==EINTR)continue;if(n<=0)break;at+=(size_t)n;}close(fd);return at==to.size();}
inline bool spill(const S &f,const S &what){             // 写完落盘才算
    const int fd=open(f.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_BINARY|O_CLOEXEC,0644);if(fd<0)return false;size_t at=0;while(at<what.size()){const auto n=write(fd,what.data()+at,(unsigned)(what.size()-at));if(n<0&&errno==EINTR)continue;if(n<=0)break;at+=(size_t)n;}
    const bool ok=at==what.size()&&!fsync(fd);return !close(fd)&&ok;}
inline void firm(const S &dir){const int d=open(dir.c_str(),O_RDONLY|O_CLOEXEC);if(d>=0){fsync(d);close(d);}}      // 夹子落盘；Windows 上夹子打不开，也用不着
inline void wipe(const S &p){struct stat s;if(lstat(p.c_str(),&s))return;if(S_ISDIR(s.st_mode)){for(auto &n:list(p))wipe(p+"/"+n);rmdir(p.c_str());}else unlink(p.c_str());}
inline bool make(const S &dir){for(size_t k=1;k!=S::npos;){k=dir.find('/',k+1);mkdir(dir.substr(0,k).c_str(),0755);}return isdir(dir);}
inline S stamp(time_t t){struct tm *m=localtime(&t);char b[24];return m&&strftime(b,sizeof b,"%Y%m%d-%H%M",m)?S(b):S("0");}

// ==================== 一、资源包 ====================
struct Need{int version=-1;S sum;};                        // 这版游戏要第几版、那版 res.tsv 的 SHA-256。app 的 game/res.txt 头一行
enum Kind{
    GOOD,        // 就是它，可以导入
    OPENED,      // 解压开的夹子，也可以直接导入；path 是放着 res.tsv 的那一层
    HALF,        // 没下完
    AWAY,        // 还在网盘里，这台设备上只有个占位
    NESTED,      // 外面又套了一层压缩包
    OTHER,       // 是资源包，版号不对
    TORN,        // 解压开的夹子，少了文件
    BROKEN,      // 是这一版，坏了
    SHUT,        // 打不开
    BUSY,        // 别的程序占着
    DISK,        // 读到一半读不出来
    ALIEN};      // 不相干的文件
struct Look{Kind kind=ALIEN;int version=0;int64_t size=0;S path;bool ours=false;S file;};      // ours：看得出是我们的（内容认得，或者名字里写着）。file：坏的是里头哪一个，写在页面上，玩家截图就看得见
using Read=std::function<int64_t(void *to,int64_t at,size_t n)>;      // 从第 at 个字节起读 n 个，回读到几个；这一段读不了回 -1（安卓从网盘来的只能从头往后读，末尾就回 -1）
inline bool halfway(const S &n){for(const char *t:{".download",".crdownload",".downloading",".part",".partial",".tmp",".aria2",".td",".xltd",".opdownload",".!ut",".baiduyun.p.downloading"})if(ends(n,t))return true;return false;}
inline bool named(const S &n){for(const char *t:{"资源包","hailu","HAILU"})if(n.find(t)!=S::npos)return true;return false;}
// 翻夹子时，这个名字、这么大的文件值不值得打开看：名字像我们的，或者有 64 MB 以上。不能给路径的平台（安卓的“选文件夹”）自己列，用它挑，挑中的再交给 look()
inline bool worth(const S &name,int64_t size){return named(leaf(name))||size>=(64<<20);}
// 清单对不对：GOOD、OTHER、BROKEN、ALIEN；all 是里头所有文件加起来多大
inline Kind judge(const S &tsv,const Need &need,int &version,int64_t &all){
    const auto h=cut(tsv.substr(0,tsv.find('\n')),'\t');if(h.size()<5||h[0]!="hailu")return ALIEN;version=atoi(h[2].c_str());all=strtoll(h[4].c_str(),0,10);
    return version!=need.version||h[1]!="1"?OTHER:sha(tsv)!=need.sum?BROKEN:GOOD;}
// 认一个文件，只看内容，名字只用来分辨没下完和占位。len 不知道就给 -1
inline Look look(const Read &r,int64_t len,const S &name,const Need &need){
    Look L;L.size=len;L.path=name;const S n=leaf(name);L.ours=named(n);const bool late=halfway(n);auto say=[&](Kind k){L.kind=k;return L;};
    if(n[0]=='.'&&ends(n,".icloud"))return say(AWAY);if(!len)return say(late||L.ours?HALF:ALIEN);
    uint8_t h[30];const int64_t got=r(h,0,30);if(got<0)return say(SHUT);if(got<30)return say(late?HALF:ALIEN);
    // 头一个文件叫什么
    const bool zip=u32(h)==0x04034b50;S first;if(zip){first.resize(std::min<uint32_t>(u16(h+26),1024));if(r(&first[0],30,first.size())!=(int64_t)first.size())return say(late?HALF:SHUT);}
    uint8_t e[22]={0};const bool tail=len>=22&&r(e,len-22,22)==22,whole=tail&&u32(e)==0x06054b50&&int64_t(u32(e+16))+u32(e+12)+22==len;
    if(first=="res.tsv"){
        const uint32_t z=u32(h+22);if(z<16||z>(64u<<20))return say(L.ours?BROKEN:ALIEN);S tsv(z,0);if(r(&tsv[0],30+7+u16(h+28),z)!=(int64_t)z){L.ours=true;return say(HALF);}
        int64_t all=0;const Kind k=judge(tsv,need,L.version,all);if(k==ALIEN)return say(k);L.ours=true;if(k!=GOOD)return say(k==BROKEN&&late?HALF:k);
        if(whole||(!tail&&(len<0||len>=all)))return say(GOOD);      // 末尾读不了的，导入时逐个核
        return say(len<all||late||u32(e)!=0x06054b50?HALF:BROKEN);}      // 末尾的记号没有：短了一截，或者下载软件先把大小占好、末尾还是一片零，都是没下完
    // 压缩包里头套着
    static const uint8_t rar[]={'R','a','r','!',0x1a,7},seven[]={'7','z',0xbc,0xaf,0x27,0x1c};
    if(!memcmp(h,rar,6)||!memcmp(h,seven,6))return say(L.ours?(late?HALF:NESTED):ALIEN);
    if(zip){auto mine=[](const S &p){const S q=leaf(p);return ends(q,".hailu")||q=="res.tsv";};bool in=mine(first)||named(first);
        if(!in&&tail&&u32(e)==0x06054b50&&u32(e+12)<(8u<<20)){S d(u32(e+12),0);if(r(&d[0],u32(e+16),d.size())==(int64_t)d.size())for(size_t p=0;p+46<=d.size()&&u32(&d[p])==0x02014b50&&!in;){const uint32_t a=u16(&d[p+28]);if(p+46+a>d.size())break;in=mine(d.substr(p+46,a));p+=46+a+u16(&d[p+30])+u16(&d[p+32]);}}
        if(in){L.ours=true;return say(late||(tail&&u32(e)!=0x06054b50)?HALF:NESTED);}}
    return say(late&&L.ours?HALF:L.ours&&len>(1<<30)&&!u32(h)?HALF:ALIEN);}
// 认一个夹子：里头这一层有 res.tsv，就是有人把资源包解压开了
inline Look opened(const S &dir,const Need &need){
    Look L;L.path=dir;S tsv;if(!slurp(dir+"/res.tsv",tsv,64<<20))return L;int64_t all=0;L.kind=judge(tsv,need,L.version,all);L.ours=L.kind!=ALIEN;L.size=all;if(L.kind!=GOOD)return L;
    const auto T=cut(tsv,'\n');for(size_t i=1;i<T.size();i++){if(T[i].empty())continue;const auto c=cut(T[i],'\t');struct stat s;if(c.size()!=3||stat((dir+"/"+c[2]).c_str(),&s)||int64_t(s.st_size)!=strtoll(c[1].c_str(),0,10)){L.kind=TORN;return L;}}
    L.kind=OPENED;return L;}
inline Look look(const S &path,const Need &need){          // 本机上的一个文件或夹子
    if(isdir(path))return opened(path,need);Look L;L.path=path;L.ours=named(leaf(path));L.kind=SHUT;struct stat s;if(stat(path.c_str(),&s))return L;L.size=s.st_size;
#ifdef SF_DATALESS
    if(s.st_flags&SF_DATALESS){L.kind=AWAY;return L;}      // iCloud 里还没取下来的，一读就会卡着等下载
#elif defined _WIN32
    {wchar_t w[1100];const DWORD a=MultiByteToWideChar(CP_UTF8,0,path.c_str(),-1,w,1100)?GetFileAttributesW(w):0;if(a!=INVALID_FILE_ATTRIBUTES&&a&(0x1000|0x40000|0x400000)){L.kind=AWAY;return L;}}      // OneDrive 这类：不在本机、一开就下、一读就下
#endif
    const int fd=open(path.c_str(),O_RDONLY|O_BINARY|O_CLOEXEC);
#ifdef _WIN32
    if(fd<0&&(_doserrno==ERROR_SHARING_VIOLATION||_doserrno==ERROR_LOCK_VIOLATION))L.kind=BUSY;
#endif
    if(fd<0)return L;bool io=false;L=look([fd,&io](void *to,int64_t at,size_t n)->int64_t{size_t k=0;while(k<n){const auto g=pread(fd,(char*)to+k,n-k,at+(int64_t)k);if(g<0&&errno==EINTR)continue;if(g<0){io=true;return -1;}if(!g)break;k+=(size_t)g;}return (int64_t)k;},s.st_size,path,need);close(fd);if(io)L.kind=DISK;return L;}
// 往里找到底。roots 按先后，一层一层往下；找到能导入的马上回来。seconds 到点就停；going 每进一个夹子问一声（给玩家看找到哪儿了），回 false 就不找了
// 回来的都是我们的，能用的在前；空的就是没找到
struct Hunt{std::vector<S> roots;int depth=32;double seconds=30;std::function<bool(const S &dir)> going;};
inline std::vector<Look> hunt(const Hunt &h,const Need &need){
    std::vector<Look> found;std::set<std::pair<uint64_t,uint64_t>> been;struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);std::vector<std::pair<S,int>> todo;for(auto &r:h.roots)todo.push_back({r,0});
    auto rank=[&]{std::stable_sort(found.begin(),found.end(),[](const Look &x,const Look &y){return x.kind<y.kind;});};
    for(size_t i=0;i<todo.size();i++){const auto [dir,deep]=todo[i];struct stat s;if(stat(dir.c_str(),&s)||(s.st_ino&&!been.insert({uint64_t(s.st_dev),uint64_t(s.st_ino)}).second))continue;
        clock_gettime(CLOCK_MONOTONIC,&b);if(double(b.tv_sec-a.tv_sec)+1e-9*double(b.tv_nsec-a.tv_nsec)>h.seconds||(h.going&&!h.going(dir)))break;
        const auto L=list(dir);if(std::binary_search(L.begin(),L.end(),S("res.tsv"))){Look x=opened(dir,need);if(x.ours){found.push_back(x);if(x.kind==OPENED){rank();return found;}continue;}}
        for(auto &n:L){const S p=dir+"/"+n;if(lstat(p.c_str(),&s)||S_ISLNK(s.st_mode))continue;
            if(S_ISDIR(s.st_mode)){if(n[0]!='.'&&n[0]!='$'&&!ends(n,".app")&&!ends(n,".photoslibrary")&&deep<h.depth)todo.push_back({p,deep+1});if(!ends(n,".download"))continue;}      // Safari 没下完的是个叫 .download 的夹子，东西在里头，照样进去看
            if(!S_ISREG(s.st_mode)||!worth(n,s.st_size))continue;Look x=look(p,need);if(!x.ours||x.kind==ALIEN)continue;found.push_back(x);if(x.kind==GOOD){rank();return found;}}}
    rank();return found;}
inline S say(const Look &L,const Need &need){               // 给玩家看的。能导入的回空
    const S v=std::to_string(L.version),w=std::to_string(need.version);
    switch(L.kind){
        case GOOD:case OPENED:return "";
        case HALF:return "这个资源包还没下载完整。等它下载完再来选，要是早就停了，请重新下载一次。";
        case AWAY:return "这个资源包还在网盘里，没有取到这台设备上。先到网盘里把它下载到本机，再回来选。";
        case NESTED:return "资源包外面还套着一层压缩包。先把它解压，再选里头的资源包。";
        case OTHER:return L.version>need.version?"这是第 "+v+" 版资源包，这个游戏还只认第 "+w+" 版。请先更新游戏。":"这是第 "+v+" 版资源包，现在的游戏要用第 "+w+" 版。";
        case TORN:return "这个夹子是资源包解压出来的，可是里头少了文件。请重新解压一次，或者直接选没解压的资源包。";
        case BROKEN:return L.file.empty()?"这份资源包坏了，请重新下载一次。":"资源包里有一处坏了（"+L.file+"）。请重新下载一次。";
        case BUSY:return "资源包正被别的程序占着。先退出网盘或者下载软件，再选一次。";
        case DISK:return "资源包读到一半读不出来了，放它的地方可能有问题。把它拷到别处，再选一次。";
        case SHUT:return "打不开这个文件，请重新选一次。";
        default:return "这个文件不是《小航海时代》的资源包。资源包约 2.9 GB，下载时的名字是“小航海时代-资源包-"+w+"”。";}}
inline S nothing(const Need &need){return "这里没有找到资源包。要用的是第 "+std::to_string(need.version)+" 版，约 2.9 GB，请选它所在的夹子，或者直接选那个文件。";}      // 翻完一个夹子，什么也没有

// ==================== 二、压缩包（只存不压，备份和日志用） ====================
inline uint32_t crc(const S &b){static uint32_t T[256];if(!T[1])for(uint32_t i=0;i<256;i++){uint32_t c=i;for(int k=0;k<8;k++)c=c&1?0xedb88320u^c>>1:c>>1;T[i]=c;}uint32_t c=~0u;for(uint8_t x:b)c=T[(c^x)&255]^c>>8;return ~c;}
inline S zip(const Files &F,time_t when){
    S o,d;auto p2=[](S &s,uint32_t v){s+=char(v);s+=char(v>>8);};auto p4=[&](S &s,uint32_t v){p2(s,v&65535);p2(s,v>>16);};struct tm *m=localtime(&when);const uint32_t clock=m?m->tm_hour<<11|m->tm_min<<5|m->tm_sec/2:0,day=m?(m->tm_year-80)<<9|(m->tm_mon+1)<<5|m->tm_mday:33;
    for(auto &f:F){const S &n=f.first,&b=f.second;const uint32_t at=(uint32_t)o.size(),c=crc(b);auto same=[&](S &s){p2(s,20);p2(s,0x800);p2(s,0);p2(s,clock);p2(s,day);p4(s,c);p4(s,(uint32_t)b.size());p4(s,(uint32_t)b.size());p2(s,(uint32_t)n.size());p2(s,0);};      // 0x800：名字是 UTF-8
        p4(o,0x04034b50);same(o);o+=n;o+=b;p4(d,0x02014b50);p2(d,20);same(d);p2(d,0);p2(d,0);p2(d,0);p4(d,0);p4(d,at);d+=n;}
    const uint32_t at=(uint32_t)o.size();o+=d;p4(o,0x06054b50);p4(o,0);p2(o,(uint32_t)F.size());p2(o,(uint32_t)F.size());p4(o,(uint32_t)d.size());p4(o,at);p2(o,0);return o;}
inline bool unzip(const S &z,Files &F){                    // 只认自己出的那种：没压过、没有附注
    if(z.size()<22)return false;const char *e=&z[z.size()-22];if(u32(e)!=0x06054b50||size_t(u32(e+16))+u32(e+12)+22!=z.size())return false;size_t p=u32(e+16);const size_t end=z.size()-22;
    for(uint32_t i=u16(e+10);i--;){if(p+46>end||u32(&z[p])!=0x02014b50||u16(&z[p+10]))return false;const size_t n=u32(&z[p+24]),a=u16(&z[p+28]),at=u32(&z[p+42]);if(p+46+a>end||at+30>z.size()||u32(&z[at])!=0x04034b50)return false;
        const size_t b=at+30+u16(&z[at+26])+u16(&z[at+28]);if(b+n>z.size())return false;F.push_back({z.substr(p+46,a),z.substr(b,n)});p+=46+a+u16(&z[p+30])+u16(&z[p+32]);}
    return true;}
inline S put(const S &dir,const S &name,const S &bytes){    // 先写在旁边，好了才换名；回空是没写成
    if(!make(dir))return "";const S to=dir+"/"+name,t=dir+"/."+name+".part";if(!spill(t,bytes)||rename(t.c_str(),to.c_str())){const int why=errno;unlink(t.c_str());errno=why;return "";}firm(dir);return to;}
inline S full(){return errno==ENOSPC||errno==EDQUOT?"空间不够，没能写下来。请腾出一点空间再试。":"没能写下来，请再试一次。";}

// ==================== 三、存档备份 ====================
// voyage 是正在用的那个夹子（环境变量 SEA_VOYAGE）。装走的只有这几样：voyage、voyage.port、save/ 里的（原版的格子和跟着它的小账）、save.homeport/ 里的（大本营的账）。
// 压缩包里头一个文件是清单 save.tsv，后头各样照 voyage 底下的相对路径放，一字不改。清单的样子见 交接/玩家找文件.md
inline bool plain(const S &n){if(n.empty()||n[0]=='.'||n.size()>64||ends(n,".new")||ends(n,".part"))return false;for(char c:n)if(!isalnum((unsigned char)c)&&!strchr("._-",c))return false;return true;}
inline bool kept(const S &p){if(p=="voyage"||p=="voyage.port")return true;for(const char *d:{"save/","save.homeport/"})if(starts(p,d))return plain(p.substr(strlen(d)));return false;}
inline Files gather(const S &voyage,S &mark){               // mark：名字、大小、时刻连成一串。前后两回一样，中间就没人动过
    Files F;mark="";std::vector<S> N={"voyage","voyage.port"};for(const char *d:{"save","save.homeport"})for(auto &n:list(voyage+"/"+d))if(plain(n))N.push_back(S(d)+"/"+n);
    for(auto &n:N){struct stat s;if(stat((voyage+"/"+n).c_str(),&s)||!S_ISREG(s.st_mode))continue;
#if defined __APPLE__
        const int64_t t=s.st_mtimespec.tv_sec*1000000000ll+s.st_mtimespec.tv_nsec;
#elif defined _WIN32
        const int64_t t=s.st_mtime;
#else
        const int64_t t=s.st_mtim.tv_sec*1000000000ll+s.st_mtim.tv_nsec;
#endif
        mark+=n+" "+std::to_string(int64_t(s.st_size))+" "+std::to_string(t)+"\n";F.push_back({n,""});}
    return F;}
struct Bag{S no,path;bool same=false,none=false;time_t when=0;S from;int slots=0;S hero;int day=0;time_t saved=0;};      // 最后三样说里头最新的那一格：主角叫什么（国标码，各平台自己转）、游戏里第几日、几时存的
// 备份：出在哪、是不是没变化没出、是不是压根没有存档、哪天的、从哪个平台来（“iPhone 0.1”这样）、里头几格存档（照载入页数：自动存的两个 tc_ 文件是一份）
static constexpr const char *NONE="还没有存档，没有可以备份的。";
inline S bagged(const S &voyage,const S &who,time_t now,S &body,S &no){      // 装成一个压缩包，回它的字节。body：清单去掉头一行，认得出有没有变化
    Files F;S mark,after;bool ok=false;for(int k=0;k<8&&!ok;k++){if(k)usleep(60000);F=gather(voyage,mark);ok=true;for(auto &[n,b]:F)if(!slurp(voyage+"/"+n,b,64<<20))ok=false;gather(voyage,after);ok=ok&&mark==after;}      // 存档是整夹对调的，正撞上就重来
    if(!ok){no="正在存档，没能备份。请过一会儿再试。";return "";}if(std::none_of(F.begin(),F.end(),[](auto &f){return starts(f.first,"save/")&&f.first.find("_slot")!=S::npos;})){no=NONE;return "";}
    int64_t all=0;body="";for(auto &[n,b]:F){all+=(int64_t)b.size();body+=sha(b)+"\t"+std::to_string(b.size())+"\t"+n+"\n";}
    F.insert(F.begin(),{"save.tsv","hailu-save\t1\t"+std::to_string(F.size())+"\t"+std::to_string(all)+"\t"+std::to_string((long long)now)+"\t"+who+"\n"+body});return zip(F,now);}
static constexpr const char *BAG="小航海时代存档-",*BEFORE="-恢复前",*SELF="-自动",*KEPT=".hlsave";      // 备份不用 .zip 收尾：iPhone 的“文件”一点就替人解压开，进不了游戏。里头还是普通的 zip，2026-12-26 以前出的 .zip 照收
// 夹子里这些名字，哪几份该删。只清自动留的：最新的一份留着，再往前四个玩过的日子各留那天最后一份；恢复之前自动留的另算，留两份。玩家自己按的、改过名的、拷来的一律不碰
inline std::vector<S> stale(std::vector<S> L){
    std::sort(L.rbegin(),L.rend());std::set<S> days;int before=0;const size_t k=strlen(BAG);std::vector<S> out;
    for(auto &n:L){if(!starts(n,BAG)||n.size()<k+17)continue;const S mid=n.substr(k,13);S tail=n.substr(k+13);const char *e=ends(tail,KEPT)?KEPT:ends(tail,".zip")?".zip":nullptr;if(!e)continue;tail.resize(tail.size()-strlen(e));if(mid.find_first_not_of("0123456789-")!=S::npos)continue;
        if(tail==BEFORE){if(++before>2)out.push_back(n);}else if(tail==SELF&&(days.size()>=5||!days.insert(mid.substr(0,8)).second))out.push_back(n);}
    return out;}
inline void trim(const S &dir){for(auto &n:stale(list(dir)))unlink((dir+"/"+n).c_str());}
// 出一份备份到 to。who：“平台 版本”。force：玩家自己按的，没变化也出，留到玩家自己删；自动的不给，和上一份一样就不出（same），名字带“-自动”，多了会清
inline Bag pack(const S &voyage,const S &to,const S &who,bool force,const char *tail=nullptr){
    Bag B;B.when=time(nullptr);B.from=who;S body,was;const S z=bagged(voyage,who,B.when,body,B.no),note=voyage+".bag",mark=sha(body);if(!B.no.empty()){B.none=B.no==NONE;return B;}
    if(!force&&slurp(note,was)&&was==mark){B.same=true;return B;}
    B.path=put(to,BAG+stamp(B.when)+(tail?tail:force?"":SELF)+KEPT,z);if(B.path.empty()){B.no=full();return B;}spill(note,mark);trim(to);return B;}
// 原存档一格：0x20 主角号（0 拉斐尔 1 赫德拉姆 2 莉露 3 李华梅 4 佐伯 5 伍丁 6 蒂雅），0x30 名，0x58 姓，0x78 存的时刻（秒），0x100 游戏日期（一天 48 格）。只读，认玩家用
inline void tell(const S &b,Bag &B){if(b.size()<0x104)return;const time_t t=(time_t)(u32(&b[0x78])|uint64_t(u32(&b[0x7c]))<<32);if(B.saved&&t<=B.saved)return;auto word=[&](size_t at,size_t n){const S w=b.substr(at,n);return w.substr(0,w.find('\0'));};const S name=word(0x30,40),family=word(0x58,24);const uint32_t who=u32(&b[0x20]);B.saved=t;B.hero=who==3||who==4?family+name:name+(name.empty()||family.empty()?"":"\xa1\xa4")+family;      // 东方人姓在前、不加点；中间那两个字节是国标的“·”
    B.day=int(u32(&b[0x100])/48)+1;}
// 认一份备份，不动任何东西。解压开的夹子也认（Safari 和“文件”会替人解压）
inline Bag peek(const S &from,Files &F){
    Bag B;B.path=from;const S odd="这个文件不是《小航海时代》的存档备份。备份的名字是“小航海时代存档-”加日期。",bad="这份存档备份坏了，没有恢复。请换一份。";S z,tsv;Files R;const bool dir=isdir(from);F.clear();
    if(dir){if(!slurp(from+"/save.tsv",tsv)){B.no=odd;return B;}}
    else{if(!slurp(from,z)){B.no="打不开这个文件，请重新选一次。";return B;}if(z.size()<4||u32(&z[0])!=0x04034b50){B.no=odd;return B;}if(z.compare(30,8,"save.tsv")){B.no=odd;return B;}if(!unzip(z,R)||R.empty()||R[0].first!="save.tsv"){B.no=bad;return B;}tsv=R[0].second;}
    const auto T=cut(tsv,'\n');const auto h=cut(T[0],'\t');if(h.size()<6||h[0]!="hailu-save"){B.no=odd;return B;}if(h[1]!="1"){B.no="这份存档备份是更新的版本出的，请先更新游戏。";return B;}B.when=(time_t)strtoll(h[4].c_str(),0,10);B.from=h[5];
    std::set<S> seen;bool self=false;for(size_t i=1;i<T.size();i++){if(T[i].empty())continue;const auto c=cut(T[i],'\t');S b;if(c.size()!=3||!kept(c[2])||!seen.insert(c[2]).second){B.no=bad;return B;}
        if(dir){if(!slurp(from+"/"+c[2],b,64<<20)){B.no=bad;return B;}}else{auto q=std::find_if(R.begin(),R.end(),[&](auto &r){return r.first==c[2];});if(q==R.end()){B.no=bad;return B;}b=q->second;}
        if(std::to_string(b.size())!=c[1]||sha(b)!=c[0]){B.no=bad;return B;}if(c[2].find("_slot")!=S::npos){const bool tc=c[2].find("tc_slot")!=S::npos;B.slots+=!(tc&&self);self|=tc;tell(b,B);}F.push_back({c[2],b});}
    if(std::to_string(F.size())!=h[2]||!B.slots)B.no=bad;return B;}
// 夹子里现有的备份，新的在前。每份都整个核过，坏的不列。放在后台线程
inline std::vector<Bag> bags(const S &dir){std::vector<Bag> v;for(auto &n:list(dir)){Files F;if(n[0]=='.')continue;Bag b=peek(dir+"/"+n,F);if(b.no.empty())v.push_back(b);}std::stable_sort(v.begin(),v.end(),[](const Bag &a,const Bag &b){return a.when>b.when;});return v;}
// 恢复：先认，再把手上的备份一份到 to，再解到 voyage 旁边。正在用的一个字节不动，要等 settle() 才换上。
// 游戏已经开起来了，就请玩家重开（原程序手里还拿着旧账，当场换会被它写回去）；还在导入页、没开游戏的，接着叫 settle() 就行
inline Bag restore(const S &from,const S &voyage,const S &to,const S &who){
    Files F;Bag B=peek(from,F);if(!B.no.empty())return B;const Bag was=pack(voyage,to,who,true,BEFORE);if(!was.no.empty()&&!was.none){B.no="手上的存档没能先备份一份，所以没有恢复。"+was.no;return B;}
    const S in=voyage+".in",part=in+".part";wipe(part);wipe(in);bool ok=make(part);for(const char *d:{"/save","/save.homeport"})ok=ok&&make(part+d);
    for(auto &[n,b]:F)ok=ok&&spill(part+"/"+n,b);for(const char *d:{"/save","/save.homeport",""})firm(part+d);if(!ok||rename(part.c_str(),in.c_str())){B.no=full();wipe(part);return B;}firm(in.substr(0,in.rfind('/')));return B;}
// 换上以后收拾旧夹：存档那几样整个作废（voyage、voyage.port、save、旁边 save. 开头的副本、锁和账），别的都是跟着这台机器走的，搬进新夹，不丢
inline void finish(const S &old,const S &voyage){for(auto &n:list(old)){struct stat s;const bool ours=n=="save"||starts(n,"save.")||n=="voyage"||n=="voyage.new"||starts(n,"voyage.port");if(!ours&&lstat((voyage+"/"+n).c_str(),&s))rename((old+"/"+n).c_str(),(voyage+"/"+n).c_str());}firm(voyage);wipe(old);}
// 开机最早的地方叫，在谁碰存档之前。有装好等着的就换上，回 true；断在哪一步，下回接着换，不会半新半旧
// 装好以后、重开以前，游戏还开着，再怎么存都是写旧夹，盖不到等着的这份
inline bool settle(const S &voyage){
    const S in=voyage+".in",old=voyage+".old";wipe(in+".part");const bool wait=isdir(in);
    if(isdir(voyage)){const int fd=open((voyage+"/save.lock").c_str(),O_RDWR|O_CLOEXEC);const bool busy=(wait||isdir(old))&&fd>=0&&flock(fd,LOCK_EX|LOCK_NB)&&errno==EWOULDBLOCK;if(fd>=0)close(fd);if(busy)return false;      // 另一个窗口正开着这份存档
        if(isdir(old))finish(old,voyage);if(!wait)return false;if(rename(voyage.c_str(),old.c_str()))return false;}
    if(!wait){if(isdir(old))rename(old.c_str(),voyage.c_str());return false;}
    if(rename(in.c_str(),voyage.c_str())){rename(old.c_str(),voyage.c_str());return false;}
    firm(voyage.substr(0,voyage.rfind('/')));unlink((voyage+".bag").c_str());if(isdir(old))finish(old,voyage);return true;}

// ==================== 四、日志 ====================
// 日志由 box.h 落盘，用户名也是它抹的。pages：box::pages() 那几篇。装成一个文件放进 to，拿去分享
inline Bag logs(const Files &pages,const S &to){Bag B;B.when=time(nullptr);if(pages.empty()){B.no="还没有日志。";return B;}B.path=put(to,"小航海时代日志-"+stamp(B.when)+".zip",zip(pages,B.when));if(B.path.empty())B.no=full();return B;}
}
