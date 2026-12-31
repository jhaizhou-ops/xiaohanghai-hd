"""手机包清单：程序真会读哪些文件、每类多少 MB、装箱后多少 MB。只列，不删，不改任何文件。
用法：.venv/bin/python -B main/pack/manifest.py [--root main目录] [--list 类名]。结果打印成表；--list 把某一类的文件逐个列出来。素材从 --root 找，源码一律看脚本自己所在的这份。

RULES 一行一类：类、说明、文件（相对 main/ 的通配）、依据（哪个源文件里的哪几个字在读它）、怎么算装箱后。
'原'的依据从源文件里消失了会报“依据没了”，说明读法变了，这一行要重看。
怎么带：'箱'＝已经装好的箱子，依据那几个字就是读箱子的代码，找得到算“在读”，找不到算“箱子已出，读取没接”；'原'＝照原样带（本来就压过，或装箱不划算）。没有试压出来的数。
认名：文件名（或去掉末尾编号）要在我们自己的源码里出现过才算，没出现的列进“同目录没人认领”。
程序本身、着色器归架构线，表里单列，不算素材。"""
import argparse,collections,os,re,sys
from pathlib import Path
import plate
SEA='coasts/sailing/source/';F='qa/boarding/solo/fray/'
def spelled(root):
    """奥义编排（.spell）里点了名的整张底图 → 哪几部在用。源码里只有拼路径的规矩，具体哪张只写在编排里"""
    want=collections.defaultdict(set)
    for f in sorted((root/'melee/spell').glob('*.spell')):
        for t in plate.texts(f):
            for x in set(re.findall(rb'"(?:img|front)":\s*"([^"]+)"',t)):
                k=x.decode().split('/solo/fray/')[-1]
                if '/' in k:want[k].add(f.stem)
    return want
RULES=[
 ('船模','航海船身、船员、小艇、明暗、船体贴图',['model/*.pack'],('sea.h','stringByAppendingString:@".pack"'),'箱',False),
 ('船模','船头的立体像',['model/figure/*.pack'],('figure/carved.h','/model/figure/%02d.pack'),'箱',False),
 ('船模','霸者之证和合图小物的立体件',['model/proof/*.pack'],('figure/proof.inc','/model/proof/%d.pack'),'箱',False),
 ('界面','得宝、换船首像两幕的背景、声音和工匠的手',['figure/art/*.pack','figure/art/*.m4a','figure/art/*.mov'],('figure/rite.inc','/figure/art/%s'),'原',False),
 ('界面','合图的底板和声音',['figure/art/relic/*'],('figure/proof.inc','figure/art/relic/%d.webp'),'原',False),
 ('船模','三艘终极船的船壳',['model/legend/*.pack'],('sea.h','@"model/legend/'),'箱',False),
 ('船模','海战近看的船身',['model/naval34/*.pack'],('sea.h','@"model/naval34/"'),'箱',False),
 ('船模','火枪手遮罩、参数',['model/marco.r8','model/rig.json'],('sea_make.mm','marco.r8'),'原',False),
 ('航海海岸港口','专属港网格，港口贴图、海深、植物、岩石',['coasts/sailing/assets/*.pack','coasts/sailing/assets/fronts/*/*.pack','coasts/sailing/assets/ports/*/*.pack','coasts/reference/shore/needles.pack'],(SEA+'stream.inc','@"tide.pack"'),'箱',False),
 ('航海海岸港口','地形、海图、城区表、商船',['coasts/sailing/assets/*','coasts/sailing/assets/ports/*/*','coasts/sailing/assets/fronts/*/*'],(SEA+'stream.inc','loader.base=@"assets/"'),'原',True),
 ('声音','地下黑市：开锁三声、雨',['play/lantern/art/*'],('play/lantern/sea.inc','../../play/lantern/art/%@.wav'),'原',False),
 ('航海海岸港口','大本营：六座城的房子和自己家的手绘图集',['play/homeport/*.pack'],('play/homeport/home.inc','../../play/homeport/'),'箱',False),
 ('声音','海战混音底子',['model/duel57.pcm'],('mix56.h','model/duel57.pcm'),'原',False),
 ('声音','单独海战的曲子',['model/battle19.m4a'],('sounds56.inc','model/battle19.m4a'),'原',False),
 ('声音','战报',['coasts/sailing/assets/report/*'],(SEA+'hud.inc','assets/report/%@.wav'),'原',False),
 ('航海海岸港口','名胜和奇观的模型',['play/landmark/*.pack'],('play/landmark/mark.inc','../../play/landmark/'),'箱',False),
 ('声音','大本营：打桩、上梁、钟',['play/homeport/sound/*.m4a'],('play/homeport/deed.inc','play/homeport/sound/'),'原',False),
 ('城镇行人','各港 20 张，里斯本 1 张，遮挡图',['towns/ports/crowd/*.pack','towns/ports/crowd/cover/*.pack'],('towns/ports/assets.inc','ports/crowd/%s.pack'),'箱',False),
 ('里斯本','三景排班表、街道底图',['towns/host/*.pack'],('towns/host/stage.inc','towns/host/%s.pack'),'箱',False),
 ('城镇底图','海鸥、船、摊位货品',['towns/assets/roost.pack','towns/assets/flight.pack','towns/assets/skiff.pack','towns/ports/coast/boats.pack','towns/ports/coast/stalls.pack'],('towns/host/watch.inc','assets/roost.pack'),'箱',False),
 ('城镇底图','各港街道、广场、招牌',['towns/ports/*/*.pack','towns/ports/*/*/*.pack','towns/square/*.pack','towns/assets/shops.pack'],('towns/ports/assets.inc','ports/%s/%s.pack'),'箱',True),
 ('城镇底图','里斯本天空水面、航线表、路牌小图',['towns/assets/*','towns/navigation/*.rgba','towns/water/*.rgba','towns/passage/*.rgba','towns/ports/*/*.rgba'],('towns/host/watch.inc','assets/field.rgba'),'原',True),
 ('白刃战','46 人的动作',['melee/fig/*.pack'],('melee/figures.h','pack_movie_open'),'箱',False),
 ('白刃战','走位、击打、收势',['melee/moves/*.pack','melee/moves/win.json'],('melee/bout.mm','moves'),'箱',False),
 ('白刃战','奥义逐格背景',['melee/spell/reel/*.pack'],('melee/melee.mm','spell/reel'),'箱',False),
 ('白刃战','奥义手绘世界',['melee/spell/world/*.pack'],('melee/melee.mm','spell/world'),'箱',False),
 ('白刃战','奥义编排、光和道具、配音、题字',['melee/spell/*.spell','melee/spell/*.json','melee/spell/pics/*','melee/spell/foe/*','melee/spell/sound/*',F+'keys/title*.png',F+'keys/scene/sails_prop.png'],('melee/melee.mm','/melee/spell/pics/%s'),'原',False),
 ('白刃战','单挑血条和血字',['melee/board/*.pack'],('melee/board.mm','/melee/board/%@.pack'),'箱',False),
 ('白刃战','单挑亮相的立绘',['melee/board/stand/*.pack'],('melee/board.mm','/melee/board/stand/%03d.pack'),'箱',False),
 ('白刃战','单挑血条上的头像',['melee/board/face/*.pack'],('melee/board.mm','/melee/board/face/%03d.pack'),'箱',False),
 ('白刃战','背景：帆、人影、日和月',['melee/vista/*.pack'],('melee/melee.mm','/melee/vista/%@.pack'),'箱',False),
 ('白刃战','甲板、单挑界面、音效',['melee/deck/*/*','melee/board/*','melee/sfx/*'],('melee/melee.mm','plate.resize'),'原',False),
 ('界面','海图、造船厂、酒馆、战利品等',['ui/logbook/art/*/**/*'],('ui/logbook/scene.h','scene/%@.jpg'),'原',False),
 ('界面','羊皮纸、皮面这些底图',['ui/logbook/art/*'],('ui/logbook/canvas.h','../ui/logbook/art/'),'原',True),      # 按名字认：没人点名的不进包
 ('界面','七个剧情小游戏',['ui/logbook/games/art/*.pack'],('ui/logbook/games/scene.inc','ui/logbook/games/art/%s.pack'),'箱',False),
 ('界面','赌场七张桌子和最后一桌',['play/casino/art/**/*'],('play/casino/table.inc','/art/%s/%@.pack'),'箱',False),
 ('界面','画纹章那一页',['play/crest/art/*'],('play/crest/drawn.inc','../play/crest/art/%@.pack'),'箱',False),
 ('许可','用到别人代码的许可证原文，跟着包走',['licenses/*.txt','towns/navigation/fonts/*-OFL.txt'],('pack/manifest.py','licenses/*.txt'),'原',False),
 ('界面','两款字体',['towns/navigation/fonts/*.ttf'],('ui/logbook/canvas.h','LXGWWenKaiScreen.ttf'),'原',False),
 ('原版包和替换素材','剧情、立绘、界面替换图，原版剩下的',['romfs.pack'],('towns/host/front.m','romfs.pack'),'箱',False),
]
BENCH=re.compile(r'^melee/(fig|moves|spell|spell/sound)/(adiken|carib)[\d.]|^melee/spell/foe/\w+\.(ad|ca)\.')     # 游戏里没有编号用到这两位，不进包（作者 2026-12-23 定）
RAWPORT=re.compile(r'^coasts/sailing/assets/ports/P(\d+)/(cape|casters|mirror|trees|tiles)\.|^coasts/sailing/assets/ports/P(12|13|55)/finish\.')     # 收尾前的网格，程序读 fronts/ 那份；岩石贴图只读 P11 的
OURS=['*.h','*.inc','*.mm','app/*','figure/*.[hi]*','coasts/sailing/source/*.inc','coasts/sailing/source/*.h*','model/*.h','ui/logbook/*.[mch]','towns/host/*.inc','towns/host/*.[mh]','towns/ports/**/*.inc','towns/ports/**/*.h','towns/navigation/*.inc','towns/navigation/*.h','towns/passage/*.inc','towns/passage/*.h','melee/*.mm','melee/*.h','play/crest/*.[mh]','play/crest/*.inc']
# 名字还在源码里、但游戏不直接读的原稿，逐个查过。不在这儿又没登记的，自检当场报
SPARE={'model/duel56.pcm','towns/host/fort.ls','towns/host/street.ls','towns/host/quay.ls','towns/art/ridge.rgba','towns/ports/plaza.rgba','towns/navigation/yard/chart.rgba'}
RAW=('.rgba','.vtx','.idx','.vol','.r8','.a8','.f32','.pcm','.wav','.bin','.p32','.u8','.ls','.pack')
def words(root):
    w=set()
    for g in OURS:
        for p in root.glob(g):
            if p.is_file() and '/qa/' not in str(p):
                for s in re.findall(r'"((?:[^"\\\n]|\\.)*)"',p.read_text(errors='ignore')):w|={s,s.rpartition('/')[2]}
    fmt=[re.compile(re.sub(r'%[-0-9.]*(?:d|u|02d)',r'\\d+',re.escape(s).replace('\\%','%'))+'$') for s in w if re.search(r'%[-0-9.]*[du]',s) and re.search('[a-z]{3}',s) and '%s' not in s and '%@' not in s and ' ' not in s]
    def known(name):
        a=name.partition('.')[0];b={name,name.rpartition('.')[0],a,a.removesuffix('Open'),a.removesuffix('_farOpen'),re.sub(r'_?\d+$','',a),re.sub(r'\d+_\d+$','',a)}-{''}
        return bool(b&w) or any(f.match(name) for f in fmt)
    return known
SPARE_GLOB=()                                                 # 眼下就该是空的写法，写在这儿
def gather(root,roots):
    """照 RULES 收一遍。返回：收到的 {路径:(类,文件)}，没认领的，表里的行，出错几处"""
    code=Path(__file__).resolve().parents[1];known=words(code)
    boxed=lambda f,r:(f.suffix in ('.rgba','.a8','.bin') and any((q/f.relative_to(r)).with_suffix('.pack').exists() for q in roots) or f.parent.parent.name=='fronts' and (f.suffix=='.idx' or f.name=='cape.p32'))     # 装好箱的，原稿不再算
    seen={};lost={};rows=[];bad=0
    for kind,what,globs,(src,text),how,name in RULES:
        read=text in (code/src).read_text(errors='ignore')
        if how=='原' and not read:print(f'依据没了：{kind} {what}（{src} 里找不到 {text}）');bad+=1
        for g in globs:
            hit=0                                             # 一条规则里哪怕一种没对上也要喊：分支工作区缺过奥义的名字卡，打出来的包就没有，谁也没发现
            for r in roots:
                for f in r.glob(g):
                    hit+=1;k=str(f.relative_to(r))
                    if r is not root and f.suffix!='.pack':continue
                    if not f.is_file() or f.name[0]=='.' or f.suffix in ('.py','.md','.inc','.h') or BENCH.match(k) or RAWPORT.match(k) or boxed(f,r):continue
                    if name and not known(f.name):lost[k]=f.stat().st_size;continue
                    if k in seen and seen[k][0]!=(kind,what):continue
                    seen[k]=((kind,what),f)
            if not hit and g not in SPARE_GLOB:print(f'一个都没对上：{kind} {what} 的 {g}');bad+=1
        mine=[f for k,(c,f) in seen.items() if c==(kind,what)]
        if not mine:print(f'一个文件都没有：{kind} {what}');bad+=1
        rows.append((kind,what,len(mine),sum(f.stat().st_size for f in mine),'照原样带' if how=='原' else '真装箱，在读' if read else '**箱子已出，读取没接**'))
    return seen,lost,rows,bad
def files(root):
    """手机包要带的素材（打包脚本 app/ios/build.py 用）"""
    seen,_,_,bad=gather(root,[root]);assert not bad,'清单有依据对不上，先单独跑一遍 manifest.py 看是哪条';return [f for _,f in seen.values()]
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--own',type=Path,help='还没搬进主线的箱子先从这里算（我的工作区 main）');p.add_argument('--list');o=p.parse_args()
    root=o.root.resolve();code=Path(__file__).resolve().parents[1];roots=[root]+([o.own.resolve()] if o.own else [])
    boxed=lambda f,r:(f.suffix in ('.rgba','.a8','.bin') and any((q/f.relative_to(r)).with_suffix('.pack').exists() for q in roots) or f.parent.parent.name=='fronts' and (f.suffix=='.idx' or f.name=='cape.p32'))     # 装好箱的，原稿不再算
    known=words(code)
    seen,lost,rows,bad=gather(root,roots)
    if o.list is not None:
        for k,(c,f) in sorted(seen.items()):
            if o.list in c[0]+c[1]:print(f'{f.stat().st_size/1e6:9.2f} MB  {k}')
        return
    more=[f for g in (code/'towns/host/baked',root.parent/'build/profile') for f in g.rglob('*') if f.is_file()];rows.append(('规则内核','改好的原版代码',len(more),sum(f.stat().st_size for f in more),'照原样带'))
    print('| 类 | 内容 | 文件数 | MB | 状态 |\n|---|---|---|---|---|')
    for r in sorted(rows,key=lambda r:(-sum(x[3] for x in rows if x[0]==r[0]),r[0],-r[3])):print(f'| {r[0]} | {r[1]} | {r[2]} | {r[3]/1e6:.1f} | {r[4]} |')
    print(f'| **合计** | | {sum(r[2] for r in rows)} | **{sum(r[3] for r in rows)/1e6:.0f}** | |')
    gone=[f'{k}（{"、".join(sorted(w))}）' for k,w in sorted(spelled(root).items()) if not any((q/'melee/spell'/(f'reel/{k.split("/")[0]}.pack' if '/plates/' in k else f'world/{Path(k).stem}.pack')).exists() for q in roots)]
    bare=[d.name for d in sorted((root/'melee/deck').glob('*/')) if not (d/'deck.json').exists()]
    if bare:print(f'\n**有甲板图、没有 deck.json 的 {len(bare)} 条船，白刃战会跳过不演：**',*bare);bad+=1
    if gone:print(f'\n**奥义点了名、箱子或图却没有的 {len(gone)} 张：**',*gone[:20],sep='\n- ');bad+=1
    print('\n同目录里没人认领的（不进包，超过 1 MB 的）：')
    by=collections.defaultdict(int)
    for k,z in lost.items():
        if k not in seen:by[(str(Path(k).parent),Path(k).suffix)]+=z
    for (d,s),z in sorted(by.items(),key=lambda x:-x[1]):
        if z>1e6:print(f'- {d}/*{s}：{z/1e6:.1f} MB')
    # 反查：我们的源码里点了名、盘上也有、规则却没收的
    print('\n点了名却没登记的（超过 0.3 MB）：游戏在用就加进 RULES，不用就写进 SPARE');clear=True
    for d in ('model','coasts/sailing','towns/host','towns/assets','towns/art','towns/ports','towns/navigation','towns/water','melee','bin','portraits','story','ui'):
        for q,ds,fs in os.walk(root/d):
            ds[:]=[x for x in ds if x not in ('crowd','raw','guide','qa','dm','build','films','__pycache__','atlas','baked')]
            for f in fs:
                g=Path(q)/f;k=str(g.relative_to(root))
                if k not in seen and not g.is_symlink() and not BENCH.match(k) and not RAWPORT.match(k) and not boxed(g,root) and not (d=='model' and g.suffix in ('.vtx','.idx','.vol','.rgba')) and g.suffix in RAW+('.jpg','.webp','.m4a','.mp3') and g.stat().st_size>3e5 and k not in SPARE and known(f):print(f'- {k} {g.stat().st_size/1e6:.1f} MB');bad+=1;clear=False
    if clear:print('没有')
    sys.exit(bad>0)
if __name__=='__main__':main()
