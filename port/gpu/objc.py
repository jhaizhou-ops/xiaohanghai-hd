"""重编 Windows 的对象运行库（libobjc2 静态库），带两处改动。objc.py
它对还在栈上的代码块“攥一下”就偷偷复制一份到堆上，苹果的原样还回。编译器照苹果的规矩来，于是每传一个写在参数里的代码块漏一份，连它带走的东西一起：单挑每格带走一张大图。
只改这处还不够：把代码块存进字典、属性的，靠 fnd.mm 里给代码块装的 copy 还堆上那份。两处要一起在。
另一处：放掉代码块时别去看它前头那 8 个字节，那里没有计数（说明在 port/android/libs.py）"""
import re,subprocess as sp,sys
import win
D=win.PORT/'dl/objc';B=D/'b';f=D/'libobjc2-2.3/arc.mm';s=f.read_text();k='\t\treturn Block_copy(obj);';fix='\t\tif (cls == static_cast<void*>(&_NSConcreteStackBlock)) return obj;\n'
if fix not in s:assert s.count(k)==1;f.write_text(s.replace(k,fix+k))
s=f.read_text();k="if (objc_test_class_flag(classForObject(obj), objc_class_flag_fast_arc))\n\t{\n\t\t// Don't proceed";new=k.replace('if (','if (!objc_test_class_flag(classForObject(obj), objc_class_flag_is_block) && ')
if new not in s:assert s.count(k)==1;f.write_text(s.replace(k,new))
r=sp.run(['ninja','-C',str(B)],capture_output=True,text=True)
if r.returncode:sys.exit(r.stdout[-3000:])
o=next(B.rglob('arc.mm.o*'));sp.run([str(win.BIN/'x86_64-w64-mingw32-ar'),'r',str(B/'libobjc.a'),str(o)],check=True);print(B/'libobjc.a',o.name)
