"""Local build and asset contracts. No historical working directories required."""
from pathlib import Path
import json,hashlib,sys,os,re,struct
from functools import lru_cache
q=Path(__file__).resolve().parent
root=q.parents[1];coast=root/'coasts/sailing'
@lru_cache(None)
def digest(p):
 assert p.is_file(),p
 return hashlib.sha256(p.read_bytes()).hexdigest()
def reads(note):
 """编译器记下的：这个成品读过哪些我们自己的文件。"""
 names=[f.replace('\\ ',' ') for f in re.findall(r'(?:[^\s\\]|\\ )+',note.read_text().split(':',1)[1])]
 return {(root/f).resolve() for f in names if (root/f).resolve().is_relative_to(root)}
def current(folder,names):
 total=set()
 for name in names:
  p=folder/name;src=reads(folder/(name.replace('.metallib','.metal')+'.d'))
  assert len(src)>50 and p.stat().st_size>100000 and max(i.stat().st_mtime_ns for i in src)<=p.stat().st_mtime_ns,('rebuild',p)
  if name.endswith('metallib'):
   buf=p.read_bytes()
   assert buf.startswith(b'MTLB')and b'crestSprayF' in buf and b'froth86'in buf and (b'impactV81'in buf)==name.startswith('duel')
  total|=src
 return total
def sounds(p=root/'model/duel57.pcm'):
 """海战声音库不入库，条数和代码对不上时整场没声音，只在日志里留一句；这里按 mix56.h 的 load 同样的要求逐条走一遍。"""
 code=(root/'mix56.h').read_text();hz,n=map(int,re.search(r'Hz=(\d+),N=(\d+)',code).groups());b=p.read_bytes()
 have=struct.unpack_from('<3I',b);want=(0x53454138,hz,n)
 assert have==want,f'海战声音库 {p.name} 有 {have[2]} 条（{have[1]} Hz），mix56.h 要 {n} 条（{hz} Hz），海战会整场没声音。跑 .venv/bin/python main/model/duel_sfx114.py 接上拼刀三条'
 at=12
 for i in range(n):
  assert at+4<=len(b),f'{p.name} 第 {i} 条起缺数据';k=struct.unpack_from('<I',b,at)[0];at+=4+2*k
  assert 1024<=k<=hz*32 and at<=len(b),f'{p.name} 第 {i} 条长度不对：{k}'
 assert at==len(b),f'{p.name} 末尾多出 {len(b)-at} 字节'
 return n
def verify():
 old=current(root/'bin',('ocean','ocean.metallib','duel.metallib')) if '--sea' in sys.argv else ()      # 老的单独试航程序，游戏不用，只在编它时查
 slots=set();seen=set()
 for code in range(34):
  f=root/f'qa/船型登记/{code:02}.json'
  record=json.loads(f.read_text())
  assert record['code']==code and record['slot'] not in slots
  slots.add(record['slot'])
  # Unchanged issued assets retain their verified source hashes. Entries
  # for shared code are intentionally updated only in an explicit review.
  models={k:v for k,v in record['sha256'].items() if k.startswith('model/')}
  for k,v in models.items():
   assert digest(root/k)==v,k
   seen.add(k)
 print('PASS 34 ships',len(seen),'model files',*([len(old),'sources up to date'] if old else []))
 print('PASS 海战声音库',sounds(),'条，和 mix56.h 对得上')
 if '--sea' in sys.argv:return
 assert (coast/'model').resolve()==root/'model'
 world=current(coast/'bin',('world','ocean.metallib','duel.metallib'))
 # 捏船那两份：少了它，海上一有捏的船就停。它们没有海沫那些入口，单独核
 for n in('ocean_own','duel_own'):
  p=coast/f'bin/{n}.metallib';src=reads(coast/f'bin/{n}.metal.d')|{root/'forge/trim.py'}
  assert len(src)>50 and b'forgeV' in p.read_bytes() and max(i.stat().st_mtime_ns for i in src)<=p.stat().st_mtime_ns,('rebuild',p)
 shader=(coast/'bin/ocean.metallib').read_bytes()
 for sym in [b'crestSprayF',b'floatHarbour',b'froth86',b'carry74',b'escortPose',b'terrainSamples']:assert sym in shader,sym
 assert b'impactV81' not in shader
 for f in (coast/'assets').rglob('*'):
  assert f.exists() and f.resolve().is_relative_to(root),f
 for k in (11,12,13,55):
  for name in ['cape.p32','cape.idx','tiles.bin','casters.idx','casters.tiles']:
   assert (coast/'assets/fronts'/f'P{k}'/name).stat().st_size
 assert len((coast/'assets/ports.tsv').read_text().splitlines())==int(re.search(r'CHART_SITES (\d+)',(coast/'source/sites.h').read_text())[1])
 for f in ('craft','craftskin','traffic','kit','streets','wards','joinery'):assert (coast/'assets'/(f+'.pack')).stat().st_size,f
 print('PASS',len(world),'voyage and battle sources up to date, world shaders, chart, four custom ports, harbour boats and houses')
if __name__=='__main__':verify()
