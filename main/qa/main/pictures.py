"""代码里写死名字的图，文件都得在。art() 找不到图就空着不画，不报错，方屏甲板缺一截海底就是这么漏的。
认所有写成 @"….jpg/png/webp" 的名字；名字里有 %d、%@ 的换成通配，至少要有一张对得上。报：扫了几个文件、几个名字、缺哪些。"""
import re,sys;from pathlib import Path
main=Path(__file__).resolve().parents[2];art=main/'ui/logbook/art'
roots=[main/'ui/logbook',main/'coasts/sailing/source',main/'play',main/'figure',main/'towns/host']
skip={'qa','art','bin','build','dm','node_modules'}
files=[f for r in roots if r.exists() for f in r.rglob('*') if f.suffix in('.h','.m','.mm','.inc','.c') and not skip&set(f.relative_to(main).parts)]
files+=[f for f in main.iterdir() if f.suffix in('.h','.mm','.inc')]
seen={};lost=[]
# 名字常常只写了后半截（前头的目录另拼），所以按路径的尾巴对
have=['/'+str(f.relative_to(main)) for r in(art,main/'play',main/'figure',main/'coasts/sailing/assets',main/'towns/assets',main/'assets') if r.exists() for f in r.rglob('*') if f.suffix in('.jpg','.png','.webp','.pack')]
def there(name):                                            # %d、%@ 当通配；压好的 .pack 也算那一张
    stem,ext=name.rsplit('.',1);q='[^/]*'.join(re.escape(x) for x in re.split(r'%[-+0-9.#l]*[a-zA-Z@]',stem))
    hit=re.compile(q+r'\.('+ext+'|pack)$');return any(hit.search(h) for h in have)
for f in files:
    for n,line in enumerate(f.read_text(errors='replace').splitlines(),1):
        code=line.split('//')[0] if line.lstrip().startswith('//') else line
        for name in re.findall(r'@"([^"\\\s]+\.(?:jpg|png|webp))"',code):
            if name in seen or name.startswith(('/tmp/','qa/')) or 'uw4-crest/' in name:continue      # 测试和临时存的，不是素材
            name=re.sub(r'^(\.\./)+','',name)
            seen[name]=there(name)
            if not seen[name]:lost.append(f'{f.relative_to(main)}:{n} {name}')
# 名字按表拼出来的，通配只要一张对得上就过，缺一处也不报。这几样照代码里的表一张一张点：登岸二十五处（landing.h 的 LAND）、霸者之证的模型（proof.inc 的 PROOF）、来历画、合图底板
def table(f,head,item):t=(main/f).read_text();i=t.index(head);return re.findall(item,t[i:t.index('};',i)])
must=[f'ui/logbook/art/hunt/land/{k}_{x}.webp' for k in table('ui/logbook/landing.h','LAND[',r'\{"(\w+)",') for x in 'abd']
kinds=table('figure/proof.inc','PROOF[',r'\{(1\d\d),\{');must+=[f'model/proof/{k}.pack' for k in kinds]
must+=[f'ui/logbook/art/wonder/proof{k}.jpg' for k in [*range(148,155),*range(192,199)]]+[f'figure/art/relic/{k}{x}.webp' for k in range(155,162) for x in ('','m')]
if len(must)<120:lost.append(f'照表只点出 {len(must)} 个名字，表的写法变了，这里要跟着改')
lost+=[x for x in must if not (main/x).exists()]
if lost:print('FAIL 代码里写着名字、文件却不在的图：\n  '+'\n  '.join(lost));sys.exit(1)
print(f'PASS 写死名字的图都在， {len(files)} 个文件里 {len(seen)} 个名字；照表点了 {len(must)} 个')
