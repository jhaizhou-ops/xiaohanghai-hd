"""海面和内核之间的号（交一班、翻一页）对不对得上。号单在 main/ui/logbook/watch.h 的 lb_aboard 上头，这里把两头代码用到的号全扫出来对。
2026-12-30 一天里两条线先后占了 23、21，编过照不出来，点“手上几件事”会去换编制。
报红：号单上一个号写了两行；代码用了号单上没有的；号单上有、那一头没人认；一个号两头都认（页的号在 lb_watch 里先被截走，或者反过来）；页翻开了没人清（会一遍遍自己翻开）。
翻页号.py [试坏]    试坏：故意改坏五种，看报不报"""
import re,sys
from pathlib import Path
M=Path(__file__).resolve().parents[2];内='ui/logbook/watch.h';海='coasts/sailing/source/watch.inc'
def 取():
    return {str(p.relative_to(M)):p.read_text(errors='replace') for d in('coasts/sailing/source','play','app','ui/logbook') for p in (M/d).rglob('*') if p.suffix in('.inc','.h','.hpp','.m','.mm','.c') and '/qa/' not in str(p)}
去=lambda s:re.sub(r'//[^\n]*','',s)
def 算(式,n):                                             # 把那一句条件照 C 的意思算出来
    return bool(eval(re.sub(r'w->what|\bwhat\b',str(n),式).replace('||',' or ').replace('&&',' and ')))
def 查(文):
    红=[];w=文[内];表=re.findall(r'^//   (\d+) (页|班|插) (.+)$',w,re.M);单={}
    for n,类,说 in 表:
        n=int(n)
        if n in 单:红.append(f'号单上 {n} 写了两行：{单[n][1]}；{说}')
        else:单[n]=(类,说)
    码=去(w);页体=码[码.index('void lb_aboard('):];页体=页体[:页体.index('\n}\n')];班体=码[码.index('static void lb_watch('):];班体=班体[:班体.index('\n}\n')]
    页认=[int(x) for x in re.findall(r'if\(what==(\d+)\)',页体)];派=re.search(r'if\(\((w->what==8[^{]*?)\)&&running\(\)[^{]*\{[^}]*lb_aboard',班体)[1];班认={int(x) for x in re.findall(r'w->what[!=]=(\d+)',班体.replace(派,''))}
    海码=去(文[海]);清=re.search(r'if\((what==8\|\|[^;]*?)\)duty\.page=0',海码)[1];链=re.search(r'int what=(deed\.order[^;]*);',海码)[1]
    发页,发班={},{}
    for f,s in 文.items():
        s=去(s)
        for m in re.finditer(r'openPage:(\d+)|duty\.page=(\d+)',s):
            n=int(m[1] or m[2]);n and 发页.setdefault(n,set()).add(f)
        if 'sailing/source' in f:
            for m in re.finditer(r'\bw\.what=(\d+)',s):发班.setdefault(int(m[1]),set()).add(f)
    for x in re.findall(r'[?:](\d+)(?=[:;]|$)',链):int(x) and 发班.setdefault(int(x),set()).add(海)
    for x in re.findall(r'\bwhat=duty\.ashore\?(\d+):(\d+)',海码):[发班.setdefault(int(y),set()).add(海) for y in x]
    for n in sorted(set(发页)|set(发班)|set(页认)|班认):
        if n not in 单:红.append(f'{n} 号单上没有，代码在用：{"、".join(sorted(发页.get(n,set())|发班.get(n,set()))) or 内}')
    for n in 页认:
        if 页认.count(n)>1 and f'{n} 在 lb_aboard 里认了两回' not in 红:红.append(f'{n} 在 lb_aboard 里认了两回')
    for n,(类,说) in 单.items():
        在页,在班,派到,清到=n in 页认,n in 班认,算(派,n),算(清,n)
        if 类=='页':
            for 坏,话 in((not 在页,'lb_aboard 不认'),(not 派到,'lb_watch 没往 lb_aboard 送'),(在班,'lb_watch 里另有人用'),(n in 发班,'海面那头另当一班交'),(not 清到,'翻开了没人清，会自己一遍遍翻开')):坏 and 红.append(f'{n} {说}：{话}')
        else:
            for 坏,话 in((not 在班,'lb_watch 不认'),(在页 or 派到,'lb_aboard 里另有人用'),(类=='班' and n in 发页,'被当成一页翻'),(类=='插' and not 清到,'办完没人清')):坏 and 红.append(f'{n} {说}：{话}')
    return 单,红,len(set(发页)|set(发班))
文=取()
if '试坏' in sys.argv[1:]:                                   # 前两种就是那天真撞的样子
    键='coasts/sailing/source/keyboard.inc'
    def 改(*换):
        t=dict(文)
        for f,a,b in 换:assert a in t[f],(f,a);t[f]=t[f].replace(a,b,1)
        return 查(t)[1]
    案={'页和班都用 23':改((键,'openPage:24','openPage:23'),(内,'if(what==24)','if(what==23)'),(内,'w->what==24||','w->what==23||'),(海,'what==24||','what==23||')),'页和插都用 21':改(('coasts/sailing/source/gesture.inc','openPage:25','openPage:21'),(内,'if(what==25)','if(what==21)')),'新号没上号单':改((键,'openPage:24','openPage:26')),'号单写重了':改((内,'//   25 页','//   24 页')),'翻开了没人清':改((海,'||what==24','')),}
    坏=0
    for k,v in 案.items():坏+=not v;print('过　' if v else '不过',k,'｜',v[:2])
    sys.exit(坏>0)
单,红,用=查(文);print(f'{"FAIL" if 红 else "PASS"} 海面和内核之间的号： 号单 {len(单)} 个，海面写明用到 {用} 个，扫了 {len(文)} 个文件',*红,sep='\n  ' if 红 else ' ');sys.exit(bool(红))
