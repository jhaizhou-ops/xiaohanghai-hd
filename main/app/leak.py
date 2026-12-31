"""本机路径不许出门：leak.py 打好的 .app、.ipa、.apk、.zip…　哪个文件里有 ~/… 就列出来，退出码 1。
Mac 打包、签名、iPhone 打包、查包.py 都叫它。2026-12-27 查出 0.1.3785 以前的 Mac 主程序调试信息里带着 90 处。
代码里单写一个 "/Users/"（日志抹路径用的，box.h）后头没有字，不算；~/ 是公开的编译工具在它自己的打包机上留的（Windows 版的 libc++），也不算。箱子（UW4P）解开来看"""
import io,re,struct,sys,zipfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'pack'));import box
PATH=re.compile(rb'/Users/(?!runner/)[^\x00-\x1f/"\'\\ <>%][^\x00-\x1f"\'<>]*')
def plain(n):                                               # Mac 打的 zip 不标文件名是 UTF-8
    try:return n.encode('cp437').decode('utf8')
    except UnicodeError:return n
def inside(name,b):                                          # 一个文件里（箱子、包中包都解开）：[(名字, 路径)]
    if b[:4]==b'PK\x03\x04':
        with zipfile.ZipFile(io.BytesIO(b)) as z:return [x for i in z.infolist() if not i.is_dir() for x in inside(f'{name}/{plain(i.filename)}',z.read(i))]
    L=[b]
    if b[:4]==b'UW4P':
        for i in range(struct.unpack_from('<I',b,20)[0]):at,_,size,raw=struct.unpack_from('<QQII',b,32+40*i);L.append(box.unsqueeze(b[at:at+size],raw))
    return [(name,m.group().decode('utf8','replace')) for x in L for m in PATH.finditer(x)]
def files(app):
    app=Path(app);return [(p.relative_to(app.parent).as_posix(),p) for p in sorted(app.rglob('*')) if p.is_file() and not p.is_symlink()] if app.is_dir() else [(app.name,app)]
def leaks(app):return [x for n,p in files(app) for x in inside(n,p.read_bytes())]
def check(app):                                              # 打包脚本用：有就停
    L=leaks(app);assert not L,f'{Path(app).name} 里有 {len(L)} 处本机路径，不能出：'+'；'.join(f'{n} {p}' for n,p in L[:3])
if __name__=='__main__':
    bad=0
    for a in sys.argv[1:]:
        L=leaks(a);bad+=bool(L);by={}
        for n,p in L:by.setdefault(n,[]).append(p)
        n=len(files(a)) if Path(a).is_dir() else sum(not i.is_dir() for i in zipfile.ZipFile(a).infolist());print('不对' if L else '过　',f'{Path(a).name}：看了 {n} 个文件，本机路径 {len(L)} 处',*(f'\n      {k}：{len(v)} 处，比如 {v[0][:130]}' for k,v in list(by.items())[:5]))
    sys.exit(bad>0)
