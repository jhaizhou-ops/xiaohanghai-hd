"""出港、自动航行时什么都不碰，镜头自己转几回、转多大（内测 某位玩家）：spinlook.py 输出目录 [几局=3] [有柄,没柄] [档=0] [几秒=40]。
报：镜头不对着船后（差过 40 度）的每一段，从几秒到几秒、最多偏几度、那时日志里出了什么事"""
import math,os,re,shutil,sys,time;from concurrent.futures import ThreadPoolExecutor;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);A=sys.argv[2:]+['']*4;局=int(A[0] or 3);秒=float(A[3] or 40);库=H/'xinput1_4.dll'
def 走(名):
    柄=名.startswith('有柄');d=O/名;d.mkdir();(d/'pad.txt').write_text('0 0 0 0 0\n' if 柄 else '')
    g=T.Game(d,2,ORIGIN='11',DEST='50',RATE='0',GEAR=A[2] or '0',HOUR='10',MATES='14',LOFT_LOG='1',NAV_LOG='1',STREAM_LOG='1',QA_SEE='1',TOWN_TEST='',HP_TEST='',OPENING='0',TITLE_FIRST='0',QA_MONITOR='1',HAND='-1',PAD_FILE=str(d/'pad.txt'),AT_ANCHOR='1');t=time.time()
    while g.log().count('LOFT ')<60 and time.time()-t<120 and g.p.poll() is None:time.sleep(.3)
    g.tap('A',.3);time.sleep(秒);x=g.log().replace('\r','');g.p.kill();g.p.wait();B=[];最=[];t0=None;事=[]
    for l in x.splitlines():
        if l.startswith('LOFT '):
            a=l.split()
            if len(a)<15:continue
            t0=t0 or float(a[14]);now=float(a[14])-t0;偏=math.degrees(math.remainder(float(a[10])+math.pi/2-float(a[9]),math.tau))
            if now>4 and abs(偏)>40:
                if not B or now-B[-1][1]>.5:B.append([now,now,0,事[-3:]])
                B[-1][1]=now;B[-1][2]=max(B[-1][2],abs(偏))
        elif t0 and re.search(r'SAIL104|MEET|望见|看一眼|OMEN|宝|古迹|\[当值\]|手柄|SIGHT|露面|VISTA|村|近 \d+',l) and not l.startswith('NAV'):事.append(l[:110])
    return 名,round(now,1),[(round(a,1),round(b,1),round(c),e) for a,b,c,e in B]
try:
    shutil.copy(H/'pad.dll',库)
    with ThreadPoolExecutor(3) as P:
        for 名,长,B in P.map(走,[f'{k}{i}' for i in range(局) for k in (A[1] or '有柄,没柄').split(',')]):
            print('==',名,f'{长} 秒，镜头跑开 {len(B)} 段',flush=True)
            for b in B:print('    ',*b[:3],b[3],flush=True)
finally:库.unlink(missing_ok=True)
print('走完')
