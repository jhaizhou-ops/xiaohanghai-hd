"""Build the standard complement table in project catalogue order."""
from pathlib import Path
import json
base=Path(__file__).resolve().parent
data=json.loads((base/'complements.json').read_text())
assert len(data)==34
out=['// Generated from complements.json. Catalogue numbers, not save IDs.',
     'struct Complement {int required,capacity;};','constexpr Complement standardCrew[]={']
for i,e in enumerate(data):
 assert int(e['code'])==i and 0<e['required']<=e['capacity']
 out.append(' {%d,%d}, // %s %s'%(e['required'],e['capacity'],e['code'],e['name']))
out+=['};']
(base/'complements.h').write_text('\n'.join(out)+'\n')
