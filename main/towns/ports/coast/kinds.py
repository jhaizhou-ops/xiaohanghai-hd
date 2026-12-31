"""店铺组合变化时用的通用对照：105 种货物 → 柜台货品图、店铺类别 → 招牌。出 kinds.h 与 signs/kind0..3.rgba；货物与类别来自 atlas/products.json"""
import json,subprocess as sp; from pathlib import Path
import index as I
rows=json.loads((I.atlas/'products.json').read_text()); rows=list(rows.values()) if isinstance(rows,dict) else rows; 店=I.labels|{6:'贵金属店',11:'香料店',14:'药店',15:'染料店',16:'武器店',17:'矿石店'}; kinds=sorted(店)   # 后六个取自原程序 165e70 的类别名
assert [r['id'] for r in rows]==list(range(105)) and {r['category'] for r in rows}<=set(kinds)
import stock
pic=I.goods|stock.CELL
ware=[pic[r['id']] for r in rows]
by={}
for r in rows: by.setdefault(r['category'],[]).append(pic[r['id']])
side=I.sides+[0]*48                                      # 柜台另一头摆同类里的下一件
for v in by.values():
    v=list(dict.fromkeys(v))
    for a,b in zip(v,v[1:]+v[:1]):
        if a>63: side[a]=b
for n in range(0,len(kinds),4): sp.run([I.atlas/'letter','--market',f'../ports/coast/signs/kind{n//4}',*[店[k] for k in kinds[n:n+4]]],cwd=I.ports.parent,check=True)
row=list(range(19)); assert kinds==row
(I.here/'kinds.h').write_text('// coast/kinds.py 生成\n'+'\n'.join(f'static const unsigned char {n}[]={{{",".join(map(str,v))}}};' for n,v in (('wareOf',ware),('sideOf',side)))+'\n')
print('货物',len(ware),'用图',len(set(ware)),'类别',len(kinds))
