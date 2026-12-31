"""Batch front door for the coast workshop. Only approved city assets are frozen."""
from base import *
import argparse,shutil,time
from builder import new,bake,stamp
from validate import inspect,typology,require,check_route
from stills import capture
from bench import bench
from reel import film,live,paths,trace
def catalog():
    atlas=ROOT/'atlas';atlas.mkdir(exist_ok=True)
    for f in (REF/'atlas').iterdir():
        if f.name not in ['chart.js','index.html'] and f.suffix in ('.js','.png','.jpg'):
            link(atlas/f.name,f)
    ready={'P11':['定稿基准','里斯本 · 王宫与塔霍河北岸','../reference/films/里斯本整船近航_手机.mp4']}
    rows=[]
    for k,r in sites().items():
        stage='定稿' if k=='P11' else '待选址' if r['status']=='待核' else '未开工'
        if (SRC/k/'port.json').exists():
            p=project(k);stage=p['phase'];video=paths(p)[0][0]
            if video.exists() and (QA/k/'films.json').exists() and current(k):
                ready[k]=[stage,p['focus'],'../'+str(video.relative_to(ROOT))]
        rows.append([k,r['name'],r['kind'],r['area'],r['x'],r['y'],r['lat'],r['lon'],r['reference'],r['status'],r['note'],stage])
    with (ROOT/'港口台账.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f);w.writerow(['游戏ID','港名','类型','海区','游戏X','游戏Y','纬度','经度','参考港址','位置状态','备注','制作阶段']);w.writerows(rows)
    js=(REF/'atlas/chart.js').read_text()
    js=js.replace('let current=ports[11]',"let current=ports.find(t=>t.id===location.hash.slice(1))||ports.find(t=>t.id==='P55')")
    js='const playable='+json.dumps(ready,ensure_ascii=False)+'\n'+js
    js=js[:js.index(" $('badge').textContent")]+""" const entry=playable[p.id]
 $('badge').textContent=entry?'· '+entry[0]:'· 地形采样'
 $('note').textContent=entry?entry[1]:(p.note||'现代高程只作选址参考，历史水线需要单独考证。')
 $('film').hidden=!entry
 $('film').style.display=entry?'block':'none'
 if(entry){$('film').href=entry[2];$('film').textContent='观看'+p.name+'整船近航 · 42 秒'}
"""+js[js.index(' if(move){'):]
    from atlas_views import with_views
    html=(REF/'atlas/index.html').read_text().replace('../films/里斯本整船近航_手机.mp4',ready['P11'][2])
    html,js=with_views(atlas,html,js)
    (atlas/'chart.js').write_text(js)
    (atlas/'index.html').write_text(html)
    print(len(rows),'个游戏条目，可看片',list(ready))
def current(k):
    f=OUT/k/'stamp.json'
    if not f.is_file():return False
    mark=read(f)
    return (mark['input']==stamp(k) and mark['assets']==hashes(OUT/k/'port') and
        (QA/k/'rendered-assets.json').exists() and mark['assets']==read(QA/k/'rendered-assets.json'))
def report(p):
    k=p['id'];q=QA/k
    metrics=read(OUT/k/'port/metrics.json');m=read(OUT/k/'stamp.json')
    f=film(p,verify=True)
    a=read(q/'bench.json')
    lines=[f"# {k} {p['name']} · {p['phase']}",'','作品状态以城市证据卡和人工审片为准。通过技术回归不代表历史复原通过。','',
            f"**{p['epoch']} 年前后**　{p['view']}",'',p['focus'],'',
            f"共 {metrics['people']} 名岸上人物、{metrics['boats']} 条港船，场景资源 {m['bytes']/1048576:.2f} MiB。复用共享船模及材质，资源数字含该城实际使用的共享贴图。", '',
            f"普通带窗墙面按层数计数为 {m['heights']}。{p['typology']['basis']}",'',
            f"整船镜头 1260 帧。最近岸线距离 {f['shore']:.2f}，与港船静水轮廓分隔下界 {f['ship']:.2f}，均为场景单位。平均每帧港区提交约 {f['meanTriangles']} 个三角形，含树木、倒影、人物，不含主船、海面和太阳阴影。",'',
            '## 成片','']
    for path,log,tag in paths(p):
        lines.append(f"- [{path.stem}]({path.name})　{f[tag]['bytes']/1e6:.2f} MB　[抽帧]({tag}-contact.png)")
    lines+=['','## 实窗与计时','', '同设备、同机位、同一渲染器，每版每组 480 帧，每 30 帧轮换。表中数字是 GPU 毫秒。两城画面内容不同。','',
      '| 场景 | 里斯本 P95 | 本城 P95 | 本城 P99 | 本城最长 | 超 16.67 毫秒帧数 里斯本 / 本城 |','|---|---:|---:|---:|---:|---:|']
    for row in a:
        lines.append(f"| {row['scene']} | {row['p95'][0]} | {row['p95'][1]} | {row['p99'][1]} | {row['peak'][1]} | {row['late'][0]} / {row['late'][1]} |")
    lines+=['','[原始数据](pairs.tsv) · [连续航行](gpu.log) · [实窗呈现](window.txt)','',
            '```text',(q/'window.txt').read_text().strip(),'```','']
    if (q/'repeat/bench.json').exists():
        b=read(q/'repeat/bench.json')[-1]
        lines+=['',f"[同流程复测](repeat/bench.json) 的本城 P95 为 {b['p95'][1]} 毫秒，最长 {b['peak'][1]} 毫秒，超过预算 {b['late'][1]} 帧。"]
    if (q/'perf/性能优化.md').exists():
        lines+=['','[同城新旧渲染器性能复测](perf/性能优化.md)']
    (q/'报告.md').write_text('\n'.join(lines)+'\n')
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('cmd',choices='pin list new build preview play bench perf film live report review verify snapshot'.split())
    ap.add_argument('key',nargs='?')
    ap.add_argument('--dusk',action='store_true');ap.add_argument('--eco',action='store_true')
    a=ap.parse_args();k=a.key;cmd=a.cmd
    if cmd=='pin':sp.run(PYTHON+[KIT/'pin.py'],check=True);return
    if cmd=='list':catalog();return
    if not k or k not in sites():ap.error('需要台账中有效的城市编号')
    if cmd=='new':new(k);catalog();return
    if k=='P11':
        if cmd!='play':ap.error('P11 只读。使用 pin 回归，或 play P11 启动')
        p={'id':'P11'};home=runtime(k)
    else:
        p=project(k);q=QA/k;home=runtime(k)
        if cmd in ('verify','report','snapshot'):
            require(current(k),'当前输入、构建包与影片不一致，需重新构建或出片')
            inspect(home/'port');typology(home/'port',p)
            report(p);catalog();print('核验完成',q/'报告.md')
            if cmd=='snapshot':
                from savepoint import snapshot
                check();snapshot(k)
            return
        if cmd=='review':check()
        dest=bake(k)
    if cmd=='build':return
    if cmd=='perf':
        from perf import compare
        compare(p)
        return
    if cmd=='play':
        extra={'ECO':1} if a.eco else {}
        if a.dusk:extra.update(HOUR=15.03,DAY_CYCLE=309)
        os.chdir(home)
        os.execve('bin/ocean',['bin/ocean'],env(p,**extra))
    if cmd in ('preview','review'):
        capture(k,q/'shots');print('整船审片',q/'shots')
    if cmd in ('bench','review'):bench(p,q)
    if cmd in ('film','review'):
        require(p['phase']!='待考证灰盒' and (SRC/k/'证据.md').exists(),'先完成城市证据卡和灰盒设计')
        film(p);write(q/'rendered-assets.json',hashes(dest))
        catalog()
    if cmd in ('live','review'):live(p)
    if cmd=='review':report(p)
if __name__=='__main__':main()
