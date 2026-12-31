"""Seven paired scenes. Every run uses the same driver and shader library."""
from base import *
import numpy as np,fast
driver=r'''
 constexpr int batch=30;
 for(int base=0;base<n;base+=batch){
    if(getchar()==EOF)return 5;
    for(int k=0;k<batch+3;k++){@autoreleasepool{
       int j=k%3;
       if(k>=3){check(q[j]); printf("%.6f ",1000*(q[j].GPUEndTime-q[j].GPUStartTime));}
       int i=base+k;
       if(k<batch)q[j]=sea.draw(s,start+float(i)/fps,1.f/fps,i+45,out,nil);
    }}
    printf("\n");fflush(stdout);
 }
 return 0;
}}
'''
def sample(d):
    s=(d/'ocean.mm').read_text()
    code=s[:s.index(' vector<double> ms;')]+driver+s[s.index('@interface OceanView'):]
    src=d/'sample.mm';exe=d/'sample'
    if not src.exists() or src.read_text()!=code or not exe.exists() or (d/'bin/ocean').stat().st_mtime_ns>exe.stat().st_mtime_ns:
        src.write_text(code); fast.compile_mm(src,exe,d)
    return exe
def measure(p,q,homes,quick):
    q.mkdir(parents=True,exist_ok=True)
    exes=[sample((root/'bin').resolve().parent) for root in homes]
    shots=[(i+1,*r) for i,r in enumerate(p['shots']) if not quick or i in (0,5,6)]
    n=240 if quick else 480
    out=[]
    with (q/'pairs.tsv').open('w') as log:
        for j,x,h,sea,title in shots:
            procs=[sp.Popen([exe,'test','1','3840',str(n),'60','0'],cwd=root,env=env(p,CHART_X=x,HOUR=h,SEA=sea,DAY_CYCLE=228 if j==7 else 0),stdin=sp.PIPE,stdout=sp.PIPE,text=True) for root,exe in zip(homes,exes)]
            times=[[],[]]
            try:
                for i in range(n//30):
                    for k in ([0,1] if i%2==0 else [1,0]):
                        r=procs[k];r.stdin.write('x');r.stdin.flush()
                        a=np.fromstring(r.stdout.readline(),sep=' ')
                        assert len(a)==30 and np.all(a>0) and np.isfinite(a).all()
                        times[k].extend(a)
                for r in procs:assert r.wait(timeout=8)==0
            finally:
                for r in procs:
                    if r.poll() is None:r.terminate();r.wait()
            a=np.array(times).T;out.append(a)
            for i,(u,v) in enumerate(a):print(j,i,u,v,sep='\t',file=log)
            print(j,title,np.percentile(a,[50,95,99],axis=0).round(3).tolist(),flush=True)
    metrics=[]
    for title,t in zip([r[4] for r in shots]+['合计'],out+[np.vstack(out)]):
        metrics.append(dict(scene=title,frames=len(t),median=np.median(t,axis=0).round(3).tolist(),p95=np.percentile(t,95,axis=0).round(3).tolist(),p99=np.percentile(t,99,axis=0).round(3).tolist(),peak=t.max(0).round(3).tolist(),late=(t>1000/60).sum(0).tolist(),mean=t.mean(0).round(4).tolist()))
    print(metrics[-1],flush=True)
    write(q/'bench.json',metrics)
    return metrics
def bench(p,q):
    # A cross-city benchmark always compares the same optimized shaders.
    # This alias uses only the P11 *assets*. The pinned executable is untouched.
    target=runtime(p['id'])
    lisbon=OUT/'perf'/'P11'/'fast'
    lisbon.mkdir(parents=True,exist_ok=True)
    for name,directory in [('port',REF/'lisboa'),('bin',fast.build()/'bin'),('model',REF/'model'),('shore',REF/'shore')]:
        link(lisbon/name,directory)
    return measure(p,q,[lisbon,target],False)
if __name__=='__main__':bench(project(sys.argv[1]),QA/sys.argv[1])
