"""Offline stereo sampler for the Dustwake propulsion bank. See CREDITS.md."""
import numpy as np, sys,wave
from pathlib import Path
root=Path(sys.argv[1])
out=Path(__file__).resolve().parent.parent/'Content'/'Circuit'
R=48000
N=R*6
t=np.arange(N)/R
hz=np.fft.rfftfreq(N,1/R)
rng=np.random.default_rng(7468)
def read(i):
    a=(root/(str(i)+'.wav')).read_bytes()
    return np.frombuffer(a[a.index(b'data')+8:],dtype='<i2').reshape(-1,2).astype(float)/32768
jet,idle,spool,metal,debris,wreck=map(read,[187708,187734,205581,587443,703247,237375])
def play(a,start,rate):
    at=(start+rate*t)*R
    return np.stack([np.interp(at,np.arange(len(q)),q,left=0,right=0) for q in a.T],axis=1)
def eq(a,lo,hi,level):
    mag=1/np.sqrt((1+(lo/np.maximum(1,hz))**6)*(1+(hz/hi)**6))
    b=np.fft.irfft(np.fft.rfft(a,axis=0)*mag[:,None],axis=0)
    return b*level/max(.0001,np.sqrt(np.mean(b*b)))
def env(a,v):return a*v[:,None]
def swell(d,k=.035):return (1-np.exp(-t/k))*np.exp(-t/d)
def hit(source,start,speed,d,lo,hi,l,k=.006):
    return env(eq(play(source,start,speed),lo,hi,l),swell(d,k))
def loop(src,start,rate,lo,hi,v):
    # Equal-power wrap, alternate takes on left and right for reflected air.
    x=play(src,start,rate);y=play(src,start+6*rate,rate)
    p=np.minimum(1,t/.58)*np.pi*.5
    return eq(env(x,np.sin(p))+env(y,np.cos(p)),lo,hi,v)
def encode(a):
    return np.round(np.tanh(a)*32400).astype('<i2').tobytes()
# Jet light-off, boost tunnel, body contact, heavy crash, touchdown, pass.
burn=hit(jet,5.91,.74,.48,34,290,.66)+hit(jet,5.45,1.12,.94,120,5000,.31,.073)+hit(spool,7,.46,.62,800,5600,.083,.13)
gate=hit(debris,.113,.79,.29,30,380,.37)+hit(jet,5.8,.795,.98,48,880,.49,.064)+hit(jet,4.9,1.65,.87,180,7300,.34,.17)+hit(spool,4,.34,.73,500,3300,.133,.091)
rub=hit(metal,.043,.559,.36,145,7500,.23)+hit(wreck,.412,.87,.26,60,2700,.20)+hit(debris,.143,1.64,.29,44,650,.43)
smash=hit(wreck,.409,.79,.97,56,9300,.249)+hit(metal,.034,.36,.46,82,2200,.163)+hit(debris,.112,.91,.65,37,1500,.394)
land=hit(debris,.145,1.12,.166,32,240,.605)+hit(jet,.3,.49,.29,110,1150,.167)
passby=hit(jet,4.69,1.94,.79,125,8000,.55,.32)+hit(jet,5.41,1.27,.64,44,251,.46,.34)
# Build a six second exhaust take from overlapping windows within the loudest part of the recording.
roar=np.zeros((N,2))
for j in range(10):
    pos=int(N*j/10)
    dur=int(R*1.11)
    a=play(jet,rng.uniform(5.71,7.79),rng.uniform(.69,1.13))[:dur]
    roar[(np.arange(dur)+pos)%N]+=env(a,np.hanning(dur))
roar=eq(roar,36,410,.28)+eq(roar,295,3300,.108)
idlebed=loop(idle,2.33,.58,125,5400,.155)+loop(jet,.21,.53,41,384,.22)
thrust=loop(jet,.01,.55,38,665,.31)+loop(jet,7.65,.9,97,2600,.104)
compressor=loop(spool,2,.37,470,4600,.134)+loop(idle,4.2,.357,200,2245,.158)
with wave.open(str(out/'Ignition.wav'),'wb') as w:
    w.setparams((2,2,R,0,'NONE',''))
    for i,a in enumerate([burn,gate,rub,smash,land,passby,roar,idlebed,thrust,compressor]):
        if i<6:a=env(a,np.clip((3.75-t)*2.,0,1))
        w.writeframes(encode(a))
