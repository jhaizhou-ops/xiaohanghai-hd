"""退出慢在哪一步：quitwin.py 输出目录 几轮 忙|闲 程序夹 [程序夹 …]。几个包轮着来；有 QUIT_OLD 这个开关的包，新法、旧法各来一回（旧法：结束前不提线程的优先级）。
忙：关窗口前后起一批低于正常的空转把处理器占满，最多二十几秒，自己收掉。都按玩家双击那样的优先级开（计划任务起的走查会被压低）。
每回真开到海上，发窗口关闭，记四步各在第几秒：存档落盘、画法存盘写完、叫了结束（退出码有了）、系统收完（句柄放手）。叫了结束以后 0.5 秒还没收完，记下剩的线程叫什么、从哪个模块起的、优先级多少"""
import ctypes as C,os,re,shutil,sys,time;from ctypes import wintypes as W;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();轮=int(sys.argv[2]);忙=sys.argv[3]=='忙';包=[(H/x).resolve() for x in sys.argv[4:]];K=C.WinDLL('kernel32',use_last_error=True);N=C.WinDLL('ntdll');U=C.windll.user32;U.PostMessageW.argtypes=[W.HWND,C.c_uint,C.c_size_t,C.c_ssize_t]
for f in('OpenThread','OpenProcess','CreateToolhelp32Snapshot','GetCurrentProcess'):getattr(K,f).restype=W.HANDLE
K.GetThreadDescription.argtypes=[W.HANDLE,C.POINTER(C.c_wchar_p)];N.NtQueryInformationThread.argtypes=[W.HANDLE,C.c_int,C.c_void_p,C.c_ulong,C.c_void_p];N.NtSetInformationProcess.argtypes=[W.HANDLE,C.c_int,C.c_void_p,C.c_ulong];K.SetPriorityClass.argtypes=[W.HANDLE,W.DWORD];K.GetPriorityClass.argtypes=[W.HANDLE];K.CloseHandle.argtypes=[W.HANDLE];K.GetExitCodeProcess.argtypes=[W.HANDLE,C.POINTER(W.DWORD)];K.WaitForSingleObject.argtypes=[W.HANDLE,W.DWORD]
class TE(C.Structure):_fields_=[(n,t) for n,t in(('size',W.DWORD),('use',W.DWORD),('tid',W.DWORD),('pid',W.DWORD),('base',C.c_long),('d',C.c_long),('f',W.DWORD))]
class ME(C.Structure):_fields_=[('size',W.DWORD),('id',W.DWORD),('pid',W.DWORD),('a',W.DWORD),('b',W.DWORD),('at',C.c_void_p),('len',W.DWORD),('h',C.c_void_p),('name',C.c_wchar*256),('path',C.c_wchar*260)]
K.Thread32First.argtypes=K.Thread32Next.argtypes=[W.HANDLE,C.POINTER(TE)];K.Module32FirstW.argtypes=K.Module32NextW.argtypes=[W.HANDLE,C.POINTER(ME)]
def 线程(pid):
    s=K.CreateToolhelp32Snapshot(4,0);e=TE(size=C.sizeof(TE));r={};k=K.Thread32First(s,C.byref(e))
    while k:
        if e.pid==pid:r[e.tid]=e.base
        k=K.Thread32Next(s,C.byref(e))
    K.CloseHandle(s);return r
def 名册(pid):
    s=K.CreateToolhelp32Snapshot(0x18,pid);m=ME(size=C.sizeof(ME));M=[];k=K.Module32FirstW(s,C.byref(m))
    while k:M.append((m.at,m.len,m.name));k=K.Module32NextW(s,C.byref(m))
    K.CloseHandle(s);r={}
    for t,b in 线程(pid).items():
        h=K.OpenThread(0x40,0,t);p=C.c_wchar_p();a=C.c_void_p()
        if h:K.GetThreadDescription(h,C.byref(p));N.NtQueryInformationThread(h,9,C.byref(a),8,None);K.CloseHandle(h)
        r[t]=(p.value or '无名',next((n for x,l,n in M if a.value and x<=a.value<x+l),'?'),b)
    return r
def 窗(pid):
    out=[]
    def f(h,_):
        k=W.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));r=W.RECT();U.GetClientRect(h,C.byref(r))
        if k.value==pid and U.IsWindowVisible(h) and r.right>600:out.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,W.HWND,C.c_void_p)(f),0);return out[0] if out else None
def 改(p,x):
    h=int(p._handle)
    K.SetPriorityClass(h,0x20);v=C.c_ulong(2);N.NtSetInformationProcess(h,33,C.byref(v),4);v=C.c_ulong(5);N.NtSetInformationProcess(h,39,C.byref(v),4)
    return K.GetPriorityClass(h)
账={};n=0
for k in range(轮):
    for A in(包 if k%2==0 else 包[::-1]):
        法=('旧法','新法') if b'QUIT_OLD' in (A/'小航海时代.exe').read_bytes() else ('旧法',)
        for x in(法 if k//2%2==0 else 法[::-1]):
            n+=1;d=O/f'{n:02}';(d/'v').mkdir(parents=True);(d/'ctl.txt').write_text('');ver=(A/'game/stamp.txt').read_text(encoding='utf-8')[:8];log=d/'log.txt'
            env=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'remote.txt'),DM_CTL=(d/'ctl.txt').as_posix(),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='50',NAV_LOG='1',STREAM_LOG='1',WORLD_TEST='',**({'QUIT_OLD':'1'} if x=='旧法' else {}))
            env.pop('WORLD_TEST');p=runwin_.real([str(A/'小航海时代.exe')],cwd=A,env=env,stdout=log.open('wb'),stderr=runwin_.sp.STDOUT);类=改(p,x);z=time.time()+90;L=lambda:log.read_text(encoding='utf-8',errors='replace')
            while time.time()<z and p.poll() is None and not('audio: 出帧' in L() and 窗(p.pid)):time.sleep(.2)
            time.sleep(2);册=名册(p.pid);h=窗(p.pid);管=H/'home/pipes-nv.bin';w0=管.stat().st_mtime if 管.exists() else 0;累=[runwin_.real([sys.executable,'-c','import time;z=time.time()+28\nwhile time.time()<z:pass'],creationflags=0x4000) for _ in range(os.cpu_count() if 忙 else 0)];time.sleep(1.5 if 忙 else 0);t0=time.time();U.PostMessageW(h,0x10,0,0);步={};剩=None;hp=int(p._handle);c=W.DWORD()
            while time.time()-t0<120:
                t=time.time()-t0
                if '存' not in 步 and any(q.stat().st_mtime>=t0-.02 for q in d.glob('v/save/tc_slot*')):步['存']=t
                if '画' not in 步 and 管.exists() and 管.stat().st_mtime!=w0:步['画']=t
                if '叫' not in 步:
                    K.GetExitCodeProcess(hp,C.byref(c))
                    if c.value!=259:步['叫']=t
                elif 剩 is None and t-步['叫']>.5:剩=[(册.get(i,('新的','?',0)),b) for i,b in 线程(p.pid).items()][:4]
                if K.WaitForSingleObject(hp,0)==0:步['完']=t;break
                time.sleep(.01)
            [q.kill() for q in 累];码=p.poll();账.setdefault((ver,x),[]).append((round(步.get('叫',-1),1),round(步.get('完',-1)-步.get('叫',0),1)));print(ver,x,f'类 {类:#x}',{a:round(b,2) for a,b in 步.items()},'码',码,'线程',len(册),'剩',剩 or '',flush=True);p.poll() is None and p.kill()
            if n==1:
                from collections import Counter;print('   起头的线程',Counter((a,m,b) for a,m,b in 册.values()).most_common(30),flush=True)
            shutil.rmtree(d,ignore_errors=True)
for k,v in 账.items():print(*k,'｜到叫结束',[a for a,b in v],'｜系统收尾',[b for a,b in v],flush=True)
print('走完',flush=True)
