"""挂着的时候显卡歇没歇、占用涨没涨：restwin.py 输出目录 挂几分钟 [环境=值 …]。停在锚地：先量平常 60 张，再量歇着；挂的每分钟记一回占用；末了按个键，看回不回 60"""
import os,re,subprocess as sp,sys,time;from pathlib import Path
分=int(sys.argv[2]);H=Path(__file__).resolve().parent;s=(H/'seizewin.py').read_text(encoding='utf-8');i=s.index("say('key 77 .1'");sys.argv=[sys.argv[0],sys.argv[1],'0',*sys.argv[3:]];exec(compile(s[:i],'seizewin.py','exec'))
def 电():
    v=[]
    for _ in range(8):v.append([float(x) for x in sp.run(['nvidia-smi','--query-gpu=power.draw,utilization.gpu','--format=csv,noheader,nounits'],capture_output=True,text=True).stdout.split(',')]);time.sleep(.7)
    return '显卡 %.0f 瓦、忙 %.0f%%'%tuple(sum(c)/len(v) for c in zip(*v))
def 量(名):
    at=len(g.log());say('stat');z=time.time()+10
    while time.time()<z and '[账] 显存' not in g.log()[at:]:time.sleep(.2)
    x=g.log()[at:];a=re.search(r'上屏 ([\d.]+) 张/秒.*?要了 (\d+) MB 内存、真占 (\d+)',x);b=re.search(r'显存在用 (\d+) 兆.*?收着的画布 \d+ 张 (\d+) 兆',x);print(名,'每秒 %s 张，内存要了 %s 真占 %s'%a.groups() if a else '没量到','｜显存在用 %s 备用 %s'%b.groups() if b else '','｜',电(),flush=True)
[g.tap('A',.35) for _ in range(26)];say('key 40 .1','key 40 .1','key 40 .1','key 40 .1','key 40 .1');time.sleep(2)
for _ in range(3):say('key 84 .1') if 0 else None
量('停着，刚碰过');z=time.time()+60*分;k=0
while time.time()<z:time.sleep(max(1,min(48,z-time.time())));k+=1;量(f'挂了 {k} 分')
say('key 40 .1');time.sleep(.5);量('碰了一下');print('程序',g.p.poll(),*re.findall(r'\[歇着\].*',g.log())[:6],flush=True)
try:g.close()
except Exception:pass
print('走完',flush=True)
