// 安卓的壳（java/…/Sea.java、main_and.mm）和图层那边（kit_and.inc、uikit.mm）之间的口子
#pragma once
#include <condition_variable>
#include <mutex>
#include <string>
#ifdef __OBJC__
@class UIWindow;
#endif
struct ANativeWindow;
enum{SHELL_SIZE=1,SHELL_EDGES,SHELL_TOUCH,SHELL_WORDS,SHELL_KEYBOARD,SHELL_ACTIVE,SHELL_AWAY,SHELL_BACK,SHELL_KEEP};
struct ShellDone{std::mutex g;std::condition_variable c;bool over=false;};
// TOUCH：a 是 1 按下 2 移动 3 抬起 5 被系统收走，b 是哪根手指（按下、抬起时），n 根都在 id/x/y 里（像素，左上角起），f[0] 压力，t 秒。
// WORDS：s 是输入框里眼下的字，a b 选区，n/m 没选定的那段拼音从哪到哪（没有是 -1）。KEYBOARD：a 键盘多高（像素，0 是收了），b=1 是按了“完成”
struct ShellMsg{int kind=0,a=0,b=0,n=0,m=0;int id[10]{};float x[10]{},y[10]{},f[4]{};double t=0;std::string s;ShellDone *done=nullptr;};
void shell_post(const ShellMsg &m);                          // 任何线程
void shell_pane(ANativeWindow *w,int x,int y);              // 窗口来了、变了、要被收走（NULL）；收走时回来就保证不再碰它
void shell_screen(double scale,double hz);
// 反过来叫系统（main_and.mm，走 JNI）
void shell_keyboard(bool up,const std::string &text,int a,int b,int seen);void shell_buzz(int kind);extern "C" void shell_leave(void);
#ifdef __OBJC__
extern "C" void shell_escape(UIWindow *w,int down);
void shell_back(UIWindow *w);                                // 返回键
#endif
