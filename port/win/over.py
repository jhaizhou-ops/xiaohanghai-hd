#!/usr/bin/env python3
"""宿主层的源码改写成 Windows 能编的副本，用编译器的文件映射顶上，原文件一个字不动。改四样：
1. long 在 Windows 上只有 32 位，原来的代码当 64 位用：long → long long，连同格式串、数字后缀、strtol 一族；
2. 原程序直接调的宿主函数标成和 Mac 一样的约定（HLE、NVN 两套宏）。挂钩的 148 处全是整数和指针，不用标；
3. 登记表放进 PE 的段；4. 直接把系统 C 库函数交给原程序的那张表，记下“这些是 Windows 约定”。"""
import json,re,sys
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];sys.path[:0]=[str(PORT)]
import host
D=PORT/'gen/w/over';Y=PORT/'gen/w/over.yaml'
TOK=re.compile(r'("(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/)',re.S)
NAMES={'strtol':'strtoll','strtoul':'strtoull','atol':'atoll','lround':'llround','lroundf':'llroundf','lrint':'llrint','lrintf':'llrintf','labs':'llabs','ftell':'ftello','fseek':'fseeko','__builtin_clzl':'__builtin_clzll','__builtin_ctzl':'__builtin_ctzll','__builtin_popcountl':'__builtin_popcountll'}
def code(t):
    t=re.sub(r'(?<!long )\blong\b(?!\s+(?:long|double)\b)','long long',t);t=re.sub(r'\b((?:0[xX][0-9a-fA-F]+|\d+))([uU]?)[lL]\b',r'\1\2LL',t);t=re.sub(r'\b((?:0[xX][0-9a-fA-F]+|\d+))[lL][uU]\b',r'\1ULL',t)
    t=re.sub(r'(?<!unsigned )(?<!signed )\blong long\(','int64_t(',t)      # long(x) 是换类型，两个词的类型名不能这么写
    t=re.sub(r'(?<![\w.>])l?stat\(',r'w_stat(',t)
    t=re.sub(r'\b(\w+(?:\.|->))st_mtimespec\.tv_sec',r'\1st_mtime',t);t=re.sub(r'\b(\w+(?:\.|->))st_mtimespec\.tv_nsec','0',t);t=re.sub(r'\b(\w+(?:\.|->))st_mtimespec\b',r'(struct timespec){\1st_mtime,0}',t)      # 只到秒
    return re.sub(r'\b('+'|'.join(NAMES)+r')(?=\s*\()',lambda m:NAMES[m[1]],t)
def text(t):
    P=TOK.split(t)
    for i,p in enumerate(P):
        if i%2==0:P[i]=code(p)
        elif p[0]=='"':P[i]=re.sub(r'(%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?)l(?=[duxXio])',r'\1ll',p)
    return re.sub(r'__asm__\s*\(\s*"\.linker_option.*?\);','',''.join(P),flags=re.S)
SYSV='__attribute__((sysv_abi)) '
def need(t,a,b,n=1):
    if t.count(a)<n:sys.exit(f'改写对不上：{a[:60]}')
    return t.replace(a,b)
def game(name,t):                                          # 画面那半的代码（port/gpu/win.py 用）
    # 显卡不会“同一点按次序读回再写”时，帆影改用“取小”混合，和 free/ 底下那个着色器配套；主线给 iPhone 模拟器用的就是这条。开机才知道是哪种显卡，所以现问
    if name=='sea.h':return need(t,'#if TARGET_OS_SIMULATOR\n     if(sheet)','#if 1\n     if(sheet&&gpu_unordered())')
    if name=='sea_draw.mm':return need(t,'MTLClearColorMake(96,TARGET_OS_SIMULATOR,96,TARGET_OS_SIMULATOR)','MTLClearColorMake(96,gpu_unordered(),96,gpu_unordered())')
    return t
MIXED={'tuned':'score.h'}                                  # 参数里小数、整数混着的钩子：Windows 按位子递，会错开一格，要照 Mac 的约定收和回叫，在 special 里标
def mixed():                                               # 挂钩表里带小数的，都得在 MIXED 里。没标的一叫就把整数当地址读，当场崩（2026-12-30：标题一放曲子就停，“平时的曲子”那笔带来的）
    H=re.sub(r'\w+\?\(void\*\) ?(\w+):\(void\*\)\w+,',r'\1,',(host.MAIN/'ui/logbook/hooks.h').read_text(errors='ignore'));K=set(re.findall(r'\bKEEP\(0x[0-9a-f]+,\w+,(\w+)\)',H));F={n:o for n,o in re.findall(r'\bKEEP\(0x[0-9a-f]+,(\w+),(\w+)\)',H)};N=set(re.findall(r'\b(?:HOOK|SEND)\(0x[0-9a-f]+,(\w+)\)',H));got=set();bad=set();seen=set();num=r'\b(?:float|double|CGFloat)\b'
    for g in sorted([*(host.MAIN/'ui/logbook').rglob('*.[hcm]'),*(host.MAIN/'play').glob('**/*.h'),*(host.MAIN/'towns/host').glob('*.inc')]):
        s=g.read_text(errors='ignore')
        for r,o,a in re.findall(r'(\w*)[ *]*\(\*(\w+)\)\(([^()]*)\)\s*[;,]',s):
            if o in K:seen.add(o);re.search(num,a+' '+r) and bad.add(next(n for n in F if F[n]==o))
        for m in re.finditer(r'(\w+)[ *]+(\w+)\(([^(){};]*)\)\s*\{',s):      # 一行写几个的也认：返回类型、名字、参数、花括号
            r,n,a=m.groups()
            if n in N and r not in('else','return') and ('logbook' in g.parts or n not in got):got.add(n);re.search(num,a+' '+r) and bad.add(n)
    if N-got:sys.exit(f'挂钩表里这几个没找到定义，查不了有没有小数：{sorted(N-got)}')
    if K-seen:sys.exit(f'挂钩表里这几个没认出参数样子，查不了有没有小数：{sorted(K-seen)}')
    if bad-set(MIXED):sys.exit(f'带小数的钩子没标约定，Windows 上一叫就崩：{sorted(bad-set(MIXED))}。照 port/win/over.py 的 score.h 那样标')
    return len(seen),len(got),sorted(bad)
def special(name,t):
    if name=='hle.h':return re.sub(r'static ret cname\(__VA_ARGS__\)',f'static {SYSV}ret cname(__VA_ARGS__)',t)
    if name=='nvn.c':return need(t,'static ret h_##name(__VA_ARGS__)',f'static {SYSV}ret h_##name(__VA_ARGS__)')
    if name=='registration.h':return need(t,'__attribute__((used, section("__DATA," sect), ','__attribute__((used, section(sect "$m"), ')
    if name=='hle_table.c':
        t=need(re.sub(r'^#define C\(f\).*\n','',t,flags=re.M),'C(memcpy)','C(memcpy)');t=re.sub(r'\bC\((strtol|strtoul|lroundf)\)',lambda m:f'CA({m[1]}, {NAMES[m[1]]})',t);t=re.sub(r'\bC\((ldexpf|frexp|ldexp|modff)\)',r'CM(\1)',t)
        ent=lambda f,how:'DM_REGISTER("swhle", hle_ent, libc_##n, { #n, (void *)%s }); DM_REGISTER("swms", hle_ent, hle_ms_##n, { "%s", (void *)%s });'%(f,how,f)
        assert 'DM_REGISTER' not in t and len(re.findall(r'\bC[AM]?\(\w+',t))>50,'直通表又换了写法'
        return need(t,'#include <time.h>\n','#include <time.h>\n#define C(n) '+ent('n','i')+'\n#define CA(n, f) '+ent('f','i')+'\n#define CM(n) '+ent('n','fi')+'\n')
    if name=='hle_audren.c':                               # 句柄是两个指针、按值传：原程序从两个寄存器里拿，Windows 的约定却是传它的地址。从宿主叫进去的两处拆成两个数（反过来叫我们的按苹果约定标过，不用动）
        t=need(need(t,'(closeIt,void,(handle),','(closeIt,void,(uint64_t,uint64_t),'),'(render,Result,(handle),','(render,Result,(uint64_t,uint64_t),');two=lambda h:f'(uint64_t){h}.a,(uint64_t){h}.b'
        t=need(need(t,'sdk.render(mixer)',f"sdk.render({two('mixer')})"),'sdk.closeIt(h)',f"sdk.closeIt({two('h')})");assert t.count('(handle),')==0,'又有按值传句柄的了';return t
    if name=='pics.h':                                     # 装字库时顶替“换颜色通道”那一格，再自己去叫原来那个；那一格里是画图接口的函数，按苹果约定收。不标的话五个参数全乱，字变成红字黑底
        return need(t,'static void (*viewAs)(',f'static void ({SYSV}*viewAs)(')
    if name=='score.h':                                    # 放曲子：头一个参数是小数，见 MIXED
        t=need(need(t,'static void (*oldTuned)(float',f'static void ({SYSV}*oldTuned)(float'),'static void tuned(float a,',f'static {SYSV}void tuned(float a,')
        t=need(t,'    oldTuned(a,bank,tune,again,b);','    ((typeof(oldTuned))((char*)oldTuned+5))(a,bank,tune,again,b);')      # +5：给这种约定开的那扇门，见 rt/port.c 的 port_stubs
        return need(t,'int lb_air(int set){','void port_say_abi(void*,const char*);__attribute__((constructor)) static void tunedSaid(void){port_say_abi((void*)tuned,"s");}\nint lb_air(int set){')+''
    if name=='sealink.m':                                  # 只有起船首像名字那一行用了苹果的字符串，换成 C
        t=need(t,'#import <Foundation/Foundation.h>','#include <CoreFoundation/CoreFoundation.h>\n#include <dispatch/dispatch.h>\n#include <pthread.h>\n#include <stdatomic.h>')
        t=need(t,'NSString *carved=CFBridgingRelease(CFStringCreateWithCString(NULL,lb_figure(),kCFStringEncodingGB_18030_2000));','char carved[256]="";{CFStringRef c=CFStringCreateWithCString(NULL,lb_figure(),kCFStringEncodingGB_18030_2000);if(c){CFStringGetCString(c,carved,sizeof carved,kCFStringEncodingUTF8);CFRelease(c);}}')
        return need(need(t,'carved.length','carved[0]',2),'carved.UTF8String','carved')
    if name=='hle_time.c':return need(need(t,'t.tm_zone','w_zone(&t)',2),'t.tm_gmtoff','w_gmtoff(&t)')
    t=re.sub(r'=CALL\(((?:[^()]|\([^()]*\))*)\)(?=[;,])',r'=CALLP(\1)',t)      # 只取地址、当普通函数指针用的，走 Windows 约定那扇门
    return t
def sources():
    H=host.HOST;S=set()
    for cc,s,a in host.plan():
        if s.endswith('.c'):S.add(H/s)
    for d,g in((H,'*.[hc]'),(H.parent/'gfx','**/*.[hc]'),(H.parent/'gfx','**/*.inc'),(host.MAIN/'ui/logbook','*.[hc]'),(host.MAIN/'play','**/*.[hc]'),(host.MAIN/'app','*.[hcm]'),(host.MAIN/'ui/logbook','*.m'),(host.MAIN/'play','**/*.m'),(host.MAIN/'play','**/*.inc'),(host.MAIN/'towns/host','*.m'),(host.MAIN/'towns/host','*.inc'),(host.MAIN/'figure','*.[h]'),(host.MAIN/'figure','*.inc'),(host.MAIN/'pack','*.[hc]'),(host.MAIN/'towns/host','*.[hc]')):S|=set(d.glob(g))
    S.add(host.MAIN/'ui/logbook/sealink.m');return sorted(p for p in S if 'third_party' not in str(p) and '/tests/' not in str(p) and '/qa/' not in str(p))
def flags():
    mixed();host.over();old=json.loads((host.GEN/'over.yaml').read_text())['roots'];patched={str(Path(r['name']).resolve()):r['external-contents'] for r in old};seen={};R=[]
    import os
    for p in [*sources(),PORT/'check/world.c']:
        q=p.resolve();
        if q in seen:continue
        seen[q]=1;src=Path(patched.pop(str(q),q));t=src.read_text(errors='surrogateescape');u=special(q.name,text(t))
        if u==t and src==q:continue
        o=D/os.path.relpath(q,PORT.parent)
        if not o.exists() or o.read_text(errors='surrogateescape')!=u:o.parent.mkdir(parents=True,exist_ok=True);o.write_text(u,errors='surrogateescape')
        R.append({'type':'file','name':str(q),'external-contents':str(o)})
    if patched:sys.exit(f'补丁里有没映射到的：{list(patched)}')
    y=json.dumps({'version':0,'case-sensitive':'false','roots':R})
    if not Y.exists() or Y.read_text()!=y:Y.write_text(y)
    return ['-ivfsoverlay',str(Y)]
if __name__=='__main__':flags();print(sum(1 for _ in D.rglob('*') if _.is_file()),'个文件有改动')
