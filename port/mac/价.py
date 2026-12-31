#!/usr/bin/env python3
"""捏的船在 Intel 核显（Kaby Lake，UHD 617/620/630 这一代）上比底船贵多少：拆 forge.py 编出来的机器码，数指令、采样、读写、随身内存。
价.py：先跑过 forge.py（出包时会跑），产物在 port/gen/mac/forge/intelgpu_kbl_gt2r0。
数的是编出来有多少条，不是跑了多少条：循环里的一条只算一条，跳过去的也算。所以只拿来比同一道的两份，不能当毫秒。"""
import json,re,struct,sys
from pathlib import Path
D=Path(__file__).resolve().parents[1]/'gen/mac/forge/intelgpu_kbl_gt2r0'
# 第 9 代指令：低 7 位是哪一条，第 29 位是短格式（8 字节），别的 16 字节。发消息的四条，24–27 位是发给谁
OK={1,2,3,4,5,6,7,8,9,12,14,16,17,18,20,24,25,26,28,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,56,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,89,90,91,92,93,95,125,126}
def walk(b,a,end):
    n=dict(指令=0,采样=0,读写=0,随身=0,出画=0,回跳=0,图=set());p=a;last=False
    while p+8<=end:
        w,=struct.unpack_from('<I',b,p);op=w&127;short=w>>29&1
        if op not in OK or op in(126,0):break
        n['指令']+=1
        if op in(49,50,51,52):
            sf=w>>24&15;d=struct.unpack_from('<I',b,p+12)[0] if not short else 0
            if sf==2:n['采样']+=1;n['图'].add(d&255)
            elif sf==5:n['出画']+=1
            elif sf in(9,10,12,4):
                if sf==10 and d>>18&1:n['随身']+=1      # 数据口的“随身块”读写：寄存器装不下，溢到内存里
                else:n['读写']+=1
            last=not short and op in(49,50) and d>>31&1
        elif op==39:n['回跳']+=1                        # while：一个循环一条
        p+=8 if short else 16
        if last and all(x==0 for x in b[p:min(p+16,end)]):return n,p
    return n,p
def code(b,a,size):
    """一段里的机器码：从后往前接，从这里起能一路拆多远；挑长的几串，每串是一份程序（像素程序常有 8 宽、16 宽两份）"""
    end=a+size;L=[0]*(size+17)
    for p in range(end-8,a-1,-1):
        w=b[p]|b[p+3]<<24;op=w&127
        if op in OK and op!=126:s=8 if w>>29&1 else 16;L[p-a]=s+L[min(p-a+s,size)] if p+s<=end else 0
    r=[];p=0
    while p<size:
        if L[p]>=160:r.append((L[p],p));p+=L[p]
        else:p+=1
    T=[]
    for l,o in r:
        n,q=walk(b,a+o,a+o+l);n['字节']=l
        if n['出画'] or n['读写'] or n['采样'] or n['指令']>60:T.append(n)
    return T
def parts(f):
    b=f.read_bytes();n,=struct.unpack_from('<I',b,16);p=32;r={}
    for _ in range(n):
        c,s=struct.unpack_from('<II',b,p)
        if c==0x19:
            k,=struct.unpack_from('<I',b,p+64)
            for i in range(k):
                q=p+72+80*i;name=b[q:q+16].rstrip(b'\0').decode();size,=struct.unpack_from('<Q',b,q+40);off,=struct.unpack_from('<I',b,q+48)
                if name in('__compute','__vertex','__fragment'):r[name[2:]]=code(b,off,size)
        p+=s
    return r
def table():
    """{(哪份成品, 函数, 常量): 数}。同一个函数在几条管线里都有，取指令最多的那条"""
    T={}
    for f in D.glob('*.mtlp-json'):
        g=f.with_suffix('.gpu')
        if not g.exists():continue
        j=json.loads(f.read_text());S={s['label']:s for s in j['libraries'].get('specialized_functions',[])};q=j['pipelines'];q=(q.get('render_pipelines') or q.get('compute_pipelines'))[0];P=parts(g)
        for stage in('compute','vertex','fragment'):
            a=q.get(stage+'_function')
            if not a or stage not in P or not P[stage]:continue
            lab,fn=a[6:].split('#');c=''
            if lab in S:c=','.join(f"{k['id']['data']}={k['value']['data']}" for k in S[lab].get('constant_values',[]));lab=S[lab]['function'][6:].split('#')[0]
            n={k:sum(x[k] for x in P[stage]) for k in P[stage][0] if k!='图'};n['图']=len(set().union(*(x['图'] for x in P[stage])));n['份']=len(P[stage]);n['段']=stage
            if n['指令']>T.get((lab,fn,c),{'指令':0})['指令']:T[lab,fn,c]=n
    return T
def main():
    T=table();turn=dict(re.findall(r'@"(\w+)":@"(\w+)"',(Path(__file__).resolve().parents[2]/'main/forge/own.inc').read_text().split('swap=@{',1)[1].split('}',1)[0]));back={v:k for k,v in turn.items()};R=[];lone=[]
    for (l,f,c),n in T.items():
        if not l.endswith('_own'):continue
        was=T.get((l[:-4],back.get(f,f),c))
        if was:R.append((l,f,c,was,n))
        else:lone.append((l,f,c,n))
    R.sort(key=lambda r:-(r[4]['指令']-r[3]['指令']));say=lambda n:f"{n['指令']}｜{n['采样']}｜{n['图']}｜{n['读写']}｜{n['随身']}｜{n['回跳']}"
    print('| 道 | 段 | 常量 | 底船 指令｜采样｜图｜读写｜随身｜循环 | 捏的船 | 指令几倍 |\n|---|---|---|---|---|---|')
    for l,f,c,a,b in R:print(f"| {l} {f} | {b['段']} | {c} | {say(a)} | {say(b)} | {b['指令']/a['指令']:.2f} |")
    print('\n底船没有的：\n');[print(f"- {l} {f} {c} {n['段']}：{say(n)}") for l,f,c,n in sorted(lone,key=lambda r:-r[3]['指令'])]
    print('\n全部',len(T),'道，用到随身块的',sum(n['随身']>0 for n in T.values()),'；配上对的',len(R),'，没对上的',len(lone),file=sys.stderr)
if __name__=='__main__':
    if len(sys.argv)<2:main()
    for i in sys.argv[1:]:print(i,parts(D/f'{i}.gpu'))
