"""着色器的源文件，顺着引用一路找全。安卓、Windows 打包前拿它核转好的着色器是不是照现在的源码转的，比内容（mark），不比时间
metals.py 直接跑：印指纹，port/gpu/all.sh 转的时候记下来"""
import hashlib,os,re
from pathlib import Path
def metals(root):
    # bin 里是打好的包，带着一份副本，不算
    L=[root/x for x in ('coasts/sailing/source','.','ui/logbook','coasts/sailing/build','towns','melee','figure')];S=set();todo=[p for p in root.rglob('*.metal') if not {'qa','build','bin','reference','dm','kernel','run'}&set(p.relative_to(root).parts)]
    while todo:
        f=Path(os.path.abspath(todo.pop()))
        if f in S or not f.is_file():continue
        S.add(f);todo+=[next((d/n for d in [f.parent,*L] if (d/n).is_file()),f) for n in re.findall(r'^\s*#\s*include\s*"([^"]+)"',f.read_text(encoding='utf-8',errors='replace'),re.M)]
    return sorted(S,key=lambda p:p.relative_to(root.parent).as_posix())
def mark(root,read=Path.read_bytes):
    """源文件加转换器（和裁捏船那两份的 trim.py）的指纹。注释和空白不算，改了也转不出别的来。read：出给外头的代码换过字，零件包照换过的那份算（port/零件包.py）"""
    h=hashlib.sha1();G=root.parent/'port/gpu'
    for f in metals(root):h.update(b' '.join(re.sub(rb'//[^\n]*|/\*.*?\*/',b' ',read(f),flags=re.S).split())+b'\n')
    for f in (G/'air.py',G/'own.py',G/'all.sh',G/'kit.metal',G/'lite.py',root/'forge/trim.py'):h.update(read(f).replace(b'\r\n',b'\n'))
    return h.hexdigest()
if __name__=='__main__':print(mark(Path(__file__).resolve().parents[1]))
