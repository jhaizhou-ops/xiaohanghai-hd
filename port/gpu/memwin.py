"""一种环境占多少内存：memwin.py 输出目录 几回 说法:环境=值;… 说法:…。五条船出海、五条对五条打仗各一局，说法之间交错。报两样：程序自己要了多少（PrivateUsage），和整台机器多许诺了多少（开之前减掉，核显的显存算在里头）。取稳下来以后十秒的中位"""
import ctypes as C,os,re,shutil,subprocess as sp,sys,time,statistics as st;from ctypes import wintypes as W;from pathlib import Path
import runwin_,walkwin;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);Z=C.c_size_t
class PI(C.Structure):_fields_=[('cb',W.DWORD),*[(n,Z) for n in('ct','cl','cp','pt','pa','sc','kt','kp','kn','pg')],('h',W.DWORD),('p',W.DWORD),('t',W.DWORD)]
def 机():p=PI();p.cb=C.sizeof(p);C.windll.psapi.GetPerformanceInfo(C.byref(p),p.cb);return p.ct*p.pg/1e6
def 要(pid):
    c=walkwin.PMC();c.cb=C.sizeof(c);h=C.windll.kernel32.OpenProcess(0x410,0,pid);C.windll.psapi.GetProcessMemoryInfo(W.HANDLE(h),C.byref(c),c.cb);C.windll.kernel32.CloseHandle(W.HANDLE(h));return c.priv/1e6
法=[(a.split(':')[0],dict(b.split('=') for b in a.split(':')[1].split(';') if b)) for a in sys.argv[3:]];R={}
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
for i in range(int(sys.argv[2])):
    for 场 in('出海','打仗'):
        for 说,e in 法:
            time.sleep(3);前=机();d=O/f'{场}{说}{i}';d.mkdir()
            if 场=='出海':shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
            g=T.Game(d,2,**(dict(ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',VIEW_FREE='99999') if 场=='出海' else 战),**e);t=time.time()
            while time.time()-t<150 and g.p.poll() is None:
                x=g.log()
                if re.search(r'\[账本\] (起来|上街)',x) if 场=='出海' else x.count('BATTLE_MS clock')>8 or x.count('gpu_ms=')>900:break
                场=='出海' and '[存档] 载入' not in x and g.tap('A',.4);time.sleep(.5)
            time.sleep(12);A=[];B=[]
            for _ in range(10):A.append(要(g.p.pid));B.append(机()-前);time.sleep(1)
            y=re.findall(r'内存种类[^\n]*',g.log())[-1:];R.setdefault((场,说),[]).append((st.median(A),st.median(B)));print(场,说,i,f'自己要了 {st.median(A):.0f} 兆，机器多许诺 {st.median(B):.0f} 兆',y,'程序',g.p.poll(),flush=True);g.p.kill();g.p.wait()
for k,v in R.items():print('==',*k,'自己要了',f'{st.median(a for a,_ in v):.0f}','机器多许诺',f'{st.median(b for _,b in v):.0f}','各回',[round(b) for _,b in v])
print('走完')
