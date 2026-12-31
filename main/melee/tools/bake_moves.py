"""排局要用的表，一人一个文件：bake_moves.py [人 …]，写进 melee/moves/名.moves，由 melee/bout.mm 读。

内容全部来自 fray/ 里各人的动作表和 plan/ 里量好的读数，这里只搬、不算：
  开头 4 字节是说明文字的长度，接着是说明（JSON），后面是几段数组，位置写在说明的 arrays 里
  keys    每个动作：迈不迈步、起止锚点、换脚那格、踩地那几格、身子和脚各在哪、重心脚带着走多少
  table   招式表；对手不同、出刀格也不同的另存一份在 versus
  strike、parry  打任何人的每一招落在哪一格、隔多远
  arrays  两格相接的代价（change、moves）、离过渡格多远（near），这三样是半精度；刀尖在哪（edge）、轮廓（box、ink、zip）"""
import json,struct,sys
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent;MELEE=HERE.parent;FRAY=MELEE.parent/'qa/boarding/solo/fray'
if str(FRAY) not in sys.path:sys.path.insert(0,str(FRAY))
import bout,kit,pin,plan
SEQ=('CLASH_FAR','REPEL','NEAR_REPEL','LOCK_PRE','LOCK_STRAIN','LOCK_WIN','LOCK_LOSE','FELLED','FELLED_RISE')
cell=lambda c:[c[0],int(c[1])]
cells=lambda v:[cell(c) for c in v]
SWING={'kurushima':{24:(190,250),25:(214,150),26:(500,43),27:(655,210),29:(636,423)},'saeki':{23:(181,170),24:(228,119),25:(428,34),26:(598,280)}}      # 贴身被震开后把刀抡回来那几格，刀尖在素材的哪里。刀在左上方时自动量容易量错，是看着图点的
def table(T):
    r={k:cells(getattr(T,k)) for k in SEQ}
    r['ATTACK']={a:[[cell(h),cells(p)] for h,p in v] for a,v in T.ATTACK.items()}
    for k in ('NEAR','STEP','RUSH'):r[k]={a:cells(v) for a,v in getattr(T,k,{}).items()}
    r['REPLY']={a:dict(pre=cells(v['pre']),hit=cell(v['hit']),post=cells(v['post'])) for a,v in T.REPLY.items()}
    r['HURT']={a:dict(hit=cells(v['hit']),post=cells(v['post'])) for a,v in dict(T.HURT,CORNER=T.CORNER).items()}
    r.update(CONTACT=T.CONTACT,REACH=T.REACH,MEET=getattr(T,'MEET',{}),WARP=getattr(T,'WARP',bout.WARP),GROUNDED=list(getattr(T,'GROUNDED',())),LOCK_AT=T.LOCK_AT,LOCK_WARP=getattr(T,'LOCK_WARP',50),SHOVED=T.SHOVED,FELL_MARKS=T.FELL_MARKS)
    r['wary']=[[cells(T.wary(n,turn)) if n else [] for n in range(27)] for turn in (0,1)];return r
def bake(who,B):
    T=kit.TABLE[who];tag=kit.WHO[who][1];p=plan.Person(who);other=next(w for w in kit.TABLE if w not in (who,'udin'));bout.cast(who,other);keys={};stock=lambda:next(i for i,s in enumerate(p.stocks) if s==bout.stock(tag)[0])
    for k in kit.TRACK:
        if kit.tail(k)!=tag:continue
        b=kit.base(k);keys[k]=dict(track=kit.TRACK[k],feet=[[[v[0],v[3]] for v in f] for f in kit.FEET.get(k,[])],roots=kit.CLIPS[k]['roots'] if k in kit.CLIPS else None,switch=bout.SWITCH.get(k,-1),air=[int(n) for n in bout.AIR.get(k,())],reel=bout.REEL.get(k,-1),plant=[int(n) for n in bout.PLANT.get(k,())],cross=pin.PASS.get(k,99),gait=[float(v) for v in bout.GAIT[k]] if k in bout.GAIT else None)
        if b=='repel' and who in SWING:keys[k]['swing']=[[n,x,y] for n,(x,y) in SWING[who].items()]
        if b=='run':r=json.loads((FRAY/who/'run.json').read_text());g=r['down'];keys[k].update(pace=r['step'],plant=[i or len(g)-1 for i in range(len(g)) if g[i] and not g[i-1]])      # 每格走多远；脚落地是哪几格
    d=dict(who=who,tag=tag,keys=keys,front=float(bout.FRONT[tag]),lock=getattr(T,'LOCK',None) if who=='yukihisa' else None,table=table(T),stock=stock(),versus={})
    if hasattr(T,'versus'):
        for foe in kit.TABLE:
            bout.cast(who,foe);t=table(T)
            if t!=d['table']:d['versus'][foe]=dict(table=t,stock=stock())
        bout.cast(who,other)
    d['cells']=cells(p.cells);d['stocks']=[cells(s) for s in p.stocks]
    d['strike']=[[cell(b),cell(w[0]),cell(r[0]),cell(r[1]),*map(int,r[2:])] for (b,w),r in B['strike'].items() if kit.tail(b[0])==tag]
    d['parry']=[[cell(k[0]),cell(k[1]),cell(r[0]),cell(r[1]),*map(int,r[2:])] for k,r in B['parry'].items() if kit.tail(k[0][0])==tag]
    A={k:np.asarray(v,dict(change='<f2',moves='<f2',zip='u1').get(k,'<f2' if k.startswith('near') else '<f8' if k=='edge' else '<i4')) for k,v in p.a.items()};at=0;d['arrays']={}
    for k,v in A.items():at=-(-at//16)*16;d['arrays'][k]=[at,*v.shape];at+=v.nbytes
    h=json.dumps(d,ensure_ascii=False,separators=(',',':'),default=lambda v:v.item() if hasattr(v,'item') else list(v)).encode();h+=b' '*(-(4+len(h))%16);out=bytearray(struct.pack('<I',len(h))+h);base=len(out);out+=bytes(at)
    for k,v in A.items():o=base+d['arrays'][k][0];out[o:o+v.nbytes]=v.tobytes()
    f=MELEE/f'moves/{who}.moves';f.parent.mkdir(exist_ok=True);f.write_bytes(out);return len(h),len(out)
if __name__=='__main__':
    B=plan._blows()
    if B is None:raise SystemExit('落点表旧了，先跑 fray/plan_bake.py')
    S=[bake(w,B) for w in sys.argv[1:] or kit.TABLE];print(len(S),'人，说明',round(sum(a for a,_ in S)/1e6,1),'MB，共',round(sum(b for _,b in S)/1e6,1),'MB')
