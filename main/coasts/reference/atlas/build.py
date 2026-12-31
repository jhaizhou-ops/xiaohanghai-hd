"""Compile the local, offline physical chart. No political borders or external services."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFilter
from scipy.ndimage import gaussian_filter
import csv,json,struct,zipfile
import numpy as np
d=Path(__file__).resolve().parent
W,H=7200,3600
# Natural Earth 1:10m physical polygons. Follow multipart shapes, including holes.
s=zipfile.ZipFile(d/'data/land.zip').read('ne_10m_land.shp')
k=100;polys=[]
while k<len(s):
    num,words=struct.unpack_from('>2I',s,k)
    pos=k+8;k=pos+words*2
    assert struct.unpack_from('<I',s,pos)[0]==5
    rings,count=struct.unpack_from('<II',s,pos+36)
    offsets=np.r_[np.frombuffer(s,'<i4',rings,pos+44),count]
    p=np.frombuffer(s,'<f8',count*2,pos+44+rings*4).reshape(-1,2)
    xy=(p+[180,-90])*[W/360,-H/180]
    for i,j in zip(offsets,offsets[1:]):
        v=xy[i:j]
        area=np.sum(v[:-1,0]*v[1:,1]-v[:-1,1]*v[1:,0])
        polys.append((area,v))
mask=Image.new('L',(W,H))
pen=ImageDraw.Draw(mask)
for area,v in sorted(polys,key=lambda it:-abs(it[0])):pen.polygon(v.ravel().tolist(),fill=255 if area>0 else 0)
assert mask.getpixel((3800,800)) and not mask.getpixel((3000,1800))
sea=Image.new('RGB',(W,H),'#103040')
for r,color in [(44,'#1e5862'),(12,'#3a807c'),(3,'#80ab98')]:
    sea.paste(color,(0,0,W,H),mask.filter(ImageFilter.GaussianBlur(r)))
sea.paste('#aaad8c',(0,0,W,H),mask)
sea.paste('#d7cba6',(0,0,W,H),mask.filter(ImageFilter.MinFilter(3)))
sea.paste('#b7b999',(0,0,W,H),mask.filter(ImageFilter.MinFilter(7)))
sea.save(d/'earth.png',optimize=True)
elev=np.load(d/'elevation.npz')
rows=list(csv.DictReader((d/'sites.csv').open()))
ref=list(csv.DictReader((d/'game.csv').open()))
assert len(rows)==len(elev.files)==len(ref)==121
out=Image.new('RGB',(11*242,11*242))
for i,(r,src) in enumerate(zip(rows,ref)):
    assert [r[k]for k in ['id','name','x','y']]==list(src.values())
    v=elev[r['name']].astype('f')
    assert v.shape==(121,121) and np.isfinite(v).all()
    r.update(lat=float(r['lat']),lon=float(r['lon']),peak=int(np.max(v).round()),ix=i)
    y=gaussian_filter(v,.6)
    dy,dx=np.gradient(y)
    relief=np.clip(.975+(dx+.83*dy)/64,.52,1.37)
    line=np.where(np.mod(y,50)<2.6,.91,1.)
    h=np.clip(np.maximum(0,y)**.68/58,0,1)
    land=(np.array([141,157,105])+h[:,:,None]*[94,44,48])*(relief*line)[:,:,None]
    water=[32,82,97]+np.exp(np.minimum(0,v[:,:,None])*.075)*[12,37,29]
    rgb=np.where((v>.35)[:,:,None],land,water)
    image=Image.fromarray(np.clip(rgb,0,255).astype('u1')).resize((242,242),Image.Resampling.BICUBIC)
    out.paste(image,(i%11*242,i//11*242))
out.save(d/'hills.jpg',quality=93,subsampling=0)
(d/'ports.js').write_text('const ports='+json.dumps(rows,ensure_ascii=False)+';\n')
print('geometry',len(polys),'city',sum(r['kind']=='城市' for r in rows),'supply',sum(r['kind']=='补给' for r in rows),'review',sum(r['status']=='待核' for r in rows))
print('121 x 121 elevation samples, peak range',min(r['peak'] for r in rows),max(r['peak'] for r in rows))
import base64
flat=np.stack([elev[r['name']].astype('f') for r in rows])
assert flat.max()<32767
encoded=np.rint(np.maximum(0,flat)*2).astype('<u2')
(d/'heights.js').write_text("window.hmap='"+base64.b64encode(encoded.tobytes()).decode()+"';")
