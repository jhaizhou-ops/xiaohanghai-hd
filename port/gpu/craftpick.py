"""收图纸点取消、挑一张没有码的图：craftpick.py 输出目录。取消＝BRING_PICK 给一个空格（选择框关掉时外壳拿到的就是空的）。两样都要：台上的船不变、图纸一个字不改、还能接着捏"""
import os,re,shutil,sys;from pathlib import Path
os.environ['BRING_PICK']=' ';src=(Path(__file__).with_name('craftfix.py')).read_text(encoding='utf-8');i=src.index("g=T.Game(d,4");头=src[:i];尾=src[i:src.index("try:\n    g.wait")]
exec(compile(头,'craftfix.py','exec'));根=O
for 名 in ('取消','没有码'):
    O=根/名;d=O/'局';d.mkdir(parents=True);n=0
    if 名=='没有码':shutil.copy(H/'src/main/ui/logbook/art/paper.jpg',根/'纸.jpg');os.environ['BRING_PICK']=str(根/'纸.jpg')
    exec(compile(尾,'craftfix.py','exec'))
    try:
        g.wait('照常进船厂',t=240);time.sleep(4);进();click(find(4,2),1.6);q=件();click(q[-1][2:4],3);click(find(0,2),5);进();字=lambda:re.findall(r'\[捏船\] \d+ 号船换了样子，图纸 (\d+) 字',g.log());w0=字();a=shot('前')
        click(find(4,2),1.6);click(find(2,0),1.5);m=shot('挑完');time.sleep(5);b=shot('后');页=find(1,0);click(页,1.5);c=shot('还能翻页');print('      话',re.findall(r'\[晒船图\].*|\[搬\].*',g.log())[-2:],flush=True)
        ok(f'{名}：图纸没动',字()==w0,(w0,字()));ok(f'{名}：台上还是那条',差(台区(a),台区(c))<3,差(台区(a),台区(c)));click(find(1,3),1.5);L=件();click(L[1][2:4],2);click(find(0,2),5);v=shot('回船厂');ok(f'{名}：之后还能接着改，回船厂船在',len(字())>len(w0) and 暗(v)>3,(字(),暗(v)));红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',g.log());ok(f'{名}：没红字',not 红 and g.p.poll() is None,红[:2])
    except BaseException as x:坏+=1;print('没走完',名,repr(x)[:300],flush=True);g.p.poll() is None and shot('坏')
    finally:g.p.poll() is None and (g.p.kill(),g.p.wait())
print('不对',坏);print('走完',flush=True)
