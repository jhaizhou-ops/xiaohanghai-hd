"""“有新版”在 Windows 真程序里走一遍，接本机的假官网，不打真官网：freshwin.py [点|不点] [只头]。只头：只走“有新版”那一种。main/qa/新版/走.py 那支要往程序里塞库，搬不过来，这支走遥控、看日志和图。
“点”会把去官网、百度网盘、夸克网盘各真点一下，在默认浏览器里开三页。图留在 新版/，game.py 专项 ../../freshwin.py 不点"""
import http.server,json,os,re,shutil,socket,subprocess as sp,sys,threading,time
from pathlib import Path
H=Path(__file__).resolve().parent;O=H/'新版';A=H/'game/main/coasts/sailing';shutil.rmtree(O,ignore_errors=True);O.mkdir();SAY=['多佛、马六甲这些窄海峡能直接开过去了','赫德拉姆、佐伯能把俘来的船拖回家了','修好了有些手机海面全黑']
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
class S(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a):pass
    def do_GET(s):
        p=s.path[1:];got.append((p,s.headers.get('User-Agent')))
        if p=='slow':time.sleep(10)
        b=b'<html>oops' if p=='bad' else json.dumps({'v':1,'app':{'windows':{'n':100 if p=='old' else 4000,'say':SAY}}},ensure_ascii=False).encode()
        try:s.send_response(200);s.send_header('Content-Length',str(len(b)));s.end_headers();s.wfile.write(b)
        except OSError:pass
LATE={};got=[];h=http.server.ThreadingHTTPServer(('127.0.0.1',0),S);threading.Thread(target=h.serve_forever,daemon=True).start();U=f'http://127.0.0.1:{h.server_port}/';q=socket.socket();q.bind(('127.0.0.1',0));shut=q.getsockname()[1];q.close()
def go(name,home,secs,acts=(),**more):                       # acts：(标题出来几秒以后, 遥控的话)。回 (日志, 开机到标题几秒, 还在不在)
    log=O/f'{name}.txt';seen=[];rem=home/'remote.txt';rem.unlink(missing_ok=True);e={k:v for k,v in os.environ.items() if k!='HP_TEST'};e.update(GAME_HOME=home.as_posix(),REMOTE=str(rem),SILENT='1',OPENING='0',**more);p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=log.open('wb'),stderr=sp.STDOUT);t=time.time();L=lambda:log.read_text(encoding='utf-8',errors='replace')
    while '>>> nnMain' not in L() and p.poll() is None and time.time()-t<90:time.sleep(.05)
    b=time.time()-t;time.sleep(9);t=time.time()               # 那行以后还有七八秒标题才出来
    for at,w in acts:
        time.sleep(max(0,t+at-time.time()));r=home/'r.tmp';r.write_text(w+'\n',encoding='utf-8');os.replace(r,rem)
    while time.time()<t+secs and p.poll() is None:
        if '[新版]' in L() and not seen:seen.append(time.time()-t)
        time.sleep(.05)
    alive=p.poll() is None;p.kill();p.wait()
    for f in A.glob('XB_*'):shutil.move(str(f),str(O/f.name[3:]))
    LATE[name]=seen;return L(),b,alive
def new(n):d=O/('家 '+n);d.mkdir();[shutil.copy(f,d) for f in (H/'home').glob('pipes*')];return d
def news(L):return re.findall(r'\[新版\].*',L)
def ok(good,*a):print('过　' if good else '不对',*a,flush=True)
if __name__=='__main__':
    act='点' in sys.argv[1:];a=new('有新版');c=lambda k:'click '+{'收':'.363 .786','去':'.178 .633','百':'.259 .633','夸':'.340 .633','钮':'.671 .043'}[k]      # 16:9 窗口里那几颗的位置，占宽高的几成
    L,b,alive=go('有新版',a,31,[(6,'shot XB_1摊开'),(9,c('收')),(12,'shot XB_2收起'),(14,c('钮')),(17,'shot XB_3再摊开'),*([(19,c('去')),(22,c('百')),(25,c('夸')),(28,'shot XB_3点完')] if act else [])],FRESH_FROM=U+'good',FRESH_MINE='100');n=news(L);ok(alive and any('官网 4000，我 100' in x for x in n),'有新版',f'到标题 {b:.1f} 秒，还在 {alive}',n,got[-1:])
    if '只头' in sys.argv:print('走完',flush=True);sys.exit()
    L,b,alive=go('第二回',a,8,[(6,'shot XB_4第二回')],FRESH_FROM=U+'good',FRESH_MINE='100');ok(alive,'同一版第二回开',f'到标题 {b:.1f} 秒，还在 {alive}',news(L))
    for n,k,w in(('没网',dict(FRESH_FROM=f'http://127.0.0.1:{shut}/x'),'没查到'),('坏了',dict(FRESH_FROM=U+'bad'),'读不懂'),('慢十秒',dict(FRESH_FROM=U+'slow'),'没查到'),('已是最新',dict(FRESH_FROM=U+'old'),'官网 100，我 100')):
        L,b,alive=go(n,new(n),24 if n=='慢十秒' else 8,[(6,f'shot XB_5{n}')],FRESH_MINE='100',**k);x=news(L);ok(alive and len(x)==1 and w in x[0],n,f'到标题 {b:.1f} 秒，还在 {alive}',x,'标题出来约几秒后写的日志',[round(z,1) for z in LATE[n]])
    L,b,alive=go('全屏',new('全屏'),9,[(1,'key 122'),(6,'shot XB_6全屏')],FRESH_FROM=U+'good',FRESH_MINE='100');ok(alive,'全屏',f'还在 {alive}',news(L))
    L,b,alive=go('不查',new('不查'),3,FRESH_MINE='0');ok(alive and not news(L),'不查',f'到标题 {b:.1f} 秒',news(L));print('走完',flush=True)
