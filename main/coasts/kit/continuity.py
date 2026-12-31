"""Compare full-resolution rolling frames. Read one frame at a time, keeping
only metrics. Include cache hits, sun-map recentering and the lightning peak."""
from base import *
from perf import study
import numpy as np
def sequence(p):
    homes=study(p)
    q=QA/p['id']/'perf'
    outputs=[]
    # At the near zoom, x=37 crosses the shadow grid's 32-unit boundary.
    for name,x,h,sea,cycle,start in [('moving',37,13.3,1,228,0),('lowSun',50,17.4,1,309,0),('lightning',30,14.25,3,0,2.12)]:
        n=48
        args=['bin/ocean','raw','1','3840',str(n),'60',str(start)]
        procs=[];logs=[]
        try:
            for i,d in enumerate(homes):
                log=(q/f'{name}-{i}.log').open('wb');logs.append(log)
                procs.append(sp.Popen(args,env=env(p,CHART_X=x,HOUR=h,SEA=sea,DAY_CYCLE=cycle,LOG_ROUTE=1,MEASURE_SHADOW=1),cwd=d,stdout=sp.PIPE,stderr=log))
            stats=[]
            for f in range(n):
                a,b=[np.frombuffer(proc.stdout.read(3840*2160*4),'u1').reshape(2160,3840,4) for proc in procs]
                # Only count non-identical pixels to keep sparse comparisons cheap.
                mask=a.view('u4')[:,:,0]!=b.view('u4')[:,:,0]
                diff=np.abs(a[mask,:3].astype('i2')-b[mask,:3]).mean(1)
                stats.append((f,diff.sum()/mask.size, (diff>8).sum()/mask.size, diff.max(initial=0)))
            for r in procs:assert r.wait(timeout=15)==0
        finally:
            for r in procs:
                if r.poll() is None:r.terminate();r.wait()
            for log in logs:log.close()
        old,new=[Path(log.name).read_text().splitlines() for log in logs]
        def route(lines):return [l for l in lines if l.startswith('ROUTE ')][-n:]
        assert len(route(old))==n and route(old)==route(new)
        cache=[float(l.split()[3]) for l in new if l.startswith('SHADOW ') and int(l.split()[1])>=45 and l.split()[2]=='1']
        assert not cache or max(cache)<=.50001
        if name=='moving':assert cache
        t=np.array(stats)
        np.savetxt(q/(name+'-diff.tsv'),t,fmt=['%d','%.9f','%.9f','%.4f'],delimiter='\t')
        row=dict(name=name,n=n,reuse=len(cache),maxOffset=max(cache,default=0),mean=float(t[:,1].mean()),worstFrameMean=float(t[:,1].max()),worstFractionOver8=float(t[:,2].max()),peak=float(t[:,3].max()))
        outputs.append(row);print(row,flush=True)
    write(q/'continuity.json',outputs)
if __name__=='__main__':sequence(project(sys.argv[1]))
