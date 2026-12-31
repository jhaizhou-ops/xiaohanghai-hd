// av_out.cpp 里只属于 Windows 的那一份（WASAPI）；安卓的在 port/android/av_and.inc，两边同名
#if AV_PART==1
#define WIN32_LEAN_AND_MEAN
#define INITGUID
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#include <functiondiscoverykeys_devpkey.h>
static HANDLE bell(){static HANDLE h=CreateEventW(0,0,0,0);return h;}static void sys_poke(){SetEvent(bell());}static void sys_heed(){WaitForSingleObject(bell(),INFINITE);}
static void sys_name(const char *n){wchar_t w[64];MultiByteToWideChar(CP_UTF8,0,n,-1,w,64);SetThreadDescription(GetCurrentThread(),w);}
#elif AV_PART==2
static std::atomic<bool> moved{false};static HANDLE tick;
struct Watch:IMMNotificationClient{      // 只关心默认的出声口换了没有
 ULONG STDMETHODCALLTYPE AddRef()override{return 1;}ULONG STDMETHODCALLTYPE Release()override{return 1;}HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i,void **o)override{if(IsEqualIID(i,__uuidof(IUnknown))||IsEqualIID(i,__uuidof(IMMNotificationClient))){*o=this;return S_OK;}*o=0;return E_NOINTERFACE;}
 HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f,ERole r,LPCWSTR)override{if(f==eRender&&r==eConsole){moved=true;SetEvent(tick);}return S_OK;}};
struct Card{IMMDevice *d=0;IAudioClient *c=0;IAudioRenderClient *w=0;UINT32 room=0;int ch=2,per=0;uint64_t late=0;
 void shut(){if(c)c->Stop();if(w)w->Release();if(c)c->Release();if(d)d->Release();*this={};}
 bool open(IMMDeviceEnumerator *all){
  if(FAILED(all->GetDefaultAudioEndpoint(eRender,eConsole,&d))||FAILED(d->Activate(__uuidof(IAudioClient),CLSCTX_ALL,0,(void**)&c)))return shut(),false;
  WAVEFORMATEX *m=0;if(FAILED(c->GetMixFormat(&m)))return shut(),false;auto x=(WAVEFORMATEXTENSIBLE*)m;const bool same=m->nSamplesPerSec==RATE&&m->wBitsPerSample==32&&(m->wFormatTag==WAVE_FORMAT_IEEE_FLOAT||(m->wFormatTag==WAVE_FORMAT_EXTENSIBLE&&x->SubFormat.Data1==WAVE_FORMAT_IEEE_FLOAT));bool ok=false;
  if(same){      // 声卡本来就是 48 千赫浮点：要最小的一段，能到几毫秒
   IAudioClient3 *t=0;UINT32 def=0,step=0,least=0,most=0;if(SUCCEEDED(c->QueryInterface(__uuidof(IAudioClient3),(void**)&t))&&SUCCEEDED(t->GetSharedModeEnginePeriod(m,&def,&step,&least,&most))&&step){UINT32 want=(240+step-1)/step*step;want=want<least?least:want>most?most:want;if(SUCCEEDED(t->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK,want,m,0)))ok=true,per=int(want),ch=m->nChannels;}if(t)t->Release();}
  if(!ok){      // 别的采样率：交 48 千赫两声道，让系统去换
   if(per==0){c->Release();c=0;if(FAILED(d->Activate(__uuidof(IAudioClient),CLSCTX_ALL,0,(void**)&c)))return CoTaskMemFree(m),shut(),false;}
   WAVEFORMATEX f={WAVE_FORMAT_IEEE_FLOAT,2,RATE,RATE*8,8,32,0};ok=SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,0,0,&f,0));REFERENCE_TIME p=100000,q;c->GetDevicePeriod(&p,&q);per=int(p*RATE/10000000);ch=2;}
  CoTaskMemFree(m);REFERENCE_TIME l=0;if(!ok||FAILED(c->GetBufferSize(&room))||FAILED(c->SetEventHandle(tick))||FAILED(c->GetService(__uuidof(IAudioRenderClient),(void**)&w)))return shut(),false;if(SUCCEEDED(c->GetStreamLatency(&l)))late=uint64_t(l)*100;
  {IPropertyStore *s=0;PROPVARIANT v;PropVariantInit(&v);std::lock_guard<std::mutex> g(named);title[0]=0;if(SUCCEEDED(d->OpenPropertyStore(STGM_READ,&s))&&SUCCEEDED(s->GetValue(PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR)WideCharToMultiByte(CP_UTF8,0,v.pwszVal,-1,title,sizeof title,0,0);PropVariantClear(&v);if(s)s->Release();}
  return true;}};
static void run(){
 CoInitializeEx(0,COINIT_MULTITHREADED);SetThreadDescription(GetCurrentThread(),L"出声");DWORD k=0;AvSetMmThreadCharacteristicsW(L"Pro Audio",&k);tick=CreateEventW(0,0,0,0);
 IMMDeviceEnumerator *all=0;CoCreateInstance(__uuidof(MMDeviceEnumerator),0,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&all);static Watch watch;if(all)all->RegisterEndpointNotificationCallback(&watch);
 static float l[MOST],r[MOST];const bool hush=getenv("SILENT")||getenv("HUSH");FILE *tape=hush&&getenv("TAPE")?fopen(getenv("TAPE"),"wb"):nullptr;      // 自动检查：照样混、照样按钟点走，送出去的全是零。HUSH：只在这儿掐掉，前头各处以为真在放（SILENT 有几处干脆不放）；TAPE=文件 把本来要放的存下来听
 for(;;){Card c;moved=false;const bool ok=all&&c.open(all);period=ok?c.per:480;serial++;up=true;told();
  if(!ok){      // 没有声卡：按钟点把声音放掉，一秒看一回有没有新的
   uint64_t t=port_ns(),until=t+1000000000;while(!moved&&t<until){memset(l,0,480*4);memset(r,0,480*4);mix(l,r,480,t);t+=10000000;const uint64_t n=port_ns();if(t>n)WaitForSingleObject(tick,DWORD((t-n)/1000000));else if(n-t>200000000)t=n;}continue;}
  bool begun=false;
  while(!moved){UINT32 held=0;if(FAILED(c.c->GetCurrentPadding(&held)))break;unsigned n=c.room-held;if(n>unsigned(MOST))n=MOST;
   if(n){BYTE *b=0;if(FAILED(c.w->GetBuffer(n,&b)))break;memset(l,0,n*4);memset(r,0,n*4);mix(l,r,n,port_ns()+held*1000000000ull/RATE+c.late);auto f=(float*)b;
    if(tape)for(unsigned i=0;i<n;i++){const short s[2]={short(fmax(-1,fmin(1,l[i]))*32767),short(fmax(-1,fmin(1,r[i]))*32767)};fwrite(s,4,1,tape);}
    if(hush)memset(b,0,size_t(n)*c.ch*4);else if(c.ch==1)for(unsigned i=0;i<n;i++)f[i]=(l[i]+r[i])*.5f;else{if(c.ch>2)memset(b,0,size_t(n)*c.ch*4);for(unsigned i=0;i<n;i++)f[i*c.ch]=l[i],f[i*c.ch+1]=r[i];}
    if(FAILED(c.w->ReleaseBuffer(n,0)))break;}
   if(!begun){begun=true;if(FAILED(c.c->Start()))break;}if(WaitForSingleObject(tick,1000)==WAIT_TIMEOUT&&!moved)break;}      // 一秒没叫过：这张卡不灵了，重开
  c.shut();if(!moved)Sleep(50);}}
#endif
