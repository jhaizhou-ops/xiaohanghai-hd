"""给海战声音库 duel57.pcm 接上拼刀的三条：52 磕刀（原作 3 号音效，原程序判混战时放的就是它）、53 金铁声、54 喊杀。
重跑不会重复接：先截回前 52 条。出处：原作 SFX 包；344 Audio《Historical Weapons Vol. 2》Sword Slide Cuts；344 Audio《Anime Fight Voices Vol. 1》两条男声（都来自 Sonniss GDC 2026，可免费用进游戏）。"""
import struct,subprocess as sp,sys
from pathlib import Path
import numpy as np
M=Path(__file__).resolve().parent;sys.path.insert(0,str(M.parent/'coasts/sailing/sounds'));import bake
FS=44100;KEEP=52
def read(f):return np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',str(f),'-ac','1','-ar',str(FS),'-f','f32le','-']),'<f4').astype(float)
def entry(number):
    """编号对到 SFX 包里第几条：主程序 0x41ccd4 起每 12 字节一行，行号是编号加 26，第三个数是条目标识（见 sounds/README.md）"""
    g=(bake.here.parents[3]/'build/patched_v131072/main.patched.bin').read_bytes();key=struct.unpack_from('<I',g,0x41ccd4+12*(number+26)+8)[0]
    with bake.rom.open('rb') as f:
        _,idx,size,n=struct.unpack('<8sQQQ',f.read(32));f.seek(idx);t=f.read(size)
        for off,length,s,l,_ in struct.iter_unpack('<QQIHH',t[:24*n]):
            if t[24*n+s:24*n+s+l]==b'SFX.ktsl2asbin':f.seek(off);d=f.read(length)
    st=bake.bank(b'SFX');ids=[];x=64
    while x+8<=len(st) and struct.unpack_from('<I',st,x+4)[0]:ids.append(struct.unpack_from('<I',st,x+8)[0]);x+=struct.unpack_from('<I',st,x+4)[0]
    i=d.index(struct.pack('<I',key));look=d[i:i+4096]                             # 条目后面跟着它用的录音标识
    hit=[(look.index(struct.pack('<I',q)),k) for k,q in enumerate(ids) if struct.pack('<I',q) in look];return min(hit)[1],len(ids)
def fit(v,peak):v=v-v.mean();return v/abs(v).max()*peak
def ring():
    """刀剑录音里最脆的一下，前后收干净"""
    v=read(next(Path('音效库/sonniss/raw').glob('344 Audio - Historical Weapons Vol. 2/WEAPSwrd*')));w=441;e=np.sqrt(np.convolve(v**2,np.ones(w)/w,'same'));up=e[w:]/(e[:-w]+.004);i=int(np.argmax(up*np.sqrt(e[w:])))
    c=v[max(0,i-200):i-200+int(FS*.62)].copy();k=np.arange(len(c))/FS;return fit(c*np.clip(k/.002,0,1)*np.clip((.62-k)/.25,0,1),.78)
def roar(sec=2.3):
    """两条真人喊声错开时间、换高低叠成一船人的喊杀"""
    r=np.random.default_rng(4);src=[fit(read(next(Path('音效库/sonniss/raw').glob(p))),1) for p in('344 Audio - Anime Fight Voices Vol. 1/*Active Yell 19*',"344 Audio - Anime Fight Voices Vol. 1/*Ai yah*")]
    out=np.zeros(int(FS*sec))
    for i in range(46):
        v=src[i%2 if i%5 else 0];p=r.uniform(.62,1.02);w=np.interp(np.arange(0,len(v)-1,p),np.arange(len(v)),v);a=int(FS*(r.beta(1.4,2.4)*(sec-.95)));w=w[:len(out)-a]*r.uniform(.25,1);out[a:a+len(w)]+=w
    k=np.arange(len(out))/FS;return fit(out*np.clip(k/.03,0,1)*np.clip((sec-k)/.5,0,1),.80)
if __name__=='__main__':
    k,n=entry(3);print('原作 3 号音效是 SFX 包第',k,'条，共',n);k10,_=entry(10);assert k10==10,k10       # 10 号是金币，战报里核过
    a=bake.game(k).mean(1);t=np.arange(0,len(a)-1,48000/FS);clash=fit(np.interp(t,np.arange(len(a)),a),.82)
    steel=ring();clips=[clash,steel,roar()]
    b=(M/'duel57.pcm').read_bytes();magic,hz,_=struct.unpack_from('<3I',b);o=12
    for _ in range(KEEP):o+=4+2*struct.unpack_from('<I',b,o)[0]
    body=b[12:o]
    for c in clips:
        c=np.concatenate([c,np.zeros(max(0,1100-len(c)))]);body+=struct.pack('<I',len(c))+np.round(c*32767).astype('<i2').tobytes();print('%.2f 秒 峰 %.2f 均方根 %.3f'%(len(c)/FS,abs(c).max(),(c**2).mean()**.5))
    (M/'duel57.pcm').write_bytes(struct.pack('<3I',magic,hz,KEEP+len(clips))+body)
