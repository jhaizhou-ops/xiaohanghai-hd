"""战报的声音，写到 ../assets/report/。号角、金币和战败的乐句取自本机游戏包，纸声和火漆声剪自 recordings/。
只剪、滤掉低频手噪、调响度，不合成。出处见 README.md。"""
import ctypes as C,struct,subprocess as sp,sys,wave
from ctypes.util import find_library
from pathlib import Path
import numpy as np
from scipy import signal as sig
here=Path(__file__).resolve().parent;out=here.parent/'assets/report';fs=48000
rom=here.parents[3]/'build/extract/v131072/RomFS.img'
def bank(pack):
    with rom.open('rb') as f:
        _,idx,size,n=struct.unpack('<8sQQQ',f.read(32));f.seek(idx);t=f.read(size)
        for off,length,s,l,_ in struct.iter_unpack('<QQIHH',t[:24*n]):
            if t[24*n+s:24*n+s+l]==pack+b'.ktsl2stbin':f.seek(off);return f.read(length)
def game(want,pack=b'SFX'):
    """包里第 want 条，Opus 解成立体声。"""
    opus=C.CDLL(find_library('opus') or '/opt/homebrew/lib/libopus.dylib')
    opus.opus_decoder_create.argtypes=[C.c_int,C.c_int,C.POINTER(C.c_int)];opus.opus_decoder_create.restype=C.c_void_p
    opus.opus_decode_float.argtypes=[C.c_void_p,C.c_char_p,C.c_int,C.c_void_p,C.c_int,C.c_int]
    d=bank(pack);x=64
    for _ in range(want):x+=struct.unpack_from('<I',d,x+4)[0]
    p=x+struct.unpack_from('<I',d,x+12)[0];assert d[p:p+4]==b'KTSS' and d[p+32]==9
    ch=d[p+41];rate,n=struct.unpack_from('<2I',d,p+44);o,_,_,cnt,stride,fr,_,delay=struct.unpack_from('<4IHHIH',d,p+64);assert rate==fs
    h=opus.opus_decoder_create(rate,ch,C.byref(C.c_int()));raw=np.zeros((cnt*fr,ch),np.float32)
    for j in range(cnt):
        a=p+o+j*stride;l=struct.unpack_from('>I',d,a)[0];assert opus.opus_decode_float(h,d[a+8:a+8+l],l,raw.ctypes.data+j*fr*ch*4,fr,0)==fr
    return np.repeat(raw[delay:delay+n],2//ch,1).astype(float)
def tape(name,a,b,low):
    v=np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',here/'recordings'/name,'-ac','2','-ar',str(fs),'-f','f32le','-']),'<f4').reshape(-1,2).astype(float)
    v=sig.sosfiltfilt(sig.butter(2,low,'highpass',fs=fs,output='sos'),v,axis=0);return v[round(a*fs):round(b*fs)].copy()
def edge(v,i,o):
    k=np.arange(len(v))/fs;return v*(np.clip(k/i,0,1)*np.clip((k[-1]-k)/o,0,1))[:,None]
def loud(v):
    """最响 60 毫秒的均方根，dB。"""
    p=np.cumsum((v**2).mean(1));w=2880;return 10*np.log10((p[w:]-p[:-w]).max()/w)
made={ # 名: 声音, 最响处 dB
 'sheet':(edge(tape('slow-page-turns-6.wav',.55,1.42,90),.03,.12),-22),
 'horn':(game(42),-15),
 'loss':(game(31,b'bgm'),-17),   # 试听目录的 BGM_32：目录从 1 数，包里从 0 数
 'done':(game(24,b'bgm'),-20),   # 试听目录的 BGM_25：三个往上走的和弦，C、D、E
 'lay':(edge(tape('slow-page-turns-6.wav',2.66,3.16,90),.01,.15),-32),
 'coin':(game(10),-20),
 'seal':(edge(tape('pile-of-books-8.wav',.84,1.24,70),.01,.15),-14),
 'fold':(edge(tape('slow-page-turns-6.wav',4.08,4.66,90),.01,.2),-24)}
if __name__=='__main__':
    out.mkdir(exist_ok=True)
    for name in sys.argv[1:] or made:                       # 只出点名的几条，别的不重写
        v,db=made[name]
        v=v*10**((db-loud(v))/20);top=abs(v).max();assert top<.98,(name,top)
        with wave.open(str(out/f'{name}.wav'),'wb') as w:w.setparams((2,2,fs,0,'NONE',''));w.writeframes(np.round(v*32767).astype('<i2').tobytes())
        q=(v**2).mean(1);print(f'{name:6}{len(v)/fs:5.2f} 秒  峰 {top:.2f}  最响在 {np.argmax(np.convolve(q,np.ones(480),"same"))/fs:.2f} 秒')
