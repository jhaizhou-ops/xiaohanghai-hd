#include "own.h"
#include "play/shells/shells.h"
#include <unistd.h>
#include <array>
#include <chrono>
#include <condition_variable>
#include <future>
#include <mutex>
#include <fstream>
#include <sstream>
namespace forge {
struct Seat{std::string text;unsigned seq=0;std::shared_future<std::shared_ptr<const Own>> made;float metre=1;};
static std::mutex gate;static std::array<Seat,SHELLS-SHELL_OWN> seats;static unsigned turns;
// 长一条要七八十兆草稿。五条一起长，手机开局那一下会多占四百兆，过了 1.2 GB 的顶：最多两条一起，一条里头几份网挨着做
struct Turn{static inline std::mutex m;static inline std::condition_variable free;static inline int busy=0;Turn(){std::unique_lock<std::mutex> l(m);free.wait(l,[]{return busy<2;});busy++;}~Turn(){{std::lock_guard<std::mutex> l(m);busy--;}free.notify_one();}};
static std::shared_ptr<const Own> grow(Plan p,unsigned seq){const Turn t;auto o=std::make_shared<Own>();o->plan=p;o->seq=seq;const auto make=[&](int far){auto b=std::make_shared<Built>(build(p,WHOLE,far,!far));b->v.shrink_to_fit();b->i.shrink_to_fit();b->spare=true;return b;};o->near=make(0);o->far=make(1);o->tiny=make(2);return o;}
static Seat &at(int shell){return seats[size_t(shell-SHELL_OWN)];}
std::shared_ptr<const Own> own(int shell){
  std::shared_future<std::shared_ptr<const Own>> f;{std::lock_guard<std::mutex> l(gate);Seat &s=at(shell);if(!s.made.valid())s.made=std::async(std::launch::async,grow,Plan{},0u).share();f=s.made;}return f.get();}
bool ready(int shell){std::lock_guard<std::mutex> l(gate);const auto &f=at(shell).made;return !f.valid()||f.wait_for(std::chrono::seconds(0))==std::future_status::ready;}
float metre(int shell){std::lock_guard<std::mutex> l(gate);return at(shell).metre;}
}
using namespace forge;
extern "C" void forge_put(int shell,const char *plan){
  if(!ownShell(shell)||shell>=SHELLS)return;const std::string t=plan?plan:"";Plan p;const bool good=t.size()&&read(t,p);if(good)tidy(p);
  std::shared_future<std::shared_ptr<const Own>> old;std::lock_guard<std::mutex> l(gate);Seat &s=at(shell);if(s.text==(good?t:std::string()))return;old=std::move(s.made);
  s.text=good?t:"";s.seq=good?++turns:0;s.metre=good?Shape(p.hull).metre:1;s.made=good?std::async(std::launch::async,grow,p,s.seq).share():std::shared_future<std::shared_ptr<const Own>>();
}
#if defined(PORT_GAME)||defined(PLAIN_GPU)
extern "C" int kit_own_lost(void);extern "C" int kit_own_tell(void);extern "C" void kit_own_again(void);      // 安卓、Windows 的画图层（port/gpu/mtl.mm）说的，Intel Mac 是 port/mac/fell.mm
extern "C" int bench_on(void);extern int (*own_table)(void);static const int told_=(own_table=bench_on,0);      // 停的时候是不是正开着捏船台，它要问
extern "C" int forge_lost(void){return kit_own_lost();}
extern "C" int kit_own_shut(void);extern "C" int forge_shut(void){return kit_own_shut();}
extern "C" int forge_tell(void){return kit_own_tell();}
extern "C" void forge_again(void){kit_own_again();}
#else
extern "C" int forge_lost(void){return 0;}
extern "C" int forge_shut(void){return 0;}
extern "C" int forge_tell(void){return 0;}
extern "C" void forge_again(void){}
#endif
extern "C" unsigned forge_seq(int shell){if(!ownShell(shell)||shell>=SHELLS||forge_lost())return 0;std::lock_guard<std::mutex> l(gate);return at(shell).seq;}
// 走查、出图用：FORGE_TEST="17=图纸文件,18=图纸文件"，不经过内核直接摆进船队的格子
extern "C" void forge_trial(void){static bool done=false;if(done)return;done=true;const char *q=getenv("FORGE_TEST");std::istringstream f(q?q:"");std::string s;while(std::getline(f,s,',')){const size_t k=s.find('=');if(k==std::string::npos)continue;std::ifstream i(s.substr(k+1));std::stringstream b;b<<i.rdbuf();if(b.str().empty()){fprintf(stderr,"[RED] 缺图纸：%s\n",s.c_str()+k+1);fflush(nullptr);_exit(3);}forge_put(atoi(s.c_str()),b.str().c_str());}}
