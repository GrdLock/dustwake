"""Build wrapping 4K terrain materials from CC0 scan samples. See CREDITS.md."""
from pathlib import Path
import numpy as np, cv2, zlib,sys
src=Path(sys.argv[1])
out=Path(__file__).resolve().parent.parent/'Content'/'Circuit'
N=4096
rng=np.random.default_rng(204573)
sat=lambda a:np.clip(a,0,1)
cv2.setNumThreads(4)
def bake(name,materials):
    stone=name=='Mesa'
    def seednoise(n):return rng.normal(size=(n,n)).astype('f')
    seeds=[seednoise(k) for k in (4,9,21,46,100,217,451,936,12,26,5,11,43,83)]
    def noise(i):
        g=seeds[i]
        return cv2.remap(g,x*g.shape[0],y*g.shape[0],cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
    scans=[]
    for id,a,b in materials:
        maps=[cv2.imread(str(src/(id+'_'+tag+'.jpg'))) for tag in ['Diffuse','nor_dx']]
        gray=cv2.cvtColor(maps[0],cv2.COLOR_BGR2GRAY)
        scans.append((a,b,gray.mean(),gray.std(),*maps))
    dif=np.empty((N,N,4),np.uint8)
    norm=np.empty_like(dif)
    for row in range(0,N,256):
        y,x=np.mgrid[row:row+256,0:N].astype('f')/N
        broad=noise(0)+.52*noise(1)+.29*noise(2)+.17*noise(3)+.093*noise(4)
        weather=noise(8)+.45*noise(9)+.21*noise(12)+.11*noise(13)
        U=x+.012*noise(10)+.0044*noise(9)+.00076*noise(4)
        V=y+.009*noise(0)+.0032*noise(11)+.00069*noise(3)
        mask=sat(.44+.56*broad+.15*weather+.055*noise(5))
        other=sat((weather-(.54 if stone else .93))*.84+.16*noise(4)+.092*noise(6))
        w=[(1-other)*(1-mask),(1-other)*mask,other]
        value=np.zeros_like(U);nx=np.zeros_like(U);ny=np.zeros_like(U)
        for (a,b,m,s,c,n),weight in zip(scans,w):
            u=(a*U+b*V)*2048;v=(a*V-b*U)*2048
            def sample(grid):return cv2.remap(grid,u,v,cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP).astype('f')
            light=cv2.cvtColor(sample(c),cv2.COLOR_BGR2GRAY)
            slope=sample(n)/127.5-1.
            value+=weight*np.clip((light-m)/max(15,s),-3,2.4)
            scale=(a*a+b*b)**-.5
            nx+=weight*(a*slope[:,:,2]-b*slope[:,:,1])*scale
            ny+=weight*(b*slope[:,:,2]+a*slope[:,:,1])*scale
        fine=noise(7)
        if stone:
            bands=np.sin(2*np.pi*(34*V+.37*noise(10)+.082*noise(2)))
            # Weathered laminae, mineral inclusions and hairline joints.
            bed=2*np.pi*(15*V+.43*noise(10)+.16*noise(11)+.034*noise(3))
            seam=(.5+.5*np.cos(bed))**18 * sat(.52+.38*weather)
            grain=(.5+.5*np.cos(bed*5+.41*noise(4)))**9
            fissure=np.exp(-np.square((noise(2)+.31*noise(3)+.107*noise(4)+.03*noise(6))*20))*sat(.09+.42*noise(8))
            stain=sat(-.55*noise(9)+.22*noise(4)-.44)
            gray=.805+.146*value+.024*broad+.025*bands+.014*fine-.19*seam-.064*grain-.21*fissure-.044*stain
            relief=.56*seam+.093*grain+.36*fissure-.065*value
            nx+=cv2.Sobel(relief,cv2.CV_32F,1,0,ksize=3)*.52
            ny+=cv2.Sobel(relief,cv2.CV_32F,0,1,ksize=3)*.52
            hue=.042*mask-.05*other+.047*stain
            nx*=1.24;ny*=1.24
        else:
            # Two interleaved wind directions. Integer frequencies keep each
            # wave, its slope and the masks periodic across texture boundaries.
            a=2*np.pi*(69*V+12*U+.74*noise(10)+.22*noise(11)+.062*noise(3))
            b=2*np.pi*(119*V-39*U+.73*noise(0)+.19*noise(2)+.051*noise(3))
            cover=sat(.57+.53*noise(11)-.22*noise(2))
            wind=sat(.63-.58*weather-.18*noise(2)-.4*other)
            erosion=sat(.24+.27*weather+.22*noise(4)+.12*noise(5))
            ripple=cover*(np.sin(a)+.20*np.sin(2*a))+(1-cover)*.59*np.sin(b)
            gray=.856+.061*value-.046*other+.019*wind*ripple+.015*fine-.018*erosion
            hue=.039*mask-.033*other+.011*weather
            small=(1-cover)*.107*np.cos(b)
            large=cover*.132*(np.cos(a)+.374*np.cos(2*a))
            nx+=wind*(large*.174-small*.327)
            ny+=wind*(large+small)
        z=1/np.sqrt(nx*nx+ny*ny+1)
        for dest,channels in [(dif,[gray-hue,gray-.35*hue,gray+.21*hue]),(norm,[.5+.5*z,.5+.5*z*ny,.5+.5*z*nx])]:
            for k,c in enumerate(channels):dest[row:row+256,:,k]=np.rint(sat(c)*255)
            dest[row:row+256,:,3]=255
    for suffix,a in [('',dif),('N',norm)]:
        (out/(name+suffix+'.dwmap')).write_bytes(zlib.compress(a.tobytes(),2))
        print(name+suffix,flush=True)
if '--rock-only' not in sys.argv:bake('Dune',[('red_sand',3,1),('sand_01',4,-3),('gravelly_sand',6,1)])
if '--sand-only' not in sys.argv:bake('Mesa',[('cliff_side',1,0),('rock_face',2,0),('rock_boulder_cracked',2,-1)])
