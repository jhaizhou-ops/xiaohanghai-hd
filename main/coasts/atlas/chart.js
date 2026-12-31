const playable={"P11": ["定稿基准", "里斯本 · 王宫与塔霍河北岸", "../reference/films/里斯本整船近航_手机.mp4"], "P55": ["清初形制试航稿", "德济门、天后宫、顺济桥北段、开元寺双塔", "../review/P55/泉州午后_手机.mp4"]}
const $=id=>document.getElementById(id), map=$('map'),ctx=map.getContext('2d'),earth=new Image()
let current=ports.find(t=>t.id===location.hash.slice(1))||ports.find(t=>t.id==='P55'), shown=ports, type='全部', lon=0, lat=8, z=1, w,h,scale,dots=[],drag
function draw(){
 const ratio=Math.min(2,devicePixelRatio)
 w=map.clientWidth;h=map.clientHeight
 if(map.width!==Math.round(w*ratio)||map.height!==Math.round(h*ratio)){map.width=Math.round(w*ratio);map.height=Math.round(h*ratio)}
 ctx.setTransform(ratio,0,0,ratio,0,0);ctx.clearRect(0,0,w,h)
 scale=Math.min(w/364,h/169)*z
 const X=x=>w/2+(x-lon)*scale,Y=y=>h/2-(y-lat)*scale
 if(earth.naturalWidth)ctx.drawImage(earth,X(-180),Y(90),360*scale,180*scale)
 ctx.lineWidth=.6;ctx.strokeStyle='rgba(154,199,192,.25)'
 const tick=z>=9?5:z>=2?15:30
 ctx.beginPath()
 for(let i=-180;i<=180;i+=tick){ctx.moveTo(X(i),Y(-90));ctx.lineTo(X(i),Y(90))}
 for(let i=-90;i<=90;i+=tick){ctx.moveTo(X(-180),Y(i));ctx.lineTo(X(180),Y(i))}ctx.stroke()
 ctx.textAlign='center';ctx.font='13px "Songti SC",serif';ctx.fillStyle='#81acae'
 for(const [x,y,name]of [[-142,7,'太　平　洋'],[-30,21,'大 西 洋'],[78,-16,'印 度 洋'],[159,26,'太 平 洋']])ctx.fillText(name,X(x),Y(y))
 dots=[];const boxes=[]
 for(const p of [current,...shown.filter(p=>p!==current)]){
  if(!p)continue
  const x=X(p.lon),y=Y(p.lat),focus=p===current,supply=p.kind==='补给'
  if(x<0||x>w||y<0||y>h)continue
  dots.push({x,y,p})
  const r=focus?6:supply?4:3.65
  ctx.beginPath();if(supply){ctx.moveTo(x,y-r-1);ctx.lineTo(x+r+1,y);ctx.lineTo(x,y+r+1);ctx.lineTo(x-r-1,y);ctx.closePath()}else ctx.arc(x,y,r,0,Math.PI*2)
  ctx.fillStyle=focus?'#fff6d6':supply?'#48e5d5':'#ffbb56';ctx.fill();ctx.strokeStyle='#142e36';ctx.lineWidth=1.3;ctx.stroke()
  if(focus){ctx.strokeStyle='#ff773d';ctx.lineWidth=2.2;ctx.beginPath();ctx.arc(x,y,10,0,2*Math.PI);ctx.stroke()}
 }
 for(const {x,y,p} of dots){
  const focus=p===current
  if(!focus&&z<2.4&&shown.length>24&&!['P00','P22','P58','P49','P61','P34','P35','P43','S01','S02','S23','S12','S14','S19'].includes(p.id))continue
  ctx.font=(focus?'bold 15':'12')+'px "PingFang SC",sans-serif'
  const width=ctx.measureText(p.name).width+12,u=Math.max(width/2,Math.min(w-width/2,x)),v=y>32?y-21:y+22
  if(!focus&&(boxes.some(b=>Math.abs(u-b[0])<(b[1]+width)/2&&Math.abs(v-b[2])<22)||dots.some(d=>Math.abs(d.x-u)<width/2&&Math.abs(d.y-v)<13)))continue
  boxes.push([u,width,v])
  ctx.fillStyle=focus?'#993d22':'#0d2633d9';ctx.fillRect(u-width/2,v-11,width,21)
  ctx.fillStyle=focus?'#fff9e0':'#e1e6d5';ctx.fillText(p.name,u,v+4)
 }
 $('zoom').textContent=z.toFixed(1)+'×'
}
function choose(p,move){
 if(!p)return
 current=p;$('list').value=p.id
 $('label').textContent=[p.id,p.kind,p.area].join('　·　')
 $('name').textContent=p.name
 $('coords').textContent=Math.abs(p.lat).toFixed(3)+'°'+(p.lat>=0?'N':'S')+'　'+Math.abs(p.lon).toFixed(3)+'°'+(p.lon>=0?'E':'W')
 $('peak').textContent='最高约 '+p.peak+' m'
 $('hills').style.backgroundPosition=(p.ix%11*10)+'% '+Math.floor(p.ix/11)*10+'%'
 $('place').textContent='参考地点　'+p.reference
 $('status').textContent=p.status
 const [number,prior,form,x,y]=waterfronts[p.id]
 const stage=p.id==='P88'?'历史水域':p.kind==='补给'?'补给站':'港城'
 const path='../../qa/main/places/'+p.id+'-15.jpg'
 $('preview').href=path
 $('portView').src=path
 $('portView').alt=p.name+'整船视角'
 $('scene').textContent=(p.status==='待核'?'位置待核 · ':'')+stage+'　查看主线实景 ↗'
 $('berth').textContent='试航锚地 '+x+' / '+y
 $('access').textContent=p.id==='P88'?'历史水域':number<86?'自动及手动':'手动航行'
 const entry=playable[p.id]
 $('badge').textContent=entry?'· '+entry[0]:'· '+form
 $('note').textContent=entry?entry[1]:(p.note||'现代高程只作选址参考，历史水线需要单独考证。')
 $('film').hidden=!entry
 $('film').style.display=entry?'block':'none'
 if(entry){$('film').href=entry[2];$('film').textContent='观看'+p.name+'整船近航 · 42 秒'}
 if(move){lon=p.lon;lat=p.lat;z=Math.max(z,6)}
 draw()
}
function update(move=false){
 const query=$('find').value.trim().toLowerCase()
 shown=ports.filter(p=>(type==='全部'||p.kind===type||p.status===type)&&[p.name,p.reference,p.id,p.area].join(' ').toLowerCase().includes(query))
 $('list').replaceChildren(...shown.map(p=>new Option(p.id+'　'+p.name,p.id)))
 $('list').disabled=!shown.length
 if(!shown.length){$('list').add(new Option('未找到地点',''));current=null;document.querySelector('aside').style.visibility='hidden';draw();return}
 document.querySelector('aside').style.visibility='visible';choose(shown.includes(current)?current:shown[0],move)
}
function zoom(f,x=w/2,y=h/2){
 const old=z;z=Math.min(30,Math.max(1,z*f));lon+=(x-w/2)*(1-old/z)/scale;lat-=(y-h/2)*(1-old/z)/scale
 if(z===1){lon=0;lat=8}draw()
}
function hit(e){return dots.map(d=>({...d,dist:Math.hypot(d.x-e.offsetX,d.y-e.offsetY)})).sort((a,b)=>a.dist-b.dist).find(t=>t.dist<13)}
map.onwheel=e=>{e.preventDefault();zoom(Math.exp(-e.deltaY*.0025),e.offsetX,e.offsetY)}
map.onpointerdown=e=>{drag=[e.offsetX,e.offsetY,lon,lat];map.setPointerCapture(e.pointerId);$('tip').style.display='none'}
map.onpointermove=e=>{
 if(!drag){
  const d=hit(e);map.style.cursor=d?'pointer':'grab';const t=$('tip');t.style.display=d?'block':'none'
  if(d){t.textContent=d.p.id+' '+d.p.name;t.style.left=Math.min(w-140,e.offsetX+13)+'px';t.style.top=Math.max(6,e.offsetY-41)+'px'}return
 }
 lon=Math.max(-180,Math.min(180,drag[2]-(e.offsetX-drag[0])/scale));lat=Math.max(-85,Math.min(85,drag[3]+(e.offsetY-drag[1])/scale));draw()
}
map.onpointerup=e=>{if(drag&&Math.hypot(e.offsetX-drag[0],e.offsetY-drag[1])<5){let d=hit(e);if(d)choose(d.p,false)}drag=null}
map.onpointercancel=()=>drag=null;map.onpointerleave=()=>$('tip').style.display='none'
$('plus').onclick=()=>zoom(1.7);$('minus').onclick=()=>zoom(1/1.7);$('fit').onclick=()=>zoom(1/z);$('go').onclick=()=>choose(current,true)
$('list').onchange=e=>choose(ports.find(p=>p.id===e.target.value),true)
$('find').oninput=()=>update(true)
for(const b of document.querySelectorAll('[data-f]'))b.onclick=()=>{type=b.dataset.f;document.querySelector('.active').classList.remove('active');b.classList.add('active');$('find').value='';zoom(1/z);update()}
window.onresize=draw;earth.onload=draw;earth.src='earth.png';update()
