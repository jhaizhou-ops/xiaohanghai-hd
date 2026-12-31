from base import *
from validate import check_route,require
import numpy as np
import re
def trace(f):
    a=np.loadtxt([s[6:] for s in f.read_text().splitlines() if s.startswith('ROUTE ')])
    require(a.shape==(1260,8) and np.isfinite(a).all() and np.all(np.diff(a[:,0])>0),'航线记录异常')
    return a
def decode(f):
    streams=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',f]))['streams']
    v=streams[0]
    require(len(streams)==1 and [v[k] for k in ('width','height','codec_name','pix_fmt','avg_frame_rate','nb_frames')]==[1280,720,'h264','yuv420p','30/1','1260'],'视频规格错误')
    require(f.stat().st_size<20000000,'文件超过手机上限')
    raw=sp.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-i',f,'-vf','scale=240:136:flags=area,format=gray','-f','rawvideo','-'])
    g=np.frombuffer(raw,'u1').reshape(1260,136,240)
    delta=abs(np.diff(g.astype('i2'),axis=0)).mean((1,2))
    require(delta.min()>0 and delta.max()<10,'成片有重复帧或跳变')
    return dict(bytes=f.stat().st_size,minDelta=float(delta.min()),maxDelta=float(delta.max()),sha256=digest(f))
def paths(p):
    q=QA/p['id']
    return [(q/(p['name']+label+'_手机.mp4'),q/(tag+'.log'),tag) for tag,label in [('day','午后'),('dusk','日暮')]]
def film(p,verify=False):
    home=runtime(p['id']);q=QA/p['id'];result={}
    for f,log,tag in paths(p):
        if verify:
            result[tag]=decode(f)
            continue
        t=f.with_suffix('.tmp.mp4')
        stage=log.with_suffix('.tmp.log')
        extra=dict(HOUR=15.03,DAY_CYCLE=309) if tag=='dusk' else {}
        try:
            with stage.open('wb') as fp:
                r=sp.Popen(['bin/ocean','raw','1','3840','1260','30','0'],cwd=home,env=env(p,LOG_ROUTE=1,**extra),stdout=sp.PIPE,stderr=fp)
                try:
                    sp.run(['ffmpeg','-nostdin','-v','error','-xerror','-y','-f','rawvideo','-pixel_format','bgra','-s','3840x2160','-r','30','-i','-','-vf','scale=1280:720:flags=lanczos:out_color_matrix=bt709,format=yuv420p','-color_primaries','bt709','-colorspace','bt709','-color_trc','bt709','-c:v','libx264','-preset','medium','-threads','8','-b:v','3430k','-maxrate','3610k','-bufsize','4600k','-g','60','-movflags','+faststart',t],stdin=r.stdout,check=True)
                    require(r.wait()==0,'渲染失败')
                finally:
                    r.stdout.close()
                    if r.poll() is None:r.terminate();r.wait()
            result[tag]=decode(t)
            routes=trace(stage)
            if tag=='day':check_route(home/'port',p,routes)
            else:require(np.array_equal(trace(q/'day.log'),routes),'两版影片航迹不一致')
            t.replace(f);stage.replace(log)
        finally:
            t.unlink(missing_ok=True)
        for name,vf in [('contact',r'select=eq(mod(n\,84)\,12),scale=352:-2,tile=3x5:padding=3'),('view',r'select=eq(n\,780)')]:
            sp.run(['ffmpeg','-nostdin','-v','error','-y','-i',f,'-vf',vf,'-frames:v','1',q/(tag+'-'+name+'.png')],check=True)
        print(tag,f.name,result[tag],flush=True)
    a=trace(q/'day.log')
    require(np.array_equal(a,trace(q/'dusk.log')),'航迹或镜头不一致')
    result.update(check_route(home/'port',p,a))
    result['matchesP11']=bool(np.array_equal(a,trace(REF/'qa/locked/voyage.log')))
    if verify:require(result==read(q/'films.json'),'影片或场景与记录不一致')
    else:write(q/'films.json',result)
    return result
def live(p):
    q=QA/p['id'];d=runtime(p['id'])
    r=sp.run(['bin/ocean','test','1','3840','2520','60','0'],env=env(p),cwd=d,capture_output=True,text=True,check=True)
    (q/'gpu.log').write_text(r.stderr)
    print(r.stderr,flush=True)
    r=sp.run(['bin/ocean'],env=env(p,CAPE_TEST=1),cwd=d,capture_output=True,text=True,check=True,timeout=68)
    (q/'live.log').write_text(r.stderr)
    require('locked view test passed' in r.stderr,'整船视距切换失败')
    t=sp.run(PYTHON+[REF/'qa/window.py',q/'live.log'],text=True,capture_output=True)
    (q/'window.txt').write_text(t.stdout+t.stderr)
    print(t.stdout,flush=True)
    require(t.returncode==0,'窗口关闭、被遮挡或时间戳不连续，单独重测 live')
if __name__=='__main__':
    p=project(sys.argv[1])
    if sys.argv[2]=='film':film(p)
    else:live(p)
