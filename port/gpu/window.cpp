// Windows 的窗口、键盘、鼠标、手柄。键怎么变成动作只写在这里；手柄走系统的 XInput。输入层 main/app/input.h 的那几个口子也在这儿实现
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
extern "C" int win_calm(void){BOOL on=TRUE;return SystemParametersInfoW(0x1042/* SPI_GETCLIENTAREAANIMATION */,0,&on,0)&&!on;}      // 系统里关了动画
#include <windowsx.h>
#include <xinput.h>
#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <cmath>
#include "stage.h"
#include "app/input.h"
static HWND win;static std::mutex gate;static std::deque<StageDo> todo;static std::wstring hint;static std::atomic<bool> closed{false},drawn{false};static std::atomic<int> W{0},H{0};static std::atomic<double> hz{60};
static std::wstring wide(const char *s){int n=MultiByteToWideChar(CP_UTF8,0,s,-1,0,0);std::wstring w(n?n-1:0,0);if(n)MultiByteToWideChar(CP_UTF8,0,s,-1,w.data(),n);return w;}
static void put(int act,float v=0,float x=0,float y=0,int again=0){std::lock_guard<std::mutex> l(gate);if(act==DO_MOVE&&!todo.empty()&&todo.back().act==DO_MOVE){todo.back().x=x;todo.back().y=y;return;}todo.push_back({act,v,x,y,again});}
int stage_next_do(StageDo *d){std::lock_guard<std::mutex> l(gate);if(todo.empty())return 0;*d=todo.front();todo.pop_front();return 1;}
void stage_size(int *w,int *h){*w=W;*h=H;}int stage_shown(void){return W>0&&H>0;}int stage_closed(void){return closed;}double stage_hz(void){return hz;}
double stage_now(void){static LARGE_INTEGER f;if(!f.QuadPart)QueryPerformanceFrequency(&f);LARGE_INTEGER t;QueryPerformanceCounter(&t);return double(t.QuadPart)/f.QuadPart;}
void stage_until(double t){static thread_local HANDLE h=CreateWaitableTimerExW(0,0,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);const double s=t-stage_now();if(s<=0)return;LARGE_INTEGER d;d.QuadPart=-(LONGLONG)(s*1e7);if(h&&SetWaitableTimer(h,&d,0,0,0,0))WaitForSingleObject(h,1000);else Sleep(DWORD(s*1000));}
static void screenOf(){MONITORINFOEXW m;m.cbSize=sizeof m;GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&m);DEVMODEW d{};d.dmSize=sizeof d;if(EnumDisplaySettingsW(m.szDevice,ENUM_CURRENT_SETTINGS,&d)&&d.dmDisplayFrequency>1)hz=d.dmDisplayFrequency;}
static void full(){                                         // 无边框铺满所在的那块屏，再按回来
 static WINDOWPLACEMENT was{sizeof was};const LONG s=GetWindowLongW(win,GWL_STYLE);if(s&WS_OVERLAPPEDWINDOW){MONITORINFO m{sizeof m};GetWindowPlacement(win,&was);GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongW(win,GWL_STYLE,s&~WS_OVERLAPPEDWINDOW);SetWindowPos(win,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_NOOWNERZORDER|SWP_FRAMECHANGED);}
 else{SetWindowLongW(win,GWL_STYLE,s|WS_OVERLAPPEDWINDOW);SetWindowPlacement(win,&was);SetWindowPos(win,0,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);}
}
static bool filled(){return !(GetWindowLongW(win,GWL_STYLE)&WS_OVERLAPPEDWINDOW);}
static bool key(int k,int again){                           // 和 keyboard.inc 同一套键
 switch(k){
  case VK_LEFT:put(ACT_STEER,-1,0,0,again);break;case VK_RIGHT:put(ACT_STEER,1,0,0,again);break;case VK_UP:put(DO_SAIL,.25f,0,0,again);break;case VK_DOWN:put(DO_SAIL,-.25f,0,0,again);break;
  case VK_OEM_4:put(ACT_LOOK,-1,0,0,again);break;case VK_OEM_6:put(ACT_LOOK,1,0,0,again);break;case VK_OEM_MINUS:put(DO_ZOOM,1,0,0,again);break;case VK_OEM_PLUS:put(DO_ZOOM,-1,0,0,again);break;
  case VK_SPACE:if(!again)put(ACT_PAUSE);break;case 'V':if(!again)put(ACT_SPEED);break;case 'C':if(!again)put(ACT_LOCK);break;case 'X':if(!again)put(DO_STOP);break;case 'A':if(!again)put(DO_RESUME);break;case VK_RETURN:if(!again)put(ACT_CAST);break;
  case VK_F11:if(!again)full();break;case VK_ESCAPE:if(!again&&filled())full();break;default:return false;}
 hand_used(HAND_KEYS);return true;
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
 auto at=[&](POINT p,int act,float v=0){const float f=std::fmin(W/1920.f,H/1080.f);if(f>0)put(act,v,p.x/f,p.y/f);};
 switch(m){
  case WM_SIZE:W=a==SIZE_MINIMIZED?0:LOWORD(b);H=a==SIZE_MINIMIZED?0:HIWORD(b);return 0;
  case WM_MOVE:case WM_DISPLAYCHANGE:screenOf();break;
  case WM_KEYDOWN:if(key(int(a),b>>30&1))return 0;break;
  case WM_SYSKEYDOWN:if(a==VK_RETURN&&!(b>>30&1)){full();return 0;}break;
  case WM_LBUTTONDOWN:SetCapture(w);hand_used(HAND_KEYS);at({GET_X_LPARAM(b),GET_Y_LPARAM(b)},DO_DOWN);return 0;
  case WM_MOUSEMOVE:if(a&MK_LBUTTON)at({GET_X_LPARAM(b),GET_Y_LPARAM(b)},DO_MOVE);return 0;
  case WM_LBUTTONUP:ReleaseCapture();at({GET_X_LPARAM(b),GET_Y_LPARAM(b)},DO_UP);return 0;
  case WM_MOUSEWHEEL:{POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)};ScreenToClient(w,&p);hand_used(HAND_KEYS);at(p,DO_WHEEL,GET_WHEEL_DELTA_WPARAM(a)/120.f);return 0;}
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{PAINTSTRUCT s;HDC d=BeginPaint(w,&s);if(!drawn){RECT r;GetClientRect(w,&r);HBRUSH k=CreateSolidBrush(RGB(14,22,34));FillRect(d,&r,k);DeleteObject(k);std::wstring t;{std::lock_guard<std::mutex> l(gate);t=hint;}
   HFONT f=CreateFontW(-std::max(18,int(r.bottom/32)),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI"),o=(HFONT)SelectObject(d,f);SetBkMode(d,TRANSPARENT);SetTextColor(d,RGB(226,206,160));DrawTextW(d,t.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);SelectObject(d,o);DeleteObject(f);}EndPaint(w,&s);return 0;}
  case WM_CLOSE:closed=true;return 0;                       // 画面那条线程收完尾再退，别从它手底下把窗口抽走
 }
 return DefWindowProcW(w,m,a,b);
}
void stage_poke(int what,int a,int b){
 const float f=std::fmin(W/1920.f,H/1080.f);auto P=[&](int x,int y){return MAKELPARAM(int(x*f),int(y*f));};
 if(what==0){PostMessageW(win,WM_KEYDOWN,a,1);PostMessageW(win,WM_KEYUP,a,0xC0000001);}else if(what==1){PostMessageW(win,WM_LBUTTONDOWN,MK_LBUTTON,P(a,b));PostMessageW(win,WM_LBUTTONUP,0,P(a,b));}
 else if(what==2){PostMessageW(win,WM_LBUTTONDOWN,MK_LBUTTON,P(960,700));for(int i=1;i<=10;i++)PostMessageW(win,WM_MOUSEMOVE,MK_LBUTTON,P(960+a*i/10,700+b*i/10));PostMessageW(win,WM_LBUTTONUP,0,P(960+a,700+b));}
 else if(what==3)PostMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(0,WORD(short(a*120))),0);else if(what==4){ShowWindow(win,SW_MINIMIZE);std::thread([]{Sleep(2000);ShowWindow(win,SW_RESTORE);}).detach();}
}
void stage_hint(const char *t){{std::lock_guard<std::mutex> l(gate);hint=wide(t);}drawn=!t[0];if(win)InvalidateRect(win,0,FALSE);}
void *stage_window(const char *title,const char *t){
 hint=wide(t);HANDLE up=CreateEventW(0,0,0,0);std::thread([up,name=wide(title)]{
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);WNDCLASSEXW c{sizeof c};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(0);c.hCursor=LoadCursorW(0,(LPCWSTR)IDC_ARROW);c.lpszClassName=L"uw4";RegisterClassExW(&c);
  RECT s;SystemParametersInfoW(SPI_GETWORKAREA,0,&s,0);int h=int((s.bottom-s.top)*.8),w=h*16/9;if(w>(s.right-s.left)*.9)w=int((s.right-s.left)*.9),h=w*9/16;if(const char *z=getenv("STAGE_SIZE"))sscanf(z,"%dx%d",&w,&h);RECT r{0,0,w,h};AdjustWindowRectEx(&r,WS_OVERLAPPEDWINDOW,0,0);
  win=CreateWindowExW(0,L"uw4",name.c_str(),WS_OVERLAPPEDWINDOW,s.left+((s.right-s.left)-(r.right-r.left))/2,s.top+std::max(0L,((s.bottom-s.top)-(r.bottom-r.top))/2),r.right-r.left,r.bottom-r.top,0,0,c.hInstance,0);
  screenOf();ShowWindow(win,SW_SHOW);SetForegroundWindow(win);if(getenv("STAGE_FULL"))full();SetEvent(up);MSG m;while(GetMessageW(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}}).detach();
 WaitForSingleObject(up,INFINITE);CloseHandle(up);return win;
}
// ---------- main/app/input.h ----------
static std::atomic<int> last{HAND_KEYS},fixed_{-1},turns{0};static void(*sinks[4])(const HandPad*);static int nSink;
int hand_fixed(void){return fixed_;}int hand_now(void){const int f=fixed_;return f>=0?f:last.load();}int hand_turns(void){return turns;}
void hand_used(int k){const int was=hand_now();last=k;if(hand_now()!=was)turns++;}void hand_fix(int k){const int was=hand_now();fixed_=k;if(hand_now()!=was)turns++;}
const char *hand_word(int act){return "";}int hand_act(const char *l){return -1;}      // 键名表还在 main/app/input.m 里，画页面时再接
void hand_pad_to(void(*sink)(const HandPad*)){for(int i=0;i<nSink;i++)if(sinks[i]==sink)return;if(nSink<4)sinks[nSink++]=sink;}
void hand_listen(void){                                     // 四个口，一秒看 125 回；没插手柄时一秒问一回，问空口很费
 static bool once;if(once)return;once=true;HMODULE h=LoadLibraryW(L"xinput1_4.dll");auto get=h?(DWORD(WINAPI*)(DWORD,XINPUT_STATE*))GetProcAddress(h,"XInputGetState"):nullptr;if(!get)return;
 std::thread([get]{HandPad was{};for(;;){XINPUT_STATE s{};int on=-1;for(int i=0;i<4&&on<0;i++)if(get(i,&s)==ERROR_SUCCESS)on=i;HandPad p{};
  if(on>=0){const auto &g=s.Gamepad;static const int M[][2]={{XINPUT_GAMEPAD_A,PAD_A},{XINPUT_GAMEPAD_B,PAD_B},{XINPUT_GAMEPAD_X,PAD_X},{XINPUT_GAMEPAD_Y,PAD_Y},{XINPUT_GAMEPAD_LEFT_THUMB,PAD_LS},{XINPUT_GAMEPAD_RIGHT_THUMB,PAD_RS},{XINPUT_GAMEPAD_LEFT_SHOULDER,PAD_L},{XINPUT_GAMEPAD_RIGHT_SHOULDER,PAD_R},{XINPUT_GAMEPAD_START,PAD_PLUS},{XINPUT_GAMEPAD_BACK,PAD_MINUS},{XINPUT_GAMEPAD_DPAD_LEFT,PAD_LEFT},{XINPUT_GAMEPAD_DPAD_UP,PAD_UP},{XINPUT_GAMEPAD_DPAD_RIGHT,PAD_RIGHT},{XINPUT_GAMEPAD_DPAD_DOWN,PAD_DOWN}};
   for(auto &m:M)if(g.wButtons&m[0])p.down|=m[1];if(g.bLeftTrigger>60)p.down|=PAD_ZL;if(g.bRightTrigger>60)p.down|=PAD_ZR;auto a=[](SHORT v){return std::fmax(-1.f,v/32767.f);};p.lx=a(g.sThumbLX);p.ly=a(g.sThumbLY);p.rx=a(g.sThumbRX);p.ry=a(g.sThumbRY);
   if(p.down||std::fabs(p.lx)>.35f||std::fabs(p.ly)>.35f||std::fabs(p.rx)>.35f||std::fabs(p.ry)>.35f)hand_used(HAND_PAD);}
  if(memcmp(&p,&was,sizeof p)){was=p;if(GetForegroundWindow()!=win)p=HandPad{};for(int i=0;i<nSink;i++)sinks[i](&p);}Sleep(on<0?1000:8);}}).detach();
}
