"""Generate worn vehicle paint, milled titanium, joint normals and a soft dust sprite."""
from pathlib import Path
import numpy as np, cv2, zlib
out=Path(__file__).resolve().parent.parent/'Content'/'Circuit'
rng=np.random.default_rng(7320)
N=2048
y,x=np.mgrid[0:N,0:N].astype('f')/N
clip=lambda a:np.clip(a,0,1)
def n(w,h=None):
    return cv2.remap(rng.standard_normal((h or w,w)).astype('f'),x*w,y*(h or w),cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
def save(name,B,G,R):
    pixels=np.empty((N,N,4),np.uint8)
    pixels[:,:,3]=255
    for k,v in enumerate([B,G,R]):
        pixels[:,:,k]=np.rint(clip(v)*255)
    (out/(name+'.dwmap')).write_bytes(zlib.compress(pixels.tobytes(),2))
def pbr(name,h,a,patina):
    u=(np.roll(h,1,1)-np.roll(h,-1,1))
    v=(np.roll(h,-1,0)-np.roll(h,1,0))
    z=1/np.sqrt(1+u*u+v*v)
    save(name+'N',z*.5+.5,v*z*.5+.5,u*z*.5+.5)
    save(name,a-.115*patina,a-.019*patina,a+.034*patina)
def line(v,m,d):return clip(1.5-abs((v*m+.5)%1-.5)*N/(m*d))
def mark(v):return abs(v-np.round(v))
smoke=n(6)+.55*n(16)+.34*n(34)+.16*n(121)+.07*n(517)
grit=n(N)
for metal in [True,False]:
    M=5 if metal else 3
    u=x;v=y
    seam=np.maximum(line(u,M,1.7),line(v,M+1,1.44))
    lip=np.maximum(line(u,M,4.1),line(v,M+1,3.2))
    r=np.hypot(mark(u*M*2)-.085,mark(v*(M+1))-.055)*N/M
    screw=clip(4.3-r)*clip(r-2.)+clip(1.2-r)
    groove=line(x,M*2,.85)*clip((mark(v*(M+1))-.1)*65)
    brushed=.55*n(4,2024)+.31*n(8,1300)+.14*n(192,1480)
    chip=clip(.86*n(389)+.57*n(890)+.44*smoke-1.45+lip*.71)
    scratches=np.zeros_like(x)
    for i in range(2300):
        a,b=rng.integers(0,N,2);length=int(4+rng.exponential(16))
        cv2.line(scratches,(int(a),int(b)),(int(a+length),int(b+rng.uniform(-.7,.7)*length)),float(rng.uniform(.09,.81)),1,cv2.LINE_AA)
    amount=1 if metal else .47
    wear=clip(.57*smoke-.57)
    h=.013*grit+amount*.035*brushed-.19*seam-.051*lip-.081*chip-.08*scratches-.28*screw-.073*groove
    a=.911+.026*grit+.046*smoke+.059*brushed*amount-.39*seam+.026*lip-.19*chip-.26*screw-.11*groove-.101*wear+.155*scratches
    pbr('Alloy' if metal else 'Enamel',h*amount,a,wear+.62*chip)
r=np.hypot(x-.5,y-.5)*2
cloud=n(8)+.53*n(19)+.29*n(38)+.19*n(77)+.11*n(145)+.067*n(400)
opacity=clip(1-r*r)**3*clip(.625+.241*cloud+.074*smoke)
save('Plume',opacity,opacity,opacity)
