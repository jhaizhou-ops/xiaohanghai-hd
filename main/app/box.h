// 日志存成文件：玩家出了事，靠它查。五个平台共用这一份，各家外壳在动别的以前叫一次 box::open，把机型这些告诉它。
// 一回一个夹子，名字是几点开的，留这回和前三回。程序往 stderr、stdout 写的话直接落进文件，不经管道转手：崩掉、被强行关掉，最后一行也在。
// 封顶：一回最多 5 MB。头一段 head.txt 写满 1 MB 就换到 tail-0、tail-1 轮着写，各 2 MB，写满一个就把另一个清空接着写。所以开头和最近的都在，丢的是中间。
// 上回是怎么收场的，看那回夹子里的 state：R 正在玩，A 退到后台，Q 正常退出。下回打开时还是 R、那个进程又不在了，就是没正常退出；手机没电、电脑重启过的不算。
// 给人看的一份走 box::pages：四回各拼成一篇，抹掉电脑用户名。装成一个文件、弹分享是 carry.h 的事。
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#include <share.h>
#include <windows.h>
#else
#include <sys/file.h>
#include <unistd.h>
#endif
extern "C" void box_state(char s);                           // R 回到前台，A 退到后台，Q 要正常退出了。哪条线程都能叫
namespace box{
namespace fs=std::filesystem;
struct Facts{std::string app,pack,device,system,look;};      // app 版本、资源包第几版、机型、系统、画质。没有的空着，那一行不写
struct Page{std::string name,text;};
enum:long long{HEAD=1<<20,TAIL=2<<20};enum{KEEP=4};
struct Self{fs::path root,mine;std::atomic<int> state{-1},part{-1};std::atomic<bool> bad{false};};
inline Self& self(){static Self *s=new Self;return *s;}      // 不拆：退出的时候别的线程还在写
#ifdef _WIN32
inline int make(const fs::path &p,bool fresh){int f=-1;_wsopen_s(&f,p.c_str(),_O_WRONLY|_O_CREAT|_O_APPEND|_O_BINARY|(fresh?_O_TRUNC:0),_SH_DENYNO,_S_IREAD|_S_IWRITE);return f;}
inline int hold(const fs::path &p){int f=-1;_wsopen_s(&f,p.c_str(),_O_RDWR|_O_CREAT|_O_BINARY,_SH_DENYWR,_S_IREAD|_S_IWRITE);return f;}      // 别的进程占着就打不开
inline void point(int f){for(FILE *o:{stderr,stdout}){if(_fileno(o)<0){FILE *q;_wfreopen_s(&q,L"NUL",L"wb",o);}_dup2(f,_fileno(o));}_close(f);}      // 双击打开的没有黑窗口，这两个还没接着东西，先随便接一个
inline void put(int f,char c){_lseek(f,0,SEEK_SET);_write(f,&c,1);}inline void shut(int f){_close(f);}
inline double upFor(){return GetTickCount64()/1e3;}
#else
inline int make(const fs::path &p,bool fresh){return ::open(p.c_str(),O_WRONLY|O_CREAT|O_APPEND|O_CLOEXEC|(fresh?O_TRUNC:0),0644);}
inline int hold(const fs::path &p){const int f=::open(p.c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0644);if(f>=0&&flock(f,LOCK_EX|LOCK_NB)){::close(f);return -1;}return f;}
inline void point(int f){dup2(f,2);dup2(f,1);::close(f);}inline void put(int f,char c){if(pwrite(f,&c,1,0)<0){}}inline void shut(int f){::close(f);}
#ifdef __APPLE__
inline double upFor(){return clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW)*1e-9;}      // 睡着的时候也走
#else
inline double upFor(){timespec t;clock_gettime(CLOCK_BOOTTIME,&t);return t.tv_sec+t.tv_nsec*1e-9;}
#endif
#endif
inline std::string clock(const char *f){char s[64];const time_t t=time(nullptr);tm q;
#ifdef _WIN32
    localtime_s(&q,&t);
#else
    localtime_r(&t,&q);
#endif
    strftime(s,sizeof s,f,&q);return s;}
inline std::vector<fs::path> runs(){std::vector<fs::path> v;std::error_code e;for(fs::directory_iterator i(self().root,e),z;!e&&i!=z;i.increment(e))if(i->is_directory(e)&&fs::exists(i->path()/"state",e))v.push_back(i->path());std::sort(v.rbegin(),v.rend());return v;}      // 新的在前
inline std::string slurp(const fs::path &p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
inline long long size(const fs::path &p){std::error_code e;const auto n=fs::file_size(p,e);return e?0:(long long)n;}
// 换下来的那段写过了头，当场截短：开头那段留头，末尾的留尾
inline void trim(const fs::path &p,long long most,bool head){
    std::error_code e;if(size(p)<=most)return;if(head){fs::resize_file(p,most,e);return;}
    std::string t(size_t(most),0);{std::ifstream f(p,std::ios::binary);f.seekg(-most,std::ios::end);f.read(t.data(),most);}fs::path q=p;q+="~";{std::ofstream f(q,std::ios::binary);f.write(t.data(),most);}fs::rename(q,p,e);
}
// 看着大小，满了就换一段。平常一秒看一眼；写得凶的时候一秒看二十眼
inline void turn(){
    auto &s=self();const char *const N[]={"tail-0.txt","tail-1.txt"};long long was=0;
    for(;;){
        const int k=s.part;const long long n=size(s.mine/(k<0?"head.txt":N[k]));if(n>=(k<0?HEAD:TAIL)){const int to=k<0?0:!k,f=make(s.mine/N[to],true);if(f>=0){point(f);s.part=to;trim(s.mine/(k<0?"head.txt":N[k]),k<0?HEAD:TAIL,k<0);fprintf(stderr,"[日志] %s 接着写\n",clock("%H:%M:%S").c_str());}}
        std::this_thread::sleep_for(std::chrono::milliseconds(n-was>1<<16||n<was?50:1000));was=n;}
}
// dir：日志放哪。force：不管 stderr 现在接着什么都改成写文件；平常接着终端、管道、别的文件就是我们自己在查东西，不动它
inline bool open(const fs::path &dir,const Facts &a,bool force=false){
    auto &s=self();if(s.state>=0)return true;
#ifndef _WIN32
    struct stat q;if(!force&&!fstat(2,&q)&&(!S_ISCHR(q.st_mode)||isatty(2)))return false;
#endif
    std::error_code e;s.root=dir;fs::create_directories(dir,e);
    // 上一回怎么收场的
    const auto old=runs();std::string last;const double up=upFor();const double now=double(time(nullptr));
    if(!old.empty()){const fs::path p=old[0]/"state";const int f=hold(p);if(f<0)last="还开着（另一个窗口）";else{shut(f);const std::string t=slurp(p);const double born=t.size()>2?atof(t.c_str()+2):0;
        if(t[0]=='Q')last="正常退出";else if(t[0]=='A')last="退到后台以后被系统收走";else if(born<now-up-60)last="没退出，中间机器重启过";else last="没有正常退出",s.bad=true;}}
    s.mine=dir/clock("%Y%m%d-%H%M%S");for(int k=2;fs::exists(s.mine,e);k++)s.mine=dir/(clock("%Y%m%d-%H%M%S")+"-"+std::to_string(k));
    fs::create_directories(s.mine,e);const int f=make(s.mine/"head.txt",true),st=hold(s.mine/"state");if(f<0||st<0){if(f>=0)shut(f);if(st>=0)shut(st);s.bad=false;return false;}      // 盘满了、没地方写：照样开游戏，只是没有日志
    char w[40];const int n=snprintf(w,sizeof w,"R %.0f\n",now);
#ifdef _WIN32
    _write(st,w,n);
#else
    if(write(st,w,n)<0){}
#endif
    s.state=st;point(f);setvbuf(stderr,nullptr,_IONBF,0);
#ifdef _WIN32
    setvbuf(stdout,nullptr,_IONBF,0);
#else
    setvbuf(stdout,nullptr,_IOLBF,0);
#endif
    for(size_t k=KEEP-1;k<old.size();k++){const int h=hold(old[k]/"state");if(h<0)continue;shut(h);fs::remove_all(old[k],e);}      // 还开着的不删
    const auto room=fs::space(dir,e);std::string t="小航海时代 日志\n开始　　"+clock("%Y-%m-%d %H:%M:%S")+"\n";
    auto line=[&](const char *n,const std::string &v){if(!v.empty())t+=std::string(n)+v+"\n";};line("版本　　",a.app);line("资源包　",a.pack);line("机型　　",a.device);line("系统　　",a.system);line("画质　　",a.look);
    if(!e){char g[40];snprintf(g,sizeof g,"%.1f GB",room.available/1e9);line("剩余空间",std::string("　")+g);}line("上一回　",last.empty()?"没有":last);
    fprintf(stderr,"%s\n",t.c_str());atexit([]{box_state('Q');});std::thread(turn).detach();return true;
}
inline bool on(){return self().state>=0;}
inline bool crashed(){return self().bad.exchange(false);}    // 上回没正常退出：只答一次“是”，问过就算问过了
// ---------- 给人看的一份 ----------
// 抹掉电脑用户名：主目录换成 ~；别处写成 ~、C:\Users\某某 的也抹
inline std::string scrub(std::string t){
    auto swap=[&](const std::string &a,const std::string &b){if(a.size()>3)for(size_t i=0;(i=t.find(a,i))!=t.npos;i+=b.size())t.replace(i,a.size(),b);};
    for(const char *k:{"HOME","USERPROFILE"})if(const char *h=getenv(k))swap(h,"~");
    for(const std::string a:{"/Users/","/home/","\\Users\\","\\\\Users\\\\"})for(size_t i=0;(i=t.find(a,i))!=t.npos;){i+=a.size();size_t j=i;while(j<t.size()&&(unsigned char)t[j]>=0x20&&!strchr("/\\\"'",t[j]))j++;t.replace(i,j-i,"某某");}
    return t;
}
// 新的在前，各不过 5 MB
static const char *const GAP="\n\n……写得太多，中间的没留……\n\n";
inline std::vector<Page> pages(){
    std::vector<Page> v;std::error_code e;for(auto &d:runs()){if(v.size()==KEEP)break;
        std::string t=slurp(d/"head.txt");fs::path a=d/"tail-0.txt",b=d/"tail-1.txt";const bool A=fs::exists(a,e),B=fs::exists(b,e);
        if(A||B){if(A&&B&&fs::last_write_time(a,e)>fs::last_write_time(b,e))std::swap(a,b);std::string z=(A&&B)?slurp(a)+slurp(b):slurp(A?d/"tail-0.txt":d/"tail-1.txt");if(t.size()>HEAD)t.resize(HEAD);t+=GAP;t+=z;}
        const size_t most=HEAD+2*TAIL;if(t.size()>most){const std::string z=t.substr(t.size()-(most-HEAD-strlen(GAP)));t.resize(HEAD);t+=GAP;t+=z;}
        v.push_back({d.filename().string()+".txt",scrub(std::move(t))});}
    return v;
}
}
#ifdef BOX_HERE                                              // 只在一个文件里写实
extern "C" void box_state(char c){const int f=box::self().state;if(f>=0)box::put(f,c);}
#endif
