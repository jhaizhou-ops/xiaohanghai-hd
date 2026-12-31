"""急修：拿已经放行的正式包做底，只换 libvoyage.so 和清单里的版本，别的一个字节不动，用正式钥匙重签。
swap.py 底包.apk 没剥过符号的libvoyage.so    在要出的那一笔上跑（版本号照它），工作区要干净"""
import sys,zipfile,struct,shutil,os,subprocess as sp
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parent)];A=sys.argv[1:];sys.argv=['apk.py']
import apk
T=apk.T;C=apk.C;donor=Path(A[0]).resolve();so=Path(A[1]).resolve();ks=apk.release(False,True);O=C.GEN/'换.tmp';shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True)
sp.run([str(C.NDK/'llvm-strip'),'--strip-unneeded',str(so),'-o',str(O/'libvoyage.so')],check=True);apk.base(O,apk.HERE/'AndroidManifest.xml',O/'base.apk',False)
n=C.load('a_stamp',apk.MAIN/'app/stamp.py').stamp();out=C.GEN/f'发布/小航海时代-安卓-0.1.{n[0]}.apk';print('版本',n)
with zipfile.ZipFile(donor) as d,zipfile.ZipFile(O/'base.apk') as b,zipfile.ZipFile(out,'w') as z:
    def put(name,data,how,to):
        k=zipfile.ZipInfo(name,(2026,1,1,0,0,0));k.compress_type=how;k.external_attr=0o644<<16;q=0 if how else -(z.fp.tell()+30+len(name.encode()))%to
        if q:q+=to if q<4 else 0;k.extra=struct.pack('<HH',0xd935,q-4)+bytes(q-4)
        z.writestr(k,data)
    new={i.filename for i in b.infolist()};swapped=[]
    for i in b.infolist():put(i.filename,b.read(i),i.compress_type,4)
    for i in d.infolist():
        if i.filename.startswith('META-INF/') or i.filename in new:continue
        x=d.read(i)
        if i.filename=='lib/arm64-v8a/libvoyage.so':x=(O/'libvoyage.so').read_bytes();swapped.append(i.filename)
        put(i.filename,x,i.compress_type,16384 if not i.compress_type and (i.filename.endswith('.so') or len(x)>=65536) else 4)
    print('换了',swapped,'清单那边',sorted(new))
sp.run([T.java('java'),'-jar',str(T.BT/'lib/apksigner.jar'),'sign','--alignment-preserved','true','--v4-signing-enabled','false','--ks',str(ks[0]),'--ks-key-alias',ks[2],'--ks-pass','env:HAILU_PW','--key-pass','env:HAILU_PW',str(out)],env=dict(os.environ,HAILU_PW=ks[1]),check=True);shutil.rmtree(O);apk.proof(out,False)
with zipfile.ZipFile(donor) as d,zipfile.ZipFile(out) as z:
    a={i.filename:(i.file_size,i.CRC) for i in d.infolist() if not i.filename.startswith('META-INF/')};b={i.filename:(i.file_size,i.CRC) for i in z.infolist() if not i.filename.startswith('META-INF/')}
    print('和底包比：',len(a),len(b),'不同',[n for n in {**a,**b} if a.get(n)!=b.get(n)]);print(out,out.stat().st_size)
