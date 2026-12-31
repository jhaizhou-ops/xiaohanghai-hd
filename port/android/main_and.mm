// 安卓上的入口：定好素材、存档、日志在哪，给的环境和 app/ios/main.mm 一样，然后把画面交给航行那一层（海面、城镇、海战都在它里面）。Java 那头见 java/…/Sea.java
#import "inc/UIKit/UIKit.h"
#include "shell.h"
#include "app/pipes.h"
#include <dirent.h>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <sys/stat.h>
#include <unistd.h>
extern std::atomic<int> kit_jobs_done,kit_jobs_all;void kit_own_all();double kit_jobs_part();double prepDone(){static double top=0;return top=MAX(top,(kit_jobs_done+kit_jobs_part())/MAX(1350000,kit_jobs_all.load()));}      // 只许往前
#include "app/prep.inc"
#include "thrift.h"
#include "bring.inc"
#include "carry.inc"
#include "app/link.h"
#include <sys/system_properties.h>
// ---------- 和 Java 来回 ----------
static JavaVM *vm;static jclass sea_;static jmethodID mType,mBuzz,mLeave,mReady,mChoose,mSay,mFetch,mShare,mKeep,mAsk,mReopen,mSorry,mLook,mSite,mPicture,mShy;
static JNIEnv *env(){JNIEnv *e=nullptr;if(vm->GetEnv((void**)&e,JNI_VERSION_1_6)==JNI_OK)return e;vm->AttachCurrentThread(&e,nullptr);static thread_local struct Off{~Off(){vm->DetachCurrentThread();}} off;(void)off;return e;}      // 队列的线程闲下来自己会退，退之前没跟虚拟机说一声，虚拟机就停机
void shell_keyboard(bool up,const std::string &s,int a,int b,int seen){JNIEnv *e=env();jstring t=e->NewStringUTF(s.c_str());e->CallStaticVoidMethod(sea_,mType,jboolean(up),t,a,b,seen);e->DeleteLocalRef(t);}
void shell_buzz(int k){env()->CallStaticVoidMethod(sea_,mBuzz,k);}extern "C" void shell_shy(float l,float t,float r,float b){env()->CallStaticVoidMethod(sea_,mShy,l,t,r,b);}extern "C" void shell_leave(){env()->CallStaticVoidMethod(sea_,mLeave);}
#define SEA(r,n,...) extern "C" JNIEXPORT r JNICALL Java_com_example_xhh_Sea_##n(JNIEnv *e,jclass c,##__VA_ARGS__)
SEA(void,pane,jobject s,jint w,jint h){ANativeWindow *n=s?ANativeWindow_fromSurface(e,s):nullptr;shell_pane(n,w,h);if(n)ANativeWindow_release(n);}
SEA(void,screen,jfloat k,jfloat hz){shell_screen(k,hz);}
SEA(void,edges,jfloat l,jfloat t,jfloat r,jfloat b){ShellMsg m;m.kind=SHELL_EDGES;m.f[0]=l;m.f[1]=t;m.f[2]=r;m.f[3]=b;shell_post(m);}
SEA(void,touch,jint kind,jint finger,jint n,jintArray id,jfloatArray x,jfloatArray y,jfloat force,jdouble t){ShellMsg m;m.kind=SHELL_TOUCH;m.a=kind;m.b=finger;m.n=n;e->GetIntArrayRegion(id,0,n,m.id);e->GetFloatArrayRegion(x,0,n,m.x);e->GetFloatArrayRegion(y,0,n,m.y);m.f[0]=force;m.t=t;shell_post(m);}
SEA(void,penned,jstring s){const char *u=e->GetStringUTFChars(s,0);fprintf(stderr,"[键盘] %s\n",u);e->ReleaseStringUTFChars(s,u);}
SEA(void,words,jstring s,jint a,jint b,jint p,jint q){ShellMsg m;m.kind=SHELL_WORDS;const char *u=e->GetStringUTFChars(s,0);m.s=u;e->ReleaseStringUTFChars(s,u);m.a=a;m.b=b;m.n=p;m.m=q;shell_post(m);}
SEA(void,keyboard,jint h,jint done){ShellMsg m;m.kind=SHELL_KEYBOARD;m.a=h;m.b=done;shell_post(m);}
SEA(void,active,jint on){ShellMsg m;m.kind=SHELL_ACTIVE;m.a=on;shell_post(m);}
extern "C" void pad_state(int make,unsigned down,const float a[6]);
extern "C" JNIEXPORT void JNICALL Java_com_example_xhh_Pad_pad(JNIEnv *e,jclass c,jint make,jint down,jfloat lx,jfloat ly,jfloat rx,jfloat ry,jfloat lt,jfloat rt){const std::array<float,6> a{lx,ly,rx,ry,lt,rt};dispatch_async(dispatch_get_main_queue(),^{pad_state(make,down,a.data());});}
SEA(void,back){ShellMsg m;m.kind=SHELL_BACK;shell_post(m);}
// 切后台：等存完档才放行。系统最多肯等五秒，留点余地
SEA(void,keep){ShellMsg m;m.kind=SHELL_KEEP;shell_post(m);}
SEA(void,away,jint on){if(!on)box_state('R');auto *d=new ShellDone;ShellMsg m;m.kind=SHELL_AWAY;m.a=on;m.done=on?d:nullptr;shell_post(m);if(!on){delete d;return;}std::unique_lock<std::mutex> l(d->g);if(d->c.wait_for(l,std::chrono::seconds(4),[&]{return d->over;})){l.unlock();delete d;box_state('A');if(carryLive)std::thread(carryAuto).detach();}else fprintf(stderr,"[后台] 四秒没存完\n");}      // 没等到就不还这一小块，那头还拿着
// 返回键：和左上角的返回同一件事。先问画面自己，它不认就退到桌面，不关游戏
int crest_page_on(void);
void shell_back(UIWindow *w){
 UIResponder *r=w.firstResponder;if([r isKindOfClass:UITextField.class]){[w makeFirstResponder:((UITextField*)r).superview];return;}
 if([r respondsToSelector:@selector(shellBack)]){[(id)r performSelector:@selector(shellBack)];return;}
 shell_escape(w,1);dispatch_after(dispatch_time(DISPATCH_TIME_NOW,60*NSEC_PER_MSEC),dispatch_get_main_queue(),^{shell_escape(w,0);});
}
// ---------- 开张 ----------
MTKView *seaView(CGRect at);void warmPipes();
@interface NSObject(Voyage) -(void)prepareVoyage;-(void)beginClock;-(void)shellBack; @end
extern std::atomic<bool> kit_awake;static bool coldStart,sentOut;extern bool kit_prep;bool kit_idle();void kit_drain();void kit_keep();void kit_told(int*,int*,std::string*);static double born;static std::string doneMark;      // 编齐过一回的记号。光看有没有存盘的不行：编一批存一批，编到一半退出去也有
static void openGame(MTKView *sea,UIWindow *win,Prep *page,int n){      // 着色器备好了再造海；头一次打开要译一阵，放准备页。和 port/gpu/start.mm 同一个次序
 const CGSize z=win.contentView.bounds.size;auto again=^(Prep *p){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,50*NSEC_PER_MSEC),dispatch_get_main_queue(),^{openGame(sea,win,p,n+1);});};
 if(z.width<z.height||z.width<64){again(page);return;}
 if(!sentOut||pipesWarm<99||(kit_prep&&!kit_idle())){if(sentOut&&n%240==239)dispatch_async(dispatch_get_global_queue(0,0),^{kit_keep();});      // 十二秒存一回：编到一半退了、崩了，下回接着编，不从头来
  if((n>=12||coldStart)&&!page){page=[[Prep alloc]initWithFrame:win.contentView.bounds];if(coldStart)page.what=@"头一次要准备几分钟，别关";[win.contentView addSubview:page];bringCry(page);}again(page);return;}
 if(kit_prep){kit_prep=false;int had,made;std::string few;kit_told(&had,&made,&few);/* 叫过它，往后现译的才一条条记：玩家说哪儿顿一下，靠这个认 */fprintf(stderr,"[准备] 用了 %.1f 秒，认出来 %d 条，真译 %d 条\n",CACurrentMediaTime()-born,had,made);dispatch_async(dispatch_get_global_queue(0,0),^{kit_drain();if(FILE *f=fopen(doneMark.c_str(),"w"))fclose(f);});}
 void(^go)(void)=^{sea.frame=win.contentView.bounds;[win.contentView addSubview:sea];[page removeFromSuperview];[(id)sea prepareVoyage];[win makeFirstResponder:sea];dispatch_async(dispatch_get_main_queue(),^{[(id)sea beginClock];});dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_main_queue(),^{carryCrash();});};if(page)[page finish:go];else go();
}
static std::string bookApk,bookHome,bookRoot;static bool bringUp(){return pack_open(bookApk,bringDir,bookHome,bookRoot)==2;}extern "C" void shell_choose(int k){env()->CallStaticVoidMethod(sea_,mChoose,k);}
extern "C" void shell_say(const char *s){JNIEnv *e=env();jstring t=e->NewStringUTF(s);e->CallStaticVoidMethod(sea_,mSay,t);e->DeleteLocalRef(t);}
static std::string text(JNIEnv *e,jstring s){if(!s)return "";const char *u=e->GetStringUTFChars(s,0);std::string o=u;e->ReleaseStringUTFChars(s,u);return o;}
SEA(void,brought,jint what,jint fd,jlong size,jboolean drop,jstring name){if(what==BRING_BOOK){const int f=fd;dispatch_async(dispatch_get_main_queue(),^{carryGot(f);});return;}if(what==BRING_PHOTO){const int f=fd;dispatch_async(dispatch_get_main_queue(),^{photoGot(f);});return;}bringGot(fd,size,drop,text(e,name));}
static void two(jmethodID m,const char *a,const char *b){JNIEnv *e=env();jstring x=e->NewStringUTF(a),y=e->NewStringUTF(b);e->CallStaticVoidMethod(sea_,m,x,y);e->DeleteLocalRef(x);e->DeleteLocalRef(y);}
extern "C" void shell_share(const char *f,const char *t){two(mShare,f,t);}extern "C" void shell_keep(const char *f,const char *n){two(mKeep,f,n);}
SEA(void,pictured,jboolean ok){const bool y=ok;dispatch_async(dispatch_get_main_queue(),^{photoKept(y);});}extern "C" void shell_picture(const char *f){JNIEnv *e=env();jstring t=e->NewStringUTF(f);e->CallStaticVoidMethod(sea_,mPicture,t);e->DeleteLocalRef(t);}
extern "C" void shell_look(const char *u,const char *who){two(mLook,u,who);}extern "C" void shell_site(const char *u){JNIEnv *e=env();jstring t=e->NewStringUTF(u);e->CallStaticVoidMethod(sea_,mSite,t);e->DeleteLocalRef(t);}
SEA(void,looked,jbyteArray b,jstring why){const auto then=freshThen;freshThen=nil;if(!then)return;if(!b){then(NULL,0,text(e,why).c_str());return;}std::string s(size_t(e->GetArrayLength(b)),0);e->GetByteArrayRegion(b,0,jsize(s.size()),(jbyte*)s.data());then(s.data(),s.size(),NULL);}      // 有没有新版：取来的文件，没取成是空
extern "C" void shell_sorry(int old){env()->CallStaticVoidMethod(sea_,mSorry,jboolean(old));}SEA(void,sorry,jint k){if(k)carryLogs(^(NSString*){});else box_state('Q');}      // 显卡不够格那一句底下两颗：发日志；关掉（算正常退出，下回不问崩没崩）。这时画面没起来，主线程停着，只能走后台
// 显卡掉了线（mtl.mm 的 perish）：照切后台那样先存档，再说一声，点一下重开。在自己的线程上做，谁卡着都不耽误
static void carryAsk(const std::string &words,std::initializer_list<const char*> picks,void(^then)(int));extern "C" void shell_reopen(void);
static std::atomic<bool> gone_{false};static std::string goneSaid;
static void goneAsk(){if(gpu_last())carryAsk(goneSaid,{"重新打开","发日志"},^(int){});else carryAsk(goneSaid,{"重新打开"},^(int){});gone_=true;}
extern void (*goods_say)();extern "C" void shell_gone(void){std::thread([]{ShellDone *d=new ShellDone;ShellMsg m;m.kind=SHELL_AWAY;m.a=1;m.done=d;shell_post(m);bool saved;{std::unique_lock<std::mutex> l(d->g);saved=d->c.wait_for(l,std::chrono::seconds(6),[&]{return d->over;});}fprintf(stderr,"[显卡] 掉线以后%s\n",saved?"存好了档":"六秒没存完");fflush(stderr);
 // 最省的画法也停了：照样许 TA 重开，能玩一会儿是一会儿，多一颗发日志。从前说“眼下还用不了”，只剩关掉，可 TA 明明玩了一百来秒（某位玩家，2026-12-28）
 goneSaid=std::string("画面卡住了，要重新打开游戏。\n")+(saved?"刚才的进度已经存好，在“载入存档”最上面。\n":"")+(gpu_last()>1?"再打开时会换一种画法。还卡住，请把日志发给我们。":gpu_last()?"已经是最省的画法了，再卡住，请把日志发给我们。":"再打开时会画得省一点。");goneAsk();}).detach();}      // 回话见 answered：主线程这时可能停着，不经过它
extern "C" void shell_reopen(void){box_state('Q');env()->CallStaticVoidMethod(sea_,mReopen);}
static void carryAsk(const std::string &words,std::initializer_list<const char*> picks,void(^then)(int)){
 carryAnswer=then;JNIEnv *e=env();jclass k=e->FindClass("java/lang/String");jobjectArray a=e->NewObjectArray(picks.size(),k,nullptr);int i=0;for(auto *p:picks){jstring s=e->NewStringUTF(p);e->SetObjectArrayElement(a,i++,s);e->DeleteLocalRef(s);}jstring w=e->NewStringUTF(words.c_str());e->CallStaticVoidMethod(sea_,mAsk,w,a);e->DeleteLocalRef(w);e->DeleteLocalRef(a);e->DeleteLocalRef(k);}
SEA(void,answered,jint k){if(gone_){if(k==1){carryLogs(^(NSString*){});std::thread(goneAsk).detach();return;}/* 分享单盖在上头，回来框还在 */shell_reopen();return;}const int n=k;dispatch_async(dispatch_get_main_queue(),^{void(^go)(int)=carryAnswer;carryAnswer=nil;if(go)go(n);});}
SEA(jobjectArray,stale,jobjectArray names){std::vector<std::string> L;for(int i=0;i<e->GetArrayLength(names);i++)L.push_back(text(e,(jstring)e->GetObjectArrayElement(names,i)));L=Carry::stale(L);jobjectArray a=e->NewObjectArray(L.size(),e->FindClass("java/lang/String"),nullptr);for(size_t i=0;i<L.size();i++)e->SetObjectArrayElement(a,i,e->NewStringUTF(L[i].c_str()));return a;}
SEA(void,hunt,jstring root,jboolean aloud){bringHunt(text(e,root),aloud);}
extern "C" void shell_fetch(const char *u){JNIEnv *e=env();jstring t=e->NewStringUTF(u);e->CallStaticVoidMethod(sea_,mFetch,t);e->DeleteLocalRef(t);}
SEA(void,kept,jstring name,jboolean ok){fprintf(stderr,"[备份] %s %s\n",text(e,name).c_str(),ok?"放好了":"没写成");}
SEA(void,start,jstring lib,jstring files,jstring cache,jstring apk,jobjectArray more){@autoreleasepool{
 e->GetJavaVM(&vm);sea_=(jclass)e->NewGlobalRef(c);mSorry=e->GetStaticMethodID(c,"unfit","(Z)V");mLook=e->GetStaticMethodID(c,"look","(Ljava/lang/String;Ljava/lang/String;)V");mSite=e->GetStaticMethodID(c,"site","(Ljava/lang/String;)V");mType=e->GetStaticMethodID(c,"type","(ZLjava/lang/String;III)V");mBuzz=e->GetStaticMethodID(c,"buzz","(I)V");mShy=e->GetStaticMethodID(c,"shy","(FFFF)V");mLeave=e->GetStaticMethodID(c,"leave","()V");mReady=e->GetStaticMethodID(c,"ready","()V");mChoose=e->GetStaticMethodID(c,"choose","(I)V");mSay=e->GetStaticMethodID(c,"say","(Ljava/lang/String;)V");mFetch=e->GetStaticMethodID(c,"fetch","(Ljava/lang/String;)V");mShare=e->GetStaticMethodID(c,"share","(Ljava/lang/String;Ljava/lang/String;)V");mKeep=e->GetStaticMethodID(c,"keep","(Ljava/lang/String;Ljava/lang/String;)V");mAsk=e->GetStaticMethodID(c,"ask","(Ljava/lang/String;[Ljava/lang/String;)V");mReopen=e->GetStaticMethodID(c,"reopen","()V");mPicture=e->GetStaticMethodID(c,"picture","(Ljava/lang/String;)V");
 auto str=[&](jstring s){const char *u=e->GetStringUTFChars(s,0);std::string o=u;e->ReleaseStringUTFChars(s,u);return o;};const std::string own=str(files),tmp=str(cache);
 for(int i=0;i<e->GetArrayLength(more);i++){const std::string s=str((jstring)e->GetObjectArrayElement(more,i));const size_t q=s.find('=');if(q!=s.npos)setenv(s.substr(0,q).c_str(),s.substr(q+1).c_str(),1);}
 setenv("HOME",own.c_str(),1);setenv("TMPDIR",tmp.c_str(),1);setenv("GAME_HOME",own.c_str(),1);
 {auto prop=[](const char *k){char v[PROP_VALUE_MAX]="";__system_property_get(k,v);return std::string(v);};const char *v=getenv("APP_VERSION");char ram[32];snprintf(ram,32,"，内存 %.0f GB",double(sysconf(_SC_PHYS_PAGES))*sysconf(_SC_PAGESIZE)/1073741824.);box::Facts a;a.app=v?v:"";a.device=prop("ro.product.manufacturer")+" "+prop("ro.product.model")+"（"+prop("ro.soc.model")+"）"+ram;a.system="安卓 "+prop("ro.build.version.release")+"（"+prop("ro.build.display.id")+"）";
  if(box::open(own+"/logs",a,true))core_catch(box_state);carryOwn=own;carryTmp=tmp;carryWho="安卓 "+std::string(v?v:"0.1").substr(0,std::string(v?v:"0.1").find("（"));if(Carry::settle(own+"/voyage"))fprintf(stderr,"[恢复] 存档换上了\n");}
 const std::string root=own+"/game/main/coasts/sailing";bookApk=str(apk);bringDir=own+"/res";bookHome=own+"/game";bookRoot=root;mkdir(bringDir.c_str(),0700);const int got=pack_open(bookApk,bringDir,bookHome,root);bringHas=got==2;fprintf(stderr,"[资源包] 要第 %d 版，%s\n",pack_need.version,got==2?"有":"没有");      // 运行目录还得真有，空的
 for(size_t q=own.size();(q=root.find('/',q+1))!=root.npos;)mkdir(root.substr(0,q).c_str(),0700);mkdir(root.c_str(),0700);if(!got||chdir(root.c_str())){fprintf(stderr,"[启航] 安装包里没有素材，或者进不了 %s\n",root.c_str());abort();}
 // 着色器成品按着色器的指纹存（apk.py 的 content 打进包里）。换了版本，旧成品再也用不上，不删就一版一版攒下去，开机还整个读进内存
 if(FILE *f=fopen((own+"/game/main/shaders.tag").c_str(),"rb")){char t[33]={};fread(t,1,32,f);fclose(f);setenv("PIPE_TAG",t,1);if(DIR *d=opendir(own.c_str())){while(auto *x=readdir(d))if(!strncmp(x->d_name,"pipes-",6)&&!strstr(x->d_name,t))unlink((own+"/"+x->d_name).c_str());closedir(d);}}
 const std::string mine=own+"/voyage";mkdir(mine.c_str(),0700);
 for(auto &k:std::initializer_list<std::pair<const char*,const char*>>{{"SEA_VOYAGE",mine.c_str()},{"TITLE_FIRST","1"},{"SHIP_CODE","15"},{"PORT_SCENE","1"},{"OCEAN_CAPE","1"},{"INSIGNIA","1"},{"HOUR","14.5"},{"DAY_CYCLE","240"},{"SHOT","3"},{"SEA","1"},{"ORIGIN","18"},{"RATE","1"},{"AT_ANCHOR","1"}})setenv(k.first,k.second,0);
 fprintf(stderr,"[启航] 素材 %s\n[启航] 存档 %s\n",root.c_str(),mine.c_str());born=CACurrentMediaTime();
 UIWindow *win=[[UIWindow alloc]initWithContentRect:CGRectZero styleMask:0 backing:NSBackingStoreBuffered defer:NO];e->CallStaticVoidMethod(c,mReady);
 MTLCreateSystemDefaultDevice();kit_prep=true;if(gpu_dated()){setenv("OLD_PHONE","1",0);Thrift::on()=true;fprintf(stderr,"[省] 驱动不到 1.3 的老芯片：一开始就画最小的一步，影子减半，船和小船用省的模型\n");}
 // 头一次打开有几百条画法要编，手机上可能要几分钟。准备页自己也要一条才画得出来：一起放出去，它就排在后头，玩家对着黑屏以为卡死。所以先编它、让页面露面，再放开那几百条。编过的（盘上有成品）不等
 doneMark=own+"/pipes-ok"+(getenv("PIPE_TAG")?std::string("-")+getenv("PIPE_TAG"):std::string());coldStart=access(doneMark.c_str(),F_OK)!=0;fprintf(stderr,"[准备] %s\n",coldStart?"画法还没编齐过，编好一批存一批":"画法编齐过了");
 __block void(^light)(void);void(^l)(void)=^{if(!kit_awake){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,10*NSEC_PER_MSEC),dispatch_get_main_queue(),^{light();});return;}
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(coldStart?1500:0)*NSEC_PER_MSEC),dispatch_get_main_queue(),^{warmPipes();sentOut=true;if(pipesWarm<99&&!getenv("NO_OWN"))kit_own_all();});};light=l;dispatch_async(dispatch_get_main_queue(),^{light();});      // NO_OWN：模拟器译得慢，城里那些用到再译
 __block void(^wait)(int);void(^w)(int)=^(int n){const CGSize z=win.contentView.bounds.size;if(z.width<=z.height||z.width<64){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,20*NSEC_PER_MSEC),dispatch_get_main_queue(),^{wait(n+1);});return;}void(^on)(void)=^{carryLive=true;carryDoor();goods_say=[]{carryAsk("读不到素材，要重新打开游戏。",{"重新打开"},^(int){shell_reopen();});};born=CACurrentMediaTime();MTKView *sea=seaView(win.contentView.bounds);sea.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;openGame(sea,win,nil,0);};if(got==2)on();else bringOpen(win.contentView,on);};wait=w;dispatch_async(dispatch_get_main_queue(),^{wait(0);});
 [NSApplication.sharedApplication run];
}}
