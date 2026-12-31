"""Read only the name/position fields in the existing built Chinese data tables."""
from pathlib import Path
import mmap,struct,csv
root=Path(__file__).resolve().parent
base=root.parents[1]/'build'
def read(fn):
    with fn.open('rb') as f:return mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
def extract():
    rom=read(base/'extract/v131072/RomFS.img')
    main=read(base/'patched_v131072/main.patched.bin')
    magic,pos,length,count=struct.unpack_from('<8s3Q',rom)
    assert magic==b'DMROMFS1' and length+pos==len(rom)
    directory=pos+24*count
    tables=[]
    for i in range(count):
        a,k,o,l,t=struct.unpack_from('<QQIHH',rom,pos+24*i)
        name=rom[directory+o:directory+o+l].decode()
        if name not in ('World0_SC.nro','World1_SC.nro'):continue
        start=rom.find('伦敦'.encode('gbk')+bytes(20),a,a+k)
        assert start>a
        rows=[]
        for j in range((a+k-start)//168):
            rec=start+j*168
            namebytes=rom[rec:rec+24].split(b'\0')[0]
            x,y=struct.unpack_from('<QQ',rom,rec+24)
            if not namebytes or x>=40000 or y>=20000:break
            rows.append((namebytes.decode('gbk'),x,y))
        print(name,i,len(rows),'records','at relative',start-a)
        tables.append(rows)
    assert len(tables)==4 and all(len(t)==97 for t in tables)
    ports=tables[0]
    for t in tables[1:]:
        assert [n for n,*_ in t]==[n for n,*_ in ports]
        print('coordinate changes',[(a,b) for a,b in zip(ports,t) if a!=b])
    assert ports[11][0]=='里斯本'
    # Localization references target the name slot at the end of each 96-byte record.
    refs=main.find(struct.pack('<Q',main.find('夏威夷'.encode('gbk')+b'\0')))-24
    stops=[]
    for j in range(24):
        k,d,typ=struct.unpack_from('<3Q',main,refs+j*24)
        if j==0:first=d
        assert typ==1027 and d==first+96*j
        name=main[k:k+23].split(b'\0')[0].decode('gbk')
        x,y=struct.unpack_from('<QQ',main,d-88)
        assert 0<=x<40000 and 0<=y<20000
        stops.append((name,x,y))
    assert stops[0][0]=='依努维克' and stops[-1][0]=='汪加努' and stops[20][0]=='关岛'
    print('supply records',len(stops))
    assert len(set(n for n,*_ in ports+stops))==121
    with (root/'game.csv').open('w') as f:
        out=csv.writer(f);out.writerow(['table_row','game_name','game_x','game_y'])
        for label,table in [('P',ports),('S',stops)]:
            for j,r in enumerate(table):out.writerow([f'{label}{j:02}',*r])
if __name__=='__main__':extract()
