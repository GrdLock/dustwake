"""Dustwake / Afterburn. 96 bars, original stereo race cue mastered at 48 kHz."""
import numpy as np
from pathlib import Path
import wave
sr=48000
rng=np.random.default_rng(61429)
beat=19200
pi=np.pi
tau=pi*2
n=beat*4*96
track=np.zeros((n,2),np.float32)
room=np.zeros_like(track)
drums=np.zeros_like(track)
def hz(note):return 440*2**((note-69)/12)
def ts(b):return np.arange(int(beat*b))/sr
def env(t,a,d,r=.07):
    return (1-np.exp(-t/a))*np.exp(-t/d)*np.minimum(1.,(t[-1]-t)/r)
def pan(at,x,v=1,p=0,bus=track):
    k=int(at*beat)%n
    end=min(n-k,len(x))
    for i in range(2):
        g=v*np.sqrt(.5+(i-.5)*p)
        bus[k:k+end,i]+=x[:end]*g
        if end<len(x):bus[:len(x)-end,i]+=x[end:]*g
def noise(t,lo,hi):
    f=np.fft.rfftfreq(t.size,1/sr)
    z=np.fft.rfft(rng.normal(size=t.size))
    out=np.fft.irfft(z*np.minimum(1,(f/lo)**2)/(1+(f/hi)**4),n=len(t))
    return out/out.std()
t=ts(1.3)
kick=np.tanh(1.55*np.sin(tau*(47*t+2.98*(1-np.exp(-t*49))))*np.exp(-9*t)+.25*noise(t,2800,8500)*np.exp(-290*t))*env(t,.0006,.63)
snare=(.51*np.sin(tau*(182*t+.83*(1-np.exp(-t*62))))*np.exp(-16*t)+.28*noise(t,1100,8500)*np.exp(-13*t)+.16*noise(t,370,2400)*np.exp(-8*t))*env(t,.0004,.61)
hat=noise(t,7900,11900)*env(t,.001,.029)
shaker=noise(t,6400,13800)*env(t,.003,.098)
clap=noise(t,1380,5600)*sum(np.exp(-np.maximum(0,t-i)*43)*(t>=i) for i in (0,.014,.026))*.24
t=ts(6)
crash=noise(t,7000,12000)*env(t,.003,.56)
swell=noise(t,1100,9000)*env(t,.02,.48)[::-1]
def bass(at,key,length,v):
    t=ts(length)
    q=hz(key)*tau*t
    grain=np.sin(q+.49*np.sin(2*q))+ .42*np.sin(2*q)+.18*np.sin(3.005*q)+.14*np.sin(5*q)
    z=np.tanh(1.56*grain)*env(t,.003,.31,.026)
    pan(at,z,v)
def arp(at,key,v,p):
    t=ts(1.4);q=tau*hz(key)*t
    a=np.sin(q+1.21*np.sin(2*q)*np.exp(-24*t))+.23*np.sin(3.01*q)+.12*np.sin(4*q)
    pan(at,a*env(t,.0017,.094),v,p,room)
def strings(at,key,length,v,p,brass=False):
    t=ts(length);q=tau*hz(key)*t
    sig=0.
    for k in range(1,9 if brass else 6):
        sig=sig+(np.sin(k*q*(1-.0026)+k*.16*np.sin(t*23))+np.sin(k*q*(1+.0029)+k*.11*np.sin(t*18)))*np.exp(-k*t*(.86 if brass else .14))/k
    pan(at,np.tanh(sig*.78)*env(t,.034 if brass else .25,1.12 if brass else 2.5,.14 if brass else .43),v,p,room)
def hook(at,key,length,v):
    t=ts(length);q=tau*hz(key)*(t-.00032*(1-np.exp(-t*68)))+.055*np.sin(tau*5*t)
    for det,p in ((1,-.33),(.997,.45)):
        s=q*det
        lead=np.sin(s+.49*np.sin(s*2)*np.exp(-4*t))+.24*np.sin(2*s)+.19*np.sin(3*s)+.1*np.sin(5*s)
        pan(at,np.tanh(lead*1.28)*env(t,.012,.55,.065),v,p,room)
roots=[38,38,34,36,38,41,36,33]
mode={38:[0,3,7,14],34:[0,4,7,14],36:[0,4,7,12],41:[0,4,7,14],33:[0,4,7,12]}
pattern=[0,7,12,3,7,14,12,7]
lead=[[(0,74,1.35),(1.5,77,.47),(2,81,.67),(2.75,79,.37),(3.25,77,.8)],[(.25,72,.5),(.96,74,1.6),(3,69,1.1)],[(0,70,1.3),(1.5,74,.44),(2,77,.74),(3,81,.59),(3.66,79,.36)],[(0,76,1.4),(1.5,72,.6),(2.5,69,1.5)]]
for bar in range(96):
    at=bar*4;i=bar%8;group=bar//8
    r=roots[i];chord=mode[r]
    drop=group in (0,4,8)
    main=group in (2,3,6,7,10,11)
    if i==0:
        pan(at,crash,.123,-.25,drums)
        pan(at-6,swell,.079,.35,room)
    if not drop or i>=4:
        hits=([0,1,2,3] if group in (1,2,6,9,10) else [0,.75,2,2.5,3.5] if i%2==0 else [0,1.75,2.5])
        for k in hits:pan(at+k,kick,.73 if k%1==0 else .57,0,drums)
        for k in [1,3]:
            pan(at+k,snare,.84,0,drums);pan(at+k+.018,clap,.39,.28,room)
        if i%2:pan(at+2.75,snare,.17,-.36,drums)
    else:
        pan(at,kick,.68,0,drums)
        pan(at+2,snare,.54,0,room)
    if i==7:
        for k in range(6):pan(at+3.25+k*.125,snare,.14+.042*k,(k-3)/6,drums)
    for j in range(16):
        if drop and j%2==1:continue
        pan(at+j*.25+.009*(j%2),shaker if j%4==2 else hat,.036 if j%2 else .068,(.4 if j%2 else -.38),drums)
    for j in range(4):
        strings(at+.015*j,r+12+chord[j],5.1,.105 if drop else .066,[-.31,.6,-.7,.28][j])
    for j in range(8):
        if j%2==0 or not drop:
            arp(at+j*.5,r+24+[chord[0],chord[2],12,chord[1],chord[2],chord[3],12,chord[2]][j],.099 if main else .138,.52*np.sin(j*2.1))
    if not drop:
        for j,d in enumerate([0,.5,.75,1.25,1.5,1.75,2,2.5,2.75,3.25,3.5,3.75]):
            bass(at+d,r+(12 if j in (2,8) else 7 if j==11 and i%2 else 0),.46 if j in (0,3,6,9) else .23,.34 if j in (0,6) else .26)
        if not main or i%4==0:
            for k in (0,7,12,15 if r==38 else 16):
                strings(at,r+k,1.86,.129,(k-6)*.056,True)
    else:
        bass(at,r,3.8,.43)
        for j in (1.5,2.75,3.5):bass(at+j,r+12,.5,.17)
    if main:
        for start,note,length in lead[i%4]:
            key=note if i<4 else note-12
            hook(at+start,key,length,.129)
            if group in (7,11):hook(at+start,key+7,length,.042)
    if group in (5,9):
        for j in (0,1.5,2.75):
            for k in [0,7,12]:strings(at+j,r+12+k,.77,.096,(-.4 if k==7 else .27),True)
# Alternating eighth-note echoes plus a short stereo early reflection field
for delay,gain in ((.75,.25),(1.5,.11),(2.25,.054),(.092,.085),(.145,.071),(.21,.06),(.32,.04)):
    track+=np.roll(room[:,::-1],round(beat*delay),axis=0)*gain
track+=room
for i in range(96*4):
    start=i*beat
    track[start:start+beat]*=(1-.4*np.exp(-np.arange(beat)/3950))[:,None]
track+=drums
track=np.tanh(track*1.39)*.92
out=Path(__file__).resolve().parent.parent/'Content'/'Circuit'/'Afterburn.wav'
with wave.open(str(out),'wb') as w:
    w.setparams((2,2,sr,0,'NONE',''))
    w.writeframes((track*32767).astype('<i2').tobytes())
print(out,len(track)/sr,np.max(np.abs(track)),np.sqrt(np.mean(track**2)))
