"""Windows 读出来的 rom: 和原件对。在 Mac 上跑：romdrill.py [测试机上的补丁箱子，没指就是“送”上去的那个]。资源包用测试机上那份 .hailu。
原件取自本机 main/romfs.pack（素材换了会重出的那份，整份、没有补丁），每个文件一个 sha1；rom.exe 在测试机上照原程序的接口读，一口 1000003 字节，段的接缝都跨到"""
import hashlib,subprocess as sp,sys;from pathlib import Path
R=Path(__file__).resolve().parents[3];sys.path[:0]=[str(R/'port/gpu'),str(R/'main/pack')];import win,res
FAR='''import subprocess as sp,sys,hashlib,os
e=dict(os.environ,DM_ROMFS=sys.argv[1]);L=[l.rstrip().split(' ',2) for l in open('rom.want',encoding='utf-8')];p=sp.Popen(['rom.exe'],stdin=sp.PIPE,stdout=sp.PIPE,stderr=open('rom.err','wb'),env=e)
import threading;threading.Thread(target=lambda:(p.stdin.write(''.join('rom:/'+k+chr(10) for *_,k in L).encode()),p.stdin.close())).start();bad=[];z=0
for n,h,k in L:
    s=hashlib.sha1();left=int(n)
    while left:
        b=p.stdout.read(min(left,1<<20))
        if not b:break
        s.update(b);left-=len(b);z+=len(b)
    if left or s.hexdigest()!=h:bad.append(k)
print('不一样',len(bad),'个，共',len(L),'个，',z//10**6,'MB，多出来',len(p.stdout.read()),'字节，退出码',p.wait(),bad[:6]);print(open('rom.err',encoding='utf-8',errors='replace').read()[-700:])
'''
m=res.Image(R/'main/romfs.pack');W=[]
for k in sorted(m.files):b=m.get(k);W.append((len(b),hashlib.sha1(b).hexdigest(),k))
O=R/'port/gen/gpu/game/save';(O/'rom.want').write_text(''.join(f'{n} {h} {k}\n' for n,h,k in W));(O/'romfar.py').write_text(FAR)
for k,v in((k,h) for _,h,k in W if k.startswith('EventBG')):
    f=R/'main/story/romfs'/k
    if f.exists() and hashlib.sha1(f.read_bytes()).hexdigest()!=v:print('本机 romfs.pack 里的',k,'和 main/story/romfs 的不一样，先重出')
APP=sys.argv[1] if sys.argv[1:] else 'game/game/main/romfs.app.pack'
win.ps('mkdir svt/pk,svt/bare -Force|Out-Null',60);sp.run(['scp','-q',*win.SSH,*(str(O/x) for x in('rom.exe','rom.want','romfar.py')),f'{win.HOST}:{win.FAR}/svt/'],check=True)
# 资源包是个只存不压的 zip，romfs.pack 在里头；取出来摆在补丁箱子旁边。bare 那份没有补丁箱子：改过的那几份该报不一样，走查才算灵
print(win.ps(f'''Copy-Item "{APP}" svt/pk/romfs.app.pack -Force;$env:PYTHONUTF8="1";python -c "import zipfile,glob,shutil;z=zipfile.ZipFile(glob.glob('*-1.hailu')[0]);shutil.copyfileobj(z.open('main/romfs.pack'),open('svt/pk/romfs.pack','wb'),1<<20)";Copy-Item svt/pk/romfs.pack svt/bare/romfs.pack -Force;cd svt;foreach($d in "pk","bare"){{"## $d";python -B romfar.py "$d/romfs.pack" 2>&1}}''',300)[1].strip())
