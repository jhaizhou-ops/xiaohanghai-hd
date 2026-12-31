"""平常航行的海声，写到 ../assets/afloat.pack。全是真录音，只剪、滤、接头、调响度。出处见 README.md。在 main/coasts/sailing/sounds 里跑：
  ../../../../.venv/bin/python sea.py [Sonniss 原件目录]
次序照 murmur.h 的 MM_…：船头浪、拍岸、风三条循环，三声船身吱呀，四声海鸥。24 kHz 单声道 16 位；开头是各条多长。"""
import subprocess as sp,sys
from pathlib import Path
import numpy as np
from scipy import signal as sig
import bake
sys.path.insert(0,str(bake.here.parents[2]/'pack'));import box
F=24000;raw=Path(sys.argv[1] if len(sys.argv)>1 else '音效库/sonniss/raw');old=bake.here.parents[2]/'model/recordings56'
def tape(p,a,n,lo,hi=11300):
    """从第 a 秒取 n 秒，滤掉低频轰和用不着的高频。前后各多取一秒，滤波的起头不留在里面。"""
    v=np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',str(p),'-ac','1','-ar',str(F),'-f','f32le','-']),'<f4').astype(float)
    k=round((a-1)*F) if a>=1 else 0;w=v[k:round((a+n+1)*F)];w=sig.sosfiltfilt(sig.butter(3,[lo,hi],'bandpass',fs=F,output='sos'),w);s=round(a*F)-k;return w[s:s+round(n*F)].copy()
def loop(v,over):
    """尾巴叠到头上。两段不相干，按等功率叠，响度不塌也不鼓。"""
    w=round(over*F);n=len(v)-w;t=np.sin(np.linspace(0,np.pi/2,w));o=v[:n].copy();o[:w]=o[:w]*t+v[n:]*t[::-1];return o
def even(v,sec,most):
    """把慢的起伏压平一些，剩下的起伏由程序照海况给：响度按 sec 秒的均方根拉到一样，最多补 most 倍。绕着圈算，接头不受影响。"""
    n=len(v);w=round(sec*F);e=np.convolve(np.concatenate([v[-w:],v,v[:w]])**2,np.hanning(2*w+1)/np.hanning(2*w+1).sum(),'same')[w:w+n];e=np.sqrt(e);return v*np.clip(np.sqrt(np.mean(v**2))/e,1/most,most)
def rms(v,db):v=v*10**(db/20)/np.sqrt(np.mean(v**2));return v
def one(v,i,o,db):
    k=np.arange(len(v))/F;v=v*np.clip(k/i,0,1)*np.clip((k[-1]-k)/o,0,1);return v*10**((db-10*np.log10(np.convolve(v**2,np.ones(1440)/1440,'valid').max()))/20)
norway=raw/'Just Sound Effects - Rocky Coast of Norway/WATRWave_Medium Waves at Pebble Beach_JSE_RCoN_Stereo.wav'
storm=raw/'344 Audio - Extreme Winds Vol. 1/WINDDsgn_EXT, Eye Of The Storm_344 Audio_Extreme Winds Vol 1.wav'
gull=sig.resample_poly(bake.game(34).mean(1),1,2);gull=sig.sosfiltfilt(sig.butter(6,950,'highpass',fs=F,output='sos'),gull)
def calls():
    # 录音里两只对叫，底下有一层浪：切掉 950 赫以下，再按频谱把那层沙沙声减掉，只留叫声的谐音
    f,t,S=sig.stft(gull,F,nperseg=1024,noverlap=768);A=abs(S);floor=np.percentile(A,35,axis=1)[:,None];near=sig.medfilt2d(A,(31,1));g=np.clip((A-1.7*np.maximum(near,floor))/(A+1e-12),.02,1);_,v=sig.istft(S*g,F,nperseg=1024,noverlap=768)
    return [one(v[round(a*F):round(b*F)].copy(),.02,.09,-20) for a,b in((.13,.52),(.80,1.04),(1.33,1.82),(3.15,3.52))]
def made():
    bow=rms(loop(even(tape(old/'360630.mp3',3,27.5,90),1.5,1.6),1.5),-23)
    surf=rms(loop(tape(norway,33.2,29.5,110),1.5),-23)
    wind=rms(loop(even(tape(storm,60,25,70,6000),2.,1.5),2.),-23)
    creak=[one(tape(old/'456814.mp3',a,n,85,5200),.05,.35,-20) for a,n in((0,.95),(.62,.9),(1.15,.98))]
    return dict(zip(('船头浪','拍岸','风','吱呀一','吱呀二','吱呀三','海鸥一','海鸥二','海鸥三','海鸥四'),[bow,surf,wind,*creak,*calls()]))
if __name__=='__main__':
    m=made();p=[]
    for n,v in m.items():
        top=abs(v).max();v=v*min(1,.98/top);p.append(np.round(v*32767).astype('<i2'));print(f'{n} {len(v)/F:.2f} 秒 峰 {top:.2f} 接头 {abs(v[0]-v[-1]):.3f}')
    b=np.array([len(x) for x in p],'<u4').tobytes()+b''.join(x.tobytes() for x in p);out=bake.here.parent/'assets/afloat.pack'
    print(out.name,box.write(out,box.BYTES,0,0,[(0,0,0,0,0,b)])//1024,'KB，解开',len(b)//1024,'KB')
