"""Build the offline Foley bank. Only this bake needs ffmpeg or scipy."""
from pathlib import Path
import struct, subprocess as sp, numpy as np
from scipy import signal as sig
from functools import lru_cache
root=Path(__file__).resolve().parent
fs=44100
rng=np.random.default_rng(1656)
@lru_cache(None)
def raw(k):
 return np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',root/'recordings56'/f'{k}.mp3','-ac','2','-ar',str(fs),'-f','f32le','-']),'<f4').reshape(-1,2).astype(float)
def norm(y):
 return y/max(1.e-7,max(abs(y)))
def band(x,lo,hi):
 return sig.sosfilt(sig.butter(2,[lo,hi],btype='bandpass',fs=fs,output='sos'),x)
def cut(k,a,b,s=1.,lo=43,hi=14000,fade=.08,ch=None):
 x=raw(k)[round(fs*a):round(fs*b)]
 x=x.mean(1) if ch is None else x[:,ch]
 y=norm(band(sig.resample_poly(x,100,round(100*s)),lo,hi))
 t=np.arange(len(y))/fs
 return y*np.minimum(1,t/.001)*np.clip((t[-1]-t)/fade,0,1)
def stack(*layers):
 n=max(round(t*fs)+len(y) for t,g,y in layers)
 out=np.zeros(n)
 for t,g,y in layers:
  start=round(t*fs);out[start:start+len(y)]+=y*g
 return out
def dust(sec,lo,hi):
 x=band(rng.normal(size=round(fs*sec)),lo,hi)
 return x/(np.std(x)*3.5)
def body(f,decay):
 t=np.arange(fs*2)/fs
 return (np.sin(2*np.pi*(t*f+1.33*(1-np.exp(-50*t))))+.45*np.sin(2*np.pi*t*f*2.07))*np.exp(-decay*t)*(1-np.exp(-450*t))
clips=[]
def store(name,y,rms=.19):
 # Keep the crest intact. Scale using the loudest 60 ms of the sample.
 w=2646
 power=np.cumsum(y*y)
 peak=np.sqrt(np.max(power[w:]-power[:-w])/w)
 x=y*min(.93/max(abs(y)),rms/peak)
 clips.append(x)
 print(len(clips)-1,name,round(len(x)/fs,2),round(max(abs(x)),3))
def loop(k,start,length,ch,lo,hi):
 y=cut(k,start,start+length+1,1,lo,hi,.06,ch)
 n=round(length*fs);assert len(y)>=n+fs
 u=np.arange(fs)*np.pi/(2*fs)
 y[:fs]=y[:fs]*np.sin(u)+y[n:n+fs]*np.cos(u)
 return y[:n]
# Stereo water, two independent firebeds, then low canvas/air movement.
for j in range(2):store('bow',loop(360630,3,26,j,70,11300),.19)
for j in range(2):store('embers',loop(508110,1+j*11,10+j,j,120,9300),.23)
t=np.arange(fs*18)/fs
wind=(dust(18,89,490)+.35*dust(18,570,1480))*(.64+.15*np.sin(t*2*np.pi*3/17)+.17*np.sin(t*2*np.pi*5/17))
u=np.arange(fs)*np.pi/(2*fs);wind[:fs]=wind[:fs]*np.sin(u)+wind[-fs:]*np.cos(u)
store('wind',wind[:-fs],.23)
# Keep only the clean first report. The later take contains voices.
for j,s in enumerate([.87,1.05,.95,1.12]):
 muzzle=cut(187767,.145,.88,s,53,10700,.36)
 air=cut(621003,0,1.45,1.14-.08*j,60,6100,.39)
 t=np.arange(len(muzzle))/fs
 shell=stack((0,.77,muzzle*np.exp(-3.1*t)),(.009,.61,air),(.004,.57,body(48+4*j,9)),(.074,.21,cut(794523,0,.51,.55,130,3000)))
 store('vent',shell,.32)
store('open air return',stack((0,.84,cut(187767,.32,3.35,.88,50,3900,.87)),(.105,.54,cut(591999,.24,4.7,1.23,46,490,.99))),.22)
for j,s in enumerate([.86,1.21,.74,1.06]):
 impact=cut(723974,.061,.62,s,92,4500,.25)
 wood=cut(794523,0,.69,1.62-s*.66,95,11300,.21)
 chips=cut(400638,[1.11,3.81,5.94,11.12][j],[1.62,4.48,6.62,11.84][j],s*.81,250,11200)
 store('oak',stack((0,.81,wood),(.013,.44,impact),(.027,.29,chips),(0,.39,body(82+j*9,15))),.25)
store('chain',stack((0,.76,cut(400638,11.13,11.84,1.18)),(.015,.58,cut(794523,0,.58,1.46,320,9800)),(.062,.16,cut(456814,.59,1.02,1.42,390,4100))),.235)
store('frame',stack((0,.92,cut(723974,.068,1.1,.67,60,1400)),(.01,.59,body(59,6.8)),(.12,.31,cut(456814,.25,1.76,.76,58,1200))),.23)
store('splash',cut(583348,0,2.85,1.07,70,9000),.24)
store('spar slap',stack((0,1.,cut(442773,0,2.13,.86)),(.39,.75,cut(436792,.045,1.7,.71)),(.024,.39,body(64,8))),.26)
store('mast',stack((0,.55,cut(456814,1.19,2.17,.72)),(.064,.77,cut(794523,0,.88,.68)),(.16,.87,cut(723974,.07,1.1,.78)),(.39,.41,cut(400638,11.1,13,.8))),.27)
store('creak',cut(456814,0,1.94,.84,64,2800,.32),.26)
store('hull split',stack((0,.6,cut(456814,.14,1.82,.61)),(.03,.64,cut(794523,0,.88,.59)),(.28,.85,cut(723974,.065,1,.56)),(.44,.34,cut(400638,5.8,8,.66))),.27)
store('founder',stack((0,.38,cut(591999,.54,8.7,1,32,177,1.6)),(.35,.59,cut(456814,0,1.9,.53)),(1.74,.81,cut(442773,.15,2.09,.55)),(3.68,.53,cut(436792,.01,1.73,.46)),(4.5,.71,cut(583348,.2,2.84,.61))),.26)
store('vent blast',stack((0,.91,cut(187767,.148,1.2,.88,46,7600,.39)),(.025,.73,cut(723974,.062,1.,.97)),(.07,.57,body(51,5.4))),.33)
store('deck eruption',stack((0,.7,cut(591999,0,5.1,1.12,36,2500,1.7)),(0,.81,cut(621003,0,2.,.81)),(.037,.95,cut(794523,0,.88,.63)),(.15,.41,cut(400638,3.82,5.59,.72))),.31)
store('prime',cut(508110,14.39,14.83,.99,201,8400,.04),.19)
store('water on coals',stack((0,.63,cut(436792,.21,1.67,1.26,520,11200)),(.011,.62,cut(508110,13.67,14.68,1.29,340,8600)),(0,.88,dust(1.6,1600,9400)*np.exp(-np.arange(round(fs*1.6))/fs*2.82))),.20)
store('sail split',cut(400638,1.67,3.29,1.33,200,11900,.29),.19)
t=np.arange(int(.52*fs))/fs
fly=dust(.52,170,2100)+.38*dust(.52,1740,4000)
store('shot flyby',fly*np.exp(-82*(t-.31)**2),.25)
assert len(clips)==28
with (root/'duel56.pcm').open('wb') as f:
 f.write(struct.pack('<III',0x53454138,fs,len(clips)))
 for c in clips:
  f.write(struct.pack('<I',len(c)));f.write(np.rint(c*32767).astype('<i2').tobytes())
