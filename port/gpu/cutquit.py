"""退出的当口断电、重开，存档坏不坏：cutquit.py 输出目录 情形…。每回新开一局、进雅加达、出港走一段，发窗口关闭，然后：
断N   关闭发出后过 N 毫秒当场结束进程　　断存  新一份存档刚换上就结束（在旁边的 save.new 里写着的不算，那时断，读回来是上一份）　　重开  窗口一没马上再开一份　　抢开  头一份还没退，就再开一份　　注销  不发关闭，照系统注销那样先问（WM_QUERYENDSESSION）再说（WM_ENDSESSION），五秒没退完就当场结束
加 慢 装作硬盘慢（SLOW_DISK=1500）；加 单 只搬来一格手动存的，没有自动存的。记下最后一次写存档和窗口消失各在第几秒；再从标题读上来，位置、日子和退之前比，钱粮船和落盘那份账比"""
import ctypes as C,os,re,shutil,sys,time;from ctypes import wintypes as WT;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();what=sys.argv[2:];src=H/'src/main/qa/长跑/城里存.py';U=C.windll.user32;U.PostMessageW.argtypes=[WT.HWND,C.c_uint,C.c_size_t,C.c_ssize_t];坏=0;os.environ.update(NAV_LOG='1',STREAM_LOG='1')
def 窗(pid):
    out=[]
    def f(h,_):
        k=WT.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));r=WT.RECT();U.GetClientRect(h,C.byref(r))
        if k.value==pid and U.IsWindowVisible(h) and r.right>600:out.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,WT.HWND,C.c_void_p)(f),0);return out
nav=lambda L:[(float(a),float(b),float(c)) for a,b,c in re.findall(r'^NAV (-?[\d.]+) (-?[\d.]+) .* 日 (-?[\d.]+) ',L,re.M)]
def 单(v):
    r={}
    for p in v.rglob('*'):
        try:
            if p.is_file() and p.name!='save.lock':r[str(p.relative_to(v))]=p.stat().st_mtime
        except OSError:pass
    return r
def 再开(ns,d,tag):                                           # 另起一份：日志、遥控各用各的，存档夹同一个
    (d/f'ctl{tag}.txt').write_text('');g=T.Game.__new__(T.Game);g.dir=d;g.voyage=d/'voyage';g.out=(d/f'log{tag}.txt').open('w')
    env=dict({k:v for k,v in os.environ.items() if k not in('TOWN_TEST','SLOW_DISK')},SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=str(g.voyage),DM_CTL=str(d/f'ctl{tag}.txt'),REMOTE=str(d/f'remote{tag}.txt'),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18')
    g.p=runwin_.sp.Popen(['bin/world'],cwd=T.here,env=env,stdout=g.out,stderr=g.out);g.log=lambda:(d/f'log{tag}.txt').read_text(encoding='utf-8',errors='replace');g.tap=lambda k,t=.3:((d/f'ctl{tag}.txt').open('a').write(k+'\n'),time.sleep(t));return g
for n,w in enumerate(what):
    慢='慢' in w;os.environ['SLOW_DISK']='1500' if 慢 else '0';sys.argv=[str(src),str(O/f'{n}{w}'),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];g=None
    try:
        shutil.copytree(H/'战',d/'voyage/save');'单' in w or [shutil.copy(p,p.with_name('tc_slot01' if p.name=='sc_slot01' else p.name[:-2]+'51')) for p in list((d/'voyage/save').glob('*_01'))+[d/'voyage/save/sc_slot01']];g=ns['titled']();ns['resume'](g);z=time.time()+40
        while not nav(g.log()) and time.time()<z:time.sleep(.3)
        起=nav(g.log())[-1];z=time.time()+45;q=d/'r.tmp'
        def 键(k):
            q.write_text(f'key {k} .08\n',encoding='utf-8')
            try:os.replace(q,d/'remote.txt')
            except OSError:pass
        while time.time()<z:                                 # 有话点完，船真走出一段才算数
            键(13);time.sleep(.5);g.tap('A',.4);键(87);time.sleep(.4);此=nav(g.log())[-1]
            if max(abs(此[0]-起[0]),abs(此[1]-起[1]))>400:break
        else:runwin_.snap(g.p.pid,O/f'{n}没走.png');raise RuntimeError('船没走出去 '+re.findall(r'^NAV .*',g.log(),re.M)[-1][:330])
        time.sleep(1)
        v=d/'voyage';h=窗(g.p.pid)[0];页=re.findall(r'^NAV .* 页 (\d+) ',g.log(),re.M)[-1];前=nav(g.log())[-1];老=单(v);格=lambda:{k:t for k,t in 单(v).items() if k.replace(os.sep,'/').startswith('save/tc_slot')};老格=格();t0=time.time();注=w.startswith('注销');答=C.c_size_t(9);注 and U.SendMessageTimeoutW(WT.HWND(h),0x11,0,0,2,5000,C.byref(答));U.PostMessageW(h,*((0x16,1,0) if 注 else (0x10,0,0)));落=None;没=None;二=None;m=re.match(r'断(\d+)',w)
        while time.time()-t0<60:
            t=time.time()-t0
            if 落 is None and 格()!=老格:落=t
            if 二 is None and w.startswith('抢开') and 落 is not None and g.p.poll() is None:二=再开(ns,d,'二')
            if 注 and t>=5 and g.p.poll() is None:g.p.kill();没=time.time()-t0;print('  注销：五秒没退完，照系统的规矩当场结束',flush=True);break
            if (m and t>=int(m[1])/1000) or (w.startswith('断存') and 落 is not None):
                还=g.p.poll() is None;g.p.kill();没=time.time()-t0;print('  当场结束时',f'{t:.2f} 秒，程序还在' if 还 else '程序已经自己退完',flush=True);break
            if not 窗(g.p.pid):没=time.time()-t0;break
            time.sleep(.01)
        if 二 is None:二=再开(ns,d,'二')
        开=time.time()-t0;新=单(v);末=max([t for k,t in 新.items() if 'log' not in k.lower()]+[0])-t0;码=None
        z=time.time()+90
        while time.time()<z and not re.search(r'\[账本\] (起来|上街)',二.log()) and 二.p.poll() is None:'[存档] 载入' in 二.log() or 二.tap('A',.8);time.sleep(.1)
        time.sleep(3);[二.tap('A',.4) for _ in range(4)];time.sleep(1);L=二.log();N=nav(L[L.rfind('TURNED to'):]) if 'TURNED to' in L else [];读=re.findall(r'\[账本\] 起来.*',L);码=二.p.poll();好=bool(读) and bool(N) and 码 is None;差=max(abs(N[0][0]-前[0]),abs(N[0][1]-前[1])) if N else -1;红=re.findall(r'.*(?:\[RED\]|\[崩\]|没读上|读不出|坏了).*',L)[:3]
        不存=(re.findall(r'这会儿不存',g.log()) or [''])[-1];坏+=not 好 or (落 is not None and 差>40);print('过　' if 好 and not(落 is not None and 差>40) else '不对',w,'页',页,f'｜存档落盘 {落 and round(落,2)} 秒，末一次写航程夹 {末:.2f} 秒，窗口没了 {没 and round(没,2)} 秒，再开在 {开:.2f} 秒｜退之前 {前}，读回来 {N[0] if N else None}，差 {差:.1f}｜',读[:1],红,不存,flush=True)
        二.p.kill();二.p.wait(200)
    except BaseException as e:坏+=1;print('没走完',w,repr(e)[:300],flush=True)
    finally:
        if g and g.p.poll() is None:g.p.kill()
print('不对',坏);print('走完',flush=True)
