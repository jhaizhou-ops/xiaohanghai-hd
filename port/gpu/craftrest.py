"""捏船单子里剩下的几步：craftrest.py 输出目录。换料、长颈、喷火；撤销重做；画帆画两笔、写字、画好了；换回原来的船。每步拍图"""
import re,sys;from pathlib import Path
src=(Path(__file__).with_name('craftfix.py')).read_text(encoding='utf-8');i=src.index("try:\n    g.wait");exec(compile(src[:i],'craftfix.py','exec'))
页=lambda k:click(find(1,k),1.8)
def 点件(k,t=2.):L=件();click(L[k][2:4],t);return L[k]
try:
    g.wait('照常进船厂',t=240);time.sleep(4);底=shot('船厂');钱=lambda:re.findall(r'钱=(\d+)',g.log())[-1];m0=钱();进()
    页(7);a=shot('材质');[点件(k,1.2) for k in (3,)];b=shot('换料');页(4);点件(1);shot('长颈');页(6);点件(1);click((.70,.45),2);c=shot('喷火点船头')
    d1=差(台区(a),台区(c));click(find(4,0),2);e=shot('撤销');click(find(4,1),2);f_=shot('重做');ok('撤销、重做都有反应',差(台区(c),台区(e))>.4 or 差(台区(e),台区(f_))>.4,(差(台区(c),台区(e)),差(台区(e),台区(f_)),'重做回来差',差(台区(c),台区(f_))))
    页(1);点件(9,2.5);x=shot('画帆开');say('drag .15 .3 .40 .55 .6',1.5);say('drag .40 .3 .15 .55 .6',1.5);y=shot('画了两笔');布=lambda im:im.resize((640,360)).crop((20,15,340,345));ok('画帆，两笔落在布上',差(布(x),布(y))>1,差(布(x),布(y)))
    点件(4,2.5);shot('问写什么');say('text 顺风',1);shot('字打进去');g.tap('A',1.5);shot('写字回来');say('click .28 .75',2);z=shot('落了字');ok('字落在布上',差(布(y),布(z))>.5,差(布(y),布(z)))
    点件(0,4);w=shot('画好了');ok('回到台子',find(1,0) is not None);click(find(0,2),6);v=shot('回船厂');ok('船厂里船在',暗(v)>1.5 or 差(船区(底),船区(v))>2,(暗(底),暗(v)));ok('钱没动',钱()==m0,(m0,钱()))
    进();click(find(4,2),1.6);shot('换一条');click(find(2,1),2);shot('问一句');换=find(4,3);ok('先问一句',换 is not None);click(换,6);u=shot('换回去');ok('换回原来的船',差(船区(底),船区(u))<3,差(船区(底),船区(u)))
    红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',g.log());ok('没红字，程序活着',not 红 and g.p.poll() is None,红[:3])
except BaseException as x:坏+=1;print('没走完',repr(x)[:300],flush=True);g.p.poll() is None and shot('坏')
finally:g.p.poll() is None and (g.p.kill(),g.p.wait())
print('不对',坏);print('走完',flush=True)
