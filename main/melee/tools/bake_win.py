"""获胜动作、跑步接在哪：melee/moves/win.json。赢的那一刀之后收刀几格、从收势段的第几格切进去，挑两格最像的，直接接上，不溶不淡。

收势段用各人自己的：素材线补了 win 就用 win，不然用奥义（含撤下的奥义）最后一段。每隔一格左右取一格，一秒上下演完，停在最后一格。
换了动作表、补了 win 或 run 就重跑；用到的格同时写进 plan/cells.json，让法线和贴图包跟着补。"""
import importlib.util,json,sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;MELEE=HERE.parent;FRAY=MELEE.parent/'qa/boarding/solo/fray'
if str(FRAY) not in sys.path:sys.path.insert(0,str(FRAY))
PICK={'clifford':'ogsalute','daniya':'ogcatch'}            # 克利福德是作者试玩时看过的那一段；德尼雅由素材线指定
STEP=2
def clip(who):
    import kit
    tag=kit.WHO[who][1]
    if who in PICK:return PICK[who]+tag
    if 'win'+tag in kit.TRACK and (FRAY/f'cast/assets/win{tag}/clean/001.png').exists():return 'win'+tag
    p=FRAY/f'art_{who}.py';p=p if p.exists() else FRAY/f'shelved/art_{who}.py';s=next(l for l in p.read_text().split('\n') if l.startswith('NEED='));return eval(s[5:])[-1]+tag
def one(a):
    who,have=a;import bout,kit
    T=kit.TABLE[who];k=clip(who);last=len(kit.TRACK[k])-1;run=[];src=sorted(have) or list(range(1,last+1))      # 奥义里已经用着的格，法线、贴图都有了，就从里头挑
    for n in src:
        if not run or n-run[-1]>=STEP:run.append(n)
    if run[-1]!=src[-1]:run.append(src[-1])
    r=dict(clip=k,run=run)
    for a,v in T.ATTACK.items():hit,post=v[0];q=[c for c in post if c[0]!=hit[0] or c[1]>hit[1]][:10];_,i,j=min((bout._moves(tuple(q[i]),(k,run[j]))+.02*i,i,j) for i in range(1,len(q)) for j in range(min(12,len(run)-8)));r[a]=[i,j]
    g='run'+kit.WHO[who][1]
    if g in kit.TRACK:_,i,j=min((bout._moves((g,i),('wary'+kit.WHO[who][1],j)),i,j) for i in range(len(kit.TRACK[g])) for j in range(10,40));r['halt']=[i,j]      # 从跑停下来：跑的第几格直接接戒备的第几格，起跑倒过来用
    return who,r
if __name__=='__main__':
    import kit
    c=FRAY/'plan/cells.json';C=json.loads(c.read_text());W=sys.argv[1:] or [w for w in kit.TABLE if (MELEE/f'moves/{w}.moves').exists()]
    with ProcessPoolExecutor(8) as e:R=list(e.map(one,[(w,C.get(clip(w),[])) for w in W]))
    f=MELEE/'moves/win.json';d=json.loads(f.read_text()) if f.exists() else {};d.update(R);f.write_text(json.dumps(d,separators=(',',':')))
    n=0
    for _,r in R:had=set(C.get(r['clip'],[]));n+=len(set(r['run'])-had);C[r['clip']]=sorted(had|set(r['run']))
    c.write_text(json.dumps(C,ensure_ascii=False,separators=(',',':')));print(len(R),'人，新添',n,'格')
