"""The fleets that sail in the opening world and who commands them, read from
the local game build: home port, gunnery, swordsmanship, luck, and how each
one fights. Playable heroes and the empty slots are left out."""
import math,mmap,struct
def world(base):
    with open(base/'build/extract/v131072/RomFS.img','rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as a:
        _,pos,_,count=struct.unpack_from('<8s3Q',a)
        for i in range(count):
            b,k,o,n,_=struct.unpack_from('<QQIHH',a,pos+24*i)
            if a[pos+24*count+o:pos+24*count+o+n]==b'World0_SC.nro':return a[b:b+k]
def level(e):
    n=e//30;return min(100,(math.isqrt(n<<16) if n>=2 else n)>>8)
def skill(b,o,x,y):
    st=b[o+0x28:o+0x2e];e=struct.unpack_from('<QQ',b,o+0x18)
    return min(500,(st[x]+st[y])*(100+min(200,level(e[0])+level(e[1])))//150)
# By temper: what the original has him do, and whom he goes for.
way=[0,0,3,3,1,3,0,3];prey=[2,1,1,2,2,0,1,0]
def text(b):
    """String pointers the game build fills in when it loads: where -> what."""
    r={}
    for o in range(0,len(b)-24,8):
        at,kind,to=struct.unpack_from('<QQQ',b,o)
        if kind==0x403 and at<0x40000 and 0<to<len(b):r[at]=to
    return lambda at:b[r[at]:b.index(b'\0',r[at])].decode('gbk') if at in r else ''
def names(base):
    """Portrait and full name, put together as the original does it (given
    name, middle name, family name), of each of fleets(); and the 25 houses."""
    b=world(base);t=text(b);r=[]
    for f in range(8,62):
        o=0xe420+56*b[0x5d20+32*f];r.append((b[o+0x33],'·'.join(x for x in (t(o),t(o+16),t(o+8)) if x)))
    houses=[t(0x11788+0x60*i) for i in range(25)]
    assert r[0]==(25,'詹姆斯·克利福德') and r[12][1]=='安东尼奥·范·库恩' and houses[0]=='卡斯特罗商会' and houses[16]=='库恩商会' and all(houses)
    return r,houses
def fleets(base):
    b=world(base);r=[]
    for f in range(8,62):
        v=b[0x5d20+32*f:][:32];o=0xe420+56*v[0];t=min(7,b[o+0x30])
        assert any(x!=0xd0 for x in v[1:6]) and v[0x18]<97
        r.append((v[0x18],skill(b,o,1,5),skill(b,o,0,1),b[o+0x2d],way[t],prey[t]))
    # 詹姆斯 out of London, 西门 out of 塞维利亚, as read off the running game's own formula.
    assert len(r)==54 and r[0]==(0,161,152,90,1,2) and r[20]==(13,140,145,79,1,2)
    return r
