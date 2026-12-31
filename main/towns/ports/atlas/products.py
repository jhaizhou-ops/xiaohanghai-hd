"""Names and category numbers from v131072's localized goods records."""
from source import base,struct
from pathlib import Path
import json
def products():
    main=(base/'build/patched_v131072/main.patched.bin').read_bytes()
    first=main.find(struct.pack('<Q',main.find('小麦'.encode('gbk')+b'\0')))-16
    assert first>0
    rows=[]
    for j in range(105):
        k,t,p=struct.unpack_from('<QQQ',main,first+j*24)
        if not j:start=k
        assert t==1027 and k==start+16*j
        name=main[p:p+24].split(b'\x00')[0].decode('gbk')
        rows.append(dict(id=j,name=name,category=main[k+10]))
    assert rows[-1]['name']=='鸟粪石'
    return rows
if __name__=='__main__':
    Path(__file__).with_suffix('.json').write_text(json.dumps(products(),ensure_ascii=False,indent=2)+'\n')
