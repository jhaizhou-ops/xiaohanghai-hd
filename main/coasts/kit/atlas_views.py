"""Add the sailing atlas only after every referenced view exists."""
from base import ROOT
import csv,json

def with_views(atlas,html,js):
    sailing=ROOT/'sailing'
    coverage=sailing/'世界港区覆盖.csv'
    if not coverage.exists():return html,js
    data={}
    with coverage.open(encoding="utf-8-sig") as source:
        for i,r in enumerate(csv.DictReader(source)):
            if not (sailing/'qa/world/final'/f'{i}.png').is_file():return html,js
            data[r['游戏ID']]=[i,r['表现层'],r['构图方向'],r['锚地X'],r['锚地Y']]
    if len(data)!=121:return html,js
    (atlas/'frontage.js').write_text('const waterfronts='+json.dumps(data,ensure_ascii=False)+'\n')
    html=html.replace('#reveal{',"""#preview{display:block;padding:0;margin-top:13px;overflow:hidden;background:#0b1e2a}
#portView{width:100%;aspect-ratio:16/9;display:block;object-fit:contain}
#dock{font-size:12px;padding:7px 0}
#preview span{display:block;font-size:12px;padding:6px 8px}
#reveal{""")
    html=html.replace('<div id="hills">',"""<a id="preview" target="_blank" rel="noopener"><img id="portView" alt=""><span id="scene"></span></a>
<div class="line" id="dock"><span id="berth"></span><span id="access"></span></div>
<div id="hills">""")
    html=html.replace('<script src="chart.js">','<script src="frontage.js"></script><script src="chart.js">')
    js=js.replace(" const entry=playable[p.id]", """ const [number,stage,form,x,y]=waterfronts[p.id]
 const path='../sailing/qa/world/final/'+number+'.png'
 $('preview').href=path
 $('portView').src=path
 $('portView').alt=p.name+'整船视角'
 $('scene').textContent=(p.status==='待核'?'位置待核 · ':'')+stage+'　查看实景 ↗'
 $('berth').textContent='试航锚地 '+x+' / '+y
 $('access').textContent=number<86?'自动及手动':'手动航行'
 const entry=playable[p.id]""")
    return html,js.replace(":'· 地形采样'",":'· '+form")
