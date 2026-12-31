"""双击打不开、弹一串数字：把能想到的崩法各摆一遍，看退出码是哪个。firstcrash.py 程序夹 [只跑名字里带这几个字的]
全在程序夹旁边的副本上做；系统防护开关用“只管这一个进程”的办法加（STARTUPINFOEX 的 MITIGATION_POLICY），不动系统设置；父进程先说好出错不弹框，子进程跟着不弹。六秒还活着算起来了，当场结束"""
import ctypes as C,os,shutil,struct,sys,time;from ctypes import wintypes as W;from pathlib import Path
sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);K=C.WinDLL('kernel32',use_last_error=True);K.SetErrorMode(0x8003);源=Path(sys.argv[1]).resolve();只=sys.argv[2:];台=源.parent/'头一下';shutil.rmtree(台,ignore_errors=True);台.mkdir()
class SI(C.Structure):_fields_=[('cb',W.DWORD),('r',W.LPWSTR),('d',W.LPWSTR),('t',W.LPWSTR),*[(n,W.DWORD) for n in('x','y','w','h','cx','cy','fa','fl')],('sw',W.WORD),('c2',W.WORD),('r2',C.c_void_p),('i',W.HANDLE),('o',W.HANDLE),('e',W.HANDLE)]
class SX(C.Structure):_fields_=[('s',SI),('a',C.c_void_p)]
class PI(C.Structure):_fields_=[('p',W.HANDLE),('t',W.HANDLE),('pid',W.DWORD),('tid',W.DWORD)]
K.CreateProcessW.argtypes=[W.LPCWSTR,W.LPWSTR,C.c_void_p,C.c_void_p,W.BOOL,W.DWORD,C.c_void_p,W.LPCWSTR,C.c_void_p,C.c_void_p];K.UpdateProcThreadAttribute.argtypes=[C.c_void_p,W.DWORD,C.c_size_t,C.c_void_p,C.c_size_t,C.c_void_p,C.c_void_p]
说={0xc0000005:'访问出错（玩家弹的就是这个）',0xc000001d:'不认的指令',0xc000007b:'文件坏或位数不对',0xc0000135:'缺文件',0xc0000139:'系统库里缺函数',0xc0000142:'初始化失败',0xc0000006:'读盘出错',0xc0000409:'自己叫停',0xc0000018:'地址冲突',0xc0000428:'签名不对'}
def 跑(exe,策略=0,策略2=0,环境=None):
    n=C.c_size_t();K.InitializeProcThreadAttributeList(None,1,0,C.byref(n));b=(C.c_char*n.value)();K.InitializeProcThreadAttributeList(b,1,0,C.byref(n));v=(C.c_uint64*2)(策略,策略2)
    if (策略 or 策略2) and not K.UpdateProcThreadAttribute(b,0,0x20007,v,16 if 策略2 else 8,None,None):return f'这台系统不认这个开关（{C.get_last_error()}）'
    x=SX();x.s.cb=C.sizeof(x);x.a=C.addressof(b) if 策略 or 策略2 else None;p=PI();家=台/'家';环境 and 环境.pop('留',0) or shutil.rmtree(家,ignore_errors=True);家.mkdir(exist_ok=True);e=dict(os.environ,GAME_HOME=家.as_posix(),SILENT='1',DM_AUDIO_MUTE='1',GATE_QUIET='1',**(环境 or {}));块=C.create_unicode_buffer('\0'.join(f'{k}={v}' for k,v in e.items())+'\0\0')
    if not K.CreateProcessW(str(exe),C.create_unicode_buffer(f'"{exe}"'),None,None,False,0x400|(0x80000 if x.a else 0),块,str(Path(exe).parent),C.byref(x),C.byref(p)):q=C.get_last_error();return f'起不来，系统说 {q}：{C.FormatError(q).strip()}'
    r=K.WaitForSingleObject(p.p,6000);c=W.DWORD();K.GetExitCodeProcess(p.p,C.byref(c))
    if r:
        窗=[];U=C.WinDLL('user32')
        @C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
        def 看(h,_):
            q=W.DWORD();U.GetWindowThreadProcessId(h,C.byref(q))
            if q.value==p.pid and U.IsWindowVisible(h):b=C.create_unicode_buffer(200);U.GetWindowTextW(h,b,200);窗.append(b.value)
            return True
        U.EnumWindows(看,0);有=(台/'家/起动.txt').exists();K.TerminateProcess(p.p,0);K.WaitForSingleObject(p.p,5000);K.CloseHandle(p.p);return ('起来了' if 有 else '六秒还没退，可我们一行也没跑到')+f'，窗口 {窗}'
    K.CloseHandle(p.p);return f'退出 0x{c.value:08x} {说.get(c.value,"")}'
def 试(名,f):
    if 只 and not any(k in 名 for k in 只):return
    try:r=f()
    except Exception as x:r='没摆成 '+repr(x)[:160]
    f=台/'家/起动.txt';记=[l.split('〕',1)[-1][:150] for l in f.read_text(encoding='utf-8').splitlines()] if f.exists() else None;print(f'{名}　→　{r}'+('' if 记 is None else '　记着：'+' ｜ '.join(记[1:] if len(记)>1 else 记)),flush=True)
原=源/'小航海时代.exe';字=原.read_bytes();pe=struct.unpack_from('<I',字,0x3c)[0];段={}
for i in range(struct.unpack_from('<H',字,pe+6)[0]):q=pe+24+struct.unpack_from('<H',字,pe+20)[0]+40*i;段[字[q:q+8].rstrip(b'\0').decode('latin1')]=struct.unpack_from('<IIII',字,q+8)
def 坏(改,名='小航海时代.exe',连=True):
    d=台/'坏';shutil.rmtree(d,ignore_errors=True);d.mkdir();b=bytearray(字);b=改(b) or b;(d/名).write_bytes(b)
    if 连:
        for p in 源.glob('*.dll'):shutil.copy(p,d)
        os.system(f'mklink /J "{d}\\game" "{源}\\game" >nul')
    r=跑(d/名);os.path.isdir(d/'game') and os.rmdir(d/'game');return r
def 抹(a,n):
    def f(b):b[a:a+n]=bytes(min(n,len(b)-a))
    return f
_,_,长,起=段['.text'];_,_,rl,rs=段['.rdata']
试('照原样',lambda:跑(原));试('一进门就崩',lambda:跑(原,环境={'GATE_CRASH':'1'}));试('进了 main、日志建好以前崩',lambda:跑(原,环境={'GATE_CRASH':'2','BOX':'1'}))
def 接着():
    跑(原,环境={'GATE_CRASH':'2'});r=跑(原,环境={'留':1,'BOX':'1'});q=[l for f in (台/'家').rglob('*.txt') if 'logs' in str(f) for l in f.read_text(encoding='utf-8',errors='replace').splitlines() if '早先没打开' in l];return r+'，日志里抄来 '+str(len(q))+' 行：'+' ｜ '.join(l[:90] for l in q)
试('崩一回再好好打开',接着);试('装作处理器太老（该弹人话，等着点）',lambda:跑(原,环境={'CPU_OLD':'1'}))
for k in(.1,.5,.9):试(f'程序文件坏：代码段 {k:.0%} 处抹掉一兆',lambda:坏(抹(起+int(长*k),1<<20)))
试('程序文件坏：代码段后一半全空（没解完、网盘没下全）',lambda:坏(抹(起+长//2,长-长//2)));试('程序文件坏：从中间起全空',lambda:坏(抹(len(字)//2,len(字)//2)));试('程序文件坏：最后一成全空',lambda:坏(抹(int(len(字)*.9),len(字)//10+9)))
试('程序文件坏：只读数据后一半全空',lambda:坏(抹(rs+rl//2,rl-rl//2)));试('程序文件坏：从中间截断',lambda:坏(lambda b:b[:len(b)//2]));试('程序文件坏：少最后一兆',lambda:坏(lambda b:b[:-(1<<20)]))
for k in range(8):试(f'程序文件坏：第 {k+1}/8 段抹掉一半',lambda k=k:坏(抹(len(字)*k//8+(4096 if not k else 0),len(字)//16)))
试('只解出一个程序，旁边什么也没有',lambda:坏(lambda b:None,连=False));试('路径又长又带中文',lambda:(lambda d:(d.mkdir(parents=True,exist_ok=True),shutil.copy(原,d/'小航海时代.exe'),跑(d/'小航海时代.exe'))[-1])(台/('很长的中文夹子'*7)/('再来一层带空格 的'*6)))
for 名,a,b in(('强制换地址加载',1<<8,0),('强制换地址，不能换的不许起',3<<8,0),('从下往上乱排地址',1<<16,0),('高位乱排地址',1<<20,0),('堆出错就停',1<<12,0),('严查句柄',1<<24,0),('不许用老画图口',1<<28,0),('不许外挂钩子进来',1<<32,0),('不许现生成代码',1<<36,0),('控制流防护',1<<40,0),('控制流防护，严的',3<<40,0),('只许加载微软签名的库',1<<44,0),('不许改字体',1<<48,0),('不许从网络路径加载库',1<<52,0),('不许低权限的库',1<<56,0),('只从系统夹加载',1<<60,0),('影子栈',0,1<<28),('影子栈，严的',0,3<<28)):试('防护开关：'+名,lambda:跑(原,a,b))
for l in('WIN8RTM','WIN7RTM','VISTASP2','WINXPSP3','HIGHDPIAWARE','DISABLEDXMAXIMIZEDWINDOWEDMODE'):试('兼容模式：'+l,lambda:跑(原,环境={'__COMPAT_LAYER':l}))
def 坏库(n):
    d=台/'库';shutil.rmtree(d,ignore_errors=True);d.mkdir();shutil.copy(原,d);b=bytearray(Path(os.environ['SystemRoot'],'System32',n).read_bytes());q=struct.unpack_from('<I',b,0x3c)[0];o=q+24+struct.unpack_from('<H',b,q+20)[0];vs,va,sz,at=struct.unpack_from('<IIII',b,o+8);b[at:at+sz]=bytes(sz);(d/n).write_bytes(b);return 跑(d/'小航海时代.exe')
for n in('winmm.dll','winhttp.dll','dwmapi.dll','avrt.dll'):试(f'程序旁边混进一个坏的 {n}',lambda:坏库(n))
shutil.rmtree(台,ignore_errors=True);print('走完')
