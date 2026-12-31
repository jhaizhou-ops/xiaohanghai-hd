// 索尼的手柄（PS4、PS5），直接读。Windows 自带的 XInput 只认 Xbox 那一套，从前要先加进 Steam 才能用（2026-12-31 内测 某位玩家）
// 只读不写：不发“换成完整报告”那一句，别的软件（Steam）照用它的。插线一份报告 64 字节；蓝牙不发那一句，来的是短的那种，开头十个字节一样排
// Steam 替游戏把手柄换成 Xbox 样子时，会在环境里写明哪几只不用管，照它的，只走 XInput。别的软件造出来的那只和真的这只会同时在，上头几只合成一只（app/input.m 的 tell），按一下还是一下
struct SonyIds{WORD pid;bool five;const char *name;};static const SonyIds SONY[]={{0x05c4,false,"PS4"},{0x09cc,false,"PS4"},{0x0ba0,false,"PS4 接收器"},{0x0ce6,true,"PS5"},{0x0df2,true,"PS5 高级版"}};
// 一份报告读成手柄：down 前十二位是上面 b[] 的次序，后四位十字键上下左右；a 是左杆、右杆（往右、往上为正）和两个扳机。不认得的报告回 false
static bool sonyRead(bool five,bool wire,const uint8_t *r,size_t n,unsigned &down,float a[6]){
 const uint8_t *s,*k,*t;if(n<10)return false;
 if(r[0]==0x31&&five&&n>=12)s=r+2,t=r+6,k=r+9;               // PS5 蓝牙的完整报告：别的软件叫它换过
 else if(r[0]==0x11&&!five&&n>=12)s=r+3,k=r+7,t=r+10;        // PS4 蓝牙的完整报告
 else if(r[0]!=1)return false;
 else if(five&&wire)s=r+1,t=r+5,k=r+8;                       // PS5 插线
 else s=r+1,k=r+5,t=r+8;                                     // PS4，和 PS5 蓝牙短的那种
 auto x=[](uint8_t v){return v<128?(v-128)/128.f:(v-128)/127.f;};a[0]=x(s[0]);a[1]=-x(s[1]);a[2]=x(s[2]);a[3]=-x(s[3]);a[4]=t[0]/255.f;a[5]=t[1]/255.f;
 static const unsigned F[4]={0x20,0x40,0x10,0x80};down=0;for(int i=0;i<4;i++)if(k[0]&F[i])down|=1u<<i;      // 叉 圈 方 三角
 static const unsigned G[8]={1,2,4,8,0x20,0x10,0x40,0x80};for(int i=0;i<8;i++)if(k[1]&G[i])down|=1u<<(4+i);      // L1 R1 L2 R2 Options Create L3 R3
 if(k[2]&2)down|=1u<<9;                                      // 按下触摸板，当 Create
 static const uint8_t H[9]={1,1|8,8,2|8,2,2|4,4,1|4,0};const int h=k[0]&15;down|=unsigned(H[h>8?8:h])<<12;return true;}      // 十字键从上起顺时针八个方向，8 是没按
static GCController *sony[4];static std::atomic<double> sonyLast{-99};      // sonyLast：最近一回有人碰它
static void sonyGone(int i){GCController *c=sony[i];if(!c)return;sony[i]=nil;padSaid(10+i,nil);fprintf(stderr,"[手柄] 索尼的拔了\n");[NSNotificationCenter.defaultCenter postNotificationName:GCControllerDidDisconnectNotification object:c];}
static void sonyTell(int i,const char *name,bool wire,unsigned down,const float a[6]){      // 主线程上
 GCController *c=sony[i];if(!c){c=[GCController new];c->g=[GCExtendedGamepad new];c->g->home=c;c->make=2;sony[i]=c;fprintf(stderr,"[手柄] 索尼的，%s，%s\n",name,wire?"插线":"蓝牙");[NSNotificationCenter.defaultCenter postNotificationName:GCControllerDidConnectNotification object:c];}
 GCExtendedGamepad *g=c->g;for(int j=0;j<12;j++)g->b[j]->v=down>>j&1;g->b[6]->v=std::fmax(g->b[6]->v,a[4]);g->b[7]->v=std::fmax(g->b[7]->v,a[5]);for(int j=0;j<4;j++)g->d[0]->b[j]->v=down>>(12+j)&1;
 g->d[1]->x->v=a[0];g->d[1]->y->v=a[1];g->d[2]->x->v=a[2];g->d[2]->y->v=a[3];
 if(down||a[4]>.25f||a[5]>.25f||fabsf(a[0])>.3f||fabsf(a[1])>.3f||fabsf(a[2])>.3f||fabsf(a[3])>.3f){extern std::atomic<double> kit_touch;sonyLast=kit_touch=CACurrentMediaTime();}
 padSaid(10+i,g);if(g.valueChangedHandler)g.valueChangedHandler(g,nil);}
// 一只手柄一条线：等报告，变了才上主线程说。r 是报告，n 几个字节
struct SonyFeed{bool any=false;unsigned down=0;float a[6]={},raw[2]={};Stuck held;      // raw：右杆没改过的数
 void take(int i,const SonyIds &m,bool wire,const uint8_t *r,size_t n){unsigned d;float v[6];if(!sonyRead(m.five,wire,r,n,d,v))return;raw[0]=v[2];raw[1]=v[3];tell(i,m,wire,d,v);}
 // 半天没有新报告（蓝牙断了还没报拔掉），也得看它停了多久
 void idle(int i,const SonyIds &m,bool wire){if(!any)return;float v[6];memcpy(v,a,sizeof v);v[2]=raw[0];v[3]=raw[1];tell(i,m,wire,down,v);}
 void tell(int i,const SonyIds &m,bool wire,unsigned d,float *v){char who[40];snprintf(who,sizeof who,"索尼 %s",m.name);held.look(raw[0],raw[1],who);if(held.on)v[2]=v[3]=0;bool same=any&&d==down;for(int j=0;same&&j<6;j++)same=fabsf(v[j]-a[j])<.012f;if(same)return;      // 杆子自己抖一两格不算
  any=true;down=d;memcpy(a,v,sizeof a);const char *name=m.name;std::array<float,6> w;std::copy(v,v+6,w.begin());dispatch_async(dispatch_get_main_queue(),^{sonyTell(i,name,wire,d,w.data());});}};
static bool sonySkip(WORD pid){char s[4096]="";GetEnvironmentVariableA("SDL_GAMECONTROLLER_IGNORE_DEVICES",s,sizeof s);for(char *p=s;*p;p++)*p=char(tolower(*p));char k[24];snprintf(k,sizeof k,"0x054c/0x%04x",pid);return strstr(s,k)!=nullptr;}
static void sonyWatch(){
 struct Attr{ULONG size;USHORT vid,pid,ver;};struct Caps{USHORT usage,page,in,rest[29];};struct Face{DWORD size;GUID id;DWORD flags;ULONG_PTR no;};struct Path{DWORD size;WCHAR at[600];};
 HMODULE hid=LoadLibraryW(L"hid.dll"),setup=LoadLibraryW(L"setupapi.dll");if(!hid||!setup)return;
#define F(h,n,r,...) auto n=(r(WINAPI*)(__VA_ARGS__))GetProcAddress(h,#n);if(!n)return;
 F(hid,HidD_GetHidGuid,void,GUID*)F(hid,HidD_GetAttributes,BOOLEAN,HANDLE,Attr*)F(hid,HidD_GetPreparsedData,BOOLEAN,HANDLE,void**)F(hid,HidD_FreePreparsedData,BOOLEAN,void*)F(hid,HidP_GetCaps,LONG,void*,Caps*)
 F(setup,SetupDiGetClassDevsW,HANDLE,const GUID*,const WCHAR*,HWND,DWORD)F(setup,SetupDiEnumDeviceInterfaces,BOOL,HANDLE,void*,const GUID*,DWORD,Face*)F(setup,SetupDiGetDeviceInterfaceDetailW,BOOL,HANDLE,Face*,Path*,DWORD,DWORD*,void*)F(setup,SetupDiDestroyDeviceInfoList,BOOL,HANDLE)
#undef F
 static std::mutex gate;static std::map<std::wstring,int> open_;static std::set<std::wstring> said;      // 正读着的，占第几格
 GUID id;HidD_GetHidGuid(&id);
 for(;;Sleep(2000))@autoreleasepool{                         // 两秒看一眼有没有新插的
  HANDLE all=SetupDiGetClassDevsW(&id,0,0,0x12);if(all==INVALID_HANDLE_VALUE)continue;Face f{sizeof f};
  for(DWORD n=0;SetupDiEnumDeviceInterfaces(all,0,&id,n,&f);n++){static Path p;p.size=8;if(!SetupDiGetDeviceInterfaceDetailW(all,&f,&p,sizeof p,0,0))continue;std::wstring at=p.at;for(auto &c:at)c=towlower(c);
   if(at.find(L"054c")==at.npos)continue;                     // 名字里没有索尼的号，不去碰它。蓝牙的写成 vid&0002054c
   {std::lock_guard<std::mutex> l(gate);if(open_.count(at))continue;}
   const HANDLE h=CreateFileW(p.at,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,0);if(h==INVALID_HANDLE_VALUE)continue;
   Attr t{sizeof t};Caps c{};void *d=0;const SonyIds *m=nullptr;if(HidD_GetAttributes(h,&t)&&t.vid==0x054c)for(auto &s:SONY)if(s.pid==t.pid)m=&s;
   if(m&&HidD_GetPreparsedData(h,&d)){HidP_GetCaps(d,&c);HidD_FreePreparsedData(d);}
   if(!m||c.page!=1||c.usage!=5||c.in<10){CloseHandle(h);continue;}
   if(sonySkip(t.pid)){if(said.insert(at).second)fprintf(stderr,"[手柄] 索尼的，%s，Steam 替它换成了 Xbox 的样子，照 Steam 的\n",m->name);CloseHandle(h);continue;}
   int seat=-1;{std::lock_guard<std::mutex> l(gate);bool used[4]{};for(auto &o:open_)used[o.second]=true;for(int i=3;i>=0;i--)if(!used[i])seat=i;if(seat>=0)open_[at]=seat;}if(seat<0){CloseHandle(h);continue;}
   const size_t size=c.in;const bool wire=size==64;const SonyIds ids=*m;
   [NSThread detachNewThreadWithBlock:^{SonyFeed feed;std::vector<uint8_t> r(size);OVERLAPPED o{};o.hEvent=CreateEventW(0,1,0,0);
    for(;;)@autoreleasepool{DWORD got=0;ResetEvent(o.hEvent);if(!ReadFile(h,r.data(),DWORD(size),0,&o)&&GetLastError()!=ERROR_IO_PENDING)break;while(WaitForSingleObject(o.hEvent,1000)==WAIT_TIMEOUT)feed.idle(seat,ids,wire);if(!GetOverlappedResult(h,&o,&got,1))break;if(got)feed.take(seat,ids,wire,r.data(),got);}
    CloseHandle(o.hEvent);CloseHandle(h);{std::lock_guard<std::mutex> l(gate);open_.erase(at);}dispatch_async(dispatch_get_main_queue(),^{sonyGone(seat);});}];}
  SetupDiDestroyDeviceInfoList(all);}
}
// 走查：手上没有真手柄，把报告一个字节一个字节写进来，从认报告那步起走真路。遥控 sony 产品号 1插线0蓝牙 十六进制；sony 0 是拔掉
extern "C" void sony_fake(unsigned pid,int wire,const char *hex){static SonyFeed feed;if(!pid){feed={};dispatch_async(dispatch_get_main_queue(),^{sonyGone(0);});return;}std::vector<uint8_t> r;for(;isxdigit(hex[0])&&isxdigit(hex[1]);hex+=2){unsigned v;sscanf(hex,"%2x",&v);r.push_back(uint8_t(v));}for(auto &m:SONY)if(m.pid==pid)feed.take(0,m,wire,r.data(),r.size());}
