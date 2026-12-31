#pragma once
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fcntl.h>
#include <mutex>
#include <string>
#include <thread>
#include <unistd.h>
// 航程文件（ledger.inc 的 voyage、voyage.port）怎么落盘。走着的时候每一班、每一天都要写，写的人手里攥着画面的锁：
// 有的机器落一次盘要半秒，画面就两三秒停一下（2026-12-28 内测 某位玩家）。所以一律交给后台一条线，同一份文件只留最新的；
// 读档、收摊、备份、手机切到后台以前等它写完（settle）。内核那份存档里本来就带着同一页（core_course），后台晚写这一小会儿不丢东西。
// SLOW_DISK=毫秒 装作硬盘慢，JOT_NOW=1 照旧当场写，走查用
struct Scribe{
    struct Job{std::string to,text;bool firm;};
    std::mutex g;std::condition_variable c;std::deque<Job> q;std::string doing;bool up=false;
    static Scribe &one(){static Scribe *s=new Scribe;return *s;}
    // 先写旁边那份再改名。firm：改名前先落盘，断电也只会是整份旧的或整份新的
    static bool put(const std::string &to,const std::string &s,bool firm){
        static const int slow=getenv("SLOW_DISK")?atoi(getenv("SLOW_DISK")):0;if(slow&&firm)usleep(slow*1000);
        const std::string by=to+".new";FILE *f=fopen(by.c_str(),"w");
        bool ok=f&&fputs(s.c_str(),f)>=0&&!fflush(f)&&(!firm||!fsync(fileno(f)));if(f)ok=!fclose(f)&&ok;ok=ok&&!rename(by.c_str(),to.c_str());
        if(ok&&firm){const int d=open(to.substr(0,to.rfind('/')).c_str(),O_RDONLY);if(d>=0){fsync(d);close(d);}}      // 改名记在目录里，也落盘
        if(!ok)fprintf(stderr,"LEDGER cannot write %s\n",to.c_str());return ok;
    }
    void later(const std::string &to,std::string s,bool firm){
        std::lock_guard<std::mutex> l(g);for(auto &j:q)if(j.to==to){j.text=std::move(s);j.firm|=firm;return;}
        q.push_back({to,std::move(s),firm});if(!up){up=true;std::thread([this]{run();}).detach();atexit([]{one().settle();});}c.notify_all();
    }
    bool now(const std::string &to,const std::string &s,bool firm){      // 当场写：排着的旧的作废，正写着的等它写完，免得旧的后落
        std::unique_lock<std::mutex> l(g);for(auto i=q.begin();i!=q.end();)i=i->to==to?q.erase(i):i+1;c.wait(l,[&]{return doing!=to;});doing=to;l.unlock();const bool ok=put(to,s,firm);l.lock();doing.clear();c.notify_all();return ok;
    }
    void settle(double secs=5){std::unique_lock<std::mutex> l(g);c.wait_for(l,std::chrono::duration<double>(secs),[&]{return q.empty()&&doing.empty();});}      // 排着的都写完
private:
    void run(){for(;;){Job j;{std::unique_lock<std::mutex> l(g);c.wait(l,[&]{return !q.empty()&&doing.empty();});j=std::move(q.front());q.pop_front();doing=j.to;}put(j.to,j.text,j.firm);{std::lock_guard<std::mutex> l(g);doing.clear();}c.notify_all();}}
};
