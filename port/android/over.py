#!/usr/bin/env python3
"""宿主层的源码改写成安卓能编的副本，用编译器的文件映射顶上，原文件一个字不动。改三样：
1. 夹在 C 里的 ARM 汇编和 .S 文件：苹果的写法（名字带下划线、@PAGE、段名）换成 ELF 的；2. 登记表放进 ELF 的段；3. loader.c 里两处：线程槽的偏移改成量出来的，原版代码从 .so 里取（core.py 的 image）。"""
import json,os,re,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;sys.path[:0]=[str(PORT)]
import host
D=PORT/'gen/android/over';Y=PORT/'gen/android/over.yaml'
def need(t,a,b,n=1):
    if t.count(a)!=n:sys.exit(f'改写对不上（{t.count(a)} 处，要 {n}）：{a[:70]}')
    return t.replace(a,b)
def asm(t):
    """一段汇编：苹果写法 → ELF 写法"""
    t=re.sub(r'(?<![\w.$"])_(?=[A-Za-z])(\w+)@PAGEOFF',r':lo12:\1',t);t=re.sub(r'(?<![\w.$"])_(?=[A-Za-z])(\w+)@PAGE\b',r'\1',t);t=re.sub(r'(?<![\w.$])_(?=[A-Za-z])','',t)
    t=re.sub(r'\.private_extern\b','.hidden',t);t=re.sub(r'\.alt_entry \w+','',t)
    t=re.sub(r'(?m)^\s*\.zerofill __DATA,__bss,(\w+),(\d+),(\d+).*$',r'    .bss\n    .p2align \3\n\1: .space \2\n    .text',t)
    t=re.sub(r'(?m)^\s*\.subsections_via_symbols.*$','',t);t=re.sub(r'(?m)^\s*(\.cstring|\.section __TEXT,__cstring.*)$','    .section .rodata.str1.1,"aMS",%progbits,1',t);return re.sub(r'(?m)^\s*\.section __DATA,__const.*$','    .section .data.rel.ro,"aw"',t)
def load():
    from importlib.util import spec_from_file_location as sf,module_from_spec as mf
    q=sf('winover',PORT/'win/over.py');m=mf(q);q.loader.exec_module(m);return m
def special(name,t):
    if name.endswith('.S'):return asm(t)
    if name=='hle_bigstack.c':
        P=re.split(r'(__asm__\(.*?"\);)',t,flags=re.S);return ''.join(re.sub(r'"(?:\\.|[^"\\])*"',lambda m:'"'+'\\n'.join(asm(x) for x in m[0][1:-1].split('\\n'))+'"',p) if i%2 else p for i,p in enumerate(P))
    if name=='registration.h':return need(t,'section("__DATA," sect)','section(sect)')
    if name=='loader.c':
        t=need(t,'return (uint64_t)k*8;','return (uint64_t)a_slot(k);')
        a=t.index('static void key_check(uint64_t at){');b=t.index('\n}\n',a);t=t[:a]+'static void key_check(uint64_t at){a_slot_check(g_key18,(long)at);'+t[b:]
        # 原版代码：core.py 把三段照原来的相对位置排进一个普通的 .so，系统装好就是现成的样子，不用再搬
        a=t.index('static void map_image(module_t *m,const char *dir){\n    piece x[3];');b=t.index('\n}\n',a);t=t[:a]+'''static void map_image(module_t *m,const char *dir){
    unsigned long n=0;m->base=a_module(m->name,&n);m->size=n;
    if(n<m->key_page_off+m->key_page_size||n<m->patch_off||(uint64_t)m->base%getpagesize())die("%s 的 .so 和它的表对不上（%#lx 字节，在 %p）",m->name,n,(void *)m->base);'''+t[b:]
        return need(t,'#include "dm.h"\n','#include "dm.h"\nlong a_slot(pthread_key_t k);void a_slot_check(pthread_key_t k,long at);uint8_t *a_module(const char *name,unsigned long *size);   // port/android\n')
    if name=='easel.c':return need(t,'dm_gfx_shot_at(long long k','dm_gfx_shot_at(long k')
    if name in('melee.mm','foley.mm','board.mm','ear.mm'):return re.sub(r'__asm__\("\.linker_option[^;]*;','',t)      # 告诉苹果的链接器要哪些框架，这边没有
    if name=='sea.h':return need(t,'#if TARGET_OS_SIMULATOR\n     if(sheet)','#if 1\n     if(sheet)')      # 帆影用“取小”混合，和 shade.py 换的那个着色器配套；主线给 iPhone 模拟器用的就是这条
    if name=='sea_draw.mm':return need(t,'MTLClearColorMake(96,TARGET_OS_SIMULATOR,96,TARGET_OS_SIMULATOR)','MTLClearColorMake(96,1,96,1)')
    if name=='left.c':return t[:t.index('extern const int nvn_doors;')]      # 后半是登记“谁按 Windows 约定调”，安卓和原程序同一种约定，用不着
    if name=='sealink.m':return load().special(name,t)      # 只有起船首像名字那一行用了苹果的字符串，Windows 那边已经换成 C
    if name=='thread.c':return need(t,'    pthread_setspecific(g_key18,NULL);\n','    pthread_setspecific(g_key18,NULL);\n    {extern void a_slots_here(void);a_slots_here();}         // port/android：这条线程的线程槽也在开机时量的那个位置，不在就停\n')
    return t
def sources():
    H=host.HOST;S={H/s for cc,s,a in host.plan() if s.endswith('.c')}
    for d,g in((H,'*.[hcS]'),(H.parent/'gfx','**/*.[hcS]')):S|=set(d.glob(g))
    S|={PORT/'check/world.c',PORT/'win/easel.c',PORT/'win/left.c',host.MAIN/'ui/logbook/sealink.m',host.MAIN/'sea.h',host.MAIN/'sea_draw.mm',*[host.MAIN/f'melee/{n}.mm' for n in('melee','foley','board','ear')]};return sorted(p for p in S if p.exists() and 'third_party' not in str(p) and '/tests/' not in p.as_posix())      # 不在 Mac 上编时，没用到的源文件不带
def flags():
    R=[];seen=set()
    for p in sources():
        q=p.resolve()
        if q in seen:continue
        seen.add(q);t=q.read_text(errors='surrogateescape');u=special(q.name,t)
        if u==t:continue
        o=D/os.path.relpath(q,PORT.parent)
        if not o.exists() or o.read_text(errors='surrogateescape')!=u:o.parent.mkdir(parents=True,exist_ok=True);o.write_text(u,errors='surrogateescape')
        R.append({'type':'file','name':str(q),'external-contents':str(o)})
    y=json.dumps({'version':0,'case-sensitive':'false','roots':R})
    if not Y.exists() or Y.read_text()!=y:Y.parent.mkdir(parents=True,exist_ok=True);Y.write_text(y)
    return ['-ivfsoverlay',str(Y)]
if __name__=='__main__':flags();print(*(p.name for p in D.rglob('*') if p.is_file()))
