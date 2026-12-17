"""Deterministic seamless procedural PBR map authoring. Requires NumPy and Pillow."""
from pathlib import Path
import numpy as np
from PIL import Image
out=Path(__file__).resolve().parent/'Maps'
out.mkdir(exist_ok=True)
rng=np.random.default_rng(23449)
N=1024
y,x=np.mgrid[0:N,0:N].astype('f')/N
def noise(w,h=None):
    h=h or w
    a=rng.normal(size=(h,w)).astype('f')
    u=x*w; v=y*h
    i=u.astype(int); j=v.astype(int); u-=i; v-=j
    u=u*u*(3-2*u);v=v*v*(3-2*v)
    return (a[j,i]*(1-u)+a[j,(i+1)%w]*u)*(1-v)+(a[(j+1)%h,i]*(1-u)+a[(j+1)%h,(i+1)%w]*u)*v
def save(name,a):
    Image.fromarray((np.clip(a,0,1)*255).astype('uint8')).save(out/(name+'.png'))
def surface(name,h,col,power):
    nx=(np.roll(h,1,1)-np.roll(h,-1,1))*power
    ny=(np.roll(h,-1,0)-np.roll(h,1,0))*power
    n=np.stack((nx,ny,np.ones_like(h)),axis=2)
    n/=np.linalg.norm(n,axis=2,keepdims=True)
    save(name+'N',n*.5+.5)
    save(name,np.stack([col]*3,2))
a,b,c,d=noise(4),noise(16),noise(96),noise(512)
grit=noise(1024)
ripples=np.sin(np.pi*2*(y*19+x*4+.48*a+.17*b))
pebble=np.maximum(c+.25*d-1.32,0)
h=.38*a+.15*b+.18*ripples+.12*c+.24*pebble+.038*d+.027*grit
surface('Dune',h,.86+.041*h+.037*d+.03*grit-.09*pebble,1.3)
strata=noise(3,140)+.39*noise(4,400)
bands=np.cos(6.28*(17*y+.31*a+.098*b))
cleft=np.clip((abs(noise(14,7)+.17*noise(50,28)+.04*d)-.045)*12,0,1)
h=.67*a+.29*b+.105*c+.052*d+.18*strata+.17*bands+.41*cleft
surface('Mesa',h,.74+.085*h+.028*strata+.075*cleft+.05*d,1.5)
for name,amt in [('Alloy',1),('Enamel',.44)]:
    groove=np.minimum(abs((x*4)%1-.5),abs((y*4)%1-.5))<.006
    wear=np.maximum(noise(7,340)+.45*d-1.46,0)*amt
    h=-.051*wear-.07*groove+.004*grit+.007*c
    surface(name,h,.94-.098*wear-.22*groove+.021*grit+.019*b,2.)
r=np.hypot(x-.5,y-.5)
save('Plume',np.maximum(1-r*2,0)**1.65*np.clip(.66+.24*a+.15*b+.075*c,0,1))
