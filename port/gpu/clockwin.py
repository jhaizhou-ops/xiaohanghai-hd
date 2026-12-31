"""买了大本营以后海上钟点走不走：clockwin.py 输出目录。头一局买下一处、存；再从标题读进去，出海看半分钟钟走了多少，再赶路到最高档看日子走不走（内测 某位玩家）"""
import os,re,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);src=H/'src/main/qa/长跑/城里存.py';o=O/f'局{int(time.time())}';os.environ.update(HP_TEST='gold 900000;crew 90;keel 3;found 1;go',GPU=os.environ.get('GPU','NVIDIA'),NAV_LOG='1',GEAR='0');sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];g=ns['town']();T.Walk(g).until('street',ask='B',t=60);time.sleep(4);g.p.kill();g.p.wait();g.out.close();x=(d/'log.txt').read_text(encoding='utf-8',errors='replace');(d/'log.txt').rename(d/'头一局.txt');print(*re.findall(r'.*(?:大本营|HOMEPORT|\[验\]).*',x)[:4],sep='\n')
os.environ['HP_TEST']='go';g=ns['titled']();ns['resume'](g);w=T.Walk(g);w.until('street',ask='B',t=60);w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',0,60)
for _ in range(34):g.tap('A',.35)
def 时():return float(re.findall(r'^NAV .* 时 (\S+)',g.log(),re.M)[-1])
def 量(名,秒=30):a=时();t=time.time();time.sleep(秒);b=时();got=(b-a)%24;print('过　' if got>.3 else '不对',名,f'{time.time()-t:.0f} 秒里钟走了 {got:.2f} 小时（{a:.2f} → {b:.2f}）',flush=True)
print(*re.findall(r'^HOMEPORT .*',g.log(),re.M)[-1:]);量('买了大本营，出海什么都不碰');量('再看一回',20);runwin_.snap(g.p.pid,O/'末.png');print('程序',g.p.poll(),re.findall(r'\[崩\].*',g.log())[:1],flush=True)
try:g.close()
except Exception:pass
print('走完',flush=True)
