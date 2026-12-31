"""存档提交在真盘上：savedrill.py 夹子 杀几回 [拿着]。杀：随机时刻强关，再开，正本要逐字节等于“报过成的那一批”或者“下一批”。拿着：别的程序正开着正本里的一个文件，这一批该整个不成、正本不动，松手以后照存"""
import os,random,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;D=Path(sys.argv[1]).resolve();D.mkdir(parents=True,exist_ok=True);N=int(sys.argv[2]);X=str(H/('save_old.exe' if '老' in sys.argv else 'save.exe'));SLOT=107520;BOOKS='crest love casino lamp site wonder'.split();R=random.Random(5)
if '后' in sys.argv:os.environ['LATE']='1'      # 交给后台提交，自动存的走这条
if '留' in sys.argv:os.environ['DM_SAVE_TIELESS']='1'      # NTFS 上硬走“留着上一夹来改”那条路
fine=lambda left:left in(['save','save.lock','save.work'],['save','save.lock','save.new','save.work'])      # 走那条路时旁边常留一份
BASE=bytes((i*7+(i>>8)*13)&255 for i in range(SLOT))
def fill(name,ver,n):
    k=ver*2654435761&0xffffffff
    for c in name.encode():k=(k*31+c)&0xffffffff
    a=[k>>s&255 for s in(0,8,16,24)];T=[bytes((x+j)&255 for x in range(256)) for j in a];o=bytearray(n)
    for j in range(4):o[j::4]=BASE[j:n:4].translate(T[j])
    return bytes(o)
pick=lambda i:((i*2654435761&0xffffffff)>>16)%50
def batch(i):s=f'{pick(i):02}';return {f'sc_slot{s}':(i,SLOT),**{f'{b}_{s}':(i,300+40*k) for k,b in enumerate(BOOKS)},'system':(i,256)}
def state(i):
    o={f'sc_slot{s:02}':(0,SLOT) for s in range(50)}
    for k in range(1,i+1):o.update(batch(k))
    return o
def same(home,i):
    w=state(i);h={p.name:p for p in home.iterdir()} if home.is_dir() else {}
    return set(h)==set(w) and all(h[n].stat().st_size==z and h[n].read_bytes()==fill(n,v,z) for n,(v,z) in w.items())
save=D/'save';shutil.rmtree(D,ignore_errors=True) if not D.is_mount() else [shutil.rmtree(x,ignore_errors=True) if x.is_dir() else x.unlink() for x in D.iterdir() if x.name!='System Volume Information'];save.mkdir(parents=True)
for n,(v,z) in state(0).items():(save/n).write_bytes(fill(n,v,z))
at=0;新=旧=坏=0;ms=[];扶=0
def start(i,m=100000,rest=0,**e):return sp.Popen([X,save.as_posix(),str(i),str(m),str(rest)],stdout=sp.PIPE,stderr=(D.parent/f'{D.name}.err').open('ab'),env={**os.environ,**e})
if '拿着' in sys.argv:
    p=start(1,3);print(p.communicate()[0].decode('utf-8').split());at=3;hold=(save/'sc_slot07').open('rb');t=time.time();p=start(4,1);out=p.communicate()[0].decode('utf-8').split();print('拿着的时候',out,f'{time.time()-t:.1f} 秒','正本没动' if same(save,3) else '正本变了');hold.close();p=start(4,2);print('松手以后',p.communicate()[0].decode('utf-8').split(),'过　' if same(save,5) else '不对');sys.exit()
if '断' in sys.argv:                                          # 对调的三步，每一步后头各断一回，摆出那时盘上的样子再开
    p=start(1,4);p.communicate();ok=[]
    os.rename(save,D/'save.swap');q=start(1,0);q.communicate();ok.append(('正本挪开了、新的还没换上',same(save,4)))
    shutil.copytree(save,D/'save.swap');p=start(5,1);p.communicate();ok.append(('新的换上了、旧的还没收走',same(save,5)))
    shutil.copytree(save,D/'save.new',dirs_exist_ok=True);(D/'save.new/system').write_bytes(b'x');p=start(6,1);p.communicate();ok.append(('旧的收到一半',same(save,6)))
    left=sorted(x.name for x in D.iterdir() if x.name.startswith('save'));print('过　' if all(x[1] for x in ok) and fine(left) else '不对',ok,left);sys.exit()
if '快' in sys.argv:                                          # 只量一批多少毫秒：每批之间歇两秒半，照玩的时候那样
    p=start(1,14,2500);o=p.communicate()[0].decode('utf-8');q=sorted(float(x) for x in re.findall(r'^成 \d+ ([\d.]+)',o,re.M)[2:]);g=sorted(float(x) for x in re.findall(r'^等 ([\d.]+)',o,re.M)[2:]);g and print(f'游戏那头站着等 中位 {g[len(g)//2]:.1f} 毫秒，最慢 {g[-1]:.1f}');print(f'一批 中位 {q[len(q)//2]:.0f} 毫秒，最快 {q[0]:.0f}，最慢 {q[-1]:.0f}，{len(list(save.iterdir()))} 个文件',same(save,14));sys.exit()
for k in range(N):
    p=start(at+1,**({'DM_SAVE_SETTLED':'1'} if k%2 else {}));want=R.randint(0,5);got=at;b=b''
    while got<at+want:
        l=p.stdout.readline().decode('utf-8','replace').split()
        if not l:break
        if l[0]=='成':got=int(l[1]);ms.append(float(l[2]))
        elif l[0]=='没成':print('没成',l);坏+=1
    time.sleep(R.random()*1.4*(sorted(ms[-60:])[len(ms[-60:])//2]/1e3 if ms else .2));p.kill();rest=p.stdout.read().decode('utf-8','replace');p.wait();got=max([got,*[int(x) for x in re.findall(r'^成 (\d+)',rest,re.M)]])
    if not save.is_dir():扶+=1;q=start(1,0);q.communicate()      # 对调断在当中：下回一开就该搬回来
    if same(save,got+1):at=got+1;新+=1
    elif same(save,got):at=got;旧+=1
    else:坏+=1;print('第三种！第',k,'回，报过成的是',got);shutil.copytree(save,D.parent/f'坏-{D.name}-{k}',dirs_exist_ok=True);break
p=start(at+1,30);o=p.communicate()[0].decode('utf-8');q=[float(x) for x in re.findall(r'^成 \d+ ([\d.]+)',o,re.M)];fin=same(save,at+30);left=sorted(x.name for x in D.iterdir() if x.name.startswith('save'))
q.sort();print('过　' if not 坏 and fin and fine(left) else '不对',f'强关 {新+旧+坏} 回：停在旧的一批 {旧}，已是新的一批 {新}，第三种 {坏}，对调断在当中 {扶}；完了再存 30 批{"全对" if fin else "不对"}，旁边剩 {left}；一批 中位 {q[len(q)//2]:.0f} 毫秒，最慢 {q[-1]:.0f}',flush=True)
