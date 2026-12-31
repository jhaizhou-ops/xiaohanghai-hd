"""Small original one-shot samples shared by the game and the phone reel."""
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io.wavfile import write
root=Path(__file__).resolve().parent
rng=np.random.default_rng(1588)
fs=44100
def band(t,lo,hi):
    a=signal.sosfilt(signal.butter(3,[lo,hi],fs=fs,btype='bandpass',output='sos'),rng.normal(size=len(t)))
    return a/max(1.e-6,np.std(a))
def put(x,y,t):
    offset=int(fs*t);n=min(len(x)-offset,len(y))
    x[offset:offset+n]+=y[:n]
def save(name,x):
    x=np.tanh(x/(2.8*np.std(x)+.001)*.65)
    x[-1000:]*=np.linspace(1,0,1000)
    write(root/(name+'50.wav'),fs,(x*27500).astype('i2'))
for enemy in [False,True]:
    sound=np.zeros(3*fs)
    for i in range(9 if enemy else 12):
        t=np.arange(fs*2)/fs
        pitch=rng.uniform(.83,1.1)*(1.2 if enemy else 1.)
        pulse=np.sin(2*np.pi*pitch*(t*43+.8*(1-np.exp(-117*t))))*np.exp(-13*t)
        boom=band(t,38,140)*np.exp(-7*t)*.68+band(t,145,470)*np.exp(-13*t)*.46
        crack=band(t,500,5500)*np.exp(-52*t)*.44+band(t,290,2000)*np.exp(-10*t)*.14
        dry=(pulse*1.19+boom+crack+.52*band(t,32,88)*np.exp(-4.3*t))*(1-np.exp(-2400*t))
        off=i*(.062 if enemy else .049)
        put(sound,dry*(1.1 if i==0 else rng.uniform(.38,.75)),off)
        put(sound,.24*dry,off+.13+rng.random()*.12)
        put(sound,.08*dry,off+.52+rng.random()*.31)
    save('reply' if enemy else 'salvo',sound)
for typ in ['timber','spray']:
    sound=np.zeros(2*fs)
    for i in range(14):
        t=np.arange(fs)/fs
        dt=i*.039+rng.random()*.025
        if typ=='timber':
            a=rng.uniform(105,211)
            wave=np.sin(2*np.pi*a*t)*np.exp(-27*t)+band(t,95,512)*np.exp(-19*t)+.76*band(t,1000,7500)*np.exp(-71*t)
        else:wave=(band(t,250,680)*.46+band(t,760,6000)*.39)*np.exp(-7*t)
        put(sound,wave*(1-np.exp(-1600*t))*rng.uniform(.35,.97),dt)
    save(typ,sound)

# Mast failure. Flexing fibres give way in a cluster, then the yard hits water.
t=np.arange(3*fs)/fs
fracture=band(t,60,330)*np.exp(-2.9*t)*.24
for j in range(25):
    u=t[:fs]
    freq=rng.uniform(172,721)
    grit=band(u,340,6500)*np.exp(-73*u)
    snap=.88*np.sin(2*np.pi*freq*(u-.06*u*u))*np.exp(-41*u)
    put(fracture,(grit+snap)*rng.uniform(.47,1.3),rng.exponential(.21)%1.)
fracture+=.10*band(t,210,1300)*np.exp(-11*(t-.78)**2)
save('timbersnap',fracture)
t=np.arange(9*fs)/fs
surge=band(t,38,163)*.48+band(t,230,2300)*.32
surge*=np.exp(-.24*(t-4.36)**2)
for j in range(8):
    a=rng.uniform(.32,5.72)
    surge+=np.sin(2*np.pi*(rng.uniform(85,142)*t+2.1*np.sin(3.18*t)))*np.exp(-16*(t-a)**2)*.28
save('founder',surge)
# A broad slap builds along a sweeping spar, then breaks into fine spray.
t=np.arange(2*fs)/fs
slap=band(t,45,145)*np.exp(-6.7*t)*1.17+band(t,185,680)*np.exp(-3.9*t)*.84
slap+=band(t,740,7100)*(.24*np.exp(-1.95*t)+.11*np.exp(-19*(t-.4)**2))
slap*=1-np.exp(-180*t)
for i in range(16):
    u=t[:fs];f=rng.uniform(270,1100)
    put(slap,.16*np.sin(2*np.pi*f*(u+u*u*1.5))*np.exp(-20*u),rng.uniform(.12,.65))
save('sparwash',slap)
# The keel lets go with successive low knocks and shorter fibre splits.
groan=band(t,42,111)*np.exp(-1.95*t)*.43
for i in range(21):
    u=t[:fs];b=rng.uniform(42,115)
    note=(np.sin(2*np.pi*b*(u+.014*np.sin(u*14)))+.32*band(u,220,1500))*np.exp(-10*u)
    put(groan,note*rng.uniform(.24,.79),rng.uniform(.03,1.02))
save('keel',groan)

# Single projectiles. A short, different split per strike leaves room for
# the next ball. Only the first hull strike excites the deeper frame.
for j in range(4):
    t=np.arange(round(fs*.177))/fs
    f=[154,217,132,184][j]
    x=(np.sin(2*np.pi*(f*t+.44*(1-np.exp(-172*t))))+.62*band(t,140,680))*np.exp(-37*t)
    x+=.85*band(t,620,5090)*np.exp(-141*t)
    for _ in range(6):
        u=t[:2205]
        splinter=band(u,890,7900)+.63*np.sin(2*np.pi*rng.uniform(500,1350)*u)
        put(x,splinter*np.exp(-171*u)*rng.uniform(.12,.54),rng.uniform(.004,.068))
    save('plank'+str(j),x*(1-np.exp(-4800*t)))
for j in range(3):
    t=np.arange(round(fs*.145))/fs
    f=[410,583,312][j]
    x=.84*band(t,570,7400)*np.exp(-76*t)+.42*band(t,189,615)*np.exp(-35*t)
    x+=.46*np.sin(2*np.pi*f*(t+.016*(1-np.exp(-42*t))))*np.exp(-36*t)
    for i in range(8):
        u=t[:1600]
        put(x,.43*band(u,1650,8000)*np.exp(-235*u),.005+i*rng.uniform(.005,.011))
    save('cord'+str(j),x*(1-np.exp(-3500*t)))
t=np.arange(round(fs*.61))/fs
thud=np.sin(2*np.pi*(61*t+.94*(1-np.exp(-66*t))))+.66*band(t,62,171)+.32*band(t,175,404)
save('frame',thud*np.exp(-9*t)*(1-np.exp(-290*t)))
t=np.arange(round(fs*.89))/fs
steam=.72*band(t,340,1480)*np.exp(-13*t)
steam+=band(t,1960,9630)*(1-np.exp(-24*t))*np.exp(-4.8*t)*(.68+.08*np.sin(52*t))
save('steam',steam*(1-np.exp(-120*t)))

# Three original cues. Crackling line fibres above deck, a muffled
# warning from the ports, and two overlapping body/air pulses.
rng=np.random.default_rng(54087)
t=np.arange(round(1.56*fs))/fs
rattle=band(t,770,6100)*.069*np.exp(-3*t)
for j in range(31):
    u=t[:4200]
    split=(band(u,860,7900)+.51*band(u,247,870))*np.exp(-rng.uniform(38,160)*u)
    put(rattle,split*rng.uniform(.14,.73),rng.uniform(.01,1.3))
save('singe',rattle)
t=np.arange(round(.43*fs))/fs
hiss=(.53*band(t,127,430)+.25*band(t,1100,3100)+.28*band(t,65,110))*np.exp(3.6*(t-.43))
save('prime',hiss*(1-np.exp(-70*t)))
t=np.arange(round(fs*2.82))/fs
event=np.zeros_like(t)
for delay,strength,damping in [(0,1,1),(.13,.85,.78),(.26,.19,.72),(.46,.13,.55)]:
    sub=np.sin(2*np.pi*(44*t+1.9*(1-np.exp(-43*t))))
    body=sub*.93+band(t,48,162)*.84+band(t,145,382)*.47
    edge=band(t,440,4500)*.44+band(t,2910,9210)*.31
    rumble=band(t,37,138)*.47+band(t,164,433)*.24
    x=(body*np.exp(-7*damping*t)+edge*np.exp(-43*t)+rumble*np.exp(-2.42*damping*t))
    put(event,x*strength*(1-np.exp(-3200*t)),delay)
for i in range(19):
    u=t[:8300]; f=rng.uniform(171,730)
    put(event,(.54*band(u,1100,6100)+np.sin(2*np.pi*f*u))*np.exp(-41*u)*rng.uniform(.14,.54),rng.uniform(.02,.85))
save('burst',event)
