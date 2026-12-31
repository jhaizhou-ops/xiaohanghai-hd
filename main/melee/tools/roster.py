"""开局时每位航海士、提督的单挑本钱，从本机的原版数据里读，写成 roster105.h。
只在没有原程序在后台值班时用（直接开一场海战、没进过城的航程）：裸资质，不含武器防具。有值班时一律以原程序现算的为准。"""
import math,sys
from pathlib import Path
MAIN=Path(__file__).resolve().parents[2];sys.path.insert(0,str(MAIN/'coasts/sailing/source'))
import commanders,mmap,struct
def spoken():
    """先是全员一对一的喊话，再是单挑输了的人退场时说的话：我方九句、敌方八句，按口吻（人物 +0x30）排。原程序 22800 从表 549a88（敌方输）、549a90（我方输）里取编号，8e9c0 减 5 才是文本里的第几条。"""
    root=MAIN.parent;g=(root/'build/patched_v131072/main.patched.bin').read_bytes();h=lambda a:struct.unpack_from('<H',g,a)[0]
    with open(root/'build/extract/v131072/RomFS.img','rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as a:
        _,pos,_,n=struct.unpack_from('<8s3Q',a);all=[]
        for i in range(n):
            b,k,o,l,_=struct.unpack_from('<QQIHH',a,pos+24*i)
            if a[pos+24*n+o:pos+24*n+o+l]==b'mesfile.dk4':all.append(a[b:b+k])
    t=all[2]                                                             # 第三份是简体中文
    def say(i):
        k=max(j for j in range(37) if h(0x40db5c+4*j)<=i);o=struct.unpack_from('<I',t,4+8*k)[0];x,y=h(0x40de88+2*i),h(0x40de8a+2*i)
        return t[o+x:o+(y if y>x else h(0x40db5e+4*k))].split(b'\0')[0].decode('gb18030').strip().replace('\n','')
    crying=[[say(struct.unpack_from('<i',g,q+4*k)[0]-5) for k in range(9)] for q in (0x40bf30,0x40bf54,0x40bf9c,0x40bfc0)];crying[3][2]=crying[3][1]      # 全员一对一的喊话：接敌两套、乘势、缓过来（1d390、1ee28）。最后一套第三句原文是坏的（“IC要制止！”），用旁边那句
    # 单挑里说的（22600 开场，23560、23980 出招，238a0 打伤人，22910 奥义）：邀战、应战、重击、打伤了人、自己受了伤、全员对决里认出对方提督（1ce38），各按口吻；奥义按人。表里 -1 的没有词，照第一句
    row=lambda q:[say(x-5) if (x:=struct.unpack_from('<i',g,q+4*k)[0])>0 else say(struct.unpack_from('<i',g,q)[0]-5) for k in range(9)]
    duel=[row(q) for q in (0x40be34,0x40be58,0x40bec4,0x40bee8,0x40bf0c,0x40bf78)];art=[say(x-5) if (x:=struct.unpack_from('<i',g,0x404aa0+4*k)[0])>5 and x!=0x104a else '' for k in range(37)]
    art=['']+art;art[0]='星星指路，看剑！';art[2]='起风了，站稳喽！'      # 拉斐尔、丽璐原版没有奥义，这两句是我们写的
    return duel,art,crying,[[say(struct.unpack_from('<i',g,q+4*k)[0]-5) if struct.unpack_from('<i',g,q+4*k)[0]>0 else say(struct.unpack_from('<i',g,q)[0]-5) for k in range(9)] for q in (0x40bea0,0x40be7c)]
def build():
    b=commanders.world(MAIN.parent);t=commanders.text(b);rows=[];faces=[]
    for i in range(202):
        o=0xe420+56*i;v=b[o+0x28:o+0x2e];e=struct.unpack_from('<QQ',b,o+0x18);w=100+min(200,commanders.level(e[0])+commanders.level(e[1]));f=lambda x,y:min(500,(v[x]+v[y])*w//150)
        six=lambda q:[q,q*19//20,q*19//20,q//2,q//10,q*3//5];top=f(0,4);rows.append('{%d,%d,%d,0,%d,{%s},{%s}},'%(i,top,top,v[5],','.join(map(str,six(f(0,1)))),','.join(map(str,six(f(2,4))))))
    for i in range(202):
        o=0xe420+56*i;v=b[o+0x33];faces.append('{%d,"%s"},'%(0xaa if v>=0xd3 else v,'·'.join(x for x in (t(o),t(o+16),t(o+8)) if x)))
    rows.append('{202,163,163,0,60,{177,168,168,88,17,106},{400,380,380,200,40,240}},');faces.append('{220,"埃夫里"},')      # 我们自己加的一位：太平洋决战的对手。人物号 LAMP_LORD、头像号 LAMP_BUST，见 play/lantern/lamp.h
    chief=[b[0x5d20+32*f] for f in range(8,62)]
    r='// tools/roster.py 从原版开局数据写出，别手改。人物按编号排；chief105 是 8 到 61 号舰队的提督。\n#pragma once\n#include "duel105.h"\nconstexpr int People105=%d;      // 0–201 是原版的人，202 起是我们加的\ninline const Duelist105 roster105[People105]={\n'%len(rows)+'\n'.join(rows)+'\n};\nstruct Face105{int bust;const char *name;};\ninline const Face105 face105[People105]={\n'+'\n'.join(faces)+'\n};\ninline const int chief105[%d]={%s};\n'%(len(chief),','.join(map(str,chief)))
    talk,art,cries,farewell=spoken();called=[t(0xe420+56*i+(8 if 39<=i<=56 else 0)) for i in range(202)]+['埃夫里']      # 邀战时怎么称呼：39–56 号提督叫姓，别人叫名（1f450）
    return r+'// 口吻 0–8；退场词 [0] 我方的人输了，[1] 敌提督输了，原文\ninline const unsigned char tone105[People105]={'+','.join(str(b[0xe420+56*i+0x30]) for i in range(202))+',5};\ninline const char *const farewell105[2][9]={\n'+'\n'.join('{'+','.join('"%s"'%x for x in q)+'},' for q in farewell)+'\n};\n// 全员一对一的喊话，按口吻排：接敌两套、乘势、缓过来\ninline const char *const cry105[4][9]={\n'+'\n'.join('{'+','.join('"%s"'%x for x in q)+'},' for q in cries)+'\n};\n// 单挑里说的，按口吻排：邀战（%s 填对方怎么称呼）、应战、重击、打伤了人、自己受了伤，最后一套是全员对决里认出对方提督（%s 同上）。奥义按人物编号，没有的是空的。原文\ninline const char *const talk105[6][9]={\n'+'\n'.join('{'+','.join('"%s"'%x for x in q)+'},' for q in talk)+'\n};\ninline const char *const art105[38]={'+','.join('"%s"'%x for x in art)+'};\ninline const char *const called105[People105]={'+','.join('"%s"'%x for x in called)+'};\n'
if __name__=='__main__':(MAIN/'roster105.h').write_text(build())
