"""Combine per-ship design records and check continuity before baking tables."""
from pathlib import Path
import json,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from atlas41 import NEW
base=Path(__file__).resolve().parent
for file,suffix in [('forms.json','form'),('sections27.json','plan')]:
 p=base/file
 values=json.loads(p.read_text())
 for slot,name in enumerate(['light','carrack','junk','coaster','trader','galley','galiot','real','galleass','seki','atake','tekko','sue']+NEW,5):
  new=json.loads((base/(name+'.'+suffix+'.json')).read_text())
  assert new.get('slot',slot)==slot
  values[name]=new
 p.write_text('{\n'+',\n'.join('  "'+key+'": '+json.dumps(row,ensure_ascii=False) for key,row in values.items())+'\n}\n')
