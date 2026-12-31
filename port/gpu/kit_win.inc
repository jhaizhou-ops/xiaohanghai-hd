// kit.mm 里只属于 Windows 的那一份，按段包含进去
#if KIT_PART==1
#define SYS_PHONE 0
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <tlhelp32.h>
#include <imm.h>
#include <shellapi.h>
#include <dwmapi.h>
#undef interface
#elif KIT_PART==2
// “少晃”没动过的人照系统的来：Windows 设置里“动画效果”关着，就是苹果说的“减弱动态效果”（app/display.inc）
extern "C" int win_calm(void){int on=1;/* 不能写 BOOL：这儿的 BOOL 是苹果那种一个字节的，系统写四个字节，会冲掉返回地址，一开就崩 */return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&on,0)&&!on;}
static void toil(double){}      // 安卓拿它跟系统要速度，见 android/kit_and.inc
void stage_until(double t){static thread_local HANDLE h=CreateWaitableTimerExW(0,0,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);const double s=t-now_();if(s<=0)return;LARGE_INTEGER d;d.QuadPart=-(LONGLONG)(s*1e7);if(h&&SetWaitableTimer(h,&d,0,0,0,0))WaitForSingleObject(h,1000);else Sleep(DWORD(s*1000));}
// 屏幕上一次刷新是几时、隔多久一次：系统合成器说的。驱动不肯说哪张几时上屏时，拿它对拍子。说不出，或者和这块屏的频率对不上（几块屏各刷各的），回 0
static double beatOf(double &tick){DWM_TIMING_INFO t{};t.cbSize=sizeof t;LARGE_INTEGER q,f;if(FAILED(DwmGetCompositionTimingInfo(0,&t))||!t.qpcRefreshPeriod||!t.qpcVBlank)return 0;QueryPerformanceCounter(&q);const double n=now_();QueryPerformanceFrequency(&f);const double p=double(t.qpcRefreshPeriod)/f.QuadPart,ago=double(q.QuadPart-LONGLONG(t.qpcVBlank))/f.QuadPart;if(fabs(p/tick-1)>.02||fabs(ago)>1)return 0;tick=p;return n-ago;}
static DWORD mainID;static bool onMain(){return GetCurrentThreadId()==mainID;}
#elif KIT_PART==3
static void measure(){MONITORINFOEXW m;m.cbSize=sizeof m;GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTOPRIMARY),&m);DEVMODEW d{};d.dmSize=sizeof d;if(EnumDisplaySettingsW(m.szDevice,ENUM_CURRENT_SETTINGS,&d)&&d.dmDisplayFrequency>1)hz=d.dmDisplayFrequency;if(const char *s=getenv("SCAN"))hz=atof(s);const char *f=getenv("KIT_DPI");const UINT dpi=f?atoi(f):hwnd?GetDpiForWindow(hwnd):GetDpiForSystem();scale=dpi/96.;}
@implementation NSScreen
+(NSScreen*)mainScreen{static NSScreen *s;static dispatch_once_t o;dispatch_once(&o,^{s=[NSScreen new];measure();});return s;}+(NSArray*)screens{return @[self.mainScreen];}-(CGFloat)backingScaleFactor{return scale;}-(NSInteger)maximumFramesPerSecond{return 60;}      // 屏幕再快也按 60 画，见 forge
-(CGRect)take:(bool)work{MONITORINFO m{sizeof m};GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTOPRIMARY),&m);const RECT &r=work?m.rcWork:m.rcMonitor;const double k=scale;return CGRectMake(0,(m.rcMonitor.bottom-r.bottom)/k,(r.right-r.left)/k,(r.bottom-r.top)/k);}-(CGRect)frame{return [self take:false];}-(CGRect)visibleFrame{return [self take:true];}-(NSEdgeInsets)safeAreaInsets{return {};}
@end
static LPCWSTR arrow=(LPCWSTR)IDC_ARROW;static bool blind;
@implementation NSCursor{@public LPCWSTR id_;}
#define CUR(N,I) +(NSCursor*)N{static NSCursor *c;if(!c){c=[NSCursor new];c->id_=(LPCWSTR)I;}return c;}
CUR(arrowCursor,IDC_ARROW)CUR(pointingHandCursor,IDC_HAND)CUR(openHandCursor,IDC_SIZEALL)CUR(closedHandCursor,IDC_SIZEALL)CUR(crosshairCursor,IDC_CROSS)CUR(IBeamCursor,IDC_IBEAM)CUR(resizeUpDownCursor,IDC_SIZENS)CUR(resizeLeftRightCursor,IDC_SIZEWE)
-(void)set{arrow=id_;if(!blind)SetCursor(LoadCursorW(0,id_));}+(void)setHiddenUntilMouseMoves:(BOOL)b{blind=b;if(b)SetCursor(0);}+(void)hide{blind=true;SetCursor(0);}+(void)unhide{blind=false;}
@end
static NSEventModifierFlags sys_mods(){NSEventModifierFlags f=0;if(GetKeyState(VK_SHIFT)<0)f|=NSEventModifierFlagShift;if(GetKeyState(VK_CONTROL)<0)f|=NSEventModifierFlagCommand;if(GetKeyState(VK_MENU)<0)f|=NSEventModifierFlagOption;return f;}
static HANDLE stir;extern "C" void dispatch_main_wake(HANDLE e);static void sys_pump(double secs){MSG m;MsgWaitForMultipleObjectsEx(1,&stir,DWORD(secs*1000),QS_ALLINPUT,MWMO_INPUTAVAILABLE);while(PeekMessageW(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}}
static BOOL sys_open(NSString *path){wchar_t b[1100];MultiByteToWideChar(CP_UTF8,0,path.UTF8String,-1,b,1100);for(wchar_t *p=b;*p;p++)if(*p=='/')*p='\\';return (INT_PTR)ShellExecuteW(0,L"open",b,0,0,SW_SHOWNORMAL)>32;}
static void sys_copy(NSString *t){if(!OpenClipboard(hwnd))return;const int n=MultiByteToWideChar(CP_UTF8,0,t.UTF8String,-1,0,0);HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,n*2);MultiByteToWideChar(CP_UTF8,0,t.UTF8String,-1,(wchar_t*)GlobalLock(g),n);GlobalUnlock(g);EmptyClipboard();SetClipboardData(CF_UNICODETEXT,g);CloseClipboard();}
static NSString *sys_paste(){if(!OpenClipboard(hwnd))return nil;NSString *s=nil;if(HANDLE g=GetClipboardData(CF_UNICODETEXT)){auto t=(const wchar_t*)GlobalLock(g);char b[2000];if(WideCharToMultiByte(CP_UTF8,0,t,-1,b,2000,0,0))s=@(b);GlobalUnlock(g);}CloseClipboard();return s;}
static void sys_unmark(){HIMC c=ImmGetContext(hwnd);ImmNotifyIME(c,NI_COMPOSITIONSTR,CPS_CANCEL,0);ImmReleaseContext(hwnd,c);}
#elif KIT_PART==4
// ---------- 窗口 ----------
static bool active;static NSView *grab;static int clicks;static double clickAt;static POINT clickOn;
static NSString *str(const wchar_t *w){char b[64];WideCharToMultiByte(CP_UTF8,0,w,-1,b,64,0,0);return @(b);}
// Windows 的键换成苹果的键码；画面代码只认这个
static int code(WPARAM k,LPARAM l){
 static const unsigned char letter[26]={0,11,8,2,14,3,5,4,34,38,40,37,46,45,31,35,12,15,1,17,32,9,13,7,16,6},digit[10]={29,18,19,20,21,23,22,26,28,25},fn[12]={122,120,99,118,96,97,98,100,101,109,103,111};
 if(k>='A'&&k<='Z')return letter[k-'A'];if(k>='0'&&k<='9')return digit[k-'0'];if(k>=VK_F1&&k<=VK_F12)return fn[k-VK_F1];if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9){static const unsigned char n[10]={82,83,84,85,86,87,88,89,91,92};return n[k-VK_NUMPAD0];}
 switch(k){case VK_RETURN:return l>>24&1?76:36;case VK_ESCAPE:return 53;case VK_SPACE:return 49;case VK_TAB:return 48;case VK_BACK:return 51;case VK_DELETE:return 117;case VK_LEFT:return 123;case VK_RIGHT:return 124;case VK_DOWN:return 125;case VK_UP:return 126;case VK_HOME:return 115;case VK_END:return 119;case VK_PRIOR:return 116;case VK_NEXT:return 121;
  case VK_OEM_1:return 41;case VK_OEM_PLUS:return 24;case VK_OEM_COMMA:return 43;case VK_OEM_MINUS:return 27;case VK_OEM_PERIOD:return 47;case VK_OEM_2:return 44;case VK_OEM_3:return 50;case VK_OEM_4:return 33;case VK_OEM_5:return 42;case VK_OEM_6:return 30;case VK_OEM_7:return 39;case VK_SHIFT:return (l>>16&255)==0x36?60:56;case VK_CONTROL:return l>>24&1?62:59;case VK_MENU:return l>>24&1?61:58;case VK_CAPITAL:return 57;}return 0xffff;
}
static NSString *word(WPARAM k,bool shift){                   // 这个键打出什么字，照美式键盘，不看输入法和大写锁
 if(k>='A'&&k<='Z')return [NSString stringWithFormat:@"%c",int(shift?k:k+32)];static const char *const a="0123456789",*const b=")!@#$%^&*(";if(k>='0'&&k<='9')return [NSString stringWithFormat:@"%c",(shift?b:a)[k-'0']];if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9)return [NSString stringWithFormat:@"%c",int(k-VK_NUMPAD0+'0')];
 switch(k){case VK_RETURN:return @"\r";case VK_ESCAPE:return @"\033";case VK_SPACE:return @" ";case VK_TAB:return @"\t";case VK_BACK:return @"\177";case VK_OEM_1:return shift?@":":@";";case VK_OEM_PLUS:return shift?@"+":@"=";case VK_OEM_COMMA:return shift?@"<":@",";case VK_OEM_MINUS:return shift?@"_":@"-";case VK_OEM_PERIOD:return shift?@">":@".";case VK_OEM_2:return shift?@"?":@"/";case VK_OEM_3:return shift?@"~":@"`";case VK_OEM_4:return shift?@"{":@"[";case VK_OEM_5:return shift?@"|":@"\\";case VK_OEM_6:return shift?@"}":@"]";case VK_OEM_7:return shift?@"\"":@"'";}return @"";
}
@interface NSWindow(){@public NSString *ti,*sub;NSView *content;NSResponder *first;bool filled,up;}@end
@interface NSTextView(){@public bool caretOn;}-(BOOL)kitKey:(NSEvent*)e;-(void)kitChar:(NSString*)s;-(void)kitMark:(NSString*)s;-(NSPoint)kitCaret;@end
// 窗口多大、在哪：记在“设置.json”里，下回照样摆。记的是窗口样子的那份，全屏不算；坐标是屏幕像素，和缩放无关
static WINDOWPLACEMENT was{sizeof was};static NSString *kept;static bool big,laying,hauling;      // was：全屏以前窗口的样子；kept：记在哪一条，空的是不记；big：亮出来时要拉满；laying：正照记下的摆，跨屏时别再按缩放改大小
static RECT tuck(RECT r){      // 收进和它重叠最多的那块屏；哪块都不沾（外接屏拔了）就摆到主屏正中。边上那圈看不见的框不算出界
 HMONITOR on=MonitorFromRect(&r,MONITOR_DEFAULTTONULL);const bool lost=!on;if(lost)on=MonitorFromRect(&r,MONITOR_DEFAULTTOPRIMARY);MONITORINFO m{sizeof m};GetMonitorInfoW(on,&m);
 const LONG e=GetSystemMetrics(SM_CXSIZEFRAME)+GetSystemMetrics(SM_CXPADDEDBORDER);RECT q=m.rcWork;OffsetRect(&q,m.rcMonitor.left-q.left,m.rcMonitor.top-q.top);q.left-=e;q.right+=e;q.bottom+=e;      // 系统记窗口用的坐标不算任务栏
 const LONG w=std::min(r.right-r.left,q.right-q.left),h=std::min(r.bottom-r.top,q.bottom-q.top);if(lost){r.left=(q.left+q.right-w)/2;r.top=(q.top+q.bottom-h)/2;}
 r.left=std::max(q.left,std::min(r.left,q.right-w));r.top=std::max(q.top,std::min(r.top,q.bottom-h));r.right=r.left+w;r.bottom=r.top+h;return r;}
static void keep(NSWindow *w){if(!kept||!w->up||w->filled)return;WINDOWPLACEMENT p{sizeof p};if(!GetWindowPlacement(hwnd,&p)||p.showCmd==SW_SHOWMINIMIZED)return;const RECT &r=p.rcNormalPosition;
 [NSUserDefaults.standardUserDefaults setObject:[NSString stringWithFormat:@"%d %d %d %d %d",int(r.left),int(r.top),int(r.right),int(r.bottom),p.showCmd==SW_SHOWMAXIMIZED] forKey:kept];}
static void cover(){MONITORINFO m{sizeof m};GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&m);SetWindowPos(hwnd,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);}      // 不能带 SWP_NOOWNERZORDER：带了会翻到盖子上头
// 切全屏的那一瞬：窗口先变大，新大小的画面要晚一两张才上屏，中间旧画面缩在左上角、旁边是黑的。所以先拿自己窗口的最后一张铺满盖住，等新的真上了屏再撤
bool stage_fits(int,int);static HWND veil;static double veiled;
static void lift_veil(bool now){if(!veil||(!now&&!stage_fits(W,H)&&now_()-veiled<.6))return;fprintf(stderr,"[全屏] 盖了 %.0f 毫秒%s\n",(now_()-veiled)*1e3,stage_fits(W,H)?"":"，没等到新的一张");KillTimer(hwnd,2);DestroyWindow(veil);veil=0;}
static void draw_veil(){lift_veil(true);RECT r,c;GetClientRect(hwnd,&c);MONITORINFO m{sizeof m};GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&m);r=m.rcMonitor;const int w=r.right-r.left,h=r.bottom-r.top;if(c.right<1||c.bottom<1)return;
 HDC d=GetDC(hwnd),a=CreateCompatibleDC(d),b=CreateCompatibleDC(d);HBITMAP x=CreateCompatibleBitmap(d,c.right,c.bottom),y=CreateCompatibleBitmap(d,w,h);SelectObject(a,x);SelectObject(b,y);const bool ok=PrintWindow(hwnd,a,PW_CLIENTONLY|2);SetStretchBltMode(b,HALFTONE);const double s=std::max(double(w)/c.right,double(h)/c.bottom);const int u=int(w/s),v=int(h/s);StretchBlt(b,0,0,w,h,a,(c.right-u)/2,(c.bottom-v)/2,u,v,SRCCOPY);
 if(ok&&(veil=CreateWindowExW(WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"Static",L"",WS_POPUP,r.left,r.top,w,h,hwnd,0,0,0))){POINT to{r.left,r.top},from{};SIZE z{w,h};BLENDFUNCTION f{AC_SRC_OVER,0,255,0};UpdateLayeredWindow(veil,0,&to,&z,b,&from,0,&f,ULW_OPAQUE);ShowWindow(veil,SW_SHOWNA);DwmFlush();veiled=now_();SetTimer(hwnd,2,8,0);}
 DeleteDC(a);DeleteDC(b);DeleteObject(x);DeleteObject(y);ReleaseDC(hwnd,d);}
extern "C" void display_turned(int);      // main/app/display.h：切完说一声，四处设置上的字跟着变，下回开还是这样
static void full(NSWindow *w){const LONG s=GetWindowLongW(hwnd,GWL_STYLE);
 if(!w->filled){keep(w);if(w->up&&!away)draw_veil();GetWindowPlacement(hwnd,&was);if(big)was.showCmd=SW_SHOWMAXIMIZED;w->filled=true;SetWindowLongW(hwnd,GWL_STYLE,s&~WS_OVERLAPPEDWINDOW);cover();}
 else{w->filled=false;SetWindowLongW(hwnd,GWL_STYLE,s|WS_OVERLAPPEDWINDOW);if(was.showCmd!=SW_SHOWMAXIMIZED)was.showCmd=SW_SHOWNORMAL;was.rcNormalPosition=tuck(was.rcNormalPosition);laying=true;SetWindowPlacement(hwnd,&was);laying=false;SetWindowPos(hwnd,0,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);keep(w);}
 display_turned(w->filled);}
static void say(NSString *n,id o,SEL s){NSNotification *k=[NSNotification notificationWithName:n object:o userInfo:nil];id d=[o isKindOfClass:NSWindow.class]?((NSWindow*)o).delegate:nil;if(s&&[d respondsToSelector:s])((void(*)(id,SEL,id))objc_msg_lookup(d,s))(d,s,k);[NSNotificationCenter.defaultCenter postNotification:k];}
static void ime(bool on){static HIMC was;if(on){if(was){ImmAssociateContext(hwnd,was);was=0;}}else if(!was)was=ImmAssociateContext(hwnd,0);}      // 不在打字时关掉输入法，不然它把字母键吃了
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM a,LPARAM b){@autoreleasepool{
 NSWindow *w=stageWin;if(!w||h!=hwnd)return DefWindowProcW(h,m,a,b);const double k=scale;auto at=[&](LONG x,LONG y){return NSMakePoint(x/k,(H-y)/k);};
 auto send=[&](NSEvent *e){e.window=w;e.windowNumber=1;e.timestamp=now_();e.modifierFlags=mods();for(int i=0;i<nEar;i++)if(ears[i].m>>e.type&1){e=ears[i].b(e);if(!e)return;}[NSApp sendEvent:e];};
 auto mouse=[&](NSEventType t){NSEvent *e=[NSEvent new];e.type=t;e.locationInWindow=at(GET_X_LPARAM(b),GET_Y_LPARAM(b));e.clickCount=clicks;e.pressure=t==NSEventTypeLeftMouseUp?0:1;return e;};
 if((m>=WM_KEYFIRST&&m<=WM_KEYLAST)||(m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST)){static LPARAM last=-1;extern std::atomic<double> kit_touch;if(m!=WM_MOUSEMOVE||b!=last)kit_touch=now_();if(m==WM_MOUSEMOVE)last=b;}      // 系统自己补发的“没动的鼠标移动”不算
 switch(m){
  case WM_SIZE:{const int x=LOWORD(b),y=HIWORD(b);const bool gone=a==SIZE_MINIMIZED;if(gone!=away.load()){away=gone;say(NSWindowDidChangeOcclusionStateNotification,w,@selector(windowDidChangeOcclusionState:));}if(gone)return 0;W=x;H=y;w->content.frame=NSMakeRect(0,0,x/k,y/k);say(NSWindowDidResizeNotification,w,@selector(windowDidResize:));dirty=true;if(!hauling)keep(w);return 0;}
  case WM_DPICHANGED:{measure();const RECT *r=(RECT*)b;if(w->filled){RECT &n=was.rcNormalPosition;const double q=scale/k;n.right=n.left+LONG((n.right-n.left)*q);n.bottom=n.top+LONG((n.bottom-n.top)*q);cover();}else if(!laying)SetWindowPos(h,0,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);std::function<void(NSView*)> tell;tell=[&](NSView *v){[v viewDidChangeBackingProperties];for(NSView *s in v.subviews)tell(s);};w->content.frame=NSMakeRect(0,0,W/scale,H/scale);tell(w->content);say(NSWindowDidResizeNotification,w,@selector(windowDidResize:));dirty=true;return 0;}      // 全屏时换缩放，像素没变、系统不会再说大小变了，自己重排一遍
  case WM_DISPLAYCHANGE:measure();if(w->filled)cover();else if(w->up&&!IsIconic(h)&&!IsZoomed(h)){WINDOWPLACEMENT p{sizeof p};GetWindowPlacement(h,&p);const RECT r=tuck(p.rcNormalPosition);if(!EqualRect(&r,&p.rcNormalPosition)){p.rcNormalPosition=r;SetWindowPlacement(h,&p);}}return 0;      // 换了分辨率、插拔了屏
  case WM_EXITSIZEMOVE:measure();KillTimer(h,1);hauling=false;keep(w);return 0;case WM_ENTERSIZEMOVE:hauling=true;SetTimer(h,1,15,0);return 0;      // 拖窗口时系统自己转循环，靠这个钟接着办主队列
  case WM_TIMER:if(a==2){lift_veil(false);return 0;}while(dispatch_main_drain()){}showAll();lift();return 0;
  case WM_GETMINMAXINFO:{if(w->filled)break;const NSSize z=w.contentMinSize;MONITORINFO q{sizeof q};GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&q);const double f=std::min({k,(q.rcWork.right-q.rcWork.left)*.6/std::max(1.,z.width),(q.rcWork.bottom-q.rcWork.top)*.6/std::max(1.,z.height)});RECT r{0,0,LONG(z.width*f),LONG(z.height*f)};      // 缩放 200% 的小屏上，最小也别比屏还大
   AdjustWindowRectEx(&r,WS_OVERLAPPEDWINDOW,0,0);((MINMAXINFO*)b)->ptMinTrackSize={r.right-r.left,r.bottom-r.top};return 0;}
  case WM_ACTIVATE:{const bool on=LOWORD(a)!=WA_INACTIVE;extern std::atomic<bool> kit_front;kit_front=on;if(on!=active){active=on;say(on?NSWindowDidBecomeKeyNotification:NSWindowDidResignKeyNotification,w,on?@selector(windowDidBecomeKey:):@selector(windowDidResignKey:));say(on?NSApplicationDidBecomeActiveNotification:NSApplicationDidResignActiveNotification,NSApp,nil);}return 0;}
  case WM_SYSKEYDOWN:if(a==VK_RETURN&&!(b>>30&1)){[w toggleFullScreen:nil];return 0;}if(a==VK_F4)break;[[fallthrough]];
  case WM_KEYDOWN:{if(a==VK_F11){if(!(b>>30&1))[w toggleFullScreen:nil];return 0;}if(a==VK_PROCESSKEY)break;NSEvent *e=[NSEvent new];const int c=code(a,b);if(c==0xffff)break;const bool mod=a==VK_SHIFT||a==VK_CONTROL||a==VK_MENU;e.type=mod?NSEventTypeFlagsChanged:NSEventTypeKeyDown;e.keyCode=c;e.ARepeat=b>>30&1;if(mod&&e.ARepeat)return 0;e.characters=e.charactersIgnoringModifiers=mod?@"":word(a,GetKeyState(VK_SHIFT)<0);
   if([w->first isKindOfClass:NSTextView.class]){if([(NSTextView*)w->first kitKey:e])MSG_:{MSG x;while(PeekMessageW(&x,h,WM_CHAR,WM_CHAR,PM_REMOVE)){}}return 0;}send(e);return 0;}
  case WM_SYSKEYUP:case WM_KEYUP:{const int c=code(a,b);if(c==0xffff)break;NSEvent *e=[NSEvent new];const bool mod=a==VK_SHIFT||a==VK_CONTROL||a==VK_MENU;e.type=mod?NSEventTypeFlagsChanged:NSEventTypeKeyUp;e.keyCode=c;e.characters=e.charactersIgnoringModifiers=mod?@"":word(a,GetKeyState(VK_SHIFT)<0);if([w->first isKindOfClass:NSTextView.class])return 0;send(e);return 0;}
  case WM_CHAR:if([w->first isKindOfClass:NSTextView.class]&&a>=32&&a!=127){static wchar_t hi;wchar_t t[3]={wchar_t(a),0,0};if(a>=0xd800&&a<0xdc00){hi=wchar_t(a);return 0;}if(a>=0xdc00&&a<0xe000){t[0]=hi;t[1]=wchar_t(a);}[(NSTextView*)w->first kitChar:str(t)];}return 0;
  case WM_IME_STARTCOMPOSITION:case WM_IME_COMPOSITION:if([w->first isKindOfClass:NSTextView.class]){NSTextView *v=(NSTextView*)w->first;HIMC c=ImmGetContext(h);const NSPoint p=[v kitCaret];CANDIDATEFORM f{0,CFS_EXCLUDE,{LONG(p.x*k),LONG(H-p.y*k)},{LONG(p.x*k),LONG(H-p.y*k-40*k),LONG(p.x*k+2),LONG(H-p.y*k)}};ImmSetCandidateWindow(c,&f);if(m==WM_IME_COMPOSITION){auto get=[&](DWORD g){wchar_t t[256]{};LONG n=ImmGetCompositionStringW(c,g,t,510);t[std::max<LONG>(0,n/2)]=0;char o[800];WideCharToMultiByte(CP_UTF8,0,t,-1,o,800,0,0);return @(o);};if(b&GCS_RESULTSTR){[v kitMark:@""];[v kitChar:get(GCS_RESULTSTR)];}if(b&GCS_COMPSTR)[v kitMark:get(GCS_COMPSTR)];}ImmReleaseContext(h,c);return 0;}break;
  case WM_IME_ENDCOMPOSITION:if([w->first isKindOfClass:NSTextView.class]){[(NSTextView*)w->first kitMark:@""];return 0;}break;
  case WM_IME_SETCONTEXT:return DefWindowProcW(h,m,a,b&~ISC_SHOWUICOMPOSITIONWINDOW);
  case WM_LBUTTONDOWN:{SetCapture(h);const double t=now_();const POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)};clicks=t-clickAt<GetDoubleClickTime()*.001&&abs(p.x-clickOn.x)<6&&abs(p.y-clickOn.y)<6?clicks+1:1;clickAt=t;clickOn=p;send(mouse(NSEventTypeLeftMouseDown));return 0;}
  case WM_LBUTTONUP:if(!(a&MK_RBUTTON))ReleaseCapture();send(mouse(NSEventTypeLeftMouseUp));return 0;case WM_RBUTTONDOWN:SetCapture(h);send(mouse(NSEventTypeRightMouseDown));return 0;case WM_RBUTTONUP:if(!(a&MK_LBUTTON))ReleaseCapture();send(mouse(NSEventTypeRightMouseUp));return 0;
  case WM_MOUSEMOVE:{static LPARAM was=~0ll;if(b==was)return 0;was=b;if(blind){blind=false;SetCursor(LoadCursorW(0,arrow));}send(mouse(a&MK_RBUTTON?NSEventTypeRightMouseDragged:a&MK_LBUTTON?NSEventTypeLeftMouseDragged:NSEventTypeMouseMoved));return 0;}
  case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:{POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)};ScreenToClient(h,&p);NSEvent *e=[NSEvent new];e.type=NSEventTypeScrollWheel;e.locationInWindow=at(p.x,p.y);const double d=GET_WHEEL_DELTA_WPARAM(a)/120.;if(m==WM_MOUSEWHEEL)e.scrollingDeltaY=e.deltaY=d;else e.scrollingDeltaX=-d;send(e);return 0;}
  case WM_SETCURSOR:if(LOWORD(b)==HTCLIENT){SetCursor(blind?0:LoadCursorW(0,arrow));return TRUE;}break;
  case WM_ERASEBKGND:return 1;case WM_PAINT:ValidateRect(h,0);dirty=true;return 0;
  case WM_CLOSE:{id d=w.delegate;if([d respondsToSelector:@selector(windowShouldClose:)]&&!((BOOL(*)(id,SEL,id))objc_msg_lookup(d,@selector(windowShouldClose:)))(d,@selector(windowShouldClose:),w))return 0;say(NSWindowWillCloseNotification,w,@selector(windowWillClose:));[NSApp terminate:nil];return 0;}
  case WM_QUERYENDSESSION:return TRUE;case WM_ENDSESSION:if(a)[NSApp terminate:nil];return 0;
 }
 return DefWindowProcW(h,m,a,b);}
}
@implementation NSWindow @synthesize delegate,styleMask=mask_,contentMinSize,contentAspectRatio,minSize,level,animationBehavior,releasedWhenClosed,hidesOnDeactivate,ignoresMouseEvents,acceptsMouseMovedEvents,titlebarAppearsTransparent,movableByWindowBackground,alphaValue,collectionBehavior,backgroundColor;
-(instancetype)initWithContentRect:(NSRect)r styleMask:(NSWindowStyleMask)m backing:(NSUInteger)b defer:(BOOL)d{
 if(hwnd){fprintf(stderr,"[窗口] 只备了一个\n");abort();}mask_=m;alphaValue=1;WNDCLASSEXW c{sizeof c};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(0);c.lpszClassName=L"uw4kit";c.hIcon=LoadIconW(c.hInstance,MAKEINTRESOURCEW(1));RegisterClassExW(&c);RECT q{0,0,LONG(r.size.width*scale),LONG(r.size.height*scale)};if(const char *z=getenv("STAGE_SIZE")){int x=0,y=0;if(sscanf(z,"%dx%d",&x,&y)==2)q={0,0,x,y};}AdjustWindowRectEx(&q,WS_OVERLAPPEDWINDOW,0,0);
 hwnd=CreateWindowExW(0,L"uw4kit",L"",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,q.right-q.left,q.bottom-q.top,0,0,c.hInstance,0);measure();RECT f;GetClientRect(hwnd,&f);W=f.right;H=f.bottom;stageWin=self;ime(false);NSView *v=[[NSView alloc]initWithFrame:NSMakeRect(0,0,f.right/scale,f.bottom/scale)];self.contentView=v;remote_open(hwnd);return self;
}
-(NSString*)title{return ti;}-(NSString*)subtitle{return sub;}-(void)name{if(getenv("KIT_SUB")&&sub.length){SetWindowTextW(hwnd,std::wstring(L"").c_str());}wchar_t b[400];MultiByteToWideChar(CP_UTF8,0,(ti?:@"").UTF8String,-1,b,400);SetWindowTextW(hwnd,b);}-(void)setTitle:(NSString*)s{ti=[s copy];[self name];}-(void)setSubtitle:(NSString*)s{sub=[s copy];}      // 副标题是试航用的按键说明，不摆出来
-(NSView*)contentView{return content;}-(void)setContentView:(NSView*)v{Ink k;[content into:nil];content=v;v.nextResponder=self;v.frame=NSMakeRect(0,0,W/scale,H/scale);(void)v.layer;[v into:self];}
-(CGFloat)backingScaleFactor{return scale;}-(NSUInteger)occlusionState{return away||!up?0:NSWindowOcclusionStateVisible;}-(NSInteger)windowNumber{return 1;}-(NSScreen*)screen{return NSScreen.mainScreen;}-(NSResponder*)firstResponder{return first?:self;}-(BOOL)isKeyWindow{return active;}-(BOOL)isVisible{return up;}-(NSRect)frame{return NSMakeRect(0,0,W/scale,H/scale);}-(NSWindowStyleMask)styleMask{return filled?mask_|NSWindowStyleMaskFullScreen:mask_;}
-(BOOL)makeFirstResponder:(NSResponder*)r{NSResponder *n=r;if([r isKindOfClass:NSTextField.class])n=((NSTextField*)r).currentEditor;if(n==first)return YES;if(first&&![first resignFirstResponder])return NO;first=nil;if(n&&![n isKindOfClass:NSTextView.class]&&![n acceptsFirstResponder])return NO;first=n;ime([n isKindOfClass:NSTextView.class]);if(n)[n becomeFirstResponder];return YES;}
-(void)show{if(!up){ShowWindow(hwnd,big&&!filled?SW_SHOWMAXIMIZED:SW_SHOW);up=true;big=false;SetForegroundWindow(hwnd);if(getenv("STAGE_FULL"))full(self);say(NSWindowDidChangeOcclusionStateNotification,self,@selector(windowDidChangeOcclusionState:));}}-(void)makeKeyAndOrderFront:(id)s{[self show];}-(void)orderFrontRegardless{[self show];}-(void)orderFront:(id)s{[self show];}-(void)orderOut:(id)s{ShowWindow(hwnd,SW_HIDE);up=false;}-(void)makeKeyWindow{SetForegroundWindow(hwnd);}
-(void)center{MONITORINFO m{sizeof m};GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTOPRIMARY),&m);RECT r;GetWindowRect(hwnd,&r);const RECT &q=m.rcWork;SetWindowPos(hwnd,0,q.left+((q.right-q.left)-(r.right-r.left))/2,q.top+std::max(0L,((q.bottom-q.top)-(r.bottom-r.top))/2),0,0,SWP_NOSIZE|SWP_NOZORDER);}
-(BOOL)setFrameAutosaveName:(NSString*)n{      // 和苹果的同名：照记下的摆好，往后挪了、拉了都记。要在亮出来以前叫
 kept=[n copy];int l,t,r,b,z;NSString *s=[NSUserDefaults.standardUserDefaults stringForKey:n];if(!s||sscanf(s.UTF8String,"%d %d %d %d %d",&l,&t,&r,&b,&z)!=5||r-l<320||b-t<200)return YES;
 WINDOWPLACEMENT p{sizeof p};p.showCmd=SW_HIDE;p.rcNormalPosition=tuck({l,t,r,b});laying=true;SetWindowPlacement(hwnd,&p);laying=false;big=z;return YES;}
-(void)setFrameTopLeftPoint:(NSPoint)p{}-(void)setContentSize:(NSSize)z{RECT q{0,0,LONG(z.width*scale),LONG(z.height*scale)};AdjustWindowRectEx(&q,WS_OVERLAPPEDWINDOW,0,0);SetWindowPos(hwnd,0,0,0,q.right-q.left,q.bottom-q.top,SWP_NOMOVE|SWP_NOZORDER);}-(void)toggleFullScreen:(id)s{full(self);}-(void)displayIfNeeded{showAll();}-(void)close{[NSApp terminate:nil];}-(void)miniaturize:(id)s{ShowWindow(hwnd,SW_MINIMIZE);}-(void)deminiaturize:(id)s{ShowWindow(hwnd,SW_RESTORE);}-(NSRect)convertRectToScreen:(NSRect)r{return r;}-(void)setFrame:(NSRect)r display:(BOOL)d{[self setContentSize:r.size];}-(void*)kitHandle{return hwnd;}-(void)keyDown:(NSEvent*)e{}
-(void)sendEvent:(NSEvent*)e{
 const NSEventType t=e.type;if(t==NSEventTypeKeyDown){[self.firstResponder keyDown:e];return;}if(t==NSEventTypeKeyUp){[self.firstResponder keyUp:e];return;}if(t==NSEventTypeFlagsChanged){[self.firstResponder flagsChanged:e];return;}
 NSView *on=grab?:[content hitTest:e.locationInWindow];switch(t){case NSEventTypeLeftMouseDown:grab=on;if([on acceptsFirstResponder])[self makeFirstResponder:on];[on mouseDown:e];break;case NSEventTypeLeftMouseUp:{NSView *g=grab?:on;grab=nil;[g mouseUp:e];break;}case NSEventTypeLeftMouseDragged:[on mouseDragged:e];break;case NSEventTypeMouseMoved:[on mouseMoved:e];break;case NSEventTypeScrollWheel:[on scrollWheel:e];break;case NSEventTypeRightMouseDown:[on rightMouseDown:e];break;case NSEventTypeRightMouseUp:[on rightMouseUp:e];break;default:break;}
}
@end
@implementation NSPanel @synthesize becomesKeyOnlyIfNeeded;@end
// ---------- 应用 ----------
NSApplication *NSApp;
// 结束以后，系统要等每条线程都轮到一回处理器才把内存和文件放手。显卡驱动往窗口送画面时自己建了几条最低优先级的（D3D Background Thread、nvwgf2umx），电脑一忙就轮不上：
// 窗口早没了，进程还占着几百兆和素材文件，拖过两分多钟，那时盖新版写不进去（2026-12-28）。走之前全提到正常
static void hurry(){SetPriorityClass(GetCurrentProcess(),NORMAL_PRIORITY_CLASS);const HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);if(s==INVALID_HANDLE_VALUE)return;THREADENTRY32 e{sizeof e};
 for(BOOL on=Thread32First(s,&e);on;on=Thread32Next(s,&e))if(e.th32OwnerProcessID==GetCurrentProcessId())if(const HANDLE h=OpenThread(THREAD_SET_INFORMATION,FALSE,e.th32ThreadID)){SetThreadPriority(h,THREAD_PRIORITY_NORMAL);CloseHandle(h);}
 CloseHandle(s);}
static bool leaving;void kit_last(){atexit([]{if(!leaving)return;fflush(0);if(!getenv("QUIT_OLD"))hurry();TerminateProcess(GetCurrentProcess(),0);});}      // main 头一句登记，所以最后一个跑：该存的都存完了，当场结束。再往下是拆线程库，后台还有线程在等，一醒就叫停（2026-12-27，城里按 Alt+F4 四回中一回）
@implementation NSApplication{NSEvent *cur;bool over;} @synthesize delegate,mainMenu;
+(void)load{mainID=GetCurrentThreadId();SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);bells=new std::remove_pointer_t<decltype(bells)>();stage_glass();stir=CreateEventW(0,0,0,0);dispatch_main_wake(stir);}
+(NSApplication*)sharedApplication{if(!NSApp)NSApp=[NSApplication new];return NSApp;}
-(BOOL)isActive{return active;}-(NSWindow*)keyWindow{return active?stageWin:nil;}-(NSWindow*)mainWindow{return stageWin;}-(NSArray*)windows{return stageWin?@[stageWin]:@[];}-(NSEvent*)currentEvent{return cur;}-(BOOL)setActivationPolicy:(NSApplicationActivationPolicy)p{return YES;}-(void)finishLaunching{}-(void)activateIgnoringOtherApps:(BOOL)b{if(hwnd)SetForegroundWindow(hwnd);}-(void)deactivate{}
-(void)sendEvent:(NSEvent*)e{cur=e;[stageWin sendEvent:e];}-(void)postEvent:(NSEvent*)e atStart:(BOOL)b{dispatch_async(dispatch_get_main_queue(),^{[self sendEvent:e];});}-(void)stop:(id)s{over=true;}
-(void)run{smith=[[NSThread alloc]initWithBlock:^{SetThreadDescription(GetCurrentThread(),L"合成");SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_HIGHEST);forge();}];[smith start];while(!over)[NSRunLoop.mainRunLoop spin:1];}
-(void)terminate:(id)s{static bool once;if(once)return;once=true;[NSNotificationCenter.defaultCenter postNotificationName:NSApplicationWillTerminateNotification object:self];extern void (*kit_left)();if(kit_left)kit_left();closing=true;lift();fflush(0);leaving=true;exit(0);}
@end
#endif
