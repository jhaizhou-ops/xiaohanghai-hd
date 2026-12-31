"""Read the two Chinese world tables directly from the local game build."""
import mmap,struct
from pathlib import Path
base=Path(__file__).resolve().parents[4]
def worlds():
    with open(base/'build/extract/v131072/RomFS.img','rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as a:
        _,pos,_,count=struct.unpack_from('<8s3Q',a)
        for i in range(count):
            b,k,o,n,_=struct.unpack_from('<QQIHH',a,pos+24*i)
            name=a[pos+24*count+o:pos+24*count+o+n].decode()
            if name in ('World0_SC.nro','World1_SC.nro'):
                start=a.find('伦敦'.encode('gbk')+bytes(20),b,b+k)
                assert b<=start<b+k
                records=[]
                for j in range((b+k-start)//168):
                    r=a[start+168*j:start+168*(j+1)]
                    x,y=struct.unpack_from('<QQ',r,24)
                    if not r[0] or x>=40000 or y>=20000:break
                    records.append(r)
                yield i,name,records
