"""显存会不会越玩越涨：growwin.py 输出目录 几趟 [环境=值 …]。同一局里两座港之间来回：最高档自己开过去、自己进城、从码头出来再开回去，每趟海上、城里各记一回（stat）"""
import os,re,sys,time;from pathlib import Path
趟=int(sys.argv[2]);H=Path(__file__).resolve().parent;s=(H/'seizewin.py').read_text(encoding='utf-8');i=s.index("say('key 77 .1'");sys.argv=[sys.argv[0],sys.argv[1],'0','GEAR=2',*sys.argv[3:]];exec(compile(s[:i],'seizewin.py','exec'))
def 量(名):
    at=len(g.log());say('stat');z=time.time()+10
    while time.time()<z and '[账] 显存' not in g.log()[at:]:time.sleep(.2)
    x=g.log()[at:];m=re.search(r'要了 (\d+) MB 内存、真占 (\d+) MB，显存 (\d+) MB',x);n=re.search(r'显存在用 (\d+) 兆.*?收着的画布 (\d+) 张 (\d+) 兆',x);print(名,'要了 %s 真占 %s'%m.groups()[:2] if m else '没量到','｜显存在用 %s，备用 %s 张 %s'%n.groups() if n else '',flush=True)
def 点话(z,到):
    醒=0
    while time.time()<z and not 到():
        assert g.p.poll() is None,'程序停了 '+g.log()[-300:]
        n=g.log().count('[醒着]')
        if n>醒 or 'logbook_say' in g.log()[-400:]:醒=n;g.tap('A',.3)
        time.sleep(.5)
    return 到()
换=int(os.environ.get('NEXT','0'));量('出港')
for k in range(趟):
    n=g.log().count('[出海] 到港');say('key 77 .1','wait 2');[say('key 40 .1','wait .3') for _ in range((0 if k else 9) if not 换 else 9 if not k else 换)]      # 海图上挑过一回，下回光标还停在上一座附近；换=n：每趟往下数 n 座，港港不同
    runwin_.snap(g.p.pid,O/f'选{k}.png');say('key 13 .1','wait 2');time.sleep(9);量(f'第 {k+1} 趟 海上')
    if not 点话(time.time()+90,lambda:g.log().count('[出海] 到港')>n):runwin_.snap(g.p.pid,O/'卡.png');print('没到港',flush=True);break
    w=T.Walk(g);w.until('street',ask='B',t=60);time.sleep(3);[g.tap('B',.7) for _ in range(2)];量(f'第 {k+1} 趟 城里 '+re.findall(r'\[出海\] 到港 (\d+)',g.log())[-1]);a=g.log().count('TOWN asleep')
    for path in (('Right','Down','Left','Down','Right','Right','Up','Right','Down','Left','Left','Down'),('Right','Right','Right','Down'),('Left',)):
        try:w.sail(*path);break
        except TimeoutError as e:print(e,flush=True);[g.tap('B',.7) for _ in range(3)]      # 多半误进了广场：退回街上再走
    点话(time.time()+20,lambda:g.log().count('TOWN asleep')>a);time.sleep(4)
print('程序',g.p.poll(),re.findall(r'\[崩\].*',g.log())[:1],flush=True)
try:g.close()
except Exception:pass
print('走完',flush=True)
