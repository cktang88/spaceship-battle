"""Prepare environment buffers and generate original tileable hull material maps.
Run in project root. No downloaded game artwork enters the rendering pipeline.
"""
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFont
import cv2,OpenEXR,math
from scipy.ndimage import gaussian_filter
import sys
cv2.setNumThreads(3)
dst=Path('workshop/maps')
dst.mkdir(exist_ok=True)
def atlas():
    # Decode the agency's linear galactic OpenEXR texture. Preserve HDR values.
    with OpenEXR.File("research/data/starmap.exr") as f:
        a=f.channels()['RGB'].pixels
        assert a.shape==(4096,8192,3)
        a.astype('f').tofile(dst/'sky.f')
    # Native LRO DEM, in kilometers. Store surface normal offsets in local tangent space.
    h=cv2.imread('research/data/height.tif',cv2.IMREAD_UNCHANGED)
    h=np.nan_to_num(h)
    w=h.shape[1]; d=2*math.pi*1737.4/w
    c=1/np.clip(np.cos(np.linspace(-1.57,1.57,w//2)),.18,1.)[:,None]
    ny,nx=np.gradient(h,d)
    lum=cv2.imread('research/plates/albedo.jpg',0)
    lum=cv2.resize(lum,(w,w//2),interpolation=cv2.INTER_CUBIC).astype('f')/255
    a=np.stack((nx*c,ny,lum),-1).astype('f')
    a.tofile(dst/'moon.f')
def details():
    # Albedo, surface tilt, and recesses in millimetre-scale repetition units.
    r=np.random.default_rng(51229725)
    n=2048
    def noise(n0,blur=0):
        x=r.standard_normal((n0,n0),dtype=np.float32)
        if blur:x=cv2.GaussianBlur(x,(0,0),blur)
        return cv2.resize(x,(n,n),interpolation=cv2.INTER_CUBIC)
    alb=.92+noise(11)*.096+noise(53)*.051+noise(168)*.04+noise(n)*.05
    he=noise(61)*.007+noise(n)*.006
    lamp=np.zeros((n,n),'f')
    mat=noise(31)*.075+noise(110)*.048
    def zone(x,y,w,h,depth):
        if (w>108 or h>108 or (max(w,h)>49 and r.random()<.62)) and depth<9:
            wide=w>h*r.uniform(.5,1.6)
            split=round((w if wide else h)*r.uniform(.34,.66))
            if wide:zone(x,y,split,h,depth+1);zone(x+split,y,w-split,h,depth+1)
            else:zone(x,y,w,split,depth+1);zone(x,y+split,w,h-split,depth+1)
            return
        bias=r.uniform(.78,1.17)
        alb[y:y+h,x:x+w]*=bias
        he[y:y+h,x:x+w]+=r.uniform(-.07,.12)
        mat[y:y+h,x:x+w]+=r.uniform(-.13,.14)
        for dx,dy in ((1,h),(w,1)):
            sl=np.s_[y:y+dy,x:x+dx]
            alb[sl]*=r.uniform(.16,.66);he[sl]-=.3
        x+=2;y+=2;w-=4;h-=4
        if w<5 or h<5:return
        choice=r.integers(17)
        if choice==1 and w>14 and h>10:
            alb[y:y+h,x:x+w]*=.38
            he[y:y+h,x:x+w]-=.18
            for j in range(y+3,y+h-1,4):
                alb[j,x+2:x+w-1]*=1.77
                he[j,x+2:x+w-1]+=.18
        elif choice in (2,3,4):
            for j in range(y+1,y+h-1,10):
                for i in (x+1,x+w-2):
                    alb[j-1:j+2,i-1:i+2]*=.72
                    he[j,i]-=.47
        elif choice==5:
            s=min(h//2,6)
            alb[y:y+s,x:x+w]*=.27
            he[y:y+s,x:x+w]-=.13
            for i in range(x+3,x+w-3,7):
                if r.random()<.34:lamp[y+2:y+3,i:i+4]=r.uniform(.2,1.)
        elif choice in (6,7):
            s=max(1,w//12)
            alb[y:y+h,x+s:x+s+1]*=.65
            he[y:y+h,x+s:x+s+1]+=.27
        elif choice==9 and w>19 and h>12:
            he[y+2:y+h-2,x+2:x+w-2]+=.12;alb[y+2:y+h-2,x+2:x+w-2]*=r.uniform(.5,1.06)
            alb[y+4:y+6,x+4:x+9]*=.2
            alb[y+4:y+6,x+11:x+13]*=1.4
        elif choice==10:
            he[y:y+h,x:x+w]+=.19
            alb[y,x:x+w]*=1.4
    for y in range(0,n,512):
        for x in range(0,n,512):zone(x,y,512,512,0)
    for i in range(2200):
        x,y=r.integers(n,size=2)
        length=r.integers(8,256)
        a=min(length,n-x)
        alb[y,x:x+a]*=r.uniform(.81,1.13)
        he[y,x:x+a]+=r.uniform(-.08,.05)
    # Tiling finite differences.
    slope=lambda i:np.roll(he,-1,i)-np.roll(he,1,i)
    out=np.stack((np.clip(alb,.05,1.5),slope(1),slope(0),mat,lamp),axis=2).astype('f')
    for level in range(7):
        out.tofile(dst/f'plating{level}.f')
        out=out.reshape(out.shape[0]//2,2,out.shape[1]//2,2,5).mean((1,3))
    # In-world livery. This mask is projected on the hull in object coordinates.
    atlas=Image.new('L',(2048,1024))
    g=ImageDraw.Draw(atlas)
    font='/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
    def draw(x,y,t,size):g.text((x,y),t,fill=232,font=ImageFont.truetype(font,size),anchor='lt')
    for j,(n,txt) in enumerate([('347','SOUNDING'),('07','ASSIZE'),('01','CRADLE'),('02','CRADLE'),('03','CRADLE'),('36','WEIR'),('62','SHOAL'),('16','PHAROS')]):
        y=j*128
        draw(10,y+5,n,140)
        draw(340,y+12,txt,92)
        for i in range(8):
            u=910+i*43
            g.polygon([(u,y+114),(u+22,y+114),(u+78,y+12),(u+56,y+12)],fill=220)
        for i in range(4):g.rectangle((1440+i*33,y+12,1462+i*33,y+112),fill=246)
        draw(1660,y+14,'R   /   '+n,69)
    np.asarray(atlas).tofile(dst/'marks.b')
if __name__=='__main__':
    if len(sys.argv)<2 or 'atlas' in sys.argv:atlas()
    if len(sys.argv)<2 or 'details' in sys.argv:details()
