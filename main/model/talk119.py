"""海战里人物说的话：从本机原版数据里取原文，写成 talk119.inc。每套九句，按口吻 0–8 排；原版没给的那几格按它自己的规矩找替补（8fd50）。talk119.py"""
import mmap,struct
from pathlib import Path
MAIN=Path(__file__).resolve().parents[1]
root=next(p for p in (MAIN.parent,*MAIN.parents) if (p/'build/patched_v131072/main.patched.bin').exists())
g=(root/'build/patched_v131072/main.patched.bin').read_bytes();h=lambda a:struct.unpack_from('<H',g,a)[0]
with open(root/'build/extract/v131072/RomFS.img','rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as a:
    _,pos,_,n=struct.unpack_from('<8s3Q',a);T=[a[b:b+k] for b,k,o,l,_ in (struct.unpack_from('<QQIHH',a,pos+24*i) for i in range(n)) if a[pos+24*n+o:pos+24*n+o+l]==b'mesfile.dk4'][2]      # 第三份是简体中文
def say(x):                                                  # 编号 975 起要减 5 才是第几条（8e9c0）
    i=x if x<0x3cf else x-5;k=max(j for j in range(37) if h(0x40db5c+4*j)<=i);o=struct.unpack_from('<I',T,4+8*k)[0];p,q=h(0x40de88+2*i),h(0x40de8a+2*i)
    return T[o+p:o+(q if q>p else h(0x40db5e+4*k))].split(b'\0')[0].decode('gb18030').strip().replace('\n','')
# 名字、表在哪（指针 54a… 重定位以后指到的地方）、什么时候说
SETS=[('Fire',0x40c104,'炮台起火'),('Out',0x40b194,'旗舰的火灭了'),('OutFar',0x40b1b8,'僚舰的火灭了'),('Hurt',0x40c320,'挨炮受伤'),('Shock',0x40c2fc,'头一回挨炮吓懵'),
 ('Ram',0x40c200,'撞角撞上'),('Sank',0x40c14c,'打沉敌船'),('Gone',0x40c128,'我方僚舰沉了'),('Took',0x40c194,'接舷俘获敌船'),('Lost',0x40c170,'我方僚舰被俘'),('Yields',0x40c1dc,'敌船投降'),('Yield',0x40c098,'我方僚舰投降，船长自己说'),('YieldAlly',0x40c1b8,'友军的船投降'),
 ('Shot',0x40be10,'了望手射中敌提督'),('FoeTaken',0x40c050,'俘获敌旗舰'),('FoeDown',0x40c008,'击沉敌旗舰'),('FoeFled',0x40c0e0,'敌旗舰逃走'),('Won',0x40c26c,'得胜'),('Leave',0x40c224,'脱离'),('Sinking',0x40c02c,'我旗舰要沉'),('NoHands',0x40c074,'我旗舰水手死光'),('Beaten',0x40c290,'战败'),
 ('Slain',0x40c368,'打败海怪'),('Ate',0x40c6b8,'鲨鱼吃了船首像'),('Aid',0x40bdc8,'友军来援')]
def row(name,at):
    v=struct.unpack_from('<9i',g,at);keep=[x if x>0 else None for x in v]
    if name=='Shot':keep=[x if i in (0,2) else None for i,x in enumerate(keep)]      # 后五格原文是错位的（别的话的碎片），不用
    out=[]
    for t in range(9):
        order=([t]+([4,2] if t==8 else []))+list(range(9));out.append(next(keep[i] for i in order if keep[i]))
    return [say(x).replace('IC们','我们') for x in out]      # 原文有两处坏字
s='// model/talk119.py 写的，别手改。海战里人物说的话，原文，按口吻 0–8；%s 是船名、怪名、船首像或人名\nenum Line119 {'+','.join(n+'119' for n,_,_ in SETS)+',Turn119,Slow119,Slack119,Point119,Lines119};\ninline const char *const lines119[Lines119][9]={\n'
for n,a,why in SETS:s+=' {'+','.join('"%s"'%x for x in row(n,a))+'},      // '+why+'\n'
OURS=['它咬着不松口！快转舵！','它咬着不松口！请快转舵！','甩不掉！快转舵，别顶着风！','提督，甩不掉它！快转舵！','它咬着不松口！快转舵！','提督，快转舵！别顶着风！','提督，快转舵！它不松口！','甩不掉它！快转舵！','它咬着不松口！转舵吧！']      # 这一套原版没有，是我们写的
s+=' {'+','.join('"%s"'%x for x in OURS)+'},      // 海怪咬着、船又跑不起来：该转舵了（我们加的）\n'
# 点敌船自己追着打，用得着的三套
MORE=[('点了追、她比我们快，追了一阵还是够不着（我们加的）', ['她比我们快，追不上！', '她比我们快，请换一条打！', '她跑得太快了！追不上啊！', '提督，她比我们快，追不上。', '她比我们快，追不上！换一条打！', '提督，她比我们快，追不上！', '提督，她船快，我们追不上！', '她比我们快，追不上！', '她比我们快，追不上！']), ('旗舰没派炮手，开战前提一句（我们加的）', ['旗舰没派炮手，装填要慢一倍！', '旗舰没派炮手，装填要慢一倍……。', '旗舰还没派炮手！装填要慢一倍！', '提督，旗舰没派炮手，装填要慢一倍。', '旗舰没派炮手，装填要慢一倍！', '提督，旗舰没派炮手，装填要慢一倍！', '提督，旗舰没派炮手，装填要慢一倍！', '旗舰没派炮手，装填要慢一倍。', '旗舰没派炮手，装填要慢一倍！']), ('没学会挑敌船的，说一句怎么打；%s 是眼下的手怎么挑敌船（我们加的）', ['提督，%s，我们自己靠过去打！', '提督，请%s，我们自己靠过去打。', '提督！%s，我们自己靠过去打！', '提督，%s，我们自己靠过去打。', '提督，%s，我们自己靠过去打！', '提督，%s，我们自己靠过去打！', '提督，%s，我们自己靠过去打！', '提督，%s，我们自己靠过去打。', '提督，%s，我们自己靠过去打！'])]
for why,L in MORE:s+=' {'+','.join('"%s"'%x for x in L)+'},      // '+why+'\n'
(MAIN/'talk119.inc').write_text(s+'};\n');print(s)
