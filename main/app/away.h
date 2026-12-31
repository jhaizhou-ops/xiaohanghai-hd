// 手机退到后台，系统就不许再用显卡：后台线程正在造海、备战的，那几批活会带着错误回来，造出来的水面和贴图是坏的。
// 所以后台线程用显卡的一段都包在 Away::Job 里。人要走时主线程等它们停在安全处（depart），停着的等人回来再接着干（back）。
// 干完活要回主线程接着办的（开战、换上新海）走 home：人已经走了就先记着，回来才办，不然会在后台开了场，回来画面是停的。
// 只有手机会叫 depart（app/ios/main.mm），电脑上这些永远不等。别套着用：外头那层占着，里头那层会等到人回来
#pragma once
#include <chrono>
#include <condition_variable>
#include <dispatch/dispatch.h>
#include <mutex>
#include <vector>
struct Away{
 static Away& one(){static Away *a=new Away;return *a;}
 struct Job{Job(){one().enter();}~Job(){one().leave();}Job(const Job&)=delete;
  bool due()const{auto &a=one();std::lock_guard<std::mutex> l(a.gate);return a.gone;}      // 人在走了。等交出去的都画完，再叫 rest 停下
  void rest(){if(due())one().leave(),one().enter();}};
 // 回真：手上的都停稳了。最多等 most 秒，系统给的时间有限
 bool depart(double most){std::unique_lock<std::mutex> l(gate);gone=true;return news.wait_for(l,std::chrono::duration<double>(most),[&]{return !busy;});}
 void back(){{std::lock_guard<std::mutex> l(gate);gone=false;}news.notify_all();
  std::vector<dispatch_block_t> now;now.swap(kept);for(auto &b:now)home(b);}
 bool off(){std::lock_guard<std::mutex> l(gate);return gone;}
 static void home(dispatch_block_t b){dispatch_async(dispatch_get_main_queue(),^{if(one().off())one().kept.push_back([b copy]);else b();});}
private:
 std::mutex gate;std::condition_variable news;bool gone=false;int busy=0;std::vector<dispatch_block_t> kept;      // kept 只在主线程上碰
 void enter(){std::unique_lock<std::mutex> l(gate);news.wait(l,[&]{return !gone;});busy++;}
 void leave(){{std::lock_guard<std::mutex> l(gate);busy--;}news.notify_all();}
};
