// remote.mm 里只属于安卓的那几句：手指走真触点那条路。坐标是屏幕里的几分之几，左上角起。文件放在应用自己的目录，adb 送进去
// tap x y ｜ press x y 秒 ｜ drag x0 y0 x1 y1 秒 ｜ pinch x y 从多开 到多开 秒 ｜ helm x y dx dy 秒（按住往一边推着，再松） ｜ back ｜ away 秒 ｜ stat
#include <android/native_window.h>
#include <sys/resource.h>
#include <unistd.h>
extern "C" void mtl_memlist(const char*);
#include "../android/shell.h"
typedef ANativeWindow *HWND;static HWND win;
void shell_size(int *w,int *h);
static void finger(int kind,int which,std::initializer_list<std::pair<double,double>> P){int w,h;shell_size(&w,&h);ShellMsg m;m.kind=SHELL_TOUCH;m.a=kind;m.b=which;m.t=stage_now();for(auto &p:P){m.id[m.n]=m.n;m.x[m.n]=float(p.first*w);m.y[m.n]=float(p.second*h);m.n++;}shell_post(m);}
static void glide(double secs,const std::function<void(double)> &f){const double t0=stage_now();for(double t;(t=(stage_now()-t0)/std::max(.05,secs))<1;stage_until(stage_now()+.008))f(t);f(1);}
static bool sys_one(const std::string &k,std::istringstream &s){double a=0,b=0,c=0,d=0,e=0;
 if(k=="tap"||k=="click"){s>>a>>b;finger(1,0,{{a,b}});stage_until(stage_now()+.08);finger(3,0,{{a,b}});}
 else if(k=="press"){s>>a>>b>>c;finger(1,0,{{a,b}});stage_until(stage_now()+c);finger(3,0,{{a,b}});}
 else if(k=="drag"){s>>a>>b>>c>>d>>e;finger(1,0,{{a,b}});glide(e,[&](double t){finger(2,0,{{a+(c-a)*t,b+(d-b)*t}});});finger(3,0,{{c,d}});}
 else if(k=="helm"){s>>a>>b>>c>>d>>e;finger(1,0,{{a,b}});glide(.25,[&](double t){finger(2,0,{{a+c*t,b+d*t}});});stage_until(stage_now()+e);finger(3,0,{{a+c,b+d}});}
 else if(k=="pinch"){s>>a>>b>>c>>d>>e;finger(1,0,{{a-c/2,b}});finger(1,1,{{a-c/2,b},{a+c/2,b}});glide(e,[&](double t){const double g=(c+(d-c)*t)/2;finger(2,0,{{a-g,b},{a+g,b}});});finger(3,1,{{a-d/2,b},{a+d/2,b}});finger(3,0,{{a-d/2,b}});}
 else if(k=="back"){ShellMsg m;m.kind=SHELL_BACK;shell_post(m);}
 else if(k=="stat"){rusage x,y;const int f0=remote_frames;const double t0=stage_now();getrusage(RUSAGE_SELF,&x);stage_until(t0+1);getrusage(RUSAGE_SELF,&y);auto n=[](const timeval &t){return t.tv_sec+t.tv_usec*1e-6;};const double w=stage_now()-t0;fprintf(stderr,"[量] 上屏 %.1f 张/秒，处理器 %.2f 核，最多占过 %.0f MB\n",(remote_frames-f0)/w,(n(y.ru_utime)-n(x.ru_utime)+n(y.ru_stime)-n(x.ru_stime))/w,y.ru_maxrss/1e3);}
 else if(k=="mem")mtl_memlist("");      // 开的时候带 MEMLIST=文件
 else if(k=="quit")_exit(0);else return false;return true;}
static bool sys_take(const char *a,const char *b){return !rename(a,b);}static void sys_drop(const char *p){unlink(p);}
static bool sys_window(HWND w){if(win)return false;win=w;return true;}
