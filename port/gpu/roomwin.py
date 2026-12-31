"""内存不够：roomwin.py 输出目录 存档夹。甲 开机只剩 1500 兆：先提醒，点“否”照样进得到标题。乙 真不给：拿系统的作业把这个程序最多能要的内存钉在 3600 兆，一开标题就要不到，弹框说清差多少。
丙 玩着快见底：先存一份；再崩，弹框说进度存好了。只点“否”：点“是”会打开系统的设置页"""
import ctypes as C,os,re,shutil,subprocess as sp,sys,time;from ctypes import wintypes as W;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);U=C.windll.user32;K=C.WinDLL('kernel32',use_last_error=True);坏=0
U.PostMessageW.argtypes=[W.HWND,C.c_uint,C.c_size_t,C.c_ssize_t];K.CreateJobObjectW.restype=W.HANDLE;K.AssignProcessToJobObject.argtypes=[W.HANDLE,W.HANDLE];K.SetInformationJobObject.argtypes=[W.HANDLE,C.c_int,C.c_void_p,W.DWORD]
def ok(w,good,got=''):global 坏;坏+=not good;print('过　' if good else '不对',w,'→',str(got).replace('\n','／')[:420],flush=True)
class Basic(C.Structure):_fields_=[('a',C.c_int64),('b',C.c_int64),('flags',W.DWORD),('c',C.c_size_t),('d',C.c_size_t),('n',W.DWORD),('e',C.c_size_t),('f',W.DWORD),('g',W.DWORD)]
class Ext(C.Structure):_fields_=[('b',Basic),('io',C.c_uint64*6),('proc',C.c_size_t),('job',C.c_size_t),('p1',C.c_size_t),('p2',C.c_size_t)]
def 钉(p,mb):j=K.CreateJobObjectW(None,None);x=Ext();x.b.flags=0x100;x.proc=mb<<20;return bool(K.SetInformationJobObject(j,9,C.byref(x),C.sizeof(x)) and K.AssignProcessToJobObject(j,int(p._handle)))
def 框(pid):
    out=[]
    def f(h,_):
        k=W.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));c=C.create_unicode_buffer(20);U.GetClassNameW(h,c,20)
        if k.value==pid and c.value=='#32770' and U.IsWindowVisible(h):out.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,W.HWND,C.c_void_p)(f),0);return out[0] if out else None
def 等框(p,t):
    z=time.time()+t
    while time.time()<z and p.poll() is None:
        if h:=框(p.pid):b=C.create_unicode_buffer(1200);U.GetDlgItemTextW(h,0xffff,b,1200);return h,b.value
        time.sleep(.2)
    return None,''
否=lambda h:U.PostMessageW(h,0x111,7,0)
def 开(名,档=None,**e):d=O/名;(d/'家').mkdir(parents=True);档 and shutil.copytree(档,d/'家/save');(d/'ctl.txt').write_text('');(d/'盘').mkdir();f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(os.environ,GAME_HOME=(H/'home').as_posix(),SEA_VOYAGE=(d/'家').as_posix(),REMOTE=str(d/'remote.txt'),DM_CTL=(d/'ctl.txt').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',BRING='1',BRING_ROOT=(d/'盘').as_posix(),OPENING='0',**e),stdout=f.open('wb'),stderr=sp.STDOUT);return p,d,lambda:f.read_text(encoding='utf-8',errors='replace')
def 到(p,L,rx,t):
    z=time.time()+t
    while time.time()<z and p.poll() is None and not re.search(rx,L()):time.sleep(.3)
    return bool(re.search(rx,L()))
p,d,L=开('甲',MEM_LEFT='1500');h,s=等框(p,60);ok('甲：开机先提醒',bool(h) and '还差' in s and '照样开游戏' in s,s);h and 否(h);ok('甲：点“否”照样到标题',到(p,L,r'>>> nnMain',120) and p.poll() is None);p.kill();p.wait()
出=0
for 顶 in(3600,5200,6000):                                    # 三档：有的卡在进标题以前，有的正好卡在开标题一口气要的那 3.3 GB 上，和 JDRK 一样
    p,d,L=开(f'乙{顶}',MEM_LEFT='1500');钉上=钉(p,顶);h,s=等框(p,60);h and 否(h);time.sleep(1.5);h,s=等框(p,100);大=bool(re.search(r'FATAL 开不出',L()))
    if not h and p.poll() is None:print('     钉在',顶,'没碰到顶，不算');p.kill();p.wait();continue
    出+=大;ok(f'乙：钉在 {顶} 兆，真要不到，弹框说清'+('差多少' if 大 else ''),钉上 and bool(h) and '只好退出' in s and '载入存档' not in s and (('刚才要' in s and '还差' in s) if 大 else '只剩' in s),(re.findall(r'FATAL.*',L())[:1],s[:90]));h and 否(h)
    try:码=p.wait(30)
    except sp.TimeoutExpired:码='没退';p.kill()
    ok('乙：点了就退',码!='没退',码)
ok('乙：有一档正好卡在开标题那一口',出>0,出)
剩=O/'剩.txt';剩.write_text('30000');p,d,L=开('丙',H/sys.argv[2],MEM_LEFT='@'+剩.as_posix())
def tap(k,t):
    with (d/'ctl.txt').open('a') as f:f.write(k+'\n')
    time.sleep(t)
z=time.time()+120
while time.time()<z and p.poll() is None and not re.search(r'\[账本\] (起来|上街)',L()):'[存档] 载入' in L() or tap('A',.8);time.sleep(.2)
ok('丙：从标题读上了',bool(re.search(r'\[账本\] (起来|上街)',L())));time.sleep(8);n=L().count('[账] 存在第');档=lambda:max([q.stat().st_mtime for q in (d/'家/save').glob('tc_slot*')]+[0]);was=档();剩.write_text('1000');到(p,L,r'\[内存\]',20);time.sleep(1);ok('丙：快见底，先存一份',档()>was and '先存了一份' in L(),re.findall(r'\[内存\].*',L())[:2])
time.sleep(3);ok('丙：只存这一回',len(re.findall(r'\[内存\]',L()))==1);剩.write_text('30000');time.sleep(3);剩.write_text('1000');到(p,L,r'(?s)\[内存\].*\[内存\]',10);ok('丙：缓过来又见底，再存一回',len(re.findall(r'先存了一份',L()))==2);剩.write_text('90');q=d/'r.tmp';q.write_text('crash\n');os.replace(q,d/'remote.txt');h,s=等框(p,30);ok('丙：再崩，说进度存好了',bool(h) and '已经存好' in s and '只剩 0.1 GB' in s,s);h and 否(h)
try:码=p.wait(30)
except sp.TimeoutExpired:码='没退';p.kill()
ok('丙：点了就退',码!='没退',码)
p,d,L=开('丁',MEM_LEFT='30000');有,_=等框(p,25);ok('丁：内存够，不弹',not 有);到(p,L,r'>>> nnMain',60);q=d/'r.tmp';q.write_text('crash\n');os.replace(q,d/'remote.txt');h,s=等框(p,8);ok('丁：内存够的时候崩，不赖内存',not h,s);p.poll() is None and p.kill()
print('不对',坏);print('走完',flush=True)
