"""有意改过船模以后，把登记表（qa/船型登记）里这些文件的指纹换成新的。register34.py 文件…（从 main 算，如 model/cogOpen.vtx）。没点名的文件对不上，照样会在检查时拦下"""
import hashlib,json,sys
from pathlib import Path
M=Path(__file__).resolve().parents[1];名=set(sys.argv[1:]);n=0
for f in sorted((M/'qa/船型登记').glob('*.json')):
    r=json.loads(f.read_text());改=[k for k in r['sha256'] if k in 名 and r['sha256'][k]!=(h:=hashlib.sha256((M/k).read_bytes()).hexdigest()) and not r['sha256'].update({k:h})]
    if 改:f.write_text(json.dumps(r,ensure_ascii=False,indent=1)+'\n');n+=len(改);print(f.stem,'改了',len(改),'处')
print('共',n,'处')
