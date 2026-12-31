"""不透光的画法里不许有“挖掉”（discard_fragment）。有一句，显卡就不敢先剔被挡住的面，整条船、整座城层层白上色，画面却一点看不出。
2026-12-25 船身混进一句，航行贵了一倍多，回归全绿，漏了三个半小时。
当场把着色器编成中间码，顺着调用一路找，模板里编不进去的不算。两秒。管两类：写明 early_fragment_tests 的，和下面点了名的大片东西。
真要挖，另写一条画法只给要挖的那几块用，别往这些里加。"""
import re,subprocess as sp,sys,tempfile;from pathlib import Path
main=Path(__file__).resolve().parents[2]
BIG='opaqueF farF pitF timberF beastF townF homeF wardHomeF pavingF wardPavingF landF landPlainF skylineF stoneF coasterF nearCraftF buoyF hardF layerF massCastF'.split()+[f'worldF{k}' for k in range(9)]
def scan(text):
    calls={m[1]:set(re.findall(r'call [^@\n]*@"?([\w.]+)"?\(',b)) for b in re.split(r'\n(?=define )',text) if (m:=re.match(r'define[^@]*@"?([^"(]+)"?\(',b))}
    known={'air.discard_fragment':True}
    def digs(n):
        if n not in known:known[n]=False;known[n]=any(digs(c) for c in calls.get(n,()))
        return known[n]
    notes=dict(re.findall(r'^(!\d+) = (.*)$',text,re.M));out={}
    for i in re.findall(r'!\d+',re.search(r'^!air\.fragment = (.*)$',text,re.M)[1]):n=re.search(r'\)\* @"?([^",]+)"?',notes[i])[1];out[n]=(digs(n),'early_fragment_tests' in notes[i])
    return out
def check():
    paths=[x for p in ('coasts/sailing/source','.','ui/logbook','coasts/sailing/build') for x in ('-iquote',p)];bad=[];seen=set();early=set();total=0
    with tempfile.TemporaryDirectory() as t:
        jobs=[(n,sp.Popen(['xcrun','-sdk','macosx','metal','-std=metal3.1','-O1','-w','-DVOYAGE97=1',*f,*paths,'-S','-emit-llvm','-c','ocean.metal','-o',f'{t}/{k}.ll'],cwd=main),f'{t}/{k}.ll') for k,(n,f) in enumerate((('航行',[]),('海战',['-DDUEL_DAMAGE=1'])))]
        for n,p,f in jobs:
            if p.wait():sys.exit('FAIL 着色器编不成中间码，不透光画法没查成')
            draws=scan(Path(f).read_text());total+=len(draws);seen|=set(draws);early|={d for d,(_,e) in draws.items() if e};bad+=[f'{n}的 {d}' for d,(dig,e) in draws.items() if dig and (e or d in BIG)]
    lost=set(BIG)-seen
    if lost:sys.exit('FAIL 点了名的画法找不到，改过名就把 solid.py 里的名单跟着改：'+' '.join(sorted(lost)))
    if len(early)<4:sys.exit(f'FAIL 只认出 {len(early)} 条提前比深度的画法，多半是中间码的写法变了')
    if bad:sys.exit('FAIL 不透光的画法里有挖掉（discard_fragment），显卡剔不掉被挡住的面：'+'、'.join(sorted(bad)))
    print(f'PASS 不透光的画法里没有挖掉的， 两份着色器 {total} 条画法，管着 {len(early|set(BIG))} 条')
if __name__=='__main__':check()
