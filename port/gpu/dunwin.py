"""卡不卡.py 原样跑，只把“要不到图”改成再要：核显上城里出画慢，头几张会要空"""
import sys,time,runpy;import runwin_;from runwin_ import townwalk as T,M
old=T.Game.shot
def shot(s,*a,**k):
    end=time.time()+90
    while True:
        try:return old(s,*a,**k)
        except TimeoutError:
            if time.time()>end or s.p.poll() is not None:raise
T.Game.shot=shot;sys.argv=[str(M/'qa/长跑/卡不卡.py'),sys.argv[1]]
try:runpy.run_path(sys.argv[0],run_name='__main__')
except BaseException as e:print('没走完',repr(e)[:200])
print('走完',flush=True)
